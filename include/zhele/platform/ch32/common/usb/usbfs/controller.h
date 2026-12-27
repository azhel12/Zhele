/**
 * @file
 * @brief Implements USB device controller for WCH USBFS
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_CONTROLLER_H
#define ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_CONTROLLER_H

#include "endpoints_manager.h"

namespace Zhele::Usb
{
    inline void CopyFromPacketMemory(void* destination, const void* source, unsigned size)
    {
        memcpy(destination, source, size);
    }

    namespace Private
    {
        constexpr uint8_t UsbfsBaseCtrlDevPullUp = 0x20;
        constexpr uint8_t UsbfsBaseCtrlResetSie = 0x04;
        constexpr uint8_t UsbfsBaseCtrlClearAll = 0x02;
        constexpr uint8_t UsbfsBaseCtrlIntBusy = 0x08;
        constexpr uint8_t UsbfsBaseCtrlDmaEnable = 0x01;
        constexpr uint8_t UsbfsDevCtrlPullDownDisable = 0x80;
        constexpr uint8_t UsbfsDevCtrlPortEnable = 0x01;
        constexpr uint8_t UsbfsIntSuspend = 0x04;
        constexpr uint8_t UsbfsIntTransfer = 0x02;
        constexpr uint8_t UsbfsIntBusReset = 0x01;
        constexpr uint8_t UsbfsTokenSof = 0x10;
        constexpr uint8_t UsbfsAddressGpBit = 0x80;
    }

    /**
     * @brief Implements USB device controller
     *
     * @tparam _IRQNumber Irq number
     * @tparam _ClockCtrl Clock control
     * @tparam _Phy Transceiver (pins, pull-up) configuration
     */
    template<IRQn_Type _IRQNumber, typename _ClockCtrl, typename _Phy>
    class UsbfsController
    {
        static inline uint8_t _tempAddressStorage = 0x00;
    public:
        template<typename _Device>
        static void Enable();

        template<typename _Device>
        static void Reset();

        template<typename _Device>
        static void CommonHandler();

        template<typename _Device>
        static void Ep0Handler();

        template<typename _Device>
        static void SetAddress(uint16_t address);
    };

    template<IRQn_Type _IRQNumber, typename _ClockCtrl, typename _Phy>
    template<typename _Device>
    void UsbfsController<_IRQNumber, _ClockCtrl, _Phy>::Enable()
    {
        using namespace Private;

        // Each endpoint number has one DMA address shared by IN and OUT.
        static_assert([]<typename... Ep>(template_utils::type_list<Ep...>) {
            constexpr uint8_t numbers[] = {0, Ep::Number...}; // Include the control endpoint
            bool used[UsbfsEndpointMask + 1] = {};
            for (auto number : numbers) {
                if (used[number]) {
                    return false;
                }
                used[number] = true;
            }
            return true;
        }(_Device::_endpoints.remove_duplicates()), "USBFS requires unique endpoint numbers. Use BidirectionalEndpoint for shared IN/OUT.");

        _ClockCtrl::Enable();
        _Phy::Enable();

        UsbfsRegs()->BASE_CTRL = UsbfsBaseCtrlResetSie | UsbfsBaseCtrlClearAll;
        for (volatile unsigned i = 0; i < 100; ++i) {}
        UsbfsRegs()->BASE_CTRL = 0x00;
        _Device::ResetEndpoints();
        UsbfsRegs()->DEV_ADDR = 0x00;
        UsbfsRegs()->BASE_CTRL = UsbfsBaseCtrlDevPullUp | UsbfsBaseCtrlIntBusy | UsbfsBaseCtrlDmaEnable;
        UsbfsRegs()->INT_FG = 0xff;
        UsbfsRegs()->UDEV_CTRL = UsbfsDevCtrlPullDownDisable | UsbfsDevCtrlPortEnable;
        UsbfsRegs()->INT_EN = UsbfsIntSuspend | UsbfsIntBusReset | UsbfsIntTransfer;

        NVIC_EnableIRQ(_IRQNumber);
    }

    template<IRQn_Type _IRQNumber, typename _ClockCtrl, typename _Phy>
    template<typename _Device>
    void UsbfsController<_IRQNumber, _ClockCtrl, _Phy>::Reset()
    {
        _Device::ResetEndpoints();
        Private::UsbfsRegs()->DEV_ADDR = 0x00;
    }

    template<IRQn_Type _IRQNumber, typename _ClockCtrl, typename _Phy>
    template<typename _Device>
    void UsbfsController<_IRQNumber, _ClockCtrl, _Phy>::CommonHandler()
    {
        using namespace Private;

        uint8_t flags = UsbfsRegs()->INT_FG;

        if (flags & UsbfsIntTransfer) {
            uint8_t status = UsbfsRegs()->INT_ST;
            uint8_t token = status & UsbfsTokenMask;

            if (token == UsbfsTokenSetup) {
                // Endpoint field is not valid for SETUP token, SETUP always goes to Ep0
                _Device::_epHandlers.Handle(0, EndpointDirection::Out);
            } else if (token != UsbfsTokenSof) {
                _Device::_epHandlers.Handle(status & UsbfsEndpointMask, token == UsbfsTokenIn ? EndpointDirection::In : EndpointDirection::Out);
            }
            UsbfsRegs()->INT_FG = UsbfsIntTransfer;
        } else if (flags & UsbfsIntBusReset) {
            _Device::Reset();
            UsbfsRegs()->INT_FG = UsbfsIntBusReset;
        } else {
            UsbfsRegs()->INT_FG = flags;
        }
    }

    template<IRQn_Type _IRQNumber, typename _ClockCtrl, typename _Phy>
    template<typename _Device>
    void UsbfsController<_IRQNumber, _ClockCtrl, _Phy>::Ep0Handler()
    {
        using namespace Private;
        using Ep0 = typename _Device::Ep0;

        switch (UsbfsRegs()->INT_ST & UsbfsTokenMask) {
        case UsbfsTokenSetup:
            Ep0::SetupStage();
            _Device::HandleSetupRequest(reinterpret_cast<SetupPacket*>(Ep0::RxBuffer));
            break;
        case UsbfsTokenIn:
            Ep0::CompleteTx();
            Ep0::HandleTx();
            break;
        case UsbfsTokenOut:
            if (Ep0::ReceivePacket()) {
                Ep0::TryHandleDataTransfer();
            }
            break;
        }
    }

    template<IRQn_Type _IRQNumber, typename _ClockCtrl, typename _Phy>
    template<typename _Device>
    void UsbfsController<_IRQNumber, _ClockCtrl, _Phy>::SetAddress(uint16_t address)
    {
        using Ep0 = typename _Device::Ep0;

        _tempAddressStorage = address;
        Ep0::SendZLP([](){
            Private::UsbfsRegs()->DEV_ADDR = (Private::UsbfsRegs()->DEV_ADDR & Private::UsbfsAddressGpBit) | _tempAddressStorage;
            Ep0::SetRxStatus(EndpointStatus::Valid);
        });
    }
}

#endif // ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_CONTROLLER_H
