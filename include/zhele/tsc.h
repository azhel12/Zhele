/**
 * @file
 * United header for TSC (touch sensing controller)
 *
 * @author Alexey Zhelonkin
 * @license MIT
 */

#ifndef ZHELE_TSC_H
#define ZHELE_TSC_H

#include "common/tsc.h"
#include "platform_detector.h"

#if defined(ZHELE_PLATFORM_STM32)
  #include "platform/stm32/tsc.h"
#elif defined(ZHELE_CH32_FAMILY_X0)
  #include "platform/ch32/x0/tkey.h"
#else
  #error "Zhele: TSC is not supported on this platform."
#endif

#endif // ZHELE_TSC_H
