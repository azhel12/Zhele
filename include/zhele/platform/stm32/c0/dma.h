/**
 * @file
 * Implement DMA protocol for stm32c0 series
 *
 * STM32C0 has a single DMA controller with 3, 5 or 7 channels.
 *
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_C0_DMA_H
#define ZHELE_PLATFORM_STM32_C0_DMA_H

#include <stm32c0xx.h>
#include "../common/dma.h"

namespace Zhele
{
    namespace Private
    {
        IO_STRUCT_WRAPPER(DMA1, Dma1, DMA_TypeDef);

        IO_STRUCT_WRAPPER(DMA1_Channel1, Dma1Channel1, DMA_Channel_TypeDef);
        IO_STRUCT_WRAPPER(DMA1_Channel2, Dma1Channel2, DMA_Channel_TypeDef);
        IO_STRUCT_WRAPPER(DMA1_Channel3, Dma1Channel3, DMA_Channel_TypeDef);
#ifdef DMA1_Channel7
        inline constexpr IRQn_Type DmaHighIrq = DMAMUX1_DMA1_CH4_5_6_7_IRQn;
#elif defined(DMA1_Channel5)
        inline constexpr IRQn_Type DmaHighIrq = DMAMUX1_DMA1_CH4_5_IRQn;
#endif
#ifdef DMA1_Channel4
        IO_STRUCT_WRAPPER(DMA1_Channel4, Dma1Channel4, DMA_Channel_TypeDef);
#endif
#ifdef DMA1_Channel5
        IO_STRUCT_WRAPPER(DMA1_Channel5, Dma1Channel5, DMA_Channel_TypeDef);
#endif
#ifdef DMA1_Channel6
        IO_STRUCT_WRAPPER(DMA1_Channel6, Dma1Channel6, DMA_Channel_TypeDef);
#endif
#ifdef DMA1_Channel7
        IO_STRUCT_WRAPPER(DMA1_Channel7, Dma1Channel7, DMA_Channel_TypeDef);
#endif
    }

#ifdef DMA1_Channel7
    using Dma1 = DmaModule<Private::Dma1, Clock::Dma1Clock, 7>;
#elif defined(DMA1_Channel5)
    using Dma1 = DmaModule<Private::Dma1, Clock::Dma1Clock, 5>;
#else
    using Dma1 = DmaModule<Private::Dma1, Clock::Dma1Clock, 3>;
#endif
    using Dma1Channel1 = DmaChannel<Dma1, Private::Dma1Channel1, 1, DMA1_Channel1_IRQn>;
    using Dma1Channel2 = DmaChannel<Dma1, Private::Dma1Channel2, 2, DMA1_Channel2_3_IRQn>;
    using Dma1Channel3 = DmaChannel<Dma1, Private::Dma1Channel3, 3, DMA1_Channel2_3_IRQn>;
#ifdef DMA1_Channel4
    using Dma1Channel4 = DmaChannel<Dma1, Private::Dma1Channel4, 4, Private::DmaHighIrq>;
#endif
#ifdef DMA1_Channel5
    using Dma1Channel5 = DmaChannel<Dma1, Private::Dma1Channel5, 5, Private::DmaHighIrq>;
#endif
#ifdef DMA1_Channel6
    using Dma1Channel6 = DmaChannel<Dma1, Private::Dma1Channel6, 6, Private::DmaHighIrq>;
#endif
#ifdef DMA1_Channel7
    using Dma1Channel7 = DmaChannel<Dma1, Private::Dma1Channel7, 7, Private::DmaHighIrq>;
#endif
} // namespace Zhele

#endif //! ZHELE_PLATFORM_STM32_C0_DMA_H
