/**
 * @file
 * Implement DMA request selection for stm32h5 series
 *
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_H5_DMAMUX_H
#define ZHELE_PLATFORM_STM32_H5_DMAMUX_H

#include <stm32h5xx.h>

#include "dma.h"

#include <cstdint>
#include <tuple>

namespace Zhele
{
    /**
     * @brief GPDMA hardware request lines
     */
    enum class DmamuxRequestInput : uint8_t
    {
        Adc1 = 0,
#ifdef ADC2
        Adc2 = 1,
#endif
        Dac1Channel1 = 2,
        Dac1Channel2 = 3,
        Tim6Up = 4,
        Tim7Up = 5,
        Spi1Rx = 6,
        Spi1Tx = 7,
        Spi2Rx = 8,
        Spi2Tx = 9,
        Spi3Rx = 10,
        Spi3Tx = 11,
        I2c1Rx = 12,
        I2c1Tx = 13,
        I2c2Rx = 15,
        I2c2Tx = 16,
#ifdef I2C3
        I2c3Rx = 18,
        I2c3Tx = 19,
#endif
        Usart1Rx = 21,
        Usart1Tx = 22,
        Usart2Rx = 23,
        Usart2Tx = 24,
        Usart3Rx = 25,
        Usart3Tx = 26,
#ifdef UART4
        Uart4Rx = 27,
        Uart4Tx = 28,
#endif
#ifdef UART5
        Uart5Rx = 29,
        Uart5Tx = 30,
#endif
#ifdef USART6
        Usart6Rx = 31,
        Usart6Tx = 32,
#endif
#ifdef UART7
        Uart7Rx = 33,
        Uart7Tx = 34,
#endif
#ifdef UART8
        Uart8Rx = 35,
        Uart8Tx = 36,
#endif
#ifdef UART9
        Uart9Rx = 37,
        Uart9Tx = 38,
#endif
#ifdef USART10
        Usart10Rx = 39,
        Usart10Tx = 40,
#endif
#ifdef USART11
        Usart11Rx = 41,
        Usart11Tx = 42,
#endif
#ifdef UART12
        Uart12Rx = 43,
        Uart12Tx = 44,
#endif
        LpUart1Rx = 45,
        LpUart1Tx = 46,
#ifdef SPI4
        Spi4Rx = 47,
        Spi4Tx = 48,
#endif
#ifdef SPI5
        Spi5Rx = 49,
        Spi5Tx = 50,
#endif
#ifdef SPI6
        Spi6Rx = 51,
        Spi6Tx = 52,
#endif
#ifdef SAI1
        Sai1A = 53,
        Sai1B = 54,
#endif
#ifdef SAI2
        Sai2A = 55,
        Sai2B = 56,
#endif
#ifdef OCTOSPI1
        Octospi1 = 57,
#endif
        Tim1Ch1 = 58,
        Tim1Ch2 = 59,
        Tim1Ch3 = 60,
        Tim1Ch4 = 61,
        Tim1Up = 62,
        Tim1Trig = 63,
        Tim1Com = 64,
#ifdef TIM8
        Tim8Ch1 = 65,
        Tim8Ch2 = 66,
        Tim8Ch3 = 67,
        Tim8Ch4 = 68,
        Tim8Up = 69,
        Tim8Trig = 70,
        Tim8Com = 71,
#endif
        Tim2Ch1 = 72,
        Tim2Ch2 = 73,
        Tim2Ch3 = 74,
        Tim2Ch4 = 75,
        Tim2Up = 76,
        Tim3Ch1 = 77,
        Tim3Ch2 = 78,
        Tim3Ch3 = 79,
        Tim3Ch4 = 80,
        Tim3Up = 81,
        Tim3Trig = 82,
#ifdef TIM4
        Tim4Ch1 = 83,
        Tim4Ch2 = 84,
        Tim4Ch3 = 85,
        Tim4Ch4 = 86,
        Tim4Up = 87,
#endif
#ifdef TIM5
        Tim5Ch1 = 88,
        Tim5Ch2 = 89,
        Tim5Ch3 = 90,
        Tim5Ch4 = 91,
        Tim5Up = 92,
        Tim5Trig = 93,
#endif
#ifdef TIM15
        Tim15Ch1 = 94,
        Tim15Up = 95,
        Tim15Trig = 96,
        Tim15Com = 97,
#endif
#ifdef TIM16
        Tim16Ch1 = 98,
        Tim16Up = 99,
#endif
#ifdef TIM17
        Tim17Ch1 = 100,
        Tim17Up = 101,
#endif
        LpTim1Ic1 = 102,
        LpTim1Ic2 = 103,
        LpTim1Ue = 104,
        LpTim2Ic1 = 105,
        LpTim2Ic2 = 106,
        LpTim2Ue = 107,
#ifdef DCMI
        Dcmi = 108,
#endif
        HashIn = 111,
#ifdef UCPD1
        Ucpd1Rx = 112,
        Ucpd1Tx = 113,
#endif
#ifdef CORDIC
        CordicRead = 114,
        CordicWrite = 115,
#endif
#ifdef FMAC
        FmacRead = 116,
        FmacWrite = 117,
#endif
        I3c1Rx = 120,
        I3c1Tx = 121,
        I3c1Tc = 122,
        I3c1Rs = 123,
#ifdef I2C4
        I2c4Rx = 124,
        I2c4Tx = 125,
#endif
#ifdef LPTIM3
        LpTim3Ic1 = 127,
        LpTim3Ic2 = 128,
        LpTim3Ue = 129,
#endif
#ifdef LPTIM5
        LpTim5Ic1 = 130,
        LpTim5Ic2 = 131,
        LpTim5Ue = 132,
#endif
#ifdef LPTIM6
        LpTim6Ic1 = 133,
        LpTim6Ic2 = 134,
        LpTim6Ue = 135,
#endif
        I3c2Rx = 136,
        I3c2Tx = 137,
        I3c2Tc = 138,
        I3c2Rs = 139,
#ifdef JPEG
        JpegRxReq = 140,
        JpegTxReq = 141,
#endif
#ifdef ADC3
        Adc3 = 142,
#endif
#ifdef OCTOSPI2
        Octospi2 = 143,
#endif
#ifdef MDF1
        Mdf1Flt0 = 144,
        Mdf1Flt1 = 145,
        Mdf1Flt2 = 146,
        Mdf1Flt3 = 147,
        Mdf1Flt4 = 148,
        Mdf1Flt5 = 149,
#endif
#ifdef ADF1
        Adf1Flt0 = 150,
#endif
    };

    /**
     * @brief Facade over the per-channel request selection of one GPDMA instance
     *
     * @tparam _Channels Type list-free pack of the controller's channel types,
     *         indexed by channel number
     */
    template<typename... _Channels>
    class DmaMuxBase
    {
        using ChannelsTuple = std::tuple<_Channels...>;
    public:
        using RequestInput = DmamuxRequestInput;

        /**
         * @brief Request selection for one channel
         *
         * @tparam _ChannelNumber Channel number
         */
        template<unsigned _ChannelNumber>
        class Channel
        {
            using TargetChannel = std::tuple_element_t<_ChannelNumber, ChannelsTuple>;
        public:
            /**
             * @brief Set request input
             *
             * @param [in] input Request line
             *
             * @par Returns
             *  Nothing
             */
            static void SelectRequestInput(RequestInput input)
            {
                TargetChannel::SelectRequestInput(static_cast<uint8_t>(input));
            }

            /**
             * @brief Returns current request input
             *
             * @returns Current request input
             */
            static RequestInput GetRequestInput()
            {
                return static_cast<RequestInput>(TargetChannel::GetRequestInput());
            }
        };
    };

    using DmaMux1 = DmaMuxBase<Dma1Channel0, Dma1Channel1, Dma1Channel2, Dma1Channel3,
        Dma1Channel4, Dma1Channel5, Dma1Channel6, Dma1Channel7
#ifdef GPDMA1_Channel8
        , Dma1Channel8, Dma1Channel9, Dma1Channel10, Dma1Channel11
#endif
    >;
    using DmaMux2 = DmaMuxBase<Dma2Channel0, Dma2Channel1, Dma2Channel2, Dma2Channel3,
        Dma2Channel4, Dma2Channel5, Dma2Channel6, Dma2Channel7
#ifdef GPDMA2_Channel8
        , Dma2Channel8, Dma2Channel9, Dma2Channel10, Dma2Channel11
#endif
    >;

    using DmaMux1Channel0 = DmaMux1::Channel<0>;
    using DmaMux1Channel1 = DmaMux1::Channel<1>;
    using DmaMux1Channel2 = DmaMux1::Channel<2>;
    using DmaMux1Channel3 = DmaMux1::Channel<3>;
    using DmaMux1Channel4 = DmaMux1::Channel<4>;
    using DmaMux1Channel5 = DmaMux1::Channel<5>;
    using DmaMux1Channel6 = DmaMux1::Channel<6>;
    using DmaMux1Channel7 = DmaMux1::Channel<7>;
#ifdef GPDMA1_Channel8
    using DmaMux1Channel8 = DmaMux1::Channel<8>;
    using DmaMux1Channel9 = DmaMux1::Channel<9>;
    using DmaMux1Channel10 = DmaMux1::Channel<10>;
    using DmaMux1Channel11 = DmaMux1::Channel<11>;
#endif

    using DmaMux2Channel0 = DmaMux2::Channel<0>;
    using DmaMux2Channel1 = DmaMux2::Channel<1>;
    using DmaMux2Channel2 = DmaMux2::Channel<2>;
    using DmaMux2Channel3 = DmaMux2::Channel<3>;
    using DmaMux2Channel4 = DmaMux2::Channel<4>;
    using DmaMux2Channel5 = DmaMux2::Channel<5>;
    using DmaMux2Channel6 = DmaMux2::Channel<6>;
    using DmaMux2Channel7 = DmaMux2::Channel<7>;
#ifdef GPDMA2_Channel8
    using DmaMux2Channel8 = DmaMux2::Channel<8>;
    using DmaMux2Channel9 = DmaMux2::Channel<9>;
    using DmaMux2Channel10 = DmaMux2::Channel<10>;
    using DmaMux2Channel11 = DmaMux2::Channel<11>;
#endif
} // namespace Zhele

#endif //! ZHELE_PLATFORM_STM32_H5_DMAMUX_H
