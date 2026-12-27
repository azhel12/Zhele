// STM32L4+ DMAMUX1 request and synchronization inputs (RM0432).
#pragma once

#include <stm32l4xx.h>

#ifdef DMAMUX1
#include "../common/dmamux.h"

namespace Zhele
{
    enum DmamuxSyncInput
    {
        Exti0 = 0,
        Exti1 = 1,
        Exti2 = 2,
        Exti3 = 3,
        Exti4 = 4,
        Exti5 = 5,
        Exti6 = 6,
        Exti7 = 7,
        Exti8 = 8,
        Exti9 = 9,
        Exti10 = 10,
        Exti11 = 11,
        Exti12 = 12,
        Exti13 = 13,
        Exti14 = 14,
        Exti15 = 15,
        Evt0 = 16,
        Evt1 = 17,
        Evt2 = 18,
        Evt3 = 19,
        LpTim1Out = 20,
        LpTim2Out = 21,
        DsiTe = 22,
        DsiRefreshEnd = 23,
        Dma2dTxEnd = 24,
        LtdcLineIt = 25,
    };

    enum DmamuxRequestInput
    {
        Mem2Mem = 0,
        RequestGen0 = 1,
        RequestGen1 = 2,
        RequestGen2 = 3,
        RequestGen3 = 4,
        AdcReq1 = 5,
        Dac1Ch1 = 6,
        Dac1Ch2 = 7,
        Tim6Up = 8,
        Tim7Up = 9,
        Spi1Rx = 10,
        Spi1Tx = 11,
        Spi2Rx = 12,
        Spi2Tx = 13,
        Spi3Rx = 14,
        Spi3Tx = 15,
        I2c1Rx = 16,
        I2c1Tx = 17,
        I2c2Rx = 18,
        I2c2Tx = 19,
        I2c3Rx = 20,
        I2c3Tx = 21,
        I2c4Rx = 22,
        I2c4Tx = 23,
        Usart1Rx = 24,
        Usart1Tx = 25,
        Usart2Rx = 26,
        Usart2Tx = 27,
        Usart3Rx = 28,
        Usart3Tx = 29,
        Uart4Rx = 30,
        Uart4Tx = 31,
        Uart5Rx = 32,
        Uart5Tx = 33,
        LpUart1Rx = 34,
        LpUart1Tx = 35,
        Sai1A = 36,
        Sai1B = 37,
        Sai2A = 38,
        Sai2B = 39,
        Ospi1 = 40,
        Ospi2 = 41,
        Tim1Ch1 = 42,
        Tim1Ch2 = 43,
        Tim1Ch3 = 44,
        Tim1Ch4 = 45,
        Tim1Up = 46,
        Tim1Trig = 47,
        Tim1Com = 48,
        Tim8Ch1 = 49,
        Tim8Ch2 = 50,
        Tim8Ch3 = 51,
        Tim8Ch4 = 52,
        Tim8Up = 53,
        Tim8Trig = 54,
        Tim8Com = 55,
        Tim2Ch1 = 56,
        Tim2Ch2 = 57,
        Tim2Ch3 = 58,
        Tim2Ch4 = 59,
        Tim2Up = 60,
        Tim3Ch1 = 61,
        Tim3Ch2 = 62,
        Tim3Ch3 = 63,
        Tim3Ch4 = 64,
        Tim3Up = 65,
        Tim3Trig = 66,
        Tim4Ch1 = 67,
        Tim4Ch2 = 68,
        Tim4Ch3 = 69,
        Tim4Ch4 = 70,
        Tim4Up = 71,
        Tim5Ch1 = 72,
        Tim5Ch2 = 73,
        Tim5Ch3 = 74,
        Tim5Ch4 = 75,
        Tim5Up = 76,
        Tim5Trig = 77,
        Tim15Ch1 = 78,
        Tim15Up = 79,
        Tim15Trig = 80,
        Tim15Com = 81,
        Tim16Ch1 = 82,
        Tim16Up = 83,
        Tim17Ch1 = 84,
        Tim17Up = 85,
        Dfsdm1Flt0 = 86,
        Dfsdm1Flt1 = 87,
        Dfsdm1Flt2 = 88,
        Dfsdm1Flt3 = 89,
        Dcmi = 90,
        AesIn = 91,
        AesOut = 92,
        HashIn = 93,
    };

    namespace Private
    {
        IO_STRUCT_WRAPPER(DMAMUX1, Dmamux1, DMAMUX_Channel_TypeDef);
    }

    using DmaMux1 = DmaMux<Private::Dmamux1, DmamuxSyncInput, DmamuxRequestInput>;
    using DmaMux1Channel1 = DmaMux1::Channel<0>;
    using DmaMux1Channel2 = DmaMux1::Channel<1>;
    using DmaMux1Channel3 = DmaMux1::Channel<2>;
    using DmaMux1Channel4 = DmaMux1::Channel<3>;
    using DmaMux1Channel5 = DmaMux1::Channel<4>;
    using DmaMux1Channel6 = DmaMux1::Channel<5>;
    using DmaMux1Channel7 = DmaMux1::Channel<6>;
    using DmaMux2Channel1 = DmaMux1::Channel<7>;
    using DmaMux2Channel2 = DmaMux1::Channel<8>;
    using DmaMux2Channel3 = DmaMux1::Channel<9>;
    using DmaMux2Channel4 = DmaMux1::Channel<10>;
    using DmaMux2Channel5 = DmaMux1::Channel<11>;
    using DmaMux2Channel6 = DmaMux1::Channel<12>;
    using DmaMux2Channel7 = DmaMux1::Channel<13>;
}
#endif
