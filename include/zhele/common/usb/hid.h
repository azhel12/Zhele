/**
 * @file
 * Implement USB-HID class
 * 
 * @author Aleksei Zhelonkin
 * @date 2021
 * @license MIT
 */

#ifndef ZHELE_COMMON_USB_HID_H
#define ZHELE_COMMON_USB_HID_H

#include "interface.h"

#include <zhele/common/template_utils/type_list.h>

#include <span>

namespace Zhele::Usb
{
    enum class HidReportType : uint8_t
    {
        Input = 1,
        Output = 2,
        Feature = 3
    };

    enum class HidRequest : uint8_t
    {
        GetReport = 0x01,
        SetReport = 0x09,
        SetIdle = 0x0a
    };

    /**
     * @brief Implements HID report
     * 
     * @tparam _Data Raw report bytes
     */
    template<uint8_t... _Data>
    struct HidReport
    {
        static constexpr std::array<uint8_t, sizeof...(_Data)> Data = {_Data...};
    };

    /**
     * @brief Implements HID descriptor
     * 
     * @tparam _Version Version
     * @tparam _Reports All reports
     */
    template<uint16_t _Version = 0x0200, typename... _Reports>
    class HidImpl
    {
        static constexpr auto Reports = Zhele::template_utils::type_list<_Reports...>{};

        /**
         * @brief Total reports size
         * 
         * @returns Reports size
         */
        static consteval unsigned GetReportsSize()
        {
            unsigned size = 0;

            Reports.foreach([&size](auto report) {
                size += report.Data.size();
            });

            return size;
        }

    public:

        /**
         * @brief Build reports descriptors
         * 
         * @returns Report descriptor bytes
         */
        static consteval auto GetDescriptor()
        {
            constexpr unsigned size = 0x06 + 3 * sizeof...(_Reports);

            std::array<uint8_t, size> result = {
                size,                                       // Lenght
                0x21,                                       // Descriptor type
                _Version & 0xff, (_Version >> 8) & 0xff,    // Version
                0x00,                                       // County code
                sizeof...(_Reports)                         // Reports count
            };

            auto dst = result.begin();
            std::advance(dst, 0x06);

            Reports.foreach([&dst](auto report) {
                *(dst++) = 0x22;
                *(dst++) = report.Data.size() & 0xff;
                *(dst++) = (report.Data.size() >> 8) & 0xff;
            });

            return result;
        }

        /**
         * @brief Fill HID reports
         * 
         * @param [out] address Destination memory
         * 
         * @returns Total bytes writter
         */
        static consteval auto GetReports()
        {
            constexpr auto size = GetReportsSize();
            
            std::array<uint8_t, size> result;
            auto dst = result.begin();

            Reports.foreach([&dst](auto report) {
                dst = std::copy(report.Data.begin(), report.Data.end(), dst);
            });

            return result;
        }
    };

    /**
     * @brief Implements HID interface
     * 
     * @tparam _Number Interface number
     * @tparam _AlternateSetting Interface alternate setting
     * @tparam _Class Interface class
     * @tparam _SubClass Interface subclass
     * @tparam _Protocol Interface protocol
     * @tparam _HidImpl HidImpl instance
     * @tparam _Ep0 Zero endpoint instance
     * @tparam _Endpoints Endpoints 
     * 
     */
    template <uint8_t _Number, uint8_t _AlternateSetting, uint8_t _SubClass, uint8_t _Protocol, typename _HidImpl, typename _Ep0, typename... _Endpoints>
    class HidInterface : public Interface<_Number, _AlternateSetting, InterfaceClass::Hid, _SubClass, _Protocol, _Ep0, _Endpoints...>
    {
        using Base = Interface<_Number, _AlternateSetting, InterfaceClass::Hid, _SubClass, _Protocol, _Ep0, _Endpoints...>;
        

        static consteval unsigned NestedDescriptorSize()
        {
            unsigned size = 0;

            Base::Endpoints.foreach([&size](auto endpoint) {
                size += endpoint.GetDescriptor().size();
            });

            size += _HidImpl::GetDescriptor().size();

            return size;
        }
    public:

        static std::span<const uint8_t> GetReport(HidReportType type, uint8_t id)
        {
            return {};
        }

        static bool SetReport(HidReportType type, uint8_t id, std::span<const uint8_t> data)
        {
            return false;
        }

        static void SetupHandler()
        {
            const auto& setup = *reinterpret_cast<const SetupPacket*>(_Ep0::RxBuffer);
            if (setup.RequestType.Type == 0 && setup.RequestType.Dir
                && setup.Request == StandartRequestCode::GetDescriptor
                && static_cast<GetDescriptorParameter>(setup.Value) == GetDescriptorParameter::HidReportDescriptor) {
                static constexpr auto descriptor = _HidImpl::GetReports();
                _Ep0::SendData(descriptor.data(), std::min<size_t>(setup.Length, descriptor.size()));
                return;
            }

            if (setup.RequestType.Type == 1) {
                const auto type = static_cast<HidReportType>(setup.Value >> 8);
                const auto id = static_cast<uint8_t>(setup.Value);
                switch (static_cast<HidRequest>(setup.Request)) {
                case HidRequest::GetReport:
                    if (setup.RequestType.Dir && setup.Length) {
                        auto report = GetReport(type, id);
                        if (!report.empty()) {
                            _Ep0::SendData(report.data(), std::min<size_t>(setup.Length, report.size()));
                            return;
                        }
                    }
                    break;
                case HidRequest::SetReport:
                    if (!setup.RequestType.Dir && setup.Length && setup.Length <= _Ep0::MaxPacketSize) {
                        // The data stage overwrites the setup packet in the EP0 buffer.
                        static SetupPacket pending;
                        pending = setup;
                        _Ep0::SetOutDataTransferCallback([] {
                            _Ep0::ResetOutDataTransferCallback();
                            const auto size = _Ep0::RxBufferCount::Get() & 0x3ff;
                            const auto* data = reinterpret_cast<const uint8_t*>(_Ep0::RxBuffer);
                            if (size == pending.Length && SetReport(static_cast<HidReportType>(pending.Value >> 8),
                                static_cast<uint8_t>(pending.Value), {data, pending.Length})) {
                                _Ep0::SendZLP();
                            } else {
                                _Ep0::SetTxStatus(EndpointStatus::Stall);
                            }
                        });
                        _Ep0::SetRxStatus(EndpointStatus::Valid);
                        return;
                    }
                    break;
                case HidRequest::SetIdle:
                    if (!setup.RequestType.Dir && !setup.Value && !setup.Length) {
                        _Ep0::SendZLP(); // Report only on change.
                        return;
                    }
                    break;
                }
            }

            if (!setup.RequestType.Dir && setup.Length) {
                _Ep0::SetRxStatus(EndpointStatus::Stall);
            } else {
                _Ep0::SetTxStatus(EndpointStatus::Stall);
            }
        }

        /**
         * @brief Build HID interface descriptor
         * 
         * @returns Bytes of interface descriptor
         */
        static consteval auto GetDescriptor()
        {
            constexpr unsigned size = sizeof(InterfaceDescriptor) + NestedDescriptorSize();
            std::array<uint8_t, size> result;
            auto dst = result.begin();

            constexpr auto interfacefDesc = InterfaceDescriptor {
                .Number = _Number,
                .AlternateSetting = _AlternateSetting,
                .EndpointsCount = Base::EndpointsCount,
                .Class = InterfaceClass::Hid,
                .SubClass = _SubClass,
                .Protocol = _Protocol
            }.GetBytes();
            dst = std::copy(interfacefDesc.begin(), interfacefDesc.end(), dst);

            constexpr auto reportDescriptors = _HidImpl::GetDescriptor();
            dst = std::copy(reportDescriptors.begin(), reportDescriptors.end(), dst);

            Base::Endpoints.foreach([&dst](auto endpoint){
                auto nextEndpointDescriptor = endpoint.GetDescriptor();
                dst = std::copy(nextEndpointDescriptor.begin(), nextEndpointDescriptor.end(), dst);
            });

            return result;
        }
    };
}
#endif // ZHELE_COMMON_USB_HID_H