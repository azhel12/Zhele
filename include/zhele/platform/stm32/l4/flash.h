/**
 * @file
 * Implements FLASH for stm32l4 series
 * 
 * @author Alexey Zhelonkin
 * @date 2022
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_L4_FLASH_H
#define ZHELE_PLATFORM_STM32_L4_FLASH_H

#include <stm32l4xx.h>

#include "../common/flash.h"

namespace Zhele
{
    const static uint32_t MaxFlashFrequence = 24000000;
    inline void Flash::ConfigureFrequence(uint32_t frequence)
    {
        uint32_t ws = (frequence - 1) / MaxFlashFrequence;
        if(ws > 7)
            ws = 7;
        FLASH->ACR |= FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | ws;
    }

#if defined (FLASH_OPTR_BFB2)
    inline bool Flash::IsDualBank()
    {
        const uint32_t size = FlashSize();
    #if defined (FLASH_OPTR_DUALBANK)
        // RM0351: the 1 MiB variants are always dual bank.
        return size == 1024u * 1024 || (FLASH->OPTR & FLASH_OPTR_DUALBANK) != 0;
    #else
        // RM0432: DBANK applies to the largest density, DB1M to the smaller one.
        const uint32_t mask = size == FLASH_END - FLASH_BASE + 1 ? FLASH_OPTR_DBANK : FLASH_OPTR_DB1M;
        return (FLASH->OPTR & mask) != 0;
    #endif
    }
#endif
}

#endif //! ZHELE_PLATFORM_STM32_L4_FLASH_H
