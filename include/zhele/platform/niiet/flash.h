/**
 * @file
 * Flash capabilities for NIIET K1921 devices.
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_NIIET_FLASH_H
#define ZHELE_PLATFORM_NIIET_FLASH_H

#include "platform_detector.h"

#include <cstdint>

#if !defined(ZHELE_NIIET_DEVICE_K1921VG015) && !defined(ZHELE_NIIET_DEVICE_K1921VG5T) && !defined(ZHELE_NIIET_DEVICE_K1921VG7T)
  #error "Zhele: NIIET device not detected. Define K1921VG015 / K1921VG5T / K1921VG7T (compiler flag) or include the CMSIS device header before Zhele headers."
#endif

namespace Zhele
{
    class Flash
    {
    public:
        /** @brief Returns the size of user flash in bytes. */
        static constexpr uint32_t FlashSize()
        {
        #if defined(ZHELE_NIIET_DEVICE_K1921VG015)
            return 1024u * 1024u;
        #else
            return 512u * 1024u;
        #endif
        }

        /** @brief Whether the dual-bank boot API is available for this device. */
        static constexpr bool DualBankSupport()
        {
            return false;
        }

        /** @brief Returns whether user flash is configured in dual-bank mode. */
        static constexpr bool IsDualBank()
        {
            return false;
        }
    };
}

#endif // ZHELE_PLATFORM_NIIET_FLASH_H
