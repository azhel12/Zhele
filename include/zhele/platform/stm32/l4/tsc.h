/**
 * @file
 * Implements TSC for stm32l4 series
 *
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_L4_TSC_H
#define ZHELE_PLATFORM_STM32_L4_TSC_H

#include <stm32l4xx.h>

#include "iopins.h"
#include "pinlist.h"
#include "../common/tsc.h"

namespace Zhele
{
    namespace Private
    {
        IO_STRUCT_WRAPPER(TSC, TscRegs, TSC_TypeDef);

        /// TSC I/Os, G1_IO1..G8_IO4 (same map on every L4/L4+, groups are cut from the top)
        using TouchPinMap = TscPinMap<
            TscPin<IO::Pb12, 9>, TscPin<IO::Pb13, 9>, TscPin<IO::Pb14, 9>, TscPin<IO::Pb15, 9>,
            TscPin<IO::Pb4, 9>, TscPin<IO::Pb5, 9>, TscPin<IO::Pb6, 9>, TscPin<IO::Pb7, 9>,
            TscPin<IO::Pa15, 9>, TscPin<IO::Pc10, 9>, TscPin<IO::Pc11, 9>, TscPin<IO::Pc12, 9>,
            TscPin<IO::Pc6, 9>, TscPin<IO::Pc7, 9>, TscPin<IO::Pc8, 9>, TscPin<IO::Pc9, 9>,
            TscPin<IO::Pe10, 9>, TscPin<IO::Pe11, 9>, TscPin<IO::Pe12, 9>, TscPin<IO::Pe13, 9>,
            TscPin<IO::Pd10, 9>, TscPin<IO::Pd11, 9>, TscPin<IO::Pd12, 9>, TscPin<IO::Pd13, 9>,
            TscPin<IO::Pe2, 9>, TscPin<IO::Pe3, 9>, TscPin<IO::Pe4, 9>, TscPin<IO::Pe5, 9>,
            TscPin<IO::Pf14, 9>, TscPin<IO::Pf15, 9>, TscPin<IO::Pg0, 9>, TscPin<IO::Pg1, 9>
        >;

    #if defined (TSC_IOGCSR_G8E)
        static constexpr unsigned TscGroups = 8;
    #elif defined (TSC_IOGCSR_G7E)
        static constexpr unsigned TscGroups = 7;
    #else
        static constexpr unsigned TscGroups = 4;
    #endif
    } // namespace Private

    namespace Stm32
    {
        using TscPeripheral = Private::TscBase<Private::TscRegs, Clock::TscClock, Private::TouchPinMap, Private::TscGroups>;
    }
} // namespace Zhele

#endif //! ZHELE_PLATFORM_STM32_L4_TSC_H
