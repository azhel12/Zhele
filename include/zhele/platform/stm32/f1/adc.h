/**
 * @file ADC implementation for stm32f1 series
 *
 * @author Alexey Zhelonkin
 * @date 2021
 * @licence MIT
 */

#ifndef ZHELE_PLATFORM_STM32_F1_ADC_H
#define ZHELE_PLATFORM_STM32_F1_ADC_H

#include <zhele/clock.h>
#include <zhele/dma.h>
#include <zhele/iopins.h>
#include <zhele/pinlist.h>

#include "../common/adc.h"

namespace Zhele
{
    namespace Private
    {
        template <typename _Regs, typename _ClockCtrl, typename _InputPins, typename _DmaChannel>
        class Adc : public AdcBase<_Regs, _ClockCtrl, _InputPins, _DmaChannel>
        {
        public:
            // External trigger for regular channels
            enum class RegularTrigger : uint8_t
            {
                Timer1TRGO = 0, //< Timer 1 TRGO
                Timer1CC4, //< Timer 1 CC4
                Timer2TRGO, //< Timer 2 TRGO
                Timer3TRGO, //< Timer 3 TRGO
                Timer15TRGO, //< Timer 15 TRGO
            };

            // Trigger mode
            enum class TriggerMode
            {
                Disabled, //< Trigger detection disabled,
                RisingFalling, // Detection on both rising and falling edge
            };
        };

        using Adc1Pins = Zhele::IO::PinList<
            Zhele::IO::Pa0,
            Zhele::IO::Pa1,
            Zhele::IO::Pa2,
            Zhele::IO::Pa3,
            Zhele::IO::Pa4,
            Zhele::IO::Pa5,
            Zhele::IO::Pa6,
            Zhele::IO::Pa7,
            Zhele::IO::Pb0,
            Zhele::IO::Pb1,
            Zhele::IO::Pc0,
            Zhele::IO::Pc1,
            Zhele::IO::Pc2,
            Zhele::IO::Pc3,
            Zhele::IO::Pc4,
            Zhele::IO::Pc5>;

#ifdef ADC2
        IO_STRUCT_WRAPPER(ADC2, Adc2Regs, ADC_TypeDef);
#endif
#ifdef ADC3
        IO_STRUCT_WRAPPER(ADC3, Adc3Regs, ADC_TypeDef);
        using Adc3Pins = IO::PinList<IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3,
            IO::Pf6, IO::Pf7, IO::Pf8, IO::Pf9, IO::Pf10, IO::NullPin,
            IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::NullPin, IO::NullPin>;
#endif
        IO_STRUCT_WRAPPER(ADC1, Adc1Regs, ADC_TypeDef);
    }

    using Adc1 = Private::Adc<Private::Adc1Regs, Clock::Adc1Clock, Private::Adc1Pins, Dma1Channel1>;
#ifdef ADC2
    // ADC2 shares ADC1's vector and has no independent DMA request.
    using Adc2 = Private::Adc<Private::Adc2Regs, Clock::Adc2Clock, Private::Adc1Pins, void>;
#endif
#ifdef ADC3
    using Adc3 = Private::Adc<Private::Adc3Regs, Clock::Adc3Clock, Private::Adc3Pins, Dma2Channel5>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_F1_ADC_H