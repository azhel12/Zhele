/**
 * @file
 * @brief Implements USB device (USBD) for ch32v20x series
 *
 * USBD is register compatible with STM32F1 USB device peripheral (EPnR at 0x40005C00,
 * 16-bit packet memory cells with 32-bit stride at 0x40006000), so STM32 PMA backend is
 * reused as is. ch32v20x.h has no definitions for USBD, they are provided here
 * with STM32 CMSIS names.
 *
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_CH32_V2_USBD_H
#define ZHELE_PLATFORM_CH32_V2_USBD_H

#include <ch32v20x.h>

#include "clock.h"

typedef struct
{
    __IO uint16_t EP0R;
    __IO uint16_t RESERVED0;
    __IO uint16_t EP1R;
    __IO uint16_t RESERVED1;
    __IO uint16_t EP2R;
    __IO uint16_t RESERVED2;
    __IO uint16_t EP3R;
    __IO uint16_t RESERVED3;
    __IO uint16_t EP4R;
    __IO uint16_t RESERVED4;
    __IO uint16_t EP5R;
    __IO uint16_t RESERVED5;
    __IO uint16_t EP6R;
    __IO uint16_t RESERVED6;
    __IO uint16_t EP7R;
    __IO uint16_t RESERVED7[17];
    __IO uint16_t CNTR;
    __IO uint16_t RESERVED8;
    __IO uint16_t ISTR;
    __IO uint16_t RESERVED9;
    __IO uint16_t FNR;
    __IO uint16_t RESERVEDA;
    __IO uint16_t DADDR;
    __IO uint16_t RESERVEDB;
    __IO uint16_t BTABLE;
    __IO uint16_t RESERVEDC;
} USB_TypeDef;

#define USB_BASE                (APB1PERIPH_BASE + 0x00005C00UL)
#define USB_PMAADDR             (APB1PERIPH_BASE + 0x00006000UL)
#define USB                     ((USB_TypeDef *)USB_BASE)

#define USB_EP_CTR_RX           0x8000U
#define USB_EP_DTOG_RX          0x4000U
#define USB_EPRX_STAT           0x3000U
#define USB_EP_SETUP            0x0800U
#define USB_EP_T_FIELD          0x0600U
#define USB_EP_KIND             0x0100U
#define USB_EP_CTR_TX           0x0080U
#define USB_EP_DTOG_TX          0x0040U
#define USB_EPTX_STAT           0x0030U
#define USB_EPADDR_FIELD        0x000FU
#define USB_EPREG_MASK          (USB_EP_CTR_RX | USB_EP_SETUP | USB_EP_T_FIELD | USB_EP_KIND | USB_EP_CTR_TX | USB_EPADDR_FIELD)

#define USB_EP_BULK             0x0000U
#define USB_EP_CONTROL          0x0200U
#define USB_EP_ISOCHRONOUS      0x0400U
#define USB_EP_INTERRUPT        0x0600U

#define USB_CNTR_CTRM           0x8000U
#define USB_CNTR_RESETM         0x0400U
#define USB_ISTR_CTR            0x8000U
#define USB_ISTR_RESET          0x0400U
#define USB_ISTR_DIR            0x0010U
#define USB_ISTR_EP_ID          0x000FU
#define USB_DADDR_EF            0x0080U
#define USB_DADDR_ADD           0x007FU

// CH32 ioreg.h already provides IO_REG_WRAPPER and friends, STM32 one would redefine them
#define ZHELE_PLATFORM_STM32_COMMON_IOREG_H

// STM32F1 selects F1 packet memory layout (16-bit cells with 32-bit stride) in hw.h
#define STM32F1
#include "../../stm32/common/usb/hw.h"
#undef STM32F1

#include "../../stm32/common/usb/pma/controller.h"

namespace Zhele::Usb
{
    namespace Private
    {
        /**
         * @brief USBD clock and internal D+ pull-up
         */
        struct UsbdControl
        {
            static void Enable()
            {
                Zhele::Clock::Apb1PeriphClockEnable::Or(RCC_USBEN);
                EXTEN->EXTEN_CTR |= EXTEN_USBD_PU_EN;
            }
        };
    }

    IO_STRUCT_WRAPPER(USB, UsbRegs, USB_TypeDef);

    using UsbController = PmaController<UsbRegs, USB_LP_CAN1_RX0_IRQn, Private::UsbdControl>;
}

#endif // ZHELE_PLATFORM_CH32_V2_USBD_H
