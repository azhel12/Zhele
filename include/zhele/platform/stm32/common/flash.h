/**
 * @file
 * @brief Implement flash
 * @author Konstantin Chizhov
 * @date 2013
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_FLASH_H
#define ZHELE_PLATFORM_STM32_COMMON_FLASH_H

#include <cstdint>

namespace Zhele
{
    class Flash
	{
        /**
         * @brief Returns sqrt of given value where value should be 2^x
         * 
         * @param [in] value Value
         * 
         * @returns X, where 2^X = valye
        */
        static constexpr unsigned SqrtOfPowerOfTwo(uint32_t value);
    public:
        /**
         * @brief Configure flash for target system frequency
         * 
         * @param frequence Flash frequence
         * 
         * @par Returns
         *  Nothing 
        */
        static void ConfigureFrequence(uint32_t frequence);

        /**
         * @brief Returns total flash size
         * 
         * @returns Flash size in bytes
        */
        static constexpr uint32_t FlashSize();

        /** @brief Whether the dual-bank boot API is available for this device. */
        static constexpr bool DualBankSupport();

#if defined (FLASH_OPTR_BFB2) || defined (FLASH_OPTCR_BFB2)
        /** @brief Flash bank to prefer when booting from user flash. */
        enum class BootBank
        {
            First,
            Second
        };

        /** @brief Returns whether the flash is configured in dual-bank mode. */
        static bool IsDualBank();

        /** @brief Returns the configured preference. The boot ROM selects the actual boot bank. */
        static BootBank GetPreferredBootBank();

        /** @brief Returns the physical user flash bank currently mapped at FLASH_BASE. */
        static BootBank GetMappedBootBank();

        /**
         * @brief Programs the preferred boot bank and preserves the other option bits.
         * @details Call with exclusive access to the flash controller. Apply the change with
         *          ReloadOptionBytes() on L4/G4 or a reset that reloads option bytes on F4.
         * @returns true if the option was already set to the requested value or programming succeeded.
         *          Returns false in single-bank mode, for an invalid bank or if programming fails.
         */
        static bool SetPreferredBootBank(BootBank bank);
#endif

#if defined (FLASH_OPTR_BFB2)
        /**
         * @brief Reloads option bytes and resets the device.
         * @details Call with exclusive access to the flash controller.
         * @returns false if execution continues after the reload request or unlocking fails.
         */
        static bool ReloadOptionBytes();
#endif

        /**
         * @brief Returns flash page flash size
         * 
         * @returns page size in bytes
        */
        static constexpr uint32_t PageSize(unsigned page);

        /**
         * @brief Returns flash page count
         * 
         * @returns page count
        */
        static constexpr uint32_t PageCount();

        /**
         * @brief Calculates page begin address
         * 
         * @param page Page number
         * 
         * @returns Page address
        */
        static constexpr uint32_t PageAddress(unsigned page);

        /**
         * @brief Calculates page number by address
         * 
         * @param address Flash address
         * 
         * @returns Page number
        */
        static constexpr unsigned AddressToPage(const void* address);

        /**
         * @brief Unlock flash
         * 
         * @retval true Unlock success
         * @retval false Unlock failed
        */
        static bool Unlock();

        /**
         * @brief Lock flash
         * 
         * @par Returns
         *  Nothing
        */
        static void Lock();

        /**
         * @brief Returns flash lock status
         * 
         * @retval true Flash is locked
         * @retval false Flash is unlocked
        */
        static bool IsLock();

        /**
         * @brief Erase flash page
         * 
         * @param page Page number
         * 
         * @retval true Erase success
         * @retval false Erase failed
        */
        static bool ErasePage(uint32_t page);

        /**
         * @brief Writes data to flash
         * 
         * @param dst Destination address
         * @param src Data to write
         * @param size Data size
         * 
         * @retval true Write success
         * @retval false Write failed
        */
        static bool WritePage(void* dst, const void* src, unsigned size);

        /**
         * @brief Writes data to flash
         * 
         * @param page Page number
         * @param src Data to write
         * @param size Data size
         * @param offset Offset for dst
         * 
         * @retval true Write success
         * @retval false Write failed
        */
        static bool WritePage(unsigned page, const void* src, unsigned size, unsigned offset);

        /**
         * @brief Writes data to flash
         * 
         * @param dst Destination address
         * @param src Data to write
         * @param size Data size
         * 
         * @retval true Write success
         * @retval false Write failed
        */
        static bool WriteFlash(void* dst, const void* src, unsigned size);

    private:
#if defined (FLASH_OPTR_BFB2) || defined (FLASH_OPTCR_BFB2)
        static bool UnlockOptionBytes();
#endif

        /**
         * @brief Block execution while flash busy
         * 
         * @par Returns
         *  Nothing
        */
        static void WaitWhileBusy();
    };
}

#include "impl/flash.h"

#endif //! ZHELE_PLATFORM_STM32_COMMON_FLASH_H
