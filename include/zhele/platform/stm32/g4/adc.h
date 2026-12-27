/**
 * @file
 * Implements ADC for stm32g4 series
 *
 * @author Aleksei Zhelonkin & Damir Bakiev
 * @date 2026
 * @license MIT
 *
 */

#ifndef ZHELE_PLATFORM_STM32_G4_ADC_H
#define ZHELE_PLATFORM_STM32_G4_ADC_H

#include <stm32g4xx.h>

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
#if defined(TIM7)
            Timer7TRGO = 30,
#endif
#if defined(TIM8)
            Timer8TRGO = 7,
            Timer8TRGO2 = 8,
#endif
#if defined(TIM15)
            Timer15TRGO = 14,
#endif
#if defined(TIM20)
            Timer20TRGO = 16,
            Timer20TRGO2 = 17,
            Timer20CC1 = 18,
            Timer20CC2 = 19,
            Timer20CC3 = 20,
#endif
#if defined(HRTIM1)
            HrtimTrigger1 = 21,
            HrtimTrigger3 = 22,
            HrtimTrigger5 = 23,
            HrtimTrigger6 = 24,
            HrtimTrigger7 = 25,
            HrtimTrigger8 = 26,
            HrtimTrigger9 = 27,
            HrtimTrigger10 = 28,
#endif
            Exti11 = 6,
#if defined(LPTIM1)
            LpTimerOut = 29,
#endif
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
#if defined(TIM7)
            Timer7TRGO = 30,
#endif
#if defined(TIM8)
            Timer8CC4 = 7,
            Timer8TRGO = 9,
            Timer8TRGO2 = 10,
#endif
#if defined(TIM15)
            Timer15TRGO = 15,
#endif
#if defined(TIM16)
            Timer16CC1 = 27,
#endif
#if defined(TIM20)
            Timer20TRGO = 16,
            Timer20TRGO2 = 17,
            Timer20CC4 = 18,
#endif
#if defined(HRTIM1)
            HrtimTrigger2 = 19,
            HrtimTrigger4 = 20,
            HrtimTrigger5 = 21,
            HrtimTrigger6 = 22,
            HrtimTrigger7 = 23,
            HrtimTrigger8 = 24,
            HrtimTrigger9 = 25,
            HrtimTrigger10 = 26,
#endif
            Exti15 = 6,
#if defined(LPTIM1)
            LpTimerOut = 29,
#endif
        };
    };

#if defined(ADC3)
    // ADC3, ADC4 and ADC5 route different events to several selector values.
    struct Adc345TriggerSources
    {
        enum class RegularTrigger : uint8_t
        {
            Timer1CC3 = 2,
            Timer1TRGO = 9,
            Timer1TRGO2 = 10,
#if defined(TIM2)
            Timer2CC3 = 1,
            Timer2TRGO = 11,
            Timer2CC1 = 15,
#endif
#if defined(TIM3)
            Timer3CC1 = 0,
            Timer3TRGO = 4,
#endif
#if defined(TIM4)
            Timer4CC1 = 6,
            Timer4TRGO = 12,
#endif
#if defined(TIM6)
            Timer6TRGO = 13,
#endif
#if defined(TIM7)
            Timer7TRGO = 30,
#endif
#if defined(TIM8)
            Timer8CC1 = 3,
            Timer8TRGO = 7,
            Timer8TRGO2 = 8,
#endif
#if defined(TIM15)
            Timer15TRGO = 14,
#endif
#if defined(TIM20)
            Timer20TRGO = 16,
            Timer20TRGO2 = 17,
            Timer20CC1 = 18,
#endif
#if defined(HRTIM1)
            HrtimTrigger2 = 19,
            HrtimTrigger4 = 20,
            HrtimTrigger1 = 21,
            HrtimTrigger3 = 22,
            HrtimTrigger5 = 23,
            HrtimTrigger6 = 24,
            HrtimTrigger7 = 25,
            HrtimTrigger8 = 26,
            HrtimTrigger9 = 27,
            HrtimTrigger10 = 28,
#endif
            Exti2 = 5,
#if defined(LPTIM1)
            LpTimerOut = 29,
#endif
        };
        enum class InjectedTrigger : uint8_t
        {
            Timer1TRGO = 0,
            Timer1CC4 = 1,
            Timer1TRGO2 = 8,
            Timer1CC3 = 11,
#if defined(TIM2)
            Timer2TRGO = 2,
#endif
#if defined(TIM3)
            Timer3TRGO = 12,
#endif
#if defined(TIM4)
            Timer4CC3 = 4,
            Timer4TRGO = 5,
            Timer4CC4 = 6,
#endif
#if defined(TIM6)
            Timer6TRGO = 14,
#endif
#if defined(TIM7)
            Timer7TRGO = 30,
#endif
#if defined(TIM8)
            Timer8CC2 = 3,
            Timer8CC4 = 7,
            Timer8TRGO = 9,
            Timer8TRGO2 = 10,
#endif
#if defined(TIM15)
            Timer15TRGO = 15,
#endif
#if defined(TIM20)
            Timer20TRGO = 16,
            Timer20TRGO2 = 17,
            Timer20CC2 = 18,
#endif
#if defined(HRTIM1)
            HrtimTrigger2 = 19,
            HrtimTrigger4 = 20,
            HrtimTrigger5 = 21,
            HrtimTrigger6 = 22,
            HrtimTrigger7 = 23,
            HrtimTrigger8 = 24,
            HrtimTrigger9 = 25,
            HrtimTrigger10 = 26,
            HrtimTrigger1 = 27,
            HrtimTrigger3 = 28,
#endif
            Exti3 = 13,
#if defined(LPTIM1)
            LpTimerOut = 29,
#endif
        };
    };
#endif

    struct AdcCalibration
    {
        /// Factory calibration data in system memory (DS12288 tables 8 and 9), acquired at VDDA = 3.0 V
        static constexpr uint32_t VRefIntCalAddress = 0x1FFF75AA;      ///< VREFINT raw value at 30 C
        static constexpr uint32_t TempSensorCal1Address = 0x1FFF75A8;  ///< VSENSE raw value at 30 C
        static constexpr uint32_t TempSensorCal2Address = 0x1FFF75CA;  ///< VSENSE raw value at 130 C
        static constexpr int32_t TempSensorCal1Temp = 30;              ///< Temperature of the first calibration point
        static constexpr int32_t TempSensorCal2Temp = 130;             ///< Temperature of the second calibration point
        static constexpr unsigned CalibrationVdda = 3000;              ///< VDDA of the calibration, mV
    };
}

#include "../common/adc.h"

namespace Zhele
{
    namespace Private
    {
        /// Pin maps list the LQFP64 inputs; extend for other packages if needed
        struct Adc1Pins : AdcTriggerSources
        {
            static constexpr IRQn_Type Irq = ADC1_2_IRQn;
            using io_pins = IO::PinList<IO::Pa0, IO::Pa1, IO::Pa2, IO::Pb14, IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::Pf0, IO::Pb12, IO::Pb1, IO::Pb0>;
            static constexpr std::array<uint8_t, 12> channels{1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 15};
            static constexpr uint8_t TempSensorChannel = 16;
            static constexpr uint8_t VBatChannel = 17;
            static constexpr uint8_t ReferenceChannel = 18;
        };

        struct Adc2Pins : AdcTriggerSources
        {
            static constexpr IRQn_Type Irq = ADC1_2_IRQn;
            using io_pins = IO::PinList<IO::Pa0, IO::Pa1, IO::Pa6, IO::Pa7, IO::Pc4, IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3, IO::Pf1, IO::Pc5, IO::Pb2, IO::Pa5, IO::Pb15, IO::Pa4>;
            static constexpr std::array<uint8_t, 15> channels{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 17};
            static constexpr uint8_t TempSensorChannel = AdcCommon::NoChannel;
            static constexpr uint8_t VBatChannel = AdcCommon::NoChannel;
            static constexpr uint8_t ReferenceChannel = AdcCommon::NoChannel;
        };

        IO_STRUCT_WRAPPER(ADC1, Adc1Regs, ADC_TypeDef);
        IO_STRUCT_WRAPPER(ADC2, Adc2Regs, ADC_TypeDef);
        IO_STRUCT_WRAPPER(ADC12_COMMON, Adc12CommonRegs, ADC_Common_TypeDef);

#if defined (ADC3)
        struct Adc3Pins : Adc345TriggerSources
        {
            static constexpr IRQn_Type Irq = ADC3_IRQn;
            using io_pins = IO::PinList<IO::Pb1, IO::Pb13, IO::Pb0>;
            static constexpr std::array<uint8_t, 3> channels{1, 5, 12};
            static constexpr uint8_t TempSensorChannel = AdcCommon::NoChannel;
            static constexpr uint8_t VBatChannel = 17;
            static constexpr uint8_t ReferenceChannel = 18;
        };

        IO_STRUCT_WRAPPER(ADC3, Adc3Regs, ADC_TypeDef);
        IO_STRUCT_WRAPPER(ADC345_COMMON, Adc345CommonRegs, ADC_Common_TypeDef);
#endif

#if defined (ADC4)
        struct Adc4Pins : Adc345TriggerSources
        {
            static constexpr IRQn_Type Irq = ADC4_IRQn;
            using io_pins = IO::PinList<IO::Pb12, IO::Pb14, IO::Pb15>;
            static constexpr std::array<uint8_t, 3> channels{3, 4, 5};
            static constexpr uint8_t TempSensorChannel = AdcCommon::NoChannel;
            static constexpr uint8_t VBatChannel = AdcCommon::NoChannel;
            static constexpr uint8_t ReferenceChannel = 18;
        };

        IO_STRUCT_WRAPPER(ADC4, Adc4Regs, ADC_TypeDef);
#endif

#if defined (ADC5)
        struct Adc5Pins : Adc345TriggerSources
        {
            static constexpr IRQn_Type Irq = ADC5_IRQn;
            using io_pins = IO::PinList<IO::Pa8, IO::Pa9>;
            static constexpr std::array<uint8_t, 2> channels{1, 2};
            static constexpr uint8_t TempSensorChannel = 4;
            static constexpr uint8_t VBatChannel = 17;
            static constexpr uint8_t ReferenceChannel = 18;
        };

        IO_STRUCT_WRAPPER(ADC5, Adc5Regs, ADC_TypeDef);
#endif
    }

    template<typename _DmaChannel = void>
    using Adc1 = Private::Adc<Private::Adc1Regs, Private::Adc12CommonRegs, Clock::Adc12Clock, Private::Adc1Pins, _DmaChannel>;
    using Adc1NoDma = Adc1<>;

    template<typename _DmaChannel = void>
    using Adc2 = Private::Adc<Private::Adc2Regs, Private::Adc12CommonRegs, Clock::Adc12Clock, Private::Adc2Pins, _DmaChannel>;
    using Adc2NoDma = Adc2<>;

#if defined (ADC3)
    template<typename _DmaChannel = void>
    using Adc3 = Private::Adc<Private::Adc3Regs, Private::Adc345CommonRegs, Clock::Adc345Clock, Private::Adc3Pins, _DmaChannel>;
    using Adc3NoDma = Adc3<>;
#endif

#if defined (ADC4)
    template<typename _DmaChannel = void>
    using Adc4 = Private::Adc<Private::Adc4Regs, Private::Adc345CommonRegs, Clock::Adc345Clock, Private::Adc4Pins, _DmaChannel>;
    using Adc4NoDma = Adc4<>;
#endif

#if defined (ADC5)
    template<typename _DmaChannel = void>
    using Adc5 = Private::Adc<Private::Adc5Regs, Private::Adc345CommonRegs, Clock::Adc345Clock, Private::Adc5Pins, _DmaChannel>;
    using Adc5NoDma = Adc5<>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_G4_ADC_H
