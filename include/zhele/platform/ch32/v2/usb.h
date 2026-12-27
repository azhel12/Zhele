/**
 * @file
 * @brief Implements USB device (USBD or USBFS) for ch32v20x series
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_CH32_V2_USB_H
#define ZHELE_PLATFORM_CH32_V2_USB_H

#include <ch32v20x.h>

#include "clock.h"

// Two USB device controllers: USBD (PA11/PA12, default) and USBFS (PB6/PB7 on CH32V203C8)
#if defined(ZHELE_CH32_USB_USBFS)
#include "../common/usb/usbfs/layout.h"

#include <cstddef>

namespace Zhele::Usb::Private
{
    struct UsbfsLayout
    {
        using CtrlType = uint8_t;
        static constexpr CtrlType TxResShift = 0;
        static constexpr CtrlType RxResShift = 0;
        static constexpr CtrlType TxTog = 0x04;
        static constexpr CtrlType RxTog = 0x04;

        static consteval UsbfsEndpointRegs Endpoint(unsigned number)
        {
            #define ZHELE_USBFS_EP(N, MOD, RX, TX) {offsetof(USBFSD_TypeDef, UEP##N##_DMA), offsetof(USBFSD_TypeDef, UEP##N##_TX_LEN), \
                offsetof(USBFSD_TypeDef, UEP##N##_TX_CTRL), offsetof(USBFSD_TypeDef, UEP##N##_RX_CTRL), MOD, RX, TX}
            switch (number) {
            case 0: return ZHELE_USBFS_EP(0, 0, 0, 0);
            case 1: return ZHELE_USBFS_EP(1, offsetof(USBFSD_TypeDef, UEP4_1_MOD), 0x80, 0x40);
            case 2: return ZHELE_USBFS_EP(2, offsetof(USBFSD_TypeDef, UEP2_3_MOD), 0x08, 0x04);
            case 3: return ZHELE_USBFS_EP(3, offsetof(USBFSD_TypeDef, UEP2_3_MOD), 0x80, 0x40);
            case 4: return ZHELE_USBFS_EP(4, offsetof(USBFSD_TypeDef, UEP4_1_MOD), 0x08, 0x04);
            case 5: return ZHELE_USBFS_EP(5, offsetof(USBFSD_TypeDef, UEP5_6_MOD), 0x08, 0x04);
            case 6: return ZHELE_USBFS_EP(6, offsetof(USBFSD_TypeDef, UEP5_6_MOD), 0x80, 0x40);
            case 7: return ZHELE_USBFS_EP(7, offsetof(USBFSD_TypeDef, UEP7_MOD), 0x08, 0x04);
            default: return {};
            }
            #undef ZHELE_USBFS_EP
        }
    };

    struct UsbfsPhy
    {
        static void Enable()
        {
        }
    };
}

#include "../common/usb/usbfs/controller.h"

namespace Zhele::Usb
{
    using UsbController = UsbfsController<USBFS_IRQn, Zhele::Clock::UsbfsClock, Private::UsbfsPhy>;
}

#else
#include "usbd.h"
#endif

namespace Zhele::Usb
{
    /**
     * @brief USB 48 MHz clock: PLL output divided by 1 (48 MHz), 2 (96 MHz) or 3 (144 MHz)
     */
    enum class ClockSource
    {
        Pll,
        PllDiv2,
        PllDiv3,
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

        RCC->CFGR0 = (RCC->CFGR0 & ~(0x03u << 22)) | (static_cast<uint32_t>(clockSource) << 22);
    }
}

#endif // ZHELE_PLATFORM_CH32_V2_USB_H
