/**
 * @file
 * @brief Declares GPIO pin types for Baikal MCU
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_BAIKAL_COMMON_IOPINS_H
#define ZHELE_PLATFORM_BAIKAL_COMMON_IOPINS_H

#include <zhele/common/iopin.h>
#include <zhele/ioports.h>

namespace Zhele::IO
{
    using NullPin = TPin<NullPort, 0>;

#define DECLARE_PORT_PINS(PORT_TYPE_NAME, PIN_NAME_PREFIX) \
    using PIN_NAME_PREFIX ## 0  = TPin<PORT_TYPE_NAME,  0>; \
    using PIN_NAME_PREFIX ## 1  = TPin<PORT_TYPE_NAME,  1>; \
    using PIN_NAME_PREFIX ## 2  = TPin<PORT_TYPE_NAME,  2>; \
    using PIN_NAME_PREFIX ## 3  = TPin<PORT_TYPE_NAME,  3>; \
    using PIN_NAME_PREFIX ## 4  = TPin<PORT_TYPE_NAME,  4>; \
    using PIN_NAME_PREFIX ## 5  = TPin<PORT_TYPE_NAME,  5>; \
    using PIN_NAME_PREFIX ## 6  = TPin<PORT_TYPE_NAME,  6>; \
    using PIN_NAME_PREFIX ## 7  = TPin<PORT_TYPE_NAME,  7>; \
    using PIN_NAME_PREFIX ## 8  = TPin<PORT_TYPE_NAME,  8>; \
    using PIN_NAME_PREFIX ## 9  = TPin<PORT_TYPE_NAME,  9>; \
    using PIN_NAME_PREFIX ## 10 = TPin<PORT_TYPE_NAME, 10>; \
    using PIN_NAME_PREFIX ## 11 = TPin<PORT_TYPE_NAME, 11>; \
    using PIN_NAME_PREFIX ## 12 = TPin<PORT_TYPE_NAME, 12>; \
    using PIN_NAME_PREFIX ## 13 = TPin<PORT_TYPE_NAME, 13>; \
    using PIN_NAME_PREFIX ## 14 = TPin<PORT_TYPE_NAME, 14>; \
    using PIN_NAME_PREFIX ## 15 = TPin<PORT_TYPE_NAME, 15>; \
\
    using PIN_NAME_PREFIX ## 0Inv  = InvertedPin<PORT_TYPE_NAME,  0>; \
    using PIN_NAME_PREFIX ## 1Inv  = InvertedPin<PORT_TYPE_NAME,  1>; \
    using PIN_NAME_PREFIX ## 2Inv  = InvertedPin<PORT_TYPE_NAME,  2>; \
    using PIN_NAME_PREFIX ## 3Inv  = InvertedPin<PORT_TYPE_NAME,  3>; \
    using PIN_NAME_PREFIX ## 4Inv  = InvertedPin<PORT_TYPE_NAME,  4>; \
    using PIN_NAME_PREFIX ## 5Inv  = InvertedPin<PORT_TYPE_NAME,  5>; \
    using PIN_NAME_PREFIX ## 6Inv  = InvertedPin<PORT_TYPE_NAME,  6>; \
    using PIN_NAME_PREFIX ## 7Inv  = InvertedPin<PORT_TYPE_NAME,  7>; \
    using PIN_NAME_PREFIX ## 8Inv  = InvertedPin<PORT_TYPE_NAME,  8>; \
    using PIN_NAME_PREFIX ## 9Inv  = InvertedPin<PORT_TYPE_NAME,  9>; \
    using PIN_NAME_PREFIX ## 10Inv = InvertedPin<PORT_TYPE_NAME, 10>; \
    using PIN_NAME_PREFIX ## 11Inv = InvertedPin<PORT_TYPE_NAME, 11>; \
    using PIN_NAME_PREFIX ## 12Inv = InvertedPin<PORT_TYPE_NAME, 12>; \
    using PIN_NAME_PREFIX ## 13Inv = InvertedPin<PORT_TYPE_NAME, 13>; \
    using PIN_NAME_PREFIX ## 14Inv = InvertedPin<PORT_TYPE_NAME, 14>; \
    using PIN_NAME_PREFIX ## 15Inv = InvertedPin<PORT_TYPE_NAME, 15>;

    DECLARE_PORT_PINS(Porta, Pa)
    DECLARE_PORT_PINS(Portb, Pb)
    DECLARE_PORT_PINS(Portc, Pc)

#undef DECLARE_PORT_PINS
}

#endif // ZHELE_PLATFORM_BAIKAL_COMMON_IOPINS_H
