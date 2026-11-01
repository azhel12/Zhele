/**
 * @file
 * Resolves ZHELE_PLATFORM_*: tries each backend's platform_detector.h unless the user
 * already defined a platform (e.g. -DZHELE_PLATFORM_STM32)
 */
#ifndef ZHELE_PLATFORM_DETECTOR_H
#define ZHELE_PLATFORM_DETECTOR_H

#if !defined(ZHELE_PLATFORM_STM32) && !defined(ZHELE_PLATFORM_CH32) && !defined(ZHELE_PLATFORM_NIIET) && !defined(ZHELE_PLATFORM_BAIKAL)
  #include "platform/stm32/platform_detector.h"
  #include "platform/ch32/platform_detector.h"
  #include "platform/niiet/platform_detector.h"
  #include "platform/baikal/platform_detector.h"
#endif

#endif // ZHELE_PLATFORM_DETECTOR_H
