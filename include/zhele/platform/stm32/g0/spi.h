 /**
 * @file
 * Implements SPI protocol for stm32g0 series
 * 
 * @author Aleksei Zhelonkin
 * @date 2024
 * @licence MIT
 */

#ifndef ZHELE_PLATFORM_STM32_G0_SPI_H
#define ZHELE_PLATFORM_STM32_G0_SPI_H

#include "../common/spi.h"

#include "dma.h"

#include <array>
#include <cstdint>

namespace Zhele
{
    namespace Private
    {
        IO_STRUCT_WRAPPER(SPI1, Spi1Regs, SPI_TypeDef);
        IO_STRUCT_WRAPPER(SPI2, Spi2Regs, SPI_TypeDef);

        struct Spi1SsPins
        {
            using io_pins = IO::PinList<IO::Pa4, IO::Pa15, IO::Pb0, IO::Pd9>;
            static constexpr std::array<uint8_t, 4> alt_functions{0, 0, 0, 1};
        };
        struct Spi1ClockPins
        {
            using io_pins = IO::PinList<IO::Pa1, IO::Pa5, IO::Pb3, IO::Pd8>;
            static constexpr std::array<uint8_t, 4> alt_functions{0, 0, 0, 1};
        };
        struct Spi1MisoPins
        {
            using io_pins = IO::PinList<IO::Pa6, IO::Pa11, IO::Pb4, IO::Pd5>;
            static constexpr std::array<uint8_t, 4> alt_functions{0, 0, 0, 1};
        };
        struct Spi1MosiPins
        {
            using io_pins = IO::PinList<IO::Pa2, IO::Pa7, IO::Pa12, IO::Pb5, IO::Pd6>;
            static constexpr std::array<uint8_t, 5> alt_functions{0, 0, 0, 0, 1};
        };
		
        struct Spi2SsPins
        {
            using io_pins = IO::PinList<IO::Pa8, IO::Pb9, IO::Pb12, IO::Pd0>;
            static constexpr std::array<uint8_t, 4> alt_functions{1, 5, 0, 1};
        };
        struct Spi2ClockPins
        {
            using io_pins = IO::PinList<IO::Pa0, IO::Pb8, IO::Pb10, IO::Pb13, IO::Pd1>;
            static constexpr std::array<uint8_t, 5> alt_functions{0, 1, 5, 0, 1};
        };
        struct Spi2MisoPins
        {
            using io_pins = IO::PinList<IO::Pa3, IO::Pa9, IO::Pb2, IO::Pb6, IO::Pb14, IO::Pc2, IO::Pd3>;
            static constexpr std::array<uint8_t, 7> alt_functions{0, 4, 1, 4, 0, 1, 1};
        };
        struct Spi2MosiPins
        {
            using io_pins = IO::PinList<IO::Pa4, IO::Pa10, IO::Pb7, IO::Pb11, IO::Pb15, IO::Pc3, IO::Pd4>;
            static constexpr std::array<uint8_t, 7> alt_functions{1, 0, 1, 0, 0, 1, 1};
        };
#ifdef SPI3
        IO_STRUCT_WRAPPER(SPI3, Spi3Regs, SPI_TypeDef);
        struct Spi3MosiPins
        {
            using io_pins = IO::PinList<IO::Pb5>;
            static constexpr std::array<uint8_t, 1> alt_functions{9};
        };
        struct Spi3MisoPins
        {
            using io_pins = IO::PinList<IO::Pb4>;
            static constexpr std::array<uint8_t, 1> alt_functions{9};
        };
        struct Spi3ClockPins
        {
            using io_pins = IO::PinList<IO::Pb3>;
            static constexpr std::array<uint8_t, 1> alt_functions{9};
        };
        struct Spi3SsPins
        {
            using io_pins = IO::PinList<IO::Pa4>;
            static constexpr std::array<uint8_t, 1> alt_functions{9};
        };
#endif
    }

    template<typename _DmaTx = void, typename _DmaRx = void>
    using Spi1 = Private::Spi<
        Private::Spi1Regs, 
        Clock::Spi1Clock, 
        Private::Spi1MosiPins, 
        Private::Spi1MisoPins,
        Private::Spi1ClockPins,
        Private::Spi1SsPins,
        _DmaTx,
        _DmaRx>;
    using Spi1NoDma = Spi1<>;

    template<typename _DmaTx = void, typename _DmaRx = void>
    using Spi2 = Private::Spi<
        Private::Spi2Regs, 
        Clock::Spi2Clock, 
        Private::Spi2MosiPins, 
        Private::Spi2MisoPins,
        Private::Spi2ClockPins,
        Private::Spi2SsPins,
        _DmaTx,
        _DmaRx>;
    using Spi2NoDma = Spi2<>;

#ifdef SPI3
    template<typename _DmaTx = void, typename _DmaRx = void>
    using Spi3 = Private::Spi<Private::Spi3Regs, Clock::Spi3Clock,
        Private::Spi3MosiPins, Private::Spi3MisoPins, Private::Spi3ClockPins, Private::Spi3SsPins, _DmaTx, _DmaRx>;
    using Spi3NoDma = Spi3<>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_G0_SPI_H
