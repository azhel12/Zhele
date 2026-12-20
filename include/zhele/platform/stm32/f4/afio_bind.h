/**
 * @file
 * Implements utils for STM32F4 afio
 * GPIO alternate functions have hard bind
 * So, there is easy to move afio resolve in compile-time
 * 
 * @author Alexey Zhelonkin (based on Konstantin Chizhov)
 * @date 2020
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_F4_AFIO_BIND_H
#define ZHELE_PLATFORM_STM32_F4_AFIO_BIND_H

#include <zhele/common/template_utils/type_list.h>

#include <array>
#include <cstdint>

namespace Zhele::Private
{
#if defined(GPIOF) && !defined(STM32F413xx) && !defined(STM32F423xx)
    inline constexpr uint8_t Spi5Af = 5;
#else
    inline constexpr uint8_t Spi5Af = 6;
#endif
#ifdef GPIOE
    inline constexpr uint8_t Spi4Af = 5;
#else
    inline constexpr uint8_t Spi4Af = 6;
#endif
    // USART
    class Usart1Regs; class Usart2Regs; class Usart3Regs; class Uart4Regs; class Uart5Regs; class Usart6Regs;
    // SPI
    class Spi1Regs; class Spi2Regs; class Spi3Regs;
    // I2C
    class I2C1Regs; class I2C2Regs; class I2C3Regs; 
    class Uart7Regs;
    class Uart8Regs;
    class Uart9Regs;
    class Uart10Regs;
    class Spi4Regs;
    class Spi5Regs;
    class Spi6Regs;
    // USB
    class UsbRegs;

    using Regs = Zhele::template_utils::type_list<
        Usart1Regs, Usart2Regs, Usart3Regs, Uart4Regs, Uart5Regs, Usart6Regs, // Usart
        Spi1Regs, Spi2Regs, Spi3Regs, // SPI
        I2C1Regs, I2C2Regs, I2C3Regs, // I2C
        Uart7Regs, Uart8Regs, Uart9Regs, Uart10Regs, Spi4Regs, Spi5Regs, Spi6Regs,
        UsbRegs // USB_FS
    >;

    inline constexpr std::array<uint8_t, 20> alt_functions{
        7, 7, 7, 8, 8, 8, // Usart
        5, 5, 6, // SPI
        4, 4, 4, // I2C
        8, 8, 11, 11, Spi4Af, Spi5Af, 5,
        10
    };

    template <typename _Regs>
    struct AltFuncHelper
    {
        static constexpr uint8_t value = alt_functions[Regs::template search<_Regs>()];
    };

    template<typename Regs>
    const static uint8_t GetAltFunctionNumber = AltFuncHelper<Regs>::value;
} // namespace Private


#endif // !ZHELE_PLATFORM_STM32_F4_AFIO_BIND_H
