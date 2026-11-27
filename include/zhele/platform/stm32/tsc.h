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

#include "common/tsc_scan.h"

namespace Zhele::Stm32
{
    /// Initialize once with Init(prescaler). DischargeTimeMs is the minimum
    /// discharge time before each acquisition, in milliseconds.
    template <typename ElectrodePins, typename CapacitorPins, uint32_t DischargeTimeMs = 1>
        requires touch_controller<Private::TscScan<TscPeripheral, ElectrodePins, CapacitorPins, DischargeTimeMs>>
    using Tsc = Private::TscScan<TscPeripheral, ElectrodePins, CapacitorPins, DischargeTimeMs>;
}

#endif // ZHELE_PLATFORM_STM32_TSC_H
