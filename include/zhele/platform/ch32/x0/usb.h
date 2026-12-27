/**
 * @file
 * @brief Implements USB device for ch32x035 series
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_CH32_X0_USB_H
#define ZHELE_PLATFORM_CH32_X0_USB_H

#include <ch32x035.h>

#include "clock.h"
#include "iopins.h"

#include "../common/usb/usbfs/layout.h"

#include <cstddef>

namespace Zhele::Usb::Private
{
    struct UsbfsLayout
    {
        using CtrlType = uint16_t;
        static constexpr CtrlType TxResShift = 0;
        static constexpr CtrlType RxResShift = 2;
        static constexpr CtrlType TxTog = 0x40;
        static constexpr CtrlType RxTog = 0x80;

        static consteval UsbfsEndpointRegs Endpoint(unsigned number)
        {
            #define ZHELE_USBFS_EP(N, MOD, RX, TX) {offsetof(USBFSD_TypeDef, UEP##N##_DMA), offsetof(USBFSD_TypeDef, UEP##N##_TX_LEN), \
                offsetof(USBFSD_TypeDef, UEP##N##_CTRL_H), offsetof(USBFSD_TypeDef, UEP##N##_CTRL_H), MOD, RX, TX}
            switch (number) {
            case 0: return ZHELE_USBFS_EP(0, 0, 0, 0);
            case 1: return ZHELE_USBFS_EP(1, offsetof(USBFSD_TypeDef, UEP4_1_MOD), 0x80, 0x40);
            case 2: return ZHELE_USBFS_EP(2, offsetof(USBFSD_TypeDef, UEP2_3_MOD), 0x08, 0x04);
            case 3: return ZHELE_USBFS_EP(3, offsetof(USBFSD_TypeDef, UEP2_3_MOD), 0x80, 0x40);
            case 5: return ZHELE_USBFS_EP(5, offsetof(USBFSD_TypeDef, UEP567_MOD), 0x02, 0x01);
            case 6: return ZHELE_USBFS_EP(6, offsetof(USBFSD_TypeDef, UEP567_MOD), 0x08, 0x04);
            case 7: return ZHELE_USBFS_EP(7, offsetof(USBFSD_TypeDef, UEP567_MOD), 0x20, 0x10);
            default: return {}; // Ep4 shares Ep0 buffer, not supported
            }
            #undef ZHELE_USBFS_EP
        }
    };
}

#include "../common/usb/usbfs/controller.h"

namespace Zhele::Usb
{
    namespace Private
    {
        struct UsbfsPhy
        {
            static void Enable()
            {
                Zhele::Clock::AfioClock::Enable();

                IO::Pc16::Port::Enable();
                IO::Pc16::SetConfiguration<IO::Pc16::Configuration::In>();
                IO::Pc17::SetConfiguration<IO::Pc17::Configuration::In>();
                IO::Pc17::SetPullMode<IO::Pc17::PullMode::PullUp>();

#if defined(ZHELE_USB_VDD_5V)
                AFIO->CTLR = (AFIO->CTLR & ~(AFIO_CTLR_UDP_PUE | AFIO_CTLR_UDM_PUE | AFIO_CTLR_USB_PHY_V33))
                    | AFIO_CTLR_UDP_PUE_1 | AFIO_CTLR_USB_IOEN;
#else
                AFIO->CTLR = (AFIO->CTLR & ~(AFIO_CTLR_UDP_PUE | AFIO_CTLR_UDM_PUE))
                    | AFIO_CTLR_USB_PHY_V33 | AFIO_CTLR_UDP_PUE | AFIO_CTLR_USB_IOEN;
#endif
            }
        };
    }

    using UsbController = UsbfsController<USBFS_IRQn, Zhele::Clock::UsbfsClock, Private::UsbfsPhy>;

    enum class ClockSource
    {
        Hsi, ///< USBFS is clocked from the 48 MHz system clock
    };
}

#include "../common/usb/device.h"

namespace Zhele::Usb
{
    USB_DEVICE_TEMPLATE_ARGS
    template<auto clockSource>
    void USB_DEVICE_TEMPLATE_QUALIFIER::SelectClockSource()
    {
        static_assert(std::is_same_v<decltype(clockSource), Zhele::Usb::ClockSource>, "Clock source argument must be ClockSource enum value.");
    }
}

#endif // ZHELE_PLATFORM_CH32_X0_USB_H
