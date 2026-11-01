/**
 * @file
 * @brief Detects Baikal MCU platform and device
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_BAIKAL_PLATFORM_DETECTOR_H
#define ZHELE_PLATFORM_BAIKAL_PLATFORM_DETECTOR_H

#if defined(BE_U1000) || defined(__BE_U1000_H)
  #define ZHELE_PLATFORM_BAIKAL          1
  #define ZHELE_BAIKAL_DEVICE_BE_U1000   1
#endif

#endif // ZHELE_PLATFORM_BAIKAL_PLATFORM_DETECTOR_H
