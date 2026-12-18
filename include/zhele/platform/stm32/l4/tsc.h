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

#include <array>

#include "iopins.h"
#include "pinlist.h"
#include "../common/tsc.h"

namespace Zhele
{
    namespace Private
    {
        IO_STRUCT_WRAPPER(TSC, TscRegs, TSC_TypeDef);

        /// TSC I/Os, G1_IO1..G8_IO4 (same map on every L4/L4+, groups are cut from the top)
        struct TscPins
        {
            using io_pins = IO::PinList<
                IO::Pb12, IO::Pb13, IO::Pb14, IO::Pb15,
                IO::Pb4, IO::Pb5, IO::Pb6, IO::Pb7,
                IO::Pa15, IO::Pc10, IO::Pc11, IO::Pc12,
                IO::Pc6, IO::Pc7, IO::Pc8, IO::Pc9,
                IO::Pe10, IO::Pe11, IO::Pe12, IO::Pe13,
                IO::Pd10, IO::Pd11, IO::Pd12, IO::Pd13,
                IO::Pe2, IO::Pe3, IO::Pe4, IO::Pe5,
                IO::Pf14, IO::Pf15, IO::Pg0, IO::Pg1
            >;
            static constexpr std::array<uint8_t, 32> alt_functions{
                9, 9, 9, 9, // G1
                9, 9, 9, 9, // G2
                9, 9, 9, 9, // G3
                9, 9, 9, 9, // G4
                9, 9, 9, 9, // G5
                9, 9, 9, 9, // G6
                9, 9, 9, 9, // G7
                9, 9, 9, 9, // G8
            };
        };

    #if defined (TSC_IOGCSR_G8E)
        static constexpr unsigned TscGroups = 8;
    #elif defined (TSC_IOGCSR_G7E)
        static constexpr unsigned TscGroups = 7;
    #else
        static constexpr unsigned TscGroups = 4;
    #endif
    } // namespace Private

    using Tsc = Private::TscBase<Private::TscRegs, Clock::TscClock, Private::TscPins, Private::TscGroups, TSC_IRQn>;
} // namespace Zhele

#endif //! ZHELE_PLATFORM_STM32_L4_TSC_H
