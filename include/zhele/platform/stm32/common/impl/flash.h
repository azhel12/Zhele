/**
 * @file
 * @brief Implement flash
 * @author Alexey Zhelonkin
 * @date 2024
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_IMPL_FLASH_H
#define ZHELE_PLATFORM_STM32_COMMON_IMPL_FLASH_H

#include <cstdint>

namespace Zhele
{
    namespace Private
    {
        /**
         * @brief Flash controller registers, by role
         *
         * @details
         * Every family calls them KEYR/CR/SR except H5, where the ones reachable
         * from non-secure code are named NSKEYR/NSCR/NSSR. The *bit* names
         * (FLASH_CR_LOCK, FLASH_SR_BSY, ...) are shared, so only the register
         * accessors need indirection.
         */
    #if defined (STM32H5)
        inline volatile uint32_t& FlashKeyReg() { return FLASH->NSKEYR; }
        inline volatile uint32_t& FlashControlReg() { return FLASH->NSCR; }
        inline volatile uint32_t& FlashStatusReg() { return FLASH->NSSR; }
    #else
        inline volatile uint32_t& FlashKeyReg() { return FLASH->KEYR; }
        inline volatile uint32_t& FlashControlReg() { return FLASH->CR; }
        inline volatile uint32_t& FlashStatusReg() { return FLASH->SR; }
    #endif

    #if defined (SYSCFG_MEMRMP_FB_MODE) || defined (SYSCFG_MEMRMP_UFB_MODE)
        inline bool FlashBanksAreSwapped()
        {
        #if defined (SYSCFG_MEMRMP_FB_MODE)
            constexpr uint32_t swapMask = SYSCFG_MEMRMP_FB_MODE;
        #else
            constexpr uint32_t swapMask = SYSCFG_MEMRMP_UFB_MODE;
        #endif

            const bool clockEnabled = (RCC->APB2ENR & RCC_APB2ENR_SYSCFGEN) != 0;
            if (!clockEnabled)
            {
                RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
                (void)RCC->APB2ENR;
            }

            const bool swapped = (SYSCFG->MEMRMP & swapMask) != 0;
            if (!clockEnabled)
                RCC->APB2ENR &= ~RCC_APB2ENR_SYSCFGEN;

            return swapped;
        }
    #endif
    }

    inline constexpr unsigned Flash::SqrtOfPowerOfTwo(uint32_t value)
    {
        unsigned result = 0;

        if (value & (value - 1))
            return 0xffffffff;

        while (value != (1 << result))
            ++result;

        return result;
    }

    inline constexpr uint32_t Flash::FlashSize()
    {
    #if defined (FLASH_SIZE)
        return FLASH_SIZE;
    #elif defined (STM32F4) && defined (FLASHSIZE_BASE)
        return static_cast<uint32_t>(*reinterpret_cast<const volatile uint16_t*>(FLASHSIZE_BASE)) << 10u;
    #elif defined (FLASH_END)
        return FLASH_END - FLASH_BASE + 1;
    #elif defined (FLASH_BANK2_END)
        return FLASH_BANK2_END - FLASH_BASE + 1;
    #elif defined (FLASH_BANK1_END)
        return FLASH_BANK1_END - FLASH_BASE + 1;
    #else
        #error "Cannot determine flash size"
    #endif
    }

    inline constexpr bool Flash::DualBankSupport()
    {
    #if defined (FLASH_OPTR_BFB2) || defined (FLASH_OPTCR_BFB2)
        return true;
    #else
        return false;
    #endif
    }

#if !defined (STM32G4) || !defined (FLASH_OPTR_DBANK)
    inline constexpr uint32_t Flash::PageAddress(unsigned page)
    {
        return FLASH_BASE + page * PageSize(page);
    }
#endif

    inline bool Flash::Unlock()
    {
        static constexpr uint32_t flashKey1 = 0x45670123UL;
        static constexpr uint32_t flashKey2 = 0xCDEF89ABUL;

        Private::FlashKeyReg() = flashKey1;
        Private::FlashKeyReg() = flashKey2;

        WaitWhileBusy();

        return (Private::FlashControlReg() & FLASH_CR_LOCK) > 0;
    }

    inline void Flash::Lock()
    {
        Private::FlashControlReg() |= FLASH_CR_LOCK;
    }

    inline bool Flash::IsLock()
    {
        return (Private::FlashControlReg() & FLASH_CR_LOCK) != 0;
    }

#if defined (FLASH_OPTR_BFB2) || defined (FLASH_OPTCR_BFB2)
    inline Flash::BootBank Flash::GetMappedBootBank()
    {
        return IsDualBank() && Private::FlashBanksAreSwapped() ? BootBank::Second : BootBank::First;
    }

    inline bool Flash::UnlockOptionBytes()
    {
    #if defined (FLASH_OPTR_BFB2)
        auto& control = FLASH->CR;
        constexpr uint32_t lock = FLASH_CR_OPTLOCK;
    #else
        auto& control = FLASH->OPTCR;
        constexpr uint32_t lock = FLASH_OPTCR_OPTLOCK;
    #endif
        if (control & lock)
        {
            FLASH->OPTKEYR = 0x08192A3BUL;
            FLASH->OPTKEYR = 0x4C5D6E7FUL;
        }

        return (control & lock) == 0;
    }
#endif

#if defined (FLASH_OPTR_BFB2)
    inline Flash::BootBank Flash::GetPreferredBootBank()
    {
        return (FLASH->OPTR & FLASH_OPTR_BFB2) != 0 ? BootBank::Second : BootBank::First;
    }

    inline bool Flash::SetPreferredBootBank(BootBank bank)
    {
        if (bank != BootBank::First && bank != BootBank::Second)
            return false;

        WaitWhileBusy();
        if (!IsDualBank())
            return false;

        const uint32_t options = FLASH->OPTR;
        const uint32_t newOptions = (options & ~FLASH_OPTR_BFB2)
            | (bank == BootBank::Second ? FLASH_OPTR_BFB2 : 0u);
        if (options == newOptions)
            return true;

        const bool locked = IsLock();
        if (locked)
            Unlock();

        bool result = false;
        if (!IsLock() && UnlockOptionBytes())
        {
            constexpr uint32_t errors = FLASH_SR_OPERR | FLASH_SR_PROGERR | FLASH_SR_WRPERR
                | FLASH_SR_PGAERR | FLASH_SR_SIZERR | FLASH_SR_PGSERR | FLASH_SR_MISERR
                | FLASH_SR_FASTERR | FLASH_SR_RDERR | FLASH_SR_OPTVERR;
            FLASH->SR = errors | FLASH_SR_EOP;
            FLASH->OPTR = newOptions;
            FLASH->CR |= FLASH_CR_OPTSTRT;

            WaitWhileBusy();
            result = (FLASH->SR & errors) == 0 && (GetPreferredBootBank() == bank);
            FLASH->SR = FLASH_SR_EOP;
            // Restore the option register so a retry still programs the requested value.
            if (!result)
                FLASH->OPTR = options;

            FLASH->CR |= FLASH_CR_OPTLOCK;
        }

        if (locked)
            Lock();

        return result;
    }

    inline bool Flash::ReloadOptionBytes()
    {
        WaitWhileBusy();
        const bool locked = IsLock();
        if (locked)
            Unlock();

        if (!IsLock() && UnlockOptionBytes())
        {
            FLASH->CR |= FLASH_CR_OBL_LAUNCH;
            FLASH->CR |= FLASH_CR_OPTLOCK;
        }

        if (locked)
            Lock();

        return false;
    }
#endif

    inline bool Flash::WritePage(void* dst, const void* src, unsigned size)
    {
        unsigned page = AddressToPage(dst);

        if(page >= PageCount())
            return false;
        
        uint32_t offset = reinterpret_cast<uint32_t>(dst) - PageAddress(page);
        if(offset + size > PageSize(page))
            return false;

		return WriteFlash(dst, src, size);
    }

    inline bool Flash::WritePage(unsigned page, const void* src, unsigned size, unsigned offset)
    {
        if(page >= PageCount())
            return false;
        
        if(offset + size > PageSize(page))
            return false;

		return WriteFlash(reinterpret_cast<uint8_t*>(PageAddress(page)) + offset, src, size);
    }

    inline void Flash::WaitWhileBusy()
    {
    #if defined (FLASH_SR_BSY1)
        while(Private::FlashStatusReg() & FLASH_SR_BSY1) continue;
    #else
        while(Private::FlashStatusReg() & FLASH_SR_BSY) continue;
    #endif
    }
}

#endif //! ZHELE_PLATFORM_STM32_COMMON_IMPL_FLASH_H
