/**
 * @file
 * @brief Macros, templates for timers for stm32f1 series
 * @author Alexey Zhelonkin
 * @date 2019
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_F1_TIMER_H
#define ZHELE_PLATFORM_STM32_F1_TIMER_H

#include "../common/timer.h"

#include "iopins.h"
#include "remap.h"

#include <array>
#include <cstddef>
#include <cstdint>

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
#ifdef TIM4
        IO_STRUCT_WRAPPER(TIM4, Tim4Regs, TIM_TypeDef);
#endif
#ifdef TIM5
        IO_STRUCT_WRAPPER(TIM5, Tim5Regs, TIM_TypeDef);
#endif
#ifdef TIM6
        IO_STRUCT_WRAPPER(TIM6, Tim6Regs, TIM_TypeDef);
#endif
#ifdef TIM7
        IO_STRUCT_WRAPPER(TIM7, Tim7Regs, TIM_TypeDef);
#endif
#ifdef TIM8
        IO_STRUCT_WRAPPER(TIM8, Tim8Regs, TIM_TypeDef);
#endif
#ifdef TIM9
        IO_STRUCT_WRAPPER(TIM9, Tim9Regs, TIM_TypeDef);
#endif
#ifdef TIM10
        IO_STRUCT_WRAPPER(TIM10, Tim10Regs, TIM_TypeDef);
#endif
#ifdef TIM11
        IO_STRUCT_WRAPPER(TIM11, Tim11Regs, TIM_TypeDef);
#endif
#ifdef TIM12
        IO_STRUCT_WRAPPER(TIM12, Tim12Regs, TIM_TypeDef);
#endif
#ifdef TIM13
        IO_STRUCT_WRAPPER(TIM13, Tim13Regs, TIM_TypeDef);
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

        template<typename TimerClock>
        void SetTimerRemap(uint8_t value)
        {
            if constexpr (requires { typename IO::Private::PeriphRemap<TimerClock>; })
            {
                Clock::AfioClock::Enable();
                IO::Private::PeriphRemap<TimerClock>::Set(value);
            }
        }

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
            SetTimerRemap<_ClockEnReg>(PinsConfig::alt_functions[static_cast<size_t>(pinNumber)]);
        }

        template <typename _Regs, typename _ClockEnReg, IRQn_Type _IRQNumber, template<unsigned> typename _ChPins>
        template <unsigned _ChannelNumber>
        template <unsigned PinNumber>
        void GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::SelectPins()
        {
            using Pins = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::Pins;
            using PinsConfig = GPTimer<_Regs, _ClockEnReg, _IRQNumber, _ChPins>::OutputCompare<_ChannelNumber>::PinsConfig;
            using Pin = Pins::template Pin<PinNumber>;
            
            Pin::Port::Enable();
            Pin::template SetConfiguration<Pins::Configuration::AltFunc>();
            Pin::template SetDriverType<Pins::DriverType::PushPull>();
            SetTimerRemap<_ClockEnReg>(PinsConfig::alt_functions[PinNumber]);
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
            SetTimerRemap<_ClockEnReg>(PinsConfig::alt_functions[static_cast<size_t>(pinNumber)]);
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
            SetTimerRemap<_ClockEnReg>(PinsConfig::alt_functions[PinNumber]);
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

        using namespace Zhele::IO;

#ifdef TIM1
        template<unsigned ChannelNumber> struct Tim1ChPins;
        template<> struct Tim1ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa8, Pe9>; static constexpr std::array<uint8_t, 2> alt_functions{0, 3}; }; };
        template<> struct Tim1ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa9, Pe11>; static constexpr std::array<uint8_t, 2> alt_functions{0, 3}; }; };
        template<> struct Tim1ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pa10, Pe13>; static constexpr std::array<uint8_t, 2> alt_functions{0, 3}; }; };
        template<> struct Tim1ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pa11, Pe14>; static constexpr std::array<uint8_t, 2> alt_functions{0, 3}; }; };
#endif

#ifdef TIM2
        template<unsigned ChannelNumber> struct Tim2ChPins;
        template<> struct Tim2ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa0, Pa15, Pa0, Pa15>; static constexpr std::array<uint8_t, 4> alt_functions{0, 1, 2, 3}; }; };
        template<> struct Tim2ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa1, Pb3, Pa1, Pb3>; static constexpr std::array<uint8_t, 4> alt_functions{0, 1, 2, 3}; }; };
        template<> struct Tim2ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pa2, Pb10>; static constexpr std::array<uint8_t, 2> alt_functions{0, 2}; }; };
        template<> struct Tim2ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pa3, Pb11>; static constexpr std::array<uint8_t, 2> alt_functions{0, 2}; }; };
#endif

#ifdef TIM3
        template<unsigned ChannelNumber> struct Tim3ChPins;
        template<> struct Tim3ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa6, Pb4, Pc6>; static constexpr std::array<uint8_t, 3> alt_functions{0, 2, 3}; }; };
        template<> struct Tim3ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa7, Pb5, Pc7>; static constexpr std::array<uint8_t, 3> alt_functions{0, 2, 3}; }; };
        template<> struct Tim3ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pb0, Pc8>; static constexpr std::array<uint8_t, 2> alt_functions{0, 3}; }; };
        template<> struct Tim3ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pb1, Pc9>; static constexpr std::array<uint8_t, 2> alt_functions{0, 3}; }; };
#endif

#ifdef TIM4
        template<unsigned ChannelNumber> struct Tim4ChPins;
        template<> struct Tim4ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pb6, Pd12>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
        template<> struct Tim4ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pb7, Pd13>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
        template<> struct Tim4ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pb8, Pd14>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
        template<> struct Tim4ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pb9, Pd15>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif

#ifdef TIM5
        template<unsigned ChannelNumber> struct Tim5ChPins;
        template<> struct Tim5ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa0>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim5ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa1>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim5ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pa2>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim5ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pa3>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
#endif

#ifdef TIM8
        template<unsigned ChannelNumber> struct Tim8ChPins;
        template<> struct Tim8ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pc6>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim8ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pc7>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim8ChPins<2>{ struct Pins { using io_pins = IO::PinList<Pc8>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim8ChPins<3>{ struct Pins { using io_pins = IO::PinList<Pc9>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
#endif

#ifdef TIM9
        template<unsigned ChannelNumber> struct Tim9ChPins;
        template<> struct Tim9ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa2, Pe5>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
        template<> struct Tim9ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa3, Pe6>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif

#ifdef TIM10
        template<unsigned ChannelNumber> struct Tim10ChPins;
        template<> struct Tim10ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pb8, Pf6>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif

#ifdef TIM11
        template<unsigned ChannelNumber> struct Tim11ChPins;
        template<> struct Tim11ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pb9, Pf7>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif

#ifdef TIM12
        template<unsigned ChannelNumber> struct Tim12ChPins;
#if defined(AFIO_MAPR2_TIM12_REMAP)
        template<> struct Tim12ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pc4, Pb12>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
        template<> struct Tim12ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pc5, Pb13>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#else
        template<> struct Tim12ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pb14>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
        template<> struct Tim12ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pb15>; static constexpr std::array<uint8_t, 1> alt_functions{0}; }; };
#endif
#endif

#ifdef TIM13
        template<unsigned ChannelNumber> struct Tim13ChPins;
#if defined(STM32F100xE)
        template<> struct Tim13ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pc8, Pb0>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#else
        template<> struct Tim13ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa6, Pf8>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif
#endif

#ifdef TIM14
        template<unsigned ChannelNumber> struct Tim14ChPins;
#if defined(STM32F100xE)
        template<> struct Tim14ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pc9, Pb1>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#else
        template<> struct Tim14ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa7, Pf9>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif
#endif

#ifdef TIM15
        template<unsigned ChannelNumber> struct Tim15ChPins;
        template<> struct Tim15ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pa2, Pb14>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
        template<> struct Tim15ChPins<1>{ struct Pins { using io_pins = IO::PinList<Pa3, Pb15>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif

#ifdef TIM16
        template<unsigned ChannelNumber> struct Tim16ChPins;
        template<> struct Tim16ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pb8, Pa6>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif

#ifdef TIM17
        template<unsigned ChannelNumber> struct Tim17ChPins;
        template<> struct Tim17ChPins<0>{ struct Pins { using io_pins = IO::PinList<Pb9, Pa7>; static constexpr std::array<uint8_t, 2> alt_functions{0, 1}; }; };
#endif
    }

#ifdef TIM1
    using Timer1 = Private::AdvancedTimer<Private::Tim1Regs, Clock::Tim1Clock, TIM1_UP_IRQn, Private::Tim1ChPins>;
#endif
#ifdef TIM2
    using Timer2 = Private::GPTimer<Private::Tim2Regs, Clock::Tim2Clock, TIM2_IRQn, Private::Tim2ChPins>;
#endif
#ifdef TIM3
    using Timer3 = Private::GPTimer<Private::Tim3Regs, Clock::Tim3Clock, TIM3_IRQn, Private::Tim3ChPins>;
#endif
#ifdef TIM4
    using Timer4 = Private::GPTimer<Private::Tim4Regs, Clock::Tim4Clock, TIM4_IRQn, Private::Tim4ChPins>;
#endif
#ifdef TIM5
    using Timer5 = Private::GPTimer<Private::Tim5Regs, Clock::Tim5Clock, TIM5_IRQn, Private::Tim5ChPins>;
#endif
#ifdef TIM6
    using Timer6 = Private::BaseTimer<Private::Tim6Regs, Clock::Tim6Clock, TIM6_IRQn>;
#endif
#ifdef TIM7
    using Timer7 = Private::BaseTimer<Private::Tim7Regs, Clock::Tim7Clock, TIM7_IRQn>;
#endif
#ifdef TIM8
    using Timer8 = Private::AdvancedTimer<Private::Tim8Regs, Clock::Tim8Clock, TIM8_UP_IRQn, Private::Tim8ChPins>;
#endif
#ifdef TIM9
    #ifdef TIM1
    using Timer9 = Private::GPTimer<Private::Tim9Regs, Clock::Tim9Clock, TIM1_BRK_TIM9_IRQn, Private::Tim9ChPins>;
    #else
    using Timer9 = Private::GPTimer<Private::Tim9Regs, Clock::Tim9Clock, TIM9_IRQn, Private::Tim9ChPins>;
    #endif
#endif
#ifdef TIM10
    #ifdef TIM1
    using Timer10 = Private::GPTimer<Private::Tim10Regs, Clock::Tim10Clock, TIM1_UP_TIM10_IRQn, Private::Tim10ChPins>;
    #else
    using Timer10 = Private::GPTimer<Private::Tim10Regs, Clock::Tim10Clock, TIM10_IRQn, Private::Tim10ChPins>;
    #endif
#endif
#ifdef TIM11
    #ifdef TIM1
    using Timer11 = Private::GPTimer<Private::Tim11Regs, Clock::Tim11Clock, TIM1_TRG_COM_TIM11_IRQn, Private::Tim11ChPins>;
    #else
    using Timer11 = Private::GPTimer<Private::Tim11Regs, Clock::Tim11Clock, TIM11_IRQn, Private::Tim11ChPins>;
    #endif
#endif
#ifdef TIM12
    #ifdef TIM8
    using Timer12 = Private::GPTimer<Private::Tim12Regs, Clock::Tim12Clock, TIM8_BRK_TIM12_IRQn, Private::Tim12ChPins>;
    #else
    using Timer12 = Private::GPTimer<Private::Tim12Regs, Clock::Tim12Clock, TIM12_IRQn, Private::Tim12ChPins>;
    #endif
#endif
#ifdef TIM13
    #ifdef TIM8
    using Timer13 = Private::GPTimer<Private::Tim13Regs, Clock::Tim13Clock, TIM8_UP_TIM13_IRQn, Private::Tim13ChPins>;
    #else
    using Timer13 = Private::GPTimer<Private::Tim13Regs, Clock::Tim13Clock, TIM13_IRQn, Private::Tim13ChPins>;
    #endif
#endif
#ifdef TIM14
    #ifdef TIM8
    using Timer14 = Private::GPTimer<Private::Tim14Regs, Clock::Tim14Clock, TIM8_TRG_COM_TIM14_IRQn, Private::Tim14ChPins>;
    #else
    using Timer14 = Private::GPTimer<Private::Tim14Regs, Clock::Tim14Clock, TIM14_IRQn, Private::Tim14ChPins>;
    #endif
#endif
#ifdef TIM15
    using Timer15 = Private::GPTimer<Private::Tim15Regs, Clock::Tim15Clock, TIM1_BRK_TIM15_IRQn, Private::Tim15ChPins>;
#endif
#ifdef TIM16
    using Timer16 = Private::GPTimer<Private::Tim16Regs, Clock::Tim16Clock, TIM1_UP_TIM16_IRQn, Private::Tim16ChPins>;
#endif
#ifdef TIM17
    using Timer17 = Private::GPTimer<Private::Tim17Regs, Clock::Tim17Clock, TIM1_TRG_COM_TIM17_IRQn, Private::Tim17ChPins>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_F1_TIMER_H