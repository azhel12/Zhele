/**
 * @file
 * @brief Macros, templates for timers for stm32f0 series
 * @author Alexey Zhelonkin
 * @date 2019
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_F0_TIMER_H
#define ZHELE_PLATFORM_STM32_F0_TIMER_H

#include "../common/timer.h"

#include "iopins.h"

#include <array>
#include <cstddef>
#include <cstdint>

using namespace Zhele::IO;

namespace Zhele::Timers
{
    namespace Private
    {
#ifdef TIM1
        IO_STRUCT_WRAPPER(TIM1, Tim1Regs, TIM_TypeDef);
#endif
#ifdef TIM2
        IO_STRUCT_WRAPPER(TIM2, Tim2Regs, TIM_TypeDef);
#endif
#ifdef TIM3
        IO_STRUCT_WRAPPER(TIM3, Tim3Regs, TIM_TypeDef);
#endif
#ifdef TIM6
        IO_STRUCT_WRAPPER(TIM6, Tim6Regs, TIM_TypeDef);
#endif
#ifdef TIM7
        IO_STRUCT_WRAPPER(TIM7, Tim7Regs, TIM_TypeDef);
#endif
#ifdef TIM14
        IO_STRUCT_WRAPPER(TIM14, Tim14Regs, TIM_TypeDef);
#endif
#ifdef TIM15
        IO_STRUCT_WRAPPER(TIM15, Tim15Regs, TIM_TypeDef);
#endif
#ifdef TIM16
        IO_STRUCT_WRAPPER(TIM16, Tim16Regs, TIM_TypeDef);
#endif
#ifdef TIM17
        IO_STRUCT_WRAPPER(TIM17, Tim17Regs, TIM_TypeDef);
#endif
        template <typename _Regs, typename _ClockEnReg, IRQn_Type _IRQNumber, template<unsigned> typename _ChPins>
        template <unsigned _ChannelNumber>
        void GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::SelectPins(int pinNumber)
        {
            using Pins = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::Pins;
            using PinsConfig = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::PinsConfig;
            using Type = typename Pins::DataType;

            Type mask = 1 << pinNumber;
            Pins::Enable();
            Pins::SetConfiguration(Pins::Configuration::AltFunc, mask);
            Pins::SetDriverType(Pins::DriverType::PushPull, mask);
            Pins::AltFuncNumber(PinsConfig::alt_functions[static_cast<size_t>(pinNumber)], mask);
        }

        template <typename _Regs, typename _ClockEnReg, IRQn_Type _IRQNumber, template<unsigned> typename _ChPins>
        template <unsigned _ChannelNumber>
        template <unsigned PinNumber>
        void GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::SelectPins()
        {
            using Pins = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::Pins;
            using PinsConfig = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::PinsConfig;
            using Pin = typename Pins::template Pin<PinNumber>;

            Pin::Port::Enable();
            Pin::template SetConfiguration<Pin::Port::Configuration::AltFunc>();
            Pin::template SetDriverType<Pin::Port::DriverType::PushPull>();
            Pin::template AltFuncNumber<PinsConfig::alt_functions[PinNumber]>();
        }

        template <typename _Regs, typename _ClockEnReg, IRQn_Type _IRQNumber, template<unsigned> typename _ChPins>
        template <unsigned _ChannelNumber>
        template <typename Pin>
        void GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::SelectPins()
        {
            using Pins = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::Pins;
            static_assert(Pins::template IndexOf<Pin> >= 0);
            
            SelectPins<Pins::template IndexOf<Pin>>();
        }

        template <typename _Regs, typename _ClockEnReg, IRQn_Type _IRQNumber, template<unsigned> typename _ChPins>
        template <unsigned _ChannelNumber>
        void GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::SelectPins(int pinNumber)
        {
            using Pins = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::Pins;
            using PinsConfig = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::PinsConfig;
            using Type = typename Pins::DataType;

            Type mask = 1 << pinNumber;
            Pins::Enable();
            Pins::SetConfiguration(Pins::Configuration::AltFunc, mask);
            Pins::AltFuncNumber(PinsConfig::alt_functions[static_cast<size_t>(pinNumber)], mask);
        }

        template <typename _Regs, typename _ClockEnReg, IRQn_Type _IRQNumber, template<unsigned> typename _ChPins>
        template <unsigned _ChannelNumber>
        template <unsigned PinNumber>
        void GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::SelectPins()
        {
            using Pins = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::Pins;
            using PinsConfig = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::PinsConfig;
            using Pin = typename Pins::template Pin<PinNumber>;

            Pin::Port::Enable();
            Pin::template SetConfiguration<Pin::Configuration::AltFunc>();
            Pin::template AltFuncNumber<PinsConfig::alt_functions[PinNumber]>();
        }

        template <typename _Regs, typename _ClockEnReg, IRQn_Type _IRQNumber, template<unsigned> typename _ChPins>
        template <unsigned _ChannelNumber>
        template <typename Pin>
        void GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::SelectPins()
        {
            using Pins = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::InputCapture<_ChannelNumber>::Pins;
            static_assert(Pins::template IndexOf<Pin> >= 0);
            
            SelectPins<Pins::template IndexOf<Pin>>();
        }

#ifdef TIM1
        template<unsigned ChannelNumber> struct Tim1ChPins;
        template<> struct Tim1ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa8>; static constexpr std::array<uint8_t, 1> alt_functions{2}; }; };
        template<> struct Tim1ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa9>; static constexpr std::array<uint8_t, 1> alt_functions{2}; }; };
        template<> struct Tim1ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pa10>; static constexpr std::array<uint8_t, 1> alt_functions{2}; }; };
        template<> struct Tim1ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pa11>; static constexpr std::array<uint8_t, 1> alt_functions{2}; }; };
#endif

#ifdef TIM2
        template<unsigned ChannelNumber> struct Tim2ChPins;
        template<> struct Tim2ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa0, Pa5, Pa15>; static constexpr std::array<uint8_t, 3> alt_functions{2, 2, 2}; }; };
        template<> struct Tim2ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa1, Pb3>; static constexpr std::array<uint8_t, 2> alt_functions{2, 2}; }; };
        template<> struct Tim2ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pa2, Pb10>; static constexpr std::array<uint8_t, 2> alt_functions{2, 2}; }; };
        template<> struct Tim2ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pa3, Pb11>; static constexpr std::array<uint8_t, 2> alt_functions{2, 2}; }; };
#endif

#ifdef TIM3
        template<unsigned ChannelNumber> struct Tim3ChPins;
        template<> struct Tim3ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa6, Pb4>; static constexpr std::array<uint8_t, 2> alt_functions{1, 1}; }; };
        template<> struct Tim3ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa7, Pb5>; static constexpr std::array<uint8_t, 2> alt_functions{1, 1}; }; };
        template<> struct Tim3ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pb0, Pb10>; static constexpr std::array<uint8_t, 2> alt_functions{1, 1}; }; };
        template<> struct Tim3ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pb1, Pb11>; static constexpr std::array<uint8_t, 2> alt_functions{1, 1}; }; };
#endif

#ifdef TIM14
        template<unsigned ChannelNumber> struct Tim14ChPins;
        template<> struct Tim14ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa4, Pa7, Pb1>; static constexpr std::array<uint8_t, 3> alt_functions{4, 4, 0}; }; };
#endif

#ifdef TIM15
        template<unsigned ChannelNumber> struct Tim15ChPins;
        template<> struct Tim15ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa2>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim15ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa3>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
#endif

#ifdef TIM16
        template<unsigned ChannelNumber> struct Tim16ChPins;
        template<> struct Tim16ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa6, Pb8>; static constexpr std::array<uint8_t, 2> alt_functions{5, 2}; }; };
#endif

#ifdef TIM17
        template<unsigned ChannelNumber> struct Tim17ChPins;
        template<> struct Tim17ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa7, Pb9>; static constexpr std::array<uint8_t, 2> alt_functions{5, 2}; }; };
#endif
    }

#ifdef TIM1
    using Timer1 = Private::AdvancedTimer<Private::Tim1Regs, Clock::Tim1Clock, TIM1_BRK_UP_TRG_COM_IRQn, Private::Tim1ChPins>;
#endif
#ifdef TIM2
    using Timer2 = Private::GPTimer<Private::Tim2Regs, Clock::Tim2Clock, TIM2_IRQn, Private::Tim2ChPins>;
#endif
#ifdef TIM3
    using Timer3 = Private::GPTimer<Private::Tim3Regs, Clock::Tim3Clock, TIM3_IRQn, Private::Tim3ChPins>;
#endif
#ifdef TIM6
    #ifdef DAC
    using Timer6 = Private::BaseTimer<Private::Tim6Regs, Clock::Tim6Clock, TIM6_DAC_IRQn>;
    #else
    using Timer6 = Private::BaseTimer<Private::Tim6Regs, Clock::Tim6Clock, TIM6_IRQn>;
    #endif
#endif
#ifdef TIM7
    using Timer7 = Private::BaseTimer<Private::Tim7Regs, Clock::Tim7Clock, TIM7_IRQn>;
#endif
#ifdef TIM14
    using Timer14 = Private::GPTimer<Private::Tim14Regs, Clock::Tim14Clock, TIM14_IRQn, Private::Tim14ChPins>;
#endif
#ifdef TIM15
    using Timer15 = Private::GPTimer<Private::Tim15Regs, Clock::Tim15Clock, TIM15_IRQn, Private::Tim15ChPins>;
#endif
#ifdef TIM16
    using Timer16 = Private::GPTimer<Private::Tim16Regs, Clock::Tim16Clock, TIM16_IRQn, Private::Tim16ChPins>;
#endif
#ifdef TIM17
    using Timer17 = Private::GPTimer<Private::Tim17Regs, Clock::Tim17Clock, TIM17_IRQn, Private::Tim17ChPins>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_F0_TIMER_H