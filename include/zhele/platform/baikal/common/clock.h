/**
 * @file
 * @brief Implements peripheral clock control for Baikal MCU
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_BAIKAL_COMMON_CLOCK_H
#define ZHELE_PLATFORM_BAIKAL_COMMON_CLOCK_H

#include <bmcu_common.h>

#include "ioreg.h"

#include <cstdint>

#ifndef HSE_VALUE
#  error "HSE_VALUE (CLKI frequency, Hz) must be defined by the build"
#endif
#ifndef HSI_VALUE
#  define HSI_VALUE 20000000u
#endif

namespace Zhele::Clock
{
    // PCLKxEN: clock gate in the low half, active-low reset in the high half.
    IO_REG_WRAPPER(CRU->PCLK0EN, Apb0ClockEnable, uint32_t);
    IO_REG_WRAPPER(CRU->PCLK1EN, Apb1ClockEnable, uint32_t);
    IO_REG_WRAPPER(CRU->PCLK2EN, Apb2ClockEnable, uint32_t);

    template <typename _Reg, uint32_t _Mask>
    struct PeriphClock
    {
        static void Enable() { _Reg::Or(_Mask); }
        static void Disable() { _Reg::And(~_Mask); }
    };

    // GPIO has no clock gate, only the reset release.
    using PortaClock = PeriphClock<Apb0ClockEnable, CRU_PCLK0EN_GPIO0RSTN_Msk>;
    using PortbClock = PeriphClock<Apb1ClockEnable, CRU_PCLK1EN_GPIO1RSTN_Msk>;
    using PortcClock = PeriphClock<Apb2ClockEnable, CRU_PCLK2EN_GPIO2RSTN_Msk>;
}

#endif // ZHELE_PLATFORM_BAIKAL_COMMON_CLOCK_H
