/**
 * @file ADC bindings for STM32F0
 * @license MIT
 */
#pragma once

#include <stm32f0xx.h>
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
            Timer1TRGO = 0,
            Timer1CC4 = 1,
#if defined(TIM2)
            Timer2TRGO = 2,
#endif
#if defined(TIM3)
            Timer3TRGO = 3,
#endif
#if defined(TIM15)
            Timer15TRGO = 4,
#endif
        };
    };

    struct AdcCalibration
    {
        static constexpr uint32_t VRefIntCalAddress = 0x1FFFF7BA;
        static constexpr uint32_t TempSensorCal1Address = 0x1FFFF7B8;
#if defined(STM32F030x6) || defined(STM32F030x8) || defined(STM32F030xC) || defined(STM32F070x6) || defined(STM32F070xB)
        static constexpr uint32_t TempSensorCal2Address = 0;
#else
        static constexpr uint32_t TempSensorCal2Address = 0x1FFFF7C2;
#endif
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
            using io_pins = IO::PinList<IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3, IO::Pa4, IO::Pa5, IO::Pa6, IO::Pa7,
                IO::Pb0, IO::Pb1, IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::Pc4, IO::Pc5>;
            static constexpr std::array<uint8_t, 16> channels{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
            static constexpr uint8_t ReferenceChannel = 17;
            static constexpr uint8_t TempSensorChannel = 16;
#if defined(ADC_CCR_VBATEN)
            static constexpr uint8_t VBatChannel = 18;
#else
            static constexpr uint8_t VBatChannel = AdcCommon::NoChannel;
#endif
        };

        IO_STRUCT_WRAPPER(ADC1, Adc1Regs, ADC_TypeDef);
        IO_STRUCT_WRAPPER(ADC1_COMMON, AdcCommonRegs, ADC_Common_TypeDef);
    }

    template<typename _DmaChannel = void>
    using Adc1 = Private::Adc<Private::Adc1Regs, Private::AdcCommonRegs, Clock::AdcClock, Private::Adc1Pins, _DmaChannel>;
    using Adc1NoDma = Adc1<>;
}