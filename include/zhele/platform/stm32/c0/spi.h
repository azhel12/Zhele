/**
 * @file
 * @brief Implements SPI protocol for stm32c0 series
 *
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_C0_SPI_H
#define ZHELE_PLATFORM_STM32_C0_SPI_H

#include <stm32c0xx.h>

#include "../common/spi.h"

#include <array>

namespace Zhele
{
    namespace Private
    {
#ifdef SPI1
        IO_STRUCT_WRAPPER(SPI1, Spi1Regs, SPI_TypeDef);
        struct Spi1MosiPins
        {
            using io_pins = IO::PinList<IO::Pa7>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
        struct Spi1MisoPins
        {
            using io_pins = IO::PinList<IO::Pa6>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
        struct Spi1ClockPins
        {
            using io_pins = IO::PinList<IO::Pa5>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
        struct Spi1SsPins
        {
            using io_pins = IO::PinList<IO::Pa4>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
#endif
#ifdef SPI2
        IO_STRUCT_WRAPPER(SPI2, Spi2Regs, SPI_TypeDef);
        struct Spi2MosiPins
        {
            using io_pins = IO::PinList<IO::Pa4>;
            static constexpr std::array<uint8_t, 1> alt_functions{3};
        };
        struct Spi2MisoPins
        {
            using io_pins = IO::PinList<IO::Pa3>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
        struct Spi2ClockPins
        {
            using io_pins = IO::PinList<IO::Pa0>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
        struct Spi2SsPins
        {
            using io_pins = IO::PinList<IO::Pb12>;
            static constexpr std::array<uint8_t, 1> alt_functions{0};
        };
#endif
    }

#ifdef SPI1
    template<typename _DmaTx = void, typename _DmaRx = void>
    using Spi1 = Private::Spi<Private::Spi1Regs, Clock::Spi1Clock,
        Private::Spi1MosiPins, Private::Spi1MisoPins, Private::Spi1ClockPins, Private::Spi1SsPins, _DmaTx, _DmaRx>;
    using Spi1NoDma = Spi1<>;
#endif

#ifdef SPI2
    template<typename _DmaTx = void, typename _DmaRx = void>
    using Spi2 = Private::Spi<Private::Spi2Regs, Clock::Spi2Clock,
        Private::Spi2MosiPins, Private::Spi2MisoPins, Private::Spi2ClockPins, Private::Spi2SsPins, _DmaTx, _DmaRx>;
    using Spi2NoDma = Spi2<>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_C0_SPI_H
