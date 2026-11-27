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

#include "iopins.h"
#include "pinlist.h"
#include "../common/tsc.h"

namespace Zhele
{
    namespace Private
    {
        IO_STRUCT_WRAPPER(TSC, TscRegs, TSC_TypeDef);

        /// TSC I/Os, G1_IO1..G8_IO4 (RM0091, "Capacitive sensing GPIOs")
        using TouchPinMap = TscPinMap<
            TscPin<IO::Pa0, 3>, TscPin<IO::Pa1, 3>, TscPin<IO::Pa2, 3>, TscPin<IO::Pa3, 3>,
            TscPin<IO::Pa4, 3>, TscPin<IO::Pa5, 3>, TscPin<IO::Pa6, 3>, TscPin<IO::Pa7, 3>,
            TscPin<IO::Pc5, 0>, TscPin<IO::Pb0, 3>, TscPin<IO::Pb1, 3>, TscPin<IO::Pb2, 3>,
            TscPin<IO::Pa9, 3>, TscPin<IO::Pa10, 3>, TscPin<IO::Pa11, 3>, TscPin<IO::Pa12, 3>,
            TscPin<IO::Pb3, 3>, TscPin<IO::Pb4, 3>, TscPin<IO::Pb6, 3>, TscPin<IO::Pb7, 3>,
            TscPin<IO::Pb11, 3>, TscPin<IO::Pb12, 3>, TscPin<IO::Pb13, 3>, TscPin<IO::Pb14, 3>,
            TscPin<IO::Pe2, 1>, TscPin<IO::Pe3, 1>, TscPin<IO::Pe4, 1>, TscPin<IO::Pe5, 1>,
            TscPin<IO::Pd12, 1>, TscPin<IO::Pd13, 1>, TscPin<IO::Pd14, 1>, TscPin<IO::Pd15, 1>
        >;
    } // namespace Private

    namespace Stm32
    {
        /// F04x/F05x have only groups 1..6 (CMSIS declares all 8 for every F0 with TSC)
        using TscPeripheral = Private::TscBase<Private::TscRegs, Clock::TscClock, Private::TouchPinMap, 8>;
    }
} // namespace Zhele

#endif //! ZHELE_PLATFORM_STM32_F0_TSC_H
