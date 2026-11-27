/**
 * @file
 * @brief Implements TSC (touch sensing controller)
 * @date 2026
 * @author Alexey Zhelonkin
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_IMPL_TSC_H
#define ZHELE_PLATFORM_STM32_COMMON_IMPL_TSC_H

namespace Zhele::Private
{
    #define TSC_TEMPLATE_ARGS template <typename _Regs, typename _ClockCtrl, typename _Pins, uint8_t _AltFunc, unsigned _Groups, IRQn_Type _IRQNumber>
    #define TSC_TEMPLATE_QUALIFIER TscBase<_Regs, _ClockCtrl, _Pins, _AltFunc, _Groups, _IRQNumber>

    TSC_TEMPLATE_ARGS
    constexpr uint8_t TSC_TEMPLATE_QUALIFIER::GroupsMask(uint32_t ioMask)
    {
        uint8_t groups = 0;
        for (unsigned group = 0; group < _Groups; ++group) {
            if (ioMask & (0x0fu << (group * IosPerGroup))) {
                groups |= 1u << group;
            }
        }
        return groups;
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::Init(Prescaler prescaler, PulseLength pulseHigh, PulseLength pulseLow, MaxCount maxCount)
    {
        _ClockCtrl::Enable();
        _Regs()->CR = (_Regs()->CR & ~(TSC_CR_CTPH_Msk | TSC_CR_CTPL_Msk | TSC_CR_PGPSC_Msk | TSC_CR_MCV_Msk))
            | (static_cast<uint32_t>(pulseHigh) << TSC_CR_CTPH_Pos)
            | (static_cast<uint32_t>(pulseLow) << TSC_CR_CTPL_Pos)
            | (static_cast<uint32_t>(prescaler) << TSC_CR_PGPSC_Pos)
            | (static_cast<uint32_t>(maxCount) << TSC_CR_MCV_Pos)
            | TSC_CR_TSCE;
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::Enable()
    {
        _ClockCtrl::Enable();
        _Regs()->CR |= TSC_CR_TSCE;
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::Disable()
    {
        _Regs()->CR &= ~TSC_CR_TSCE;
        _ClockCtrl::Disable();
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::EnableSpreadSpectrum(uint8_t deviation, SpreadSpectrumPrescaler prescaler)
    {
        _Regs()->CR = (_Regs()->CR & ~(TSC_CR_SSD_Msk | TSC_CR_SSPSC_Msk))
            | ((static_cast<uint32_t>(deviation) << TSC_CR_SSD_Pos) & TSC_CR_SSD_Msk)
            | (static_cast<uint32_t>(prescaler) << TSC_CR_SSPSC_Pos)
            | TSC_CR_SSE;
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::DisableSpreadSpectrum()
    {
        _Regs()->CR &= ~TSC_CR_SSE;
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::SetIoDefaultMode(IoDefaultMode mode)
    {
        _Regs()->CR = (_Regs()->CR & ~TSC_CR_IODEF) | (static_cast<uint32_t>(mode) << TSC_CR_IODEF_Pos);
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::SetAcquisitionMode(AcquisitionMode mode)
    {
        _Regs()->CR = (_Regs()->CR & ~(TSC_CR_AM | TSC_CR_SYNCPOL))
            | ((static_cast<uint32_t>(mode) & 0x01) << TSC_CR_AM_Pos)
            | ((static_cast<uint32_t>(mode) >> 1) << TSC_CR_SYNCPOL_Pos);
    }

    TSC_TEMPLATE_ARGS
    template <typename... _CapacitorPins>
    void TSC_TEMPLATE_QUALIFIER::SelectSamplingCapacitors()
    {
        constexpr uint32_t mask = (IoMask<_CapacitorPins>() | ...);
        static_assert(std::popcount(mask) == std::popcount(GroupsMask(mask)), "Only one sampling capacitor per group is allowed");

        using Selected = IO::PinList<_CapacitorPins...>;
        Selected::Enable();
        Selected::template SetConfiguration<Selected::Configuration::AltFunc>();
        Selected::template SetDriverType<Selected::DriverType::OpenDrain>();
        Selected::template AltFuncNumber<_AltFunc>();

        _Regs()->IOHCR &= ~mask;
        _Regs()->IOSCR |= mask;
    }

    TSC_TEMPLATE_ARGS
    template <typename... _ChannelPins>
    void TSC_TEMPLATE_QUALIFIER::ConfigureChannels()
    {
        constexpr uint32_t mask = (IoMask<_ChannelPins>() | ...);

        using Selected = IO::PinList<_ChannelPins...>;
        Selected::Enable();
        Selected::template SetConfiguration<Selected::Configuration::AltFunc>();
        Selected::template SetDriverType<Selected::DriverType::PushPull>();
        Selected::template AltFuncNumber<_AltFunc>();

        _Regs()->IOHCR &= ~mask;
    }

    TSC_TEMPLATE_ARGS
    template <typename... _ChannelPins>
    void TSC_TEMPLATE_QUALIFIER::SelectChannels()
    {
        constexpr uint32_t mask = (IoMask<_ChannelPins>() | ...);
        static_assert(std::popcount(mask) == std::popcount(GroupsMask(mask)), "Only one channel per group can be acquired at a time");

        _Regs()->IOCCR = mask;
        _Regs()->IOGCSR = GroupsMask(mask);
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::StartAcquisition()
    {
        ClearFlags();
        _Regs()->CR |= TSC_CR_START;
    }

    TSC_TEMPLATE_ARGS
    bool TSC_TEMPLATE_QUALIFIER::IsAcquisitionComplete()
    {
        return (_Regs()->ISR & TSC_ISR_EOAF) != 0;
    }

    TSC_TEMPLATE_ARGS
    bool TSC_TEMPLATE_QUALIFIER::IsMaxCountError()
    {
        return (_Regs()->ISR & TSC_ISR_MCEF) != 0;
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::ClearFlags()
    {
        _Regs()->ICR = TSC_ICR_EOAIC | TSC_ICR_MCEIC;
    }

    TSC_TEMPLATE_ARGS
    template <typename... _ChannelPins>
    bool TSC_TEMPLATE_QUALIFIER::Acquire()
    {
        SelectChannels<_ChannelPins...>();
        StartAcquisition();
        while (!IsAcquisitionComplete()) {}
        return !IsMaxCountError();
    }

    TSC_TEMPLATE_ARGS
    template <typename _Pin>
    bool TSC_TEMPLATE_QUALIFIER::IsComplete()
    {
        constexpr unsigned group = _Pins::template IndexOf<_Pin> / IosPerGroup;
        return (_Regs()->IOGCSR & (TSC_IOGCSR_G1S << group)) != 0;
    }

    TSC_TEMPLATE_ARGS
    template <typename _Pin>
    uint16_t TSC_TEMPLATE_QUALIFIER::GetValue()
    {
        static_assert(IoMask<_Pin>() != 0);
        constexpr unsigned group = _Pins::template IndexOf<_Pin> / IosPerGroup;
        return static_cast<uint16_t>(_Regs()->IOGXCR[group]);
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::EnableInterrupt(Interrupt interrupt)
    {
        _Regs()->IER |= static_cast<uint32_t>(interrupt);
        NVIC_EnableIRQ(_IRQNumber);
    }

    TSC_TEMPLATE_ARGS
    void TSC_TEMPLATE_QUALIFIER::DisableInterrupt(Interrupt interrupt)
    {
        _Regs()->IER &= ~static_cast<uint32_t>(interrupt);
    }
}

#endif //! ZHELE_PLATFORM_STM32_COMMON_IMPL_TSC_H
