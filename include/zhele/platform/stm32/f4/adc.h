/**
 * @file ADC bindings for STM32F4
 * @license MIT
 */
#pragma once

#include <stm32f4xx.h>
#include "clock.h"
#include "dma.h"
#include "iopins.h"
#include <zhele/pinlist.h>

#include <array>
#include <cstdint>

namespace Zhele::Private
{
    struct AdcTriggerSources
    {
        enum class RegularTrigger : uint8_t
        {
            Timer1CC1 = 0,
            Timer1CC2 = 1,
            Timer1CC3 = 2,
#if defined(TIM2)
            Timer2CC2 = 3,
            Timer2CC3 = 4,
            Timer2CC4 = 5,
            Timer2TRGO = 6,
#endif
#if defined(TIM3)
            Timer3CC1 = 7,
            Timer3TRGO = 8,
#endif
#if defined(TIM4)
            Timer4CC4 = 9,
#endif
#if defined(TIM5)
            Timer5CC1 = 10,
            Timer5CC2 = 11,
            Timer5CC3 = 12,
#endif
#if defined(TIM8)
            Timer8CC1 = 13,
            Timer8TRGO = 14,
#endif
            Exti11 = 15,
        };
        enum class InjectedTrigger : uint8_t
        {
            Timer1CC4 = 0,
            Timer1TRGO = 1,
#if defined(TIM2)
            Timer2CC1 = 2,
            Timer2TRGO = 3,
#endif
#if defined(TIM3)
            Timer3CC2 = 4,
            Timer3CC4 = 5,
#endif
#if defined(TIM4)
            Timer4CC1 = 6,
            Timer4CC2 = 7,
            Timer4CC3 = 8,
            Timer4TRGO = 9,
#endif
#if defined(TIM5)
            Timer5CC4 = 10,
            Timer5TRGO = 11,
#endif
#if defined(TIM8)
            Timer8CC2 = 12,
            Timer8CC3 = 13,
            Timer8CC4 = 14,
#endif
            Exti15 = 15,
        };
    };

    struct AdcCalibration
    {
        static constexpr uint32_t VRefIntCalAddress = 0x1FFF7A2A;
        static constexpr uint32_t TempSensorCal1Address = 0x1FFF7A2C;
        static constexpr uint32_t TempSensorCal2Address = 0x1FFF7A2E;
        static constexpr int32_t TempSensorCal1Temp = 30;
        static constexpr int32_t TempSensorCal2Temp = 110;
        static constexpr unsigned CalibrationVdda = 3300;
    };
}

#include "../common/adc.h"

namespace Zhele
{
    namespace Private
    {
        struct Adc1Pins : AdcTriggerSources
        {
            static constexpr IRQn_Type Irq = ADC_IRQn;
            using io_pins = IO::PinList<IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3, IO::Pa4, IO::Pa5, IO::Pa6, IO::Pa7,
                IO::Pb0, IO::Pb1, IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::Pc4, IO::Pc5>;
            static constexpr std::array<uint8_t, 16> channels{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
            static constexpr uint8_t ReferenceChannel = 17;
            static constexpr uint8_t VBatChannel = 18;
#if defined(STM32F401xC) || defined(STM32F401xE) || defined(STM32F405xx) || defined(STM32F407xx) \
 || defined(STM32F410Tx) || defined(STM32F410Cx) || defined(STM32F410Rx) || defined(STM32F415xx) || defined(STM32F417xx)
            static constexpr uint8_t TempSensorChannel = 16;
#else
            static constexpr uint8_t TempSensorChannel = 18; // Shared with VBAT
#endif
        };

        IO_STRUCT_WRAPPER(ADC, AdcCommonRegs, ADC_Common_TypeDef);
        IO_STRUCT_WRAPPER(ADC1, Adc1Regs, ADC_TypeDef);

#if defined(ADC2)
        struct Adc2Pins : Adc1Pins
        {
            static constexpr uint8_t ReferenceChannel = AdcCommon::NoChannel;
            static constexpr uint8_t VBatChannel = AdcCommon::NoChannel;
            static constexpr uint8_t TempSensorChannel = AdcCommon::NoChannel;
        };

        IO_STRUCT_WRAPPER(ADC2, Adc2Regs, ADC_TypeDef);
#endif
#if defined(ADC3)
        struct Adc3Pins : Adc2Pins
        {
            using io_pins = IO::PinList<IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3, IO::Pf6, IO::Pf7, IO::Pf8, IO::Pf9,
                IO::Pf10, IO::Pf3, IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::Pf4, IO::Pf5>;
        };

        IO_STRUCT_WRAPPER(ADC3, Adc3Regs, ADC_TypeDef);
#endif
    }

    template<typename _DmaChannel = void>
    using Adc1 = Private::Adc<Private::Adc1Regs, Private::AdcCommonRegs, Clock::Adc1Clock, Private::Adc1Pins, _DmaChannel>;
    using Adc1NoDma = Adc1<>;
#if defined(ADC2)
    template<typename _DmaChannel = void>
    using Adc2 = Private::Adc<Private::Adc2Regs, Private::AdcCommonRegs, Clock::Adc2Clock, Private::Adc2Pins, _DmaChannel>;
    using Adc2NoDma = Adc2<>;
#endif
#if defined(ADC3)
    template<typename _DmaChannel = void>
    using Adc3 = Private::Adc<Private::Adc3Regs, Private::AdcCommonRegs, Clock::Adc3Clock, Private::Adc3Pins, _DmaChannel>;
    using Adc3NoDma = Adc3<>;
#endif
}