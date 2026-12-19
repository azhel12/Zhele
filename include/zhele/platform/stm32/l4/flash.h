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

#include <cstring>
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
        return size == 1024u * 1024 || (FLASH->OPTR & FLASH_OPTR_DUALBANK) != 0;
    #else
        const uint32_t mask = size == FLASH_END - FLASH_BASE + 1 ? FLASH_OPTR_DBANK : FLASH_OPTR_DB1M;
        return (FLASH->OPTR & mask) != 0;
    #endif
    }
#endif

    inline constexpr uint32_t Flash::PageSize(unsigned)
    {
#if defined (FLASH_OPTR_DBANK)
        return IsDualBank() ? 4096u : 8192u;
#else
        return 2048u;
#endif
    }

    inline constexpr uint32_t Flash::PageCount()
    {
        return FlashSize() / PageSize(0);
    }

    inline constexpr unsigned Flash::AddressToPage(const void* address)
    {
        const uint32_t offset = reinterpret_cast<uint32_t>(address) - FLASH_BASE;
        return offset < FlashSize() ? offset / PageSize(0) : PageCount();
    }

    namespace Private
    {
        constexpr uint32_t L4FlashErrors = FLASH_SR_OPERR | FLASH_SR_PROGERR | FLASH_SR_WRPERR
            | FLASH_SR_PGAERR | FLASH_SR_SIZERR | FLASH_SR_PGSERR | FLASH_SR_MISERR | FLASH_SR_FASTERR
            | FLASH_SR_RDERR | FLASH_SR_OPTVERR;

        inline bool BeginL4FlashOperation()
        {
            if (Flash::IsLock())
            {
                Flash::Unlock();
                if (Flash::IsLock())
                    return false;
            }
            FLASH->SR = FLASH_SR_EOP | L4FlashErrors;
            return true;
        }

        inline void FinishL4FlashOperation(uint32_t controlMask)
        {
            FLASH->CR &= ~controlMask;
            FLASH->SR = FLASH_SR_EOP;
            Flash::Lock();

            const uint32_t acr = FLASH->ACR;
            FLASH->ACR = acr & ~(FLASH_ACR_ICEN | FLASH_ACR_DCEN);
            FLASH->ACR |= FLASH_ACR_ICRST | FLASH_ACR_DCRST;
            FLASH->ACR &= ~(FLASH_ACR_ICRST | FLASH_ACR_DCRST);
            FLASH->ACR = acr;
        }
    }

    inline bool Flash::ErasePage(uint32_t page)
    {
        const uint32_t pages = PageCount();
        if (page >= pages)
            return false;

        uint32_t mask = FLASH_CR_PER | FLASH_CR_PNB;
        uint32_t control = FLASH_CR_PER;
#if defined (FLASH_CR_BKER)
        mask |= FLASH_CR_BKER;
        if (IsDualBank())
        {
            const bool upper = page >= pages / 2;
            if (upper)
                page -= pages / 2;
            if (upper != Private::FlashBanksAreSwapped())
                control |= FLASH_CR_BKER;
        }
#endif
        WaitWhileBusy();
        if (!Private::BeginL4FlashOperation())
            return false;

        FLASH->CR = (FLASH->CR & ~mask) | control | (page << FLASH_CR_PNB_Pos);
        FLASH->CR |= FLASH_CR_STRT;
        __NOP();
        WaitWhileBusy();

        const bool ok = (FLASH->SR & Private::L4FlashErrors) == 0;
        Private::FinishL4FlashOperation(mask);
        return ok;
    }

    inline bool Flash::WriteFlash(void* dst, const void* src, unsigned size)
    {
        if (size == 0)
            return true;
        const uint32_t offset = reinterpret_cast<uint32_t>(dst) - FLASH_BASE;
        const uint32_t capacity = FlashSize();
        if (!src || (offset & 7u) || offset >= capacity || size > capacity - offset)
            return false;

        WaitWhileBusy();
        if (!Private::BeginL4FlashOperation())
            return false;

        auto out = static_cast<volatile uint32_t*>(dst);
        auto in = static_cast<const uint8_t*>(src);
        FLASH->CR |= FLASH_CR_PG;
        while (size)
        {
            uint32_t words[2] = {0xffffffffu, 0xffffffffu};
            const unsigned chunk = size < 8 ? size : 8;
            std::memcpy(words, in, chunk);
            *out++ = words[0];
            __ISB();
            *out++ = words[1];
            WaitWhileBusy();
            if (FLASH->SR & Private::L4FlashErrors)
                break;
            in += chunk;
            size -= chunk;
        }
        Private::FinishL4FlashOperation(FLASH_CR_PG);
        return size == 0;
    }
}

#endif //! ZHELE_PLATFORM_STM32_L4_FLASH_H
