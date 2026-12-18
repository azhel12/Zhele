/**
 * @file
 * STM32: family dispatch for TSC
 */

#ifndef ZHELE_PLATFORM_STM32_TSC_H
#define ZHELE_PLATFORM_STM32_TSC_H

#if defined(STM32F0)
    #include "f0/tsc.h"
#elif defined(STM32L4)
    #include "l4/tsc.h"
#else
    #error This STM32 family does not support TSC
#endif

#endif // ZHELE_PLATFORM_STM32_TSC_H
