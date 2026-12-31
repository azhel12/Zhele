/**
 * @file
 * @brief Implement CRC32 module
 * @author Alezey Zhelonkin
 * @date 2024
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_CRC_H
#define ZHELE_PLATFORM_STM32_COMMON_CRC_H

#include <stdint.h>
#include <span>
#include <type_traits>

namespace Zhele::Private
{
    template<typename _Clock>
    class Crc32 {
        /**
         * @brief Reset CRC unit to initial value
         * 
         * @par Returns
         *  Nothing
        */
        static void Reset();
        static uint32_t ReflectIfNeeded(uint32_t word);
    public:
    #if defined (CRC_POL_POL)
        enum class PolynomSize {
            Bits32 = 0b00 << CRC_CR_POLYSIZE_Pos,
            Bits16 = 0b01 << CRC_CR_POLYSIZE_Pos,
            Bits8 = 0b10 << CRC_CR_POLYSIZE_Pos,
            Bits7 = 0b11 << CRC_CR_POLYSIZE_Pos,
        };

        /**
         * @brief Set polynom size
         * 
         * @param [in] polynomSize Polynom size
         * 
         * @par Returns
         *  Nothing
        */
        static void SetPolynomSize(PolynomSize polynomSize);

        /**
         * @brief Set polynom value
         * 
         * @param [in] polynom Polynom value
         * 
         * @par Returns
         *  Nothing
        */
        static void SetPolynom(auto polynom);

        /// Calculate CRC32 with the specified polynomial over possibly unaligned bytes.
        static uint32_t CalculateCrc32(uint32_t polynom, std::span<const uint8_t> data);

        /// Calculate CRC32 with the specified polynomial over caller-aligned words.
        static uint32_t CalculateCrc32(uint32_t polynom, std::span<const uint32_t> data);

        [[deprecated("Use CalculateCrc32(polynom, std::span<const uint8_t>)")]]
        static uint32_t CalculateCrc32(uint32_t polynom, const uint8_t* data, unsigned size);
    #endif

    #if defined (CRC_INIT_INIT)
        /**
         * @brief Set initial value
         * 
         * @param [in] initialValue Initial value
         * 
         * @par Returns
         *  Nothing
        */
        static void SetInitialValue(uint32_t initialValue);
    #endif

        /**
         * @brief Enables CRC module clocking
         * 
         * @par Returns
         *  Nothing
        */
        static void Enable();

        /**
         * @brief Returns polynom value
         * 
         * @returns Polynom value
        */
        static uint32_t GetPolynom();

        /**
         * @brief Returns intial value
         * 
         * @returns CRC32 initial value
        */
        static uint32_t GetInitialValue();

        /// Calculate CRC32 over bytes with no alignment requirement.
        static uint32_t CalculateCrc32(std::span<const uint8_t> data);

        /// Calculate CRC32 directly over caller-aligned words in native byte order.
        static uint32_t CalculateCrc32(std::span<const uint32_t> data);

        [[deprecated("Use CalculateCrc32(std::span<const uint8_t>)")]]
        static uint32_t CalculateCrc32(const uint8_t* data, unsigned size);

        /**
         * @brief Store data to independet register
         * 
         * @param [in] data Data to store
         * 
         * @par Returns
         *  Nothing
        */
        static void SetIDR(std::remove_cv_t<decltype(CRC_TypeDef::IDR)> data);

        /**
         * @brief Load data from independet register
         * 
         * @returns IDR register data
        */
        static std::remove_cv_t<decltype(CRC_TypeDef::IDR)> GetIDR();
    };
}

#include "impl/crc.h"

#endif //! ZHELE_PLATFORM_STM32_COMMON_CRC_H