/**
 * @file
 * @brief Implements busy-loop delays for Baikal MCU
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_BAIKAL_DELAY_H
#define ZHELE_PLATFORM_BAIKAL_DELAY_H

#include "platform_detector.h"

// The eFlash boot leaves CCLK at CLKI (25 MHz on the EVU boards) with the PLL off.
#ifndef F_CPU
#  define F_CPU 25000000u
#endif

namespace Zhele
{
    static const unsigned long DelayCyclesPerLoop = 3u;

    template<unsigned long us, unsigned long CpuFreq = F_CPU>
    void delay_us()
    {
        static const unsigned long loops = (CpuFreq / 1000000u * us) / DelayCyclesPerLoop;
        for (unsigned long i = 0; i < loops; ++i)
            __asm volatile ("nop");
    }

    template<unsigned long ms, unsigned long CpuFreq = F_CPU>
    void delay_ms()
    {
        delay_us<ms * 1000u, CpuFreq>();
    }
}

#endif // ZHELE_PLATFORM_BAIKAL_DELAY_H
