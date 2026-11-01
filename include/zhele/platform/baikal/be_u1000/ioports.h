/**
 * @file
 * @brief Implements GPIO ports for BE-U1000
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_BAIKAL_BE_U1000_IOPORTS_H
#define ZHELE_PLATFORM_BAIKAL_BE_U1000_IOPORTS_H

#include <bmcu_common.h>

#include "../common/clock.h"
#include "../common/ioreg.h"
#include "../common/ioports_gpio.h"

namespace Zhele::IO
{
#define MAKE_PORT(REGS, Clock, className, CruPort, ID) \
    namespace Private \
    { \
        IO_STRUCT_WRAPPER(REGS, className##Regs, GPIO_TypeDef); \
    } \
    using className = Private::PortImplementation<Private::className##Regs, Clock, CruPort, ID>;

    MAKE_PORT(GPIO0, Zhele::Clock::PortaClock, Porta, 0, 'A')
    MAKE_PORT(GPIO1, Zhele::Clock::PortbClock, Portb, 1, 'B')
    MAKE_PORT(GPIO2, Zhele::Clock::PortcClock, Portc, 2, 'C')

#undef MAKE_PORT
}

#endif // ZHELE_PLATFORM_BAIKAL_BE_U1000_IOPORTS_H
