/**
 * @file
 * United header for TSC (touch sensing controller)
 *
 * @author Alexey Zhelonkin
 * @license MIT
 */

#ifndef ZHELE_TSC_H
#define ZHELE_TSC_H

#include "platform_detector.h"

#if defined(ZHELE_PLATFORM_STM32)
  #include "platform/stm32/tsc.h"
#else
  #error "Zhele: TSC is not supported on this platform."
#endif

#endif // ZHELE_TSC_H
