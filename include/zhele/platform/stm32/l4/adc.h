/**
 * @file
 * Implements ADC for stm32l4 series
 *
 * @author Aleksei Zhelonkin
 * @date 2026
 * @license MIT
 *
 */

#ifndef ZHELE_PLATFORM_STM32_L4_ADC_H
#define ZHELE_PLATFORM_STM32_L4_ADC_H

#include <stm32l4xx.h>

#include "../common/ioreg.h"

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
            Timer1TRGO = 9,
            Timer1TRGO2 = 10,
#if defined(TIM2)
            Timer2CC2 = 3,
            Timer2TRGO = 11,
#endif
#if defined(TIM3)
            Timer3TRGO = 4,
            Timer3CC4 = 15,
#endif
#if defined(TIM4)
            Timer4CC4 = 5,
            Timer4TRGO = 12,
#endif
#if defined(TIM6)
            Timer6TRGO = 13,
#endif
#if defined(TIM8)
            Timer8TRGO = 7,
            Timer8TRGO2 = 8,
#endif
#if defined(TIM15)
            Timer15TRGO = 14,
#endif
            Exti11 = 6,
        };
        enum class InjectedTrigger : uint8_t
        {
            Timer1TRGO = 0,
            Timer1CC4 = 1,
            Timer1TRGO2 = 8,
#if defined(TIM2)
            Timer2TRGO = 2,
            Timer2CC1 = 3,
#endif
#if defined(TIM3)
            Timer3CC4 = 4,
            Timer3CC3 = 11,
            Timer3TRGO = 12,
            Timer3CC1 = 13,
#endif
#if defined(TIM4)
            Timer4TRGO = 5,
#endif
#if defined(TIM6)
            Timer6TRGO = 14,
#endif
#if defined(TIM8)
            Timer8CC4 = 7,
            Timer8TRGO = 9,
            Timer8TRGO2 = 10,
#endif
#if defined(TIM15)
            Timer15TRGO = 15,
#endif
            Exti15 = 6,
        };
    };

    struct AdcCalibration
    {
        /// Factory calibration data in system memory (DS10198 tables 7 and 8), acquired at VDDA = 3.0 V
        static constexpr uint32_t VRefIntCalAddress = 0x1FFF75AA;      ///< VREFINT raw value at 30 C
        static constexpr uint32_t TempSensorCal1Address = 0x1FFF75A8;  ///< VSENSE raw value at 30 C
        static constexpr uint32_t TempSensorCal2Address = 0x1FFF75CA;  ///< VSENSE raw value at TempSensorCal2Temp
        static constexpr int32_t TempSensorCal1Temp = 30;              ///< Temperature of the first calibration point
#if defined (STM32L471xx) || defined (STM32L475xx) || defined (STM32L476xx) || defined (STM32L485xx) || defined (STM32L486xx)
        static constexpr int32_t TempSensorCal2Temp = 110;             ///< Temperature of the second calibration point
#else
        static constexpr int32_t TempSensorCal2Temp = 130;             ///< Temperature of the second calibration point
#endif
        static constexpr unsigned CalibrationVdda = 3000;              ///< VDDA of the calibration, mV
    };
}

#include "../common/adc.h"

namespace Zhele
{
    namespace Private
    {
        /// Inputs ADC1 and ADC2 share (ADC12_INx), all packages listed
        using Adc12Inputs = IO::PinList<IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3,
            IO::Pa4, IO::Pa5, IO::Pa6, IO::Pa7, IO::Pc4, IO::Pc5, IO::Pb0, IO::Pb1>;
        static constexpr std::array<uint8_t, 16> Adc12Channels{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

        struct Adc1Pins : AdcTriggerSources
        {
            static constexpr IRQn_Type Irq = ADC1_IRQn;
            using io_pins = Adc12Inputs;
            static constexpr auto channels = Adc12Channels;
            static constexpr uint8_t TempSensorChannel = 17;
            static constexpr uint8_t VBatChannel = 18;
            static constexpr uint8_t ReferenceChannel = 0;
        };

        IO_STRUCT_WRAPPER(ADC1, Adc1Regs, ADC_TypeDef);

#if defined (ADC123_COMMON)
        IO_STRUCT_WRAPPER(ADC123_COMMON, AdcCommonRegs, ADC_Common_TypeDef);
#elif defined (ADC12_COMMON)
        IO_STRUCT_WRAPPER(ADC12_COMMON, AdcCommonRegs, ADC_Common_TypeDef);
#else
        IO_STRUCT_WRAPPER(ADC1_COMMON, AdcCommonRegs, ADC_Common_TypeDef);
#endif

#if defined (ADC2)
        struct Adc2Pins : AdcTriggerSources
        {
            static constexpr IRQn_Type Irq = ADC1_IRQn;
            using io_pins = Adc12Inputs;
            static constexpr auto channels = Adc12Channels;
            static constexpr uint8_t TempSensorChannel = AdcCommon::NoChannel;
            static constexpr uint8_t VBatChannel = AdcCommon::NoChannel;
            static constexpr uint8_t ReferenceChannel = AdcCommon::NoChannel;
        };

        IO_STRUCT_WRAPPER(ADC2, Adc2Regs, ADC_TypeDef);
#endif

#if defined (ADC3)
        struct Adc3Pins : AdcTriggerSources
        {
            static constexpr IRQn_Type Irq = ADC3_IRQn;
            using io_pins = IO::PinList<IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::Pf3, IO::Pf4, IO::Pf5, IO::Pf6,
                IO::Pf7, IO::Pf8, IO::Pf9, IO::Pf10>;
            static constexpr std::array<uint8_t, 12> channels{1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13};
            static constexpr uint8_t TempSensorChannel = 17;
            static constexpr uint8_t VBatChannel = 18;
            static constexpr uint8_t ReferenceChannel = AdcCommon::NoChannel;
        };

        IO_STRUCT_WRAPPER(ADC3, Adc3Regs, ADC_TypeDef);
#endif
    }

    template<typename _DmaChannel = void>
    using Adc1 = Private::Adc<Private::Adc1Regs, Private::AdcCommonRegs, Clock::AdcClock, Private::Adc1Pins, _DmaChannel>;
    using Adc1NoDma = Adc1<>;

#if defined (ADC2)
    template<typename _DmaChannel = void>
    using Adc2 = Private::Adc<Private::Adc2Regs, Private::AdcCommonRegs, Clock::AdcClock, Private::Adc2Pins, _DmaChannel>;
    using Adc2NoDma = Adc2<>;
#endif

#if defined (ADC3)
    template<typename _DmaChannel = void>
    using Adc3 = Private::Adc<Private::Adc3Regs, Private::AdcCommonRegs, Clock::AdcClock, Private::Adc3Pins, _DmaChannel>;
    using Adc3NoDma = Adc3<>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_L4_ADC_H