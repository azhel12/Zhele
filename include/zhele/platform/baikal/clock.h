/**
 * @file
 * @brief Dispatches clock to the Baikal device
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_BAIKAL_CLOCK_H
#define ZHELE_PLATFORM_BAIKAL_CLOCK_H

#include "platform_detector.h"

#if defined(ZHELE_BAIKAL_DEVICE_BE_U1000)
  #include "common/clock.h"
#else
  #error "Zhele: Baikal device not detected. Define BE_U1000 (compiler flag) or include the BASIS device header before Zhele headers."
#endif

#endif // ZHELE_PLATFORM_BAIKAL_CLOCK_H
