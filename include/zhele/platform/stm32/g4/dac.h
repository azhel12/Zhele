/**
 * @file
 * Implement DAC for stm32g4 series
 * 
 * @author Aleksei Zhelonkin & Damir Bakiev
 * @date 2026
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_G4_DAC_H
#define ZHELE_PLATFORM_STM32_G4_DAC_H

#include <stm32g4xx.h>
#include "../common/dac.h"

namespace Zhele
{
    namespace Private
    {
#ifdef DAC2
        IO_STRUCT_WRAPPER(DAC2, Dac2Regs, DAC_TypeDef);
#endif
#ifdef DAC3
        IO_STRUCT_WRAPPER(DAC3, Dac3Regs, DAC_TypeDef);
#endif
#ifdef DAC4
        IO_STRUCT_WRAPPER(DAC4, Dac4Regs, DAC_TypeDef);
#endif
    }

#ifdef DAC2
    using Dac2Channel1 = Private::DacBase<Private::Dac2Regs, Clock::Dac2Clock, 0>;
#endif
#ifdef DAC3
    using Dac3Channel1 = Private::DacBase<Private::Dac3Regs, Clock::Dac3Clock, 0>;
    using Dac3Channel2 = Private::DacBase<Private::Dac3Regs, Clock::Dac3Clock, 1>;
#endif
#ifdef DAC4
    using Dac4Channel1 = Private::DacBase<Private::Dac4Regs, Clock::Dac4Clock, 0>;
    using Dac4Channel2 = Private::DacBase<Private::Dac4Regs, Clock::Dac4Clock, 1>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_G4_DAC_H
