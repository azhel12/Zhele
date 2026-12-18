/**
 * @file
 * Implements TSC for stm32f0 series
 *
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_F0_TSC_H
#define ZHELE_PLATFORM_STM32_F0_TSC_H

#include <stm32f0xx.h>

#if !defined (TSC)
    #error "This MCU does not support TSC"
#endif

#include <array>

#include "iopins.h"
#include "pinlist.h"
#include "../common/tsc.h"

namespace Zhele
{
    namespace Private
    {
        IO_STRUCT_WRAPPER(TSC, TscRegs, TSC_TypeDef);

        /// TSC I/Os, G1_IO1..G8_IO4 (RM0091, "Capacitive sensing GPIOs")
        struct TscPins
        {
            using io_pins = IO::PinList<
                IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3,
                IO::Pa4, IO::Pa5, IO::Pa6, IO::Pa7,
                IO::Pc5, IO::Pb0, IO::Pb1, IO::Pb2,
                IO::Pa9, IO::Pa10, IO::Pa11, IO::Pa12,
                IO::Pb3, IO::Pb4, IO::Pb6, IO::Pb7,
                IO::Pb11, IO::Pb12, IO::Pb13, IO::Pb14,
                IO::Pe2, IO::Pe3, IO::Pe4, IO::Pe5,
                IO::Pd12, IO::Pd13, IO::Pd14, IO::Pd15
            >;
            static constexpr std::array<uint8_t, 32> alt_functions{
                3, 3, 3, 3, // G1
                3, 3, 3, 3, // G2
                0, 3, 3, 3, // G3
                3, 3, 3, 3, // G4
                3, 3, 3, 3, // G5
                3, 3, 3, 3, // G6
                1, 1, 1, 1, // G7
                1, 1, 1, 1, // G8
            };
        };
    } // namespace Private

    /// F04x/F05x have only groups 1..6 (CMSIS declares all 8 for every F0 with TSC)
    using Tsc = Private::TscBase<Private::TscRegs, Clock::TscClock, Private::TscPins, 8, TSC_IRQn>;
} // namespace Zhele

#endif //! ZHELE_PLATFORM_STM32_F0_TSC_H
