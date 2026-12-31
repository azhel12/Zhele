/**
 * @file
 * @brief Implements CRC32
 * @author Alezey Zhelonkin
 * @date 2024
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_IMPL_CRC_H
#define ZHELE_PLATFORM_STM32_COMMON_IMPL_CRC_H

#include <stdint.h>
#include <limits>
#include <type_traits>

namespace Zhele::Private
{
#if defined (CRC_POL_POL)
    template<typename _Clock>
    inline void Crc32<_Clock>::SetPolynomSize(PolynomSize polynomSize)
    {
        CRC->CR = (CRC->CR & ~CRC_CR_POLYSIZE_Msk) | (static_cast<uint32_t>(polynomSize));
    }

    template<typename _Clock>
    inline void Crc32<_Clock>::SetPolynom(auto polynom)
    {
        CRC->POL = polynom;
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::CalculateCrc32(uint32_t polynom, std::span<const uint8_t> data)
    {
        SetPolynom(polynom);
        return CalculateCrc32(data);
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::CalculateCrc32(uint32_t polynom, std::span<const uint32_t> data)
    {
        SetPolynom(polynom);
        return CalculateCrc32(data);
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::CalculateCrc32(uint32_t polynom, const uint8_t* data, unsigned size)
    {
        return CalculateCrc32(polynom, std::span<const uint8_t>{data, size});
    }
#endif

#if defined (CRC_INIT_INIT)
    template<typename _Clock>
    inline void Crc32<_Clock>::SetInitialValue(uint32_t initialValue)
    {
        CRC->INIT = initialValue;
    }
#endif

    template<typename _Clock>
    inline void Crc32<_Clock>::Enable()
    {
        _Clock::Enable();

    #if defined (CRC_CR_REV_IN) && defined (CRC_CR_REV_OUT)
        CRC->CR |= (0b11 << CRC_CR_REV_IN_Pos) | CRC_CR_REV_OUT;
    #endif
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::GetPolynom()
    {
    #if defined (CRC_POL_POL)
        return CRC->POL;
    #else
        return 0x4c11db7;
    #endif
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::GetInitialValue()
    {
    #if defined (CRC_INIT_INIT)
        return CRC->INIT;
    #else
        return 0xffffffff;
    #endif
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::ReflectIfNeeded(uint32_t word)
    {
#if defined (CRC_CR_REV_IN) && defined (CRC_CR_REV_OUT)
        return word;
#else
        return __RBIT(word);
#endif
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::CalculateCrc32(std::span<const uint8_t> data)
    {
        Reset();
        while (data.size() >= sizeof(uint32_t)) {
            const uint32_t word = uint32_t(data[0])
                                | (uint32_t(data[1]) << 8)
                                | (uint32_t(data[2]) << 16)
                                | (uint32_t(data[3]) << 24);
            CRC->DR = ReflectIfNeeded(word);
            data = data.subspan(sizeof(word));
        }

        uint32_t result = ReflectIfNeeded(CRC->DR);
        if (!data.empty()) {
            uint32_t tail = 0;
            unsigned bits = 0;
            for (uint8_t byte : data) {
                tail |= uint32_t(byte) << bits;
                bits += std::numeric_limits<uint8_t>::digits;
            }
            // Clear the accumulator and feed only the remaining bits mixed with the CRC.
            CRC->DR = CRC->DR;
            CRC->DR = ReflectIfNeeded((tail ^ result) << (32 - bits));
            result = (result >> bits) ^ ReflectIfNeeded(CRC->DR);
        }
        return ~result;
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::CalculateCrc32(std::span<const uint32_t> data)
    {
        Reset();
        for (uint32_t word : data) {
            CRC->DR = ReflectIfNeeded(word);
        }
        return ~ReflectIfNeeded(CRC->DR);
    }

    template<typename _Clock>
    inline uint32_t Crc32<_Clock>::CalculateCrc32(const uint8_t* data, unsigned size)
    {
        return CalculateCrc32(std::span<const uint8_t>{data, size});
    }

    template<typename _Clock>
    inline void Crc32<_Clock>::Reset()
    {
        CRC->CR |= CRC_CR_RESET;
        while(CRC->CR & CRC_CR_RESET) continue;
    }

    template<typename _Clock>
    inline void Crc32<_Clock>::SetIDR(std::remove_cv_t<decltype(CRC_TypeDef::IDR)> data)
    {
        CRC->IDR = data;
    }

    template<typename _Clock>
    inline std::remove_cv_t<decltype(CRC_TypeDef::IDR)> Crc32<_Clock>::GetIDR()
    {
        return CRC->IDR;
    }
}

#endif //! ZHELE_PLATFORM_STM32_COMMON_IMPL_CRC_H
