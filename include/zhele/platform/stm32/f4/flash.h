/**
 * @file
 * Implements FLASH for stm32f4 series
 * 
 * @author Alexey Zhelonkin
 * @date 2020
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_F4_FLASH_H
#define ZHELE_PLATFORM_STM32_F4_FLASH_H

#include <stm32f4xx.h>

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

#if defined (FLASH_OPTCR_BFB2)
    inline bool Flash::IsDualBank()
    {
        const uint32_t size = FlashSize();
        return size == 2u * 1024 * 1024
            || (size == 1024u * 1024 && (FLASH->OPTCR & FLASH_OPTCR_DB1M) != 0);
    }

    inline Flash::BootBank Flash::GetPreferredBootBank()
    {
        return (FLASH->OPTCR & FLASH_OPTCR_BFB2) != 0 ? BootBank::Second : BootBank::First;
    }

    inline bool Flash::SetPreferredBootBank(BootBank bank)
    {
        if (bank != BootBank::First && bank != BootBank::Second)
            return false;

        WaitWhileBusy();
        if (!IsDualBank())
            return false;

        const uint32_t options = FLASH->OPTCR & ~(FLASH_OPTCR_OPTLOCK | FLASH_OPTCR_OPTSTRT);
        const uint32_t newOptions = (options & ~FLASH_OPTCR_BFB2)
            | (bank == BootBank::Second ? FLASH_OPTCR_BFB2 : 0u);
        if (options == newOptions)
            return true;

        if (!UnlockOptionBytes())
            return false;

        constexpr uint32_t errors = FLASH_SR_WRPERR
#if defined(FLASH_SR_OPERR)
            | FLASH_SR_OPERR
#else
            | FLASH_SR_SOP
#endif
            | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR | FLASH_SR_RDERR;
        FLASH->SR = errors | FLASH_SR_EOP;
        FLASH->OPTCR = newOptions;
        FLASH->OPTCR = newOptions | FLASH_OPTCR_OPTSTRT;

        WaitWhileBusy();
        const bool result = (FLASH->SR & errors) == 0 && (GetPreferredBootBank() == bank);
        FLASH->SR = FLASH_SR_EOP;
        FLASH->OPTCR = (result ? newOptions : options) | FLASH_OPTCR_OPTLOCK;

        return result;
    }
#endif
}

#endif //! ZHELE_PLATFORM_STM32_F4_FLASH_H
