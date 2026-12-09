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

#include <optional>

#include "../common/flash.h"

namespace Zhele
{
#if !defined (PWR_CR5_R1MODE)
    namespace Private
    {
        inline std::optional<uint32_t> L4FlashLatency(uint32_t frequence)
        {
            if ((RCC->APB1ENR1 & RCC_APB1ENR1_PWREN) == 0)
            {
                RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
                (void)RCC->APB1ENR1;
            }

            const bool range2 = (PWR->CR1 & PWR_CR1_VOS) == PWR_CR1_VOS_1;
            if (frequence == 0 || frequence > (range2 ? 26000000u : 80000000u))
                return std::nullopt;

            // RM0351 and RM0394: 16 MHz steps in Range 1, 6/12/18/26 MHz in Range 2.
            uint32_t ws = (frequence - 1) / 16000000u;
            if (range2)
                ws = frequence <= 18000000u ? (frequence - 1) / 6000000u : 3;

            return ws << FLASH_ACR_LATENCY_Pos;
        }

        inline bool WaitForL4FlashLatency(uint32_t frequence)
        {
            const auto requiredLatency = L4FlashLatency(frequence);
            if (!requiredLatency)
                return false;

            uint32_t timeout = 10000;
            while ((FLASH->ACR & FLASH_ACR_LATENCY) < *requiredLatency && --timeout)
                continue;
            return timeout != 0;
        }
    }

    inline void Flash::ConfigureFrequence(uint32_t frequence)
    {
        const auto requiredLatency = Private::L4FlashLatency(frequence);
        if (!requiredLatency)
            return;

        const uint32_t acr = FLASH->ACR;
        const uint32_t previousLatency = acr & FLASH_ACR_LATENCY;
        // SYSCLK may still be running at the higher frequency during a downclock.
        const uint32_t latency = previousLatency > *requiredLatency ? previousLatency : *requiredLatency;
        FLASH->ACR = (acr & ~FLASH_ACR_LATENCY) | latency
            | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    }
#else
    const static uint32_t MaxFlashFrequence = 24000000;
    inline void Flash::ConfigureFrequence(uint32_t frequence)
    {
        uint32_t ws = (frequence - 1) / MaxFlashFrequence;
        if(ws > 7)
            ws = 7;
        FLASH->ACR |= FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | ws;
    }
#endif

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
