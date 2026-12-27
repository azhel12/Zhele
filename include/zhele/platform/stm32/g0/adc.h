/**
 * @file ADC bindings for STM32G0
 * @license MIT
 */
#pragma once

#include <stm32g0xx.h>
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
            Timer1TRGO2 = 0,
            Timer1CC4 = 1,
#if defined(TIM2)
            Timer2TRGO = 2,
#endif
#if defined(TIM3)
            Timer3TRGO = 3,
#endif
#if defined(TIM4)
            Timer4TRGO = 6,
#endif
#if defined(TIM6)
            Timer6TRGO = 5,
#endif
#if defined(TIM15)
            Timer15TRGO = 4,
#endif
            Exti11 = 7,
        };
    };

    struct AdcCalibration
    {
        static constexpr uint32_t VRefIntCalAddress = 0x1FFF75AA;
        static constexpr uint32_t TempSensorCal1Address = 0x1FFF75A8;
        static constexpr uint32_t TempSensorCal2Address = 0x1FFF75CA;
        static constexpr int32_t TempSensorCal1Temp = 30;
        static constexpr int32_t TempSensorCal2Temp = 130;
        static constexpr unsigned CalibrationVdda = 3000;
    };
}

#include "../common/adc.h"

namespace Zhele
{
    namespace Private
    {
        struct Adc1Pins : AdcTriggerSources
        {
            using io_pins = IO::PinList<IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3, IO::Pa4, IO::Pa5, IO::Pa6, IO::Pa7,
                IO::Pb0, IO::Pb1, IO::Pb2, IO::Pb7, IO::Pb10, IO::Pb11, IO::Pb12,
                IO::Pa11, IO::Pa12, IO::Pa13, IO::Pa14>;
            // Some packages bond the same ADC channel to a different pin.
            static constexpr std::array<uint8_t, 19> channels{
                0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 11, 15, 16, 15, 16, 17, 18};
            static constexpr uint8_t ReferenceChannel = 13;
            static constexpr uint8_t TempSensorChannel = 12;
            static constexpr uint8_t VBatChannel = 14;
        };

        IO_STRUCT_WRAPPER(ADC1, Adc1Regs, ADC_TypeDef);
        IO_STRUCT_WRAPPER(ADC1_COMMON, AdcCommonRegs, ADC_Common_TypeDef);
    }

    template<typename _DmaChannel = void>
    using Adc1 = Private::Adc<Private::Adc1Regs, Private::AdcCommonRegs, Clock::AdcClock, Private::Adc1Pins, _DmaChannel>;
    using Adc1NoDma = Adc1<>;
}