/**
 * @file
 * @brief Describes WCH USBFS endpoint registers placement (provided by family header)
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_LAYOUT_H
#define ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_LAYOUT_H

#include <stdint.h>

namespace Zhele::Usb::Private
{
    struct UsbfsEndpointRegs
    {
        uint32_t Dma;
        uint32_t TxLen;
        uint32_t TxCtrl;
        uint32_t RxCtrl;
        uint32_t Mod;
        uint8_t RxEnable;
        uint8_t TxEnable;
    };
}

#endif // ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_LAYOUT_H
