/**
 * @file
 * @brief Implements USART protocol for stm32f0 series
 * @author Alexey Zhelonkin
 * @date 2019
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_F0_USART_H
#define ZHELE_PLATFORM_STM32_F0_USART_H

#include "../common/usart.h"

#include "clock.h"
#include "dma.h"
#include "iopins.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace Zhele
{
    namespace Private
    {
        template<typename _Regs, IRQn_Type _IRQNumber, typename _ClockCtrl, typename _TxPins, typename _RxPins, typename _DmaTx, typename _DmaRx>
        void Usart<_Regs, _IRQNumber, _ClockCtrl, _TxPins, _RxPins, _DmaTx, _DmaRx>::SelectTxRxPins(int8_t txPinNumber, int8_t rxPinNumber)
        {
            using TxPins = typename _TxPins::io_pins;
            using RxPins = typename _RxPins::io_pins;

            using Type = typename TxPins::DataType;

            TxPins::Enable();
            Type maskTx(1 << txPinNumber);
            TxPins::SetConfiguration(TxPins::Configuration::AltFunc, maskTx);
            TxPins::AltFuncNumber(_TxPins::alt_functions[static_cast<size_t>(txPinNumber)], maskTx);

            if(rxPinNumber != -1)
            {
                RxPins::Enable();
                Type maskRx(1 << rxPinNumber);
                RxPins::SetConfiguration(RxPins::Configuration::AltFunc, maskRx);
                RxPins::AltFuncNumber(_RxPins::alt_functions[static_cast<size_t>(rxPinNumber)], maskRx);
            }
        }

        template<typename _Regs, IRQn_Type _IRQNumber, typename _ClockCtrl, typename _TxPins, typename _RxPins, typename _DmaTx, typename _DmaRx>
        template<int8_t TxPinNumber, int8_t RxPinNumber>
        void Usart<_Regs, _IRQNumber, _ClockCtrl, _TxPins, _RxPins, _DmaTx, _DmaRx>::SelectTxRxPins()
        {
            using TxPin = typename _TxPins::io_pins::template Pin<TxPinNumber>;

            TxPin::Port::Enable();

            TxPin::template SetConfiguration<TxPin::Port::Configuration::AltFunc>();
            TxPin::template AltFuncNumber<_TxPins::alt_functions[TxPinNumber]>();

            if constexpr(RxPinNumber != -1)
            {
                using RxPin = typename _RxPins::io_pins::template Pin<RxPinNumber>;

                if constexpr (!std::is_same_v<typename RxPin::Port, typename TxPin::Port>) {
                    RxPin::Port::Enable();
                }

                RxPin::template SetConfiguration<RxPin::Port::Configuration::AltFunc>();
                RxPin::template AltFuncNumber<_RxPins::alt_functions[RxPinNumber]>();
            }
        }

        template<typename _Regs, IRQn_Type _IRQNumber, typename _ClockCtrl, typename _TxPins, typename _RxPins, typename _DmaTx, typename _DmaRx>
        template<typename TxPin, typename RxPin>
        void Usart<_Regs, _IRQNumber, _ClockCtrl, _TxPins, _RxPins, _DmaTx, _DmaRx>::SelectTxRxPins()
        {
            const int8_t txPinIndex = _TxPins::io_pins:: template IndexOf<TxPin>;
            const int8_t rxPinIndex = !std::is_same_v<RxPin, IO::NullPin>
                                ? _RxPins::io_pins:: template IndexOf<RxPin>
                                : -1;
            static_assert(txPinIndex >= 0);
            static_assert(rxPinIndex >= -1);
            SelectTxRxPins<txPinIndex, rxPinIndex>();
        }

        struct Usart1TxPins
        {
            using io_pins = IO::PinList<IO::Pa2, IO::Pa9, IO::Pb6>;
            static constexpr std::array<uint8_t, 3> alt_functions{1, 1, 0};
        };
        struct Usart1RxPins
        {
            using io_pins = IO::PinList<IO::Pa10, IO::Pa15, IO::Pb7>;
            static constexpr std::array<uint8_t, 3> alt_functions{1, 1, 0};
        };

        struct Usart2TxPins
        {
            using io_pins = IO::PinList<IO::Pa2, IO::Pd5>;
            static constexpr std::array<uint8_t, 2> alt_functions{1, 1};
        };
        struct Usart2RxPins
        {
            using io_pins = IO::PinList<IO::Pa3, IO::Pd6>;
            static constexpr std::array<uint8_t, 2> alt_functions{1, 1};
        };

#if defined(USART8)
        inline constexpr IRQn_Type SharedUsartIrq = USART3_8_IRQn;
#elif defined(USART6)
        inline constexpr IRQn_Type SharedUsartIrq = USART3_6_IRQn;
#elif defined(USART3)
        inline constexpr IRQn_Type SharedUsartIrq = USART3_4_IRQn;
#endif
        IO_STRUCT_WRAPPER(USART1, Usart1Regs, USART_TypeDef);
    #if defined(USART2)
        IO_STRUCT_WRAPPER(USART2, Usart2Regs, USART_TypeDef);
    #endif
#ifdef USART3
        IO_STRUCT_WRAPPER(USART3, Usart3Regs, USART_TypeDef);
        struct Usart3TxPins
        {
            using io_pins = IO::PinList<IO::Pb10>;
            static constexpr std::array<uint8_t, 1> alt_functions{4};
        };
        struct Usart3RxPins
        {
            using io_pins = IO::PinList<IO::Pb11>;
            static constexpr std::array<uint8_t, 1> alt_functions{4};
        };
#endif
#ifdef USART4
        IO_STRUCT_WRAPPER(USART4, Usart4Regs, USART_TypeDef);
        struct Usart4TxPins
        {
            using io_pins = IO::PinList<IO::Pc10>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
        struct Usart4RxPins
        {
            using io_pins = IO::PinList<IO::Pc11>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
#endif
#ifdef USART5
        IO_STRUCT_WRAPPER(USART5, Usart5Regs, USART_TypeDef);
        struct Usart5TxPins
        {
            using io_pins = IO::PinList<IO::Pc12>;
            static constexpr std::array<uint8_t, 1> alt_functions{2};
        };
        struct Usart5RxPins
        {
            using io_pins = IO::PinList<IO::Pd2>;
            static constexpr std::array<uint8_t, 1> alt_functions{2};
        };
#endif
#ifdef USART6
        IO_STRUCT_WRAPPER(USART6, Usart6Regs, USART_TypeDef);
        struct Usart6TxPins
        {
            using io_pins = IO::PinList<IO::Pc0>;
            static constexpr std::array<uint8_t, 1> alt_functions{2};
        };
        struct Usart6RxPins
        {
            using io_pins = IO::PinList<IO::Pc1>;
            static constexpr std::array<uint8_t, 1> alt_functions{2};
        };
#endif
#ifdef USART7
        IO_STRUCT_WRAPPER(USART7, Usart7Regs, USART_TypeDef);
        struct Usart7TxPins
        {
            using io_pins = IO::PinList<IO::Pc0>;
            static constexpr std::array<uint8_t, 1> alt_functions{1};
        };
        struct Usart7RxPins
        {
            using io_pins = IO::PinList<IO::Pc1>;
            static constexpr std::array<uint8_t, 1> alt_functions{1};
        };
#endif
#ifdef USART8
        IO_STRUCT_WRAPPER(USART8, Usart8Regs, USART_TypeDef);
        struct Usart8TxPins
        {
            using io_pins = IO::PinList<IO::Pc2>;
            static constexpr std::array<uint8_t, 1> alt_functions{2};
        };
        struct Usart8RxPins
        {
            using io_pins = IO::PinList<IO::Pc3>;
            static constexpr std::array<uint8_t, 1> alt_functions{2};
        };
#endif
    }
    using Usart1 = Private::Usart<Private::Usart1Regs, USART1_IRQn, Clock::Usart1Clock, Private::Usart1TxPins, Private::Usart1RxPins, Dma1Channel2, Dma1Channel3>;
#if defined (USART2)
    using Usart2 = Private::Usart<Private::Usart2Regs, USART2_IRQn, Clock::Usart2Clock, Private::Usart2TxPins, Private::Usart2RxPins, Dma1Channel4, Dma1Channel5>;
#endif

#ifdef USART3
    using Usart3 = Private::Usart<Private::Usart3Regs, Private::SharedUsartIrq, Clock::Usart3Clock,
        Private::Usart3TxPins, Private::Usart3RxPins, void, void>;
#endif

#ifdef USART4
    using Usart4 = Private::Usart<Private::Usart4Regs, Private::SharedUsartIrq, Clock::Usart4Clock,
        Private::Usart4TxPins, Private::Usart4RxPins, void, void>;
#endif

#ifdef USART5
    using Usart5 = Private::Usart<Private::Usart5Regs, Private::SharedUsartIrq, Clock::Usart5Clock,
        Private::Usart5TxPins, Private::Usart5RxPins, void, void>;
#endif

#ifdef USART6
    using Usart6 = Private::Usart<Private::Usart6Regs, Private::SharedUsartIrq, Clock::Usart6Clock,
        Private::Usart6TxPins, Private::Usart6RxPins, void, void>;
#endif

#ifdef USART7
    using Usart7 = Private::Usart<Private::Usart7Regs, Private::SharedUsartIrq, Clock::Usart7Clock,
        Private::Usart7TxPins, Private::Usart7RxPins, void, void>;
#endif

#ifdef USART8
    using Usart8 = Private::Usart<Private::Usart8Regs, Private::SharedUsartIrq, Clock::Usart8Clock,
        Private::Usart8TxPins, Private::Usart8RxPins, void, void>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_F0_USART_H
