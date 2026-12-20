/**
 * @file
 * Implement i2c protocol for stm32l4 series
 * 
 * @author Alexey Zhelonkin
 * @date 2022
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_L4_I2C_H
#define ZHELE_PLATFORM_STM32_L4_I2C_H

#include "../common/i2c.h"

#include "afio_bind.h"
#include "dma.h"
#include "iopins.h"

namespace Zhele
{
    namespace Private
    {
        I2C_TEMPLATE_ARGS
        void I2C_TEMPLATE_QUALIFIER::SelectPins(uint8_t sclPinNumber, uint8_t sdaPinNumber)
        {
            using Type = typename _SclPins::DataType;

            _SclPins::Enable();
            Type maskScl(1 << sclPinNumber);
            _SclPins::SetConfiguration(_SclPins::Configuration::AltFunc, maskScl);
            _SclPins::AltFuncNumber(GetAltFunctionNumber<_Regs>, maskScl);
            _SclPins::SetDriverType(_SclPins::DriverType::OpenDrain, maskScl);
            _SclPins::SetPullMode(_SclPins::PullMode::PullUp, maskScl);

            _SdaPins::Enable();
            Type maskSda(1 << sdaPinNumber);
            _SdaPins::SetConfiguration(_SdaPins::Configuration::AltFunc, maskSda);
            _SdaPins::AltFuncNumber(GetAltFunctionNumber<_Regs>, maskSda);
            _SdaPins::SetDriverType(_SdaPins::DriverType::OpenDrain, maskSda);
            _SdaPins::SetPullMode(_SdaPins::PullMode::PullUp, maskSda);
        }
        
        I2C_TEMPLATE_ARGS
        template<unsigned sclPinNumber, unsigned sdaPinNumber>
        void I2C_TEMPLATE_QUALIFIER::SelectPins()
        {            
            using SclPin = typename _SclPins::template Pin<sclPinNumber>;
            SclPin::Port::Enable();
            SclPin::template SetConfiguration<SclPin::Port::Configuration::AltFunc>();
            SclPin::template AltFuncNumber<GetAltFunctionNumber<_Regs>>();
            SclPin::template SetDriverType<SclPin::Port::DriverType::OpenDrain>();
            SclPin::template SetPullMode<SclPin::PullMode::PullUp>();

            using SdaPin = typename _SdaPins::template Pin<sdaPinNumber>;
            if constexpr (!std::is_same_v<typename SdaPin::Port, typename SclPin::Port>)
            {
                SdaPin::Port::Enable();
            }
            SdaPin::template SetConfiguration<SdaPin::Port::Configuration::AltFunc>();
            SdaPin::template AltFuncNumber<GetAltFunctionNumber<_Regs>>();
            SdaPin::template SetDriverType<SdaPin::Port::DriverType::OpenDrain>();
            SdaPin::template SetPullMode<SdaPin::PullMode::PullUp>();
        }

        I2C_TEMPLATE_ARGS
        template<typename SclPin, typename SdaPin>
        void I2C_TEMPLATE_QUALIFIER::SelectPins()
        {
            const int sclPinIndex = _SclPins::template IndexOf<SclPin>;
            const int sdaPinIndex = _SdaPins::template IndexOf<SdaPin>;
            
            static_assert(sclPinIndex >= 0);
            static_assert(sdaPinIndex >= 0);

            SelectPins<sclPinIndex, sdaPinIndex>();
        }

        using I2C1SclPins = IO::PinList<IO::Pb6, IO::Pb8>;
        using I2C1SdaPins = IO::PinList<IO::Pb7, IO::Pb9>;

        using I2C2SclPins = IO::PinList<IO::Pb10, IO::Pb13>;
        using I2C2SdaPins = IO::PinList<IO::Pb11, IO::Pb14>;

        using I2C3SclPins = IO::PinList<IO::Pc0>;
        using I2C3SdaPins = IO::PinList<IO::Pc1>;

        IO_STRUCT_WRAPPER(I2C1, I2C1Regs, I2C_TypeDef);
#ifdef I2C2
        IO_STRUCT_WRAPPER(I2C2, I2C2Regs, I2C_TypeDef);
#endif
    #if defined (I2C3)
        IO_STRUCT_WRAPPER(I2C3, I2C3Regs, I2C_TypeDef);
    #endif
#ifdef I2C4
        IO_STRUCT_WRAPPER(I2C4, I2C4Regs, I2C_TypeDef);
        using I2C4SclPins = IO::PinList<IO::Pb6>;
        using I2C4SdaPins = IO::PinList<IO::Pb7>;
#endif
    }
        using I2c1 = Private::I2cBase<Private::I2C1Regs, I2C1_EV_IRQn, I2C1_ER_IRQn, Clock::I2c1Clock, Private::I2C1SclPins, Private::I2C1SdaPins, Dma1Stream6Channel3, Dma1Stream7Channel3>;
#ifdef I2C2
        using I2c2 = Private::I2cBase<Private::I2C2Regs, I2C2_EV_IRQn, I2C2_ER_IRQn, Clock::I2c2Clock, Private::I2C2SclPins, Private::I2C2SdaPins, Dma1Stream4Channel3, Dma1Stream4Channel3>;
#endif
    #if defined (I2C3)
        using I2c3 = Private::I2cBase<Private::I2C3Regs, I2C3_EV_IRQn, I2C3_ER_IRQn, Clock::I2c3Clock, Private::I2C3SclPins, Private::I2C3SdaPins, Dma1Stream2Channel3, Dma1Stream3Channel3>;
    #endif

#ifdef I2C4
    using I2c4 = Private::I2cBase<Private::I2C4Regs, I2C4_EV_IRQn, I2C4_ER_IRQn, Clock::I2c4Clock,
        Private::I2C4SclPins, Private::I2C4SdaPins, void, void>;
#endif
}

#endif //! ZHELE_PLATFORM_STM32_L4_I2C_H