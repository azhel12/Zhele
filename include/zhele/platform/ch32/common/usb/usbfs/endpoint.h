/**
 * @file
 * @brief Implements USB endpoint for WCH USBFS device controller
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_ENDPOINT_H
#define ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_ENDPOINT_H

#include <zhele/common/usb/endpoint.h>

#include "../../ioreg.h"

#include <cstddef>
#include <cstring>

/*
 * Family header must define Zhele::Usb::Private::UsbfsLayout before including this file:
 *  - CtrlType, TxResShift, RxResShift, TxTog, RxTog: UEPn TX/RX control registers layout;
 *  - static consteval UsbfsEndpointRegs Endpoint(unsigned number): registers offsets
 *    (Dma == 0 for an endpoint that the family does not support).
 */

namespace Zhele::Usb
{
    namespace Private
    {
        constexpr uint16_t UsbfsTxResMask = 0x03 << UsbfsLayout::TxResShift;
        constexpr uint16_t UsbfsRxResMask = 0x03 << UsbfsLayout::RxResShift;

        constexpr uint8_t UsbfsTogOk = 0x40;
        constexpr uint8_t UsbfsTokenMask = 0x30;
        constexpr uint8_t UsbfsTokenOut = 0x00;
        constexpr uint8_t UsbfsTokenIn = 0x20;
        constexpr uint8_t UsbfsTokenSetup = 0x30;
        constexpr uint8_t UsbfsEndpointMask = 0x0f;

        constexpr uint16_t UsbfsResponse(EndpointStatus status)
        {
            switch (status) {
            case EndpointStatus::Valid: return 0b00;
            case EndpointStatus::Stall: return 0b11;
            default: return 0b10;
            }
        }

        /**
         * @brief Endpoint DMA buffer
         *
         * @details Bidirectional endpoint (except Ep0) takes RX buffer at DMA address
         * and TX buffer at DMA address + 64. Ep0 shares single buffer for both directions.
         */
        template<typename _Base>
        struct UsbfsBuffer
        {
            static constexpr bool Split = _Base::Direction == EndpointDirection::Bidirectional && _Base::Number != 0;
            static constexpr unsigned Size = Split ? 64 + _Base::MaxPacketSize : _Base::MaxPacketSize;

            alignas(4) static inline uint8_t Data[(Size + 3) & ~3u];

            static constexpr uint8_t* Rx = Data;
            static constexpr uint8_t* Tx = Split ? Data + 64 : Data;
        };
    }

    /**
     * @brief Implements endpoint
     *
     * @tparam _Base Base endpoint (EndpointBase specialization)
     */
    template <typename _Base>
    class Endpoint : public _Base
    {
        static constexpr auto Regs = Private::UsbfsLayout::Endpoint(_Base::Number);
        using CtrlType = Private::UsbfsLayout::CtrlType;

        static_assert(Regs.Dma != 0, "Endpoint number is not supported by USBFS");
        static_assert(_Base::MaxPacketSize <= 64, "USBFS max packet size is 64 bytes");
        static_assert(_Base::Type != EndpointType::BulkDoubleBuffered && _Base::Type != EndpointType::ControlStatusOut, "Endpoint type is not supported by USBFS");

        static volatile CtrlType& TxCtrl() { return *reinterpret_cast<volatile CtrlType*>(USBFS_BASE + Regs.TxCtrl); }
        static volatile CtrlType& RxCtrl() { return *reinterpret_cast<volatile CtrlType*>(USBFS_BASE + Regs.RxCtrl); }

        static void SetTx(EndpointStatus status, CtrlType toggle = 0)
        {
            TxCtrl() = ((TxCtrl() ^ toggle) & ~Private::UsbfsTxResMask) | (Private::UsbfsResponse(status) << Private::UsbfsLayout::TxResShift);
        }

        static void SetRx(EndpointStatus status, CtrlType toggle = 0)
        {
            RxCtrl() = ((RxCtrl() ^ toggle) & ~Private::UsbfsRxResMask) | (Private::UsbfsResponse(status) << Private::UsbfsLayout::RxResShift);
        }
    public:
        static const uint16_t Number = _Base::Number;
        static const EndpointDirection Direction = _Base::Direction;
        static const EndpointType Type = _Base::Type;
        static const uint16_t MaxPacketSize = _Base::MaxPacketSize;
        static const uint8_t Interval = _Base::Interval;

        static volatile uint16_t& TxLenReg() { return *reinterpret_cast<volatile uint16_t*>(USBFS_BASE + Regs.TxLen); }

        /**
         * @brief Configure endpoint buffer and mode, reset toggles
         *
         * @param [in] rx Enable receiving
         * @param [in] tx Enable transmittal
         *
         * @par Returns
         *  Nothing
         */
        static void Configure(bool rx, bool tx)
        {
            *reinterpret_cast<volatile uint32_t*>(USBFS_BASE + Regs.Dma) = reinterpret_cast<uint32_t>(Private::UsbfsBuffer<_Base>::Data);

            if constexpr (_Base::Number != 0) {
                *reinterpret_cast<volatile uint8_t*>(USBFS_BASE + Regs.Mod) |= (rx ? Regs.RxEnable : 0) | (tx ? Regs.TxEnable : 0);
            }

            TxLenReg() = 0;
            TxCtrl() = Private::UsbfsResponse(EndpointStatus::Nak) << Private::UsbfsLayout::TxResShift;
            RxCtrl() = (RxCtrl() & ~(Private::UsbfsRxResMask | Private::UsbfsLayout::RxTog))
                | (Private::UsbfsResponse(rx ? EndpointStatus::Valid : EndpointStatus::Nak) << Private::UsbfsLayout::RxResShift);
        }

        /**
         * @brief Set endpoint`s RX status
         *
         * @param [in] status New status
         *
         * @par Returns
         *  Nothing
         */
        static void SetRxStatus(EndpointStatus status)
        {
            SetRx(status);
        }

        /**
         * @brief Set endpoint`s TX status
         *
         * @param [in] status New status
         *
         * @par Returns
         *  Nothing
         */
        static void SetTxStatus(EndpointStatus status)
        {
            SetTx(status);
        }

        /**
         * @brief Prepare both toggles for control transfer data stage (DATA1)
         *
         * @par Returns
         *  Nothing
         */
        static void SetupStage()
        {
            TxCtrl() = (TxCtrl() & ~(Private::UsbfsTxResMask | Private::UsbfsLayout::TxTog)) | Private::UsbfsLayout::TxTog
                | (Private::UsbfsResponse(EndpointStatus::Nak) << Private::UsbfsLayout::TxResShift);
            RxCtrl() = (RxCtrl() & ~(Private::UsbfsRxResMask | Private::UsbfsLayout::RxTog)) | Private::UsbfsLayout::RxTog
                | (Private::UsbfsResponse(EndpointStatus::Nak) << Private::UsbfsLayout::RxResShift);
        }

        /**
         * @brief Handle completed IN transaction (flip toggle, NAK until next packet)
         *
         * @par Returns
         *  Nothing
         */
        static void CompleteTx()
        {
            SetTx(EndpointStatus::Nak, Private::UsbfsLayout::TxTog);
        }

        /**
         * @brief Handle completed OUT transaction (flip toggle, NAK until RX handled)
         *
         * @par Returns
         *  Nothing
         */
        static void CompleteRx()
        {
            SetRx(EndpointStatus::Nak, Private::UsbfsLayout::RxTog);
        }
    };

    /**
     * @brief Implements endpoint data writer
     *
     * @tparam _Base Endpoint base
     */
    template<typename _Base>
    class EndpointWriter
    {
        using Ep = Endpoint<_Base>;
    public:
        static void SendData(uint16_t size)
        {
            Ep::TxLenReg() = size;
            Ep::SetTxStatus(EndpointStatus::Valid);
        }

        static void SendData(const void* data, uint16_t size)
        {
            memcpy(Private::UsbfsBuffer<_Base>::Tx, data, size);
            SendData(size);
        }
    };

    template<typename _Base>
    using UsbfsTxSupport = EndpointWithTxSupport<_Base, Endpoint<_Base>, EndpointWriter<_Base>>;

    namespace Private
    {
        IO_STRUCT_WRAPPER(USBFSD, UsbfsRegs, USBFSD_TypeDef);
    }

    /**
     * @brief Implements out (RX) endpoint
     *
     * @tparam _Base Endpoint base
     */
    template<typename _Base>
    class UsbfsOutEndpoint : public Endpoint<_Base>, public EndpointWithRxSupport
    {
        using Base = Endpoint<_Base>;
        static inline uint16_t _rxCount = 0;
    public:
        static constexpr uint8_t* Buffer = Private::UsbfsBuffer<_Base>::Rx;

        struct BufferCount
        {
            static uint16_t Get() { return _rxCount; }
        };

        static void Reset()
        {
            Base::Configure(true, false);
        }

        static void Handler()
        {
            if (Private::UsbfsRegs()->INT_ST & Private::UsbfsTogOk) {
                Base::CompleteRx();
                _rxCount = Private::UsbfsRegs()->RX_LEN;
                HandleRx();
            }
        }

        static void HandleRx();
    };

    /**
     * @brief Implements in (TX) endpoint
     *
     * @tparam _Base Endpoint base
     */
    template<typename _Base>
    class UsbfsInEndpoint : public Endpoint<_Base>, public UsbfsTxSupport<_Base>
    {
        using Base = Endpoint<_Base>;
        using TxModule = UsbfsTxSupport<_Base>;
    public:
        static constexpr uint8_t* Buffer = Private::UsbfsBuffer<_Base>::Tx;

        static void Reset()
        {
            Base::Configure(false, true);
        }

        static void Handler()
        {
            Base::CompleteTx();
            TxModule::HandleTx();
        }
    };

    /**
     * @brief Implements bidirectional endpoint
     *
     * @tparam _Base Endpoint base
     */
    template<typename _Base>
    class UsbfsBidirectionalEndpoint : public Endpoint<_Base>, public EndpointWithRxSupport, public UsbfsTxSupport<_Base>
    {
        using Base = Endpoint<_Base>;
        using TxModule = UsbfsTxSupport<_Base>;
        static inline uint16_t _rxCount = 0;
    public:
        static constexpr uint8_t* RxBuffer = Private::UsbfsBuffer<_Base>::Rx;
        static constexpr uint8_t* TxBuffer = Private::UsbfsBuffer<_Base>::Tx;

        struct RxBufferCount
        {
            static uint16_t Get() { return _rxCount; }
        };

        static void Reset()
        {
            Base::Configure(true, true);
        }

        /**
         * @brief Handle OUT transaction
         *
         * @retval true New packet received
         * @retval false Repeated packet (toggle mismatch), ignored
         */
        static bool ReceivePacket()
        {
            if ((Private::UsbfsRegs()->INT_ST & Private::UsbfsTogOk) == 0) {
                return false;
            }

            Base::CompleteRx();
            _rxCount = Private::UsbfsRegs()->RX_LEN;
            return true;
        }

        static void Handler()
        {
            if ((Private::UsbfsRegs()->INT_ST & Private::UsbfsTokenMask) == Private::UsbfsTokenIn) {
                Base::CompleteTx();
                TxModule::HandleTx();
            } else if (ReceivePacket()) {
                HandleRx();
            }
        }

        static void HandleRx();
    };

    template<uint8_t Number, EndpointType Type, uint16_t MaxPacketSize, uint8_t Interval = 0>
    using InEndpoint = UsbfsInEndpoint<InEndpointBase<Number, Type, MaxPacketSize, Interval>>;

    template<uint8_t Number, EndpointType Type, uint16_t MaxPacketSize, uint8_t Interval = 0>
    using OutEndpoint = UsbfsOutEndpoint<OutEndpointBase<Number, Type, MaxPacketSize, Interval>>;

    template<uint8_t Number, EndpointType Type, uint16_t MaxPacketSize, uint8_t Interval = 0>
    using BidirectionalEndpoint = UsbfsBidirectionalEndpoint<BidirectionalEndpointBase<Number, Type, MaxPacketSize, Interval>>;

    template<uint16_t MaxPacketSize = 64>
    using ZeroEndpoint = UsbfsBidirectionalEndpoint<ZeroEndpointBase<MaxPacketSize>>;
}

#endif // ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_ENDPOINT_H
