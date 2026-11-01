/**
 * @file
 * United header for clock
 *
 * @author Alexey Zhelonkin
 * @license MIT
 */

#ifndef ZHELE_CLOCK_H
#define ZHELE_CLOCK_H

#include "platform_detector.h"

#if defined(ZHELE_PLATFORM_STM32)
  #include "platform/stm32/clock.h"
#elif defined(ZHELE_PLATFORM_CH32)
  #include "platform/ch32/clock.h"
#elif defined(ZHELE_PLATFORM_NIIET)
  #include "platform/niiet/clock.h"
#elif defined(ZHELE_PLATFORM_BAIKAL)
  #include "platform/baikal/clock.h"
#else
  #error "Zhele: unsupported platform. Define ZHELE_PLATFORM_XX or include CMSIS device headers."
#endif

#endif // ZHELE_CLOCK_H
