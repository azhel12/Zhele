/**
 * @file
 * @brief Implements ADC
 * @date 2016
 * @author Konstantin Chizhov
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_IMPL_ADC_H
#define ZHELE_PLATFORM_STM32_COMMON_IMPL_ADC_H

namespace Zhele::Private
{
    template<typename Regs>
    bool SetAdcSequence(std::span<const uint8_t> channels)
    {
        const auto count = channels.size();
#if defined(ADC_CHSELR_CHSEL0)
        // CHSELR cannot represent duplicate channels or arbitrary permutations.
        const bool descending = count > 1 && channels[0] > channels[1];
        uint32_t mask = 1u << channels[0];
        for (unsigned i = 1; i < count; ++i)
        {
            if (descending ? channels[i] >= channels[i - 1] : channels[i] <= channels[i - 1])
            {
                return false;
            }
            mask |= 1u << channels[i];
        }
        Regs()->CFGR1 = (Regs()->CFGR1 & ~ADC_CFGR1_SCANDIR) | (descending ? ADC_CFGR1_SCANDIR : 0);
#if defined(ADC_ISR_CCRDY)
        Regs()->ISR = ADC_ISR_CCRDY;
#endif
        Regs()->CHSELR = mask;
#if defined(ADC_ISR_CCRDY)
        while (!(Regs()->ISR & ADC_ISR_CCRDY))
        {
        }
        Regs()->ISR = ADC_ISR_CCRDY;
#endif
#elif defined(ADC_SQR1_SQ1)
        std::array<uint32_t, 4> sqr = {static_cast<uint32_t>(count - 1), 0, 0, 0};
        for (unsigned rank = 1; rank <= count; ++rank)
        {
            sqr[rank / 5] |= static_cast<uint32_t>(channels[rank - 1]) << (6 * (rank % 5));
        }
        Regs()->SQR1 = sqr[0];
        Regs()->SQR2 = sqr[1];
        Regs()->SQR3 = sqr[2];
        Regs()->SQR4 = sqr[3];
#elif defined(ADC_SQR3_SQ1)
        // F1 and F4 number the sequence registers in reverse order.
        std::array<uint32_t, 3> sqr = {};
        for (unsigned i = 0; i < count; ++i)
        {
            sqr[i / 6] |= static_cast<uint32_t>(channels[i] & 0x1f) << (5 * (i % 6));
        }
        Regs()->SQR3 = sqr[0];
        Regs()->SQR2 = sqr[1];
        Regs()->SQR1 = sqr[2] | (static_cast<uint32_t>(count - 1) << ADC_SQR1_L_Pos);
#endif
        return true;
    }

    template<typename Regs>
    void SetAdcSampleTime(uint8_t channel, uint32_t value)
    {
#if defined(ADC_SMPR_SMPSEL0)
        const uint32_t select = ADC_SMPR_SMPSEL0 << channel;
        if (channel >= 12 && channel <= 14)
        {
            Regs()->SMPR = (Regs()->SMPR & ~ADC_SMPR_SMP2) | (value << ADC_SMPR_SMP2_Pos) | select;
        }
        else
        {
            Regs()->SMPR = (Regs()->SMPR & ~(ADC_SMPR_SMP1 | select)) | value;
        }
#elif defined(ADC_SMPR_SMP)
        (void)channel;
        Regs()->SMPR = (Regs()->SMPR & ~ADC_SMPR_SMP) | value;
#else
#if defined(ADC_SMPR1_SMP0)
        auto& reg = channel < 10 ? Regs()->SMPR1 : Regs()->SMPR2;
#else
        auto& reg = channel < 10 ? Regs()->SMPR2 : Regs()->SMPR1;
#endif
        const unsigned shift = (channel % 10) * 3;
        reg = (reg & ~(7u << shift)) | (value << shift);
#endif
    }
}

#if defined(ADC_CR2_RSTCAL)
#include <zhele/delay.h>

namespace Zhele::Private
{
    #define ADC_TEMPLATE_ARGS template <typename _Regs, typename _ClockCtrl, typename _InputPins, typename _DmaChannel, typename _Sources>
    #define ADC_TEMPLATE_QUALIFIER AdcBase<_Regs, _ClockCtrl, _InputPins, _DmaChannel, _Sources>
    
    ADC_TEMPLATE_ARGS
    template<ADC_TEMPLATE_QUALIFIER::ClockSource clockSource>
    void ADC_TEMPLATE_QUALIFIER::SelectClockSource()
    {
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::VerifyReady(unsigned readyMask)
    {
        uint32_t timeout = AdcTimeoutCycles * 4;
        while ((_Regs()->SR & readyMask) && --timeout)
        {}

        return timeout != 0;
    }

    ADC_TEMPLATE_ARGS
    unsigned ADC_TEMPLATE_QUALIFIER::ClockFreq()
    {
        return _ClockCtrl::ClockFreq();
    }

    ADC_TEMPLATE_ARGS
    unsigned ADC_TEMPLATE_QUALIFIER::AdcPeriodUs10(uint8_t channel)
    {
        unsigned adcTickUs4 = (4000000000u / ClockFreq());
        unsigned adcTickUs10 = adcTickUs4 * 2 + adcTickUs4 / 2;
        return (adcTickUs10 * ConvertionTimeCycles(channel) + adcTickUs10 / 2);
    }

    ADC_TEMPLATE_ARGS
    unsigned ADC_TEMPLATE_QUALIFIER::SampleTimeToReg(unsigned sampleTime)
    {
        if (sampleTime > 239)
        {
            return 7;
        }
        if (sampleTime > 71)
        {
            return 6;
        }
        if (sampleTime > 55)
        {
            return 5;
        }
        if (sampleTime > 41)
        {
            return 4;
        }
        if (sampleTime > 28)
        {
            return 3;
        }
        if (sampleTime > 13)
        {
            return 2;
        }
        if (sampleTime > 7)
        {
            return 1;
        }
        return 0;
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::SetReference(Reference)
    {
    }

    ADC_TEMPLATE_ARGS
    template<ADC_TEMPLATE_QUALIFIER::AdcDivider divider>
    void ADC_TEMPLATE_QUALIFIER::SetDivider()
    {
        _ClockCtrl::template SetPrescaler<divider>();
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::SetRegularCallback(AdcCallbackType callback)
    {
        _adcData.regularCallback = callback;
    }

    ADC_TEMPLATE_ARGS
    unsigned ADC_TEMPLATE_QUALIFIER::ConvertionTimeCycles(uint8_t channel)
    {
        unsigned sampleTimeBits;
        if (channel <= 9)
        {
            unsigned shift = channel * 3;
            sampleTimeBits = (_Regs()->SMPR2 >> shift) & 0x07;
        }
        else
        {
            channel -= 10;
            unsigned shift = channel * 3;
            sampleTimeBits = (_Regs()->SMPR1 >> shift) & 0x07;
        }

        static constexpr std::array<uint16_t, 8> sampleTimes = {1, 7, 13, 28, 41, 55, 71, 239};

        return ResolutionBits + sampleTimes[sampleTimeBits] + 1;
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::SetSampleTime(uint8_t channel, unsigned sampleTime)
    {
        if (channel > 18)
        {
            return;
        }

        SetAdcSampleTime<_Regs>(channel, SampleTimeToReg(sampleTime));
    }

    ADC_TEMPLATE_ARGS
    template<ADC_TEMPLATE_QUALIFIER::AdcDivider divider, ADC_TEMPLATE_QUALIFIER::ClockSource clockSource>
    void ADC_TEMPLATE_QUALIFIER::Init(ADC_TEMPLATE_QUALIFIER::Reference reference)
    {
        _ClockCtrl::Enable();
        SelectClockSource<clockSource>();
        SetDivider<divider>();
        _injected = {};
        _Regs()->CR1 = 0;
        _Regs()->SQR1 = 0;
        _Regs()->SQR2 = 0;
        _Regs()->SQR3 = 0;
        _Regs()->JSQR = 0;
        
        _Regs()->CR2 = ADC_CR2_ADON | ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG;
        _Regs()->CR2 |= ADC_CR2_RSTCAL;
        while (_Regs()->CR2 & ADC_CR2_RSTCAL)
        {
        }

        Zhele::delay_ms<100>(); // need delay at least one ADC cycle

        _Regs()->CR2 |= ADC_CR2_CAL;
        while (_Regs()->CR2 & ADC_CR2_CAL)
        {
        }

        _adcData.vRef = 0;
        NVIC_EnableIRQ(Irq);
    }

    ADC_TEMPLATE_ARGS
    uint8_t ADC_TEMPLATE_QUALIFIER::SetResolution(uint8_t bits)
    {
        (void)bits;
        return ResolutionBits;
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::Disable()
    {
        StopInjected();
        if constexpr (!std::is_void_v<_DmaChannel>)
        {
            if (_Regs()->CR2 & ADC_CR2_DMA)
            {
                StopRegular();
            }
        }
        _Regs()->CR1 = 0;
        _Regs()->CR2 = 0;
        _ClockCtrl::Disable();
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::DmaHandler(void *data, size_t size, bool success)
    {
        if (!success || (_Regs()->CR2 & ADC_CR2_EXTSEL) == ADC_CR2_EXTSEL)
        {
            _Regs()->CR2 &= ~(ADC_CR2_DMA | ADC_CR2_CONT | ADC_CR2_EXTTRIG);
            _DmaChannel::Disable();
        }
        _Regs()->SR &= ~(ADC_SR_EOC | ADC_SR_STRT);

        if (success)
        {
            if (_adcData.regularCallback)
            {
                _adcData.regularCallback({static_cast<uint16_t*>(data), size});
            }
        }
        else
        {
            _error = AdcError::TransferError;
        }
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::IrqHandler()
    {
        if (_injected.callback && InjectedReady())
        {
            FinishInjected(_injected.data);
        }
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::StartRegular(std::initializer_list<uint8_t> channels, std::span<uint16_t> dataBuffer, Discontinuous discontinuous)
    {
        return StartRegular(std::span<const uint8_t>(channels), dataBuffer, discontinuous);
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::StartRegular(std::span<const uint8_t> channels, std::span<uint16_t> dataBuffer, Discontinuous discontinuous)
    {
        const uint32_t trigger = Triggers::regular;
        if (channels.empty() || channels.size() > MaxRegular || discontinuous > Discontinuous::Eight
            || (!trigger && discontinuous != Discontinuous::Disabled)
            || dataBuffer.empty() || dataBuffer.size() > UINT16_MAX || dataBuffer.size() % channels.size() != 0)
        {
            _error = AdcError::ArgumentError;
            return false;
        }

        if ((_Regs()->CR2 & ADC_CR2_DMA) || !VerifyReady(ADC_SR_STRT))
        {
            _error = AdcError::NotReady;
            return false;
        }

        _Regs()->SR &= ~(ADC_SR_STRT | ADC_SR_EOC);
        for (unsigned i = 0; i < channels.size(); ++i)
        {
            if (channels[i] >= ChannelCount)
            {
                _error = AdcError::ArgumentError;
                return false;
            }
            Pins::SetConfiguration(Pins::Configuration::Analog, 1u << channels[i]);
        }
        SetAdcSequence<_Regs>(channels);

        _DmaChannel::SetTransferCallback(DmaHandler);
        auto mode = DmaBase::Periph2Mem | DmaBase::MemIncrement | DmaBase::PriorityHigh
            | DmaBase::PSize16Bits | DmaBase::MSize16Bits;
        if (trigger)
        {
            mode = mode | DmaBase::Circular;
        }
        _DmaChannel::Transfer(mode, dataBuffer.data(), &_Regs()->DR, dataBuffer.size());

        _error = AdcError::NoError;

        uint32_t controlReg = _Regs()->CR1;
        controlReg &= ~(ADC_CR1_DISCEN | ADC_CR1_DISCNUM | ADC_CR1_SCAN);
        if (discontinuous != Discontinuous::Disabled)
        {
            controlReg |= ADC_CR1_DISCEN;
            controlReg |= (static_cast<unsigned>(discontinuous) - 1) << ADC_CR1_DISCNUM_Pos;
        }
        if (channels.size() > 1 || _injected.data.size() > 1)
        {
            controlReg |= ADC_CR1_SCAN;
        }

        _Regs()->CR1 = controlReg;

        controlReg = _Regs()->CR2 & ~(ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG | ADC_CR2_CONT);
        controlReg |= ADC_CR2_DMA | (trigger ? trigger : (ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG));
        if (!trigger && dataBuffer.size() > channels.size())
        {
            controlReg |= ADC_CR2_CONT;
        }
        _Regs()->CR2 = controlReg;
        if (!trigger)
        {
            _Regs()->CR2 |= ADC_CR2_SWSTART;
        }

        return true;
    }

    ADC_TEMPLATE_ARGS
    template <typename... _Pins>
    bool ADC_TEMPLATE_QUALIFIER::StartRegular(std::span<uint16_t> dataBuffer)
    {
        return StartRegular({static_cast<uint8_t>(ChannelNum<_Pins>())...}, dataBuffer);
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::RegularReady()
    {
        return (_Regs()->CR2 & ADC_CR2_DMA) == 0 && _DmaChannel::Ready();
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::StopRegular()
    {
        _Regs()->CR2 &= ~(ADC_CR2_EXTTRIG | ADC_CR2_CONT | ADC_CR2_DMA);
        _DmaChannel::Disable();
        _DmaChannel::ClearFlags();
        _Regs()->SR &= ~(ADC_SR_STRT | ADC_SR_EOC);
        _Regs()->SQR1 = 0;
        _Regs()->SQR2 = 0;
        _Regs()->SQR3 = 0;
    }

    ADC_TEMPLATE_ARGS
    template <typename _Pin>
    constexpr unsigned ADC_TEMPLATE_QUALIFIER::ChannelNum()
    {
        static_assert(Pins::template IndexOf<_Pin> >= 0);
        return Pins::template IndexOf<_Pin>;
    }

    ADC_TEMPLATE_ARGS
    ADC_TEMPLATE_QUALIFIER::AdcError ADC_TEMPLATE_QUALIFIER::GetError()
    {
        return _error;
    }

    ADC_TEMPLATE_ARGS
    int16_t ADC_TEMPLATE_QUALIFIER::ReadTemperature()
    {
        SetSampleTime(TempSensorChannel, 250);
        uint16_t rawValue = ReadInjected(TempSensorChannel);
        int16_t v25 = 14100;	// x10000
        int16_t Avg_Slope = 43; // x10000
        int16_t value = (v25 - ToVolts(rawValue)) / Avg_Slope + 25;
        return value;
    }

    ADC_TEMPLATE_ARGS
    AdcData ADC_TEMPLATE_QUALIFIER::_adcData;

    ADC_TEMPLATE_ARGS
    unsigned ADC_TEMPLATE_QUALIFIER::ToVolts(uint16_t value)
    {
        if(_adcData.vRef == 0)
        {
            for(int i = 0; i < 4; i++)
            {
                _adcData.vRef += ReadInjected(ReferenceChannel);
            }
            _adcData.vRef /= 4;
        }
        return VRefNominal * value / _adcData.vRef;
    }
}

#else
namespace Zhele::Private
{
    #define ADC_TEMPLATE_ARGS template<typename _Regs, typename _CommonRegs, typename _ClockCtrl, typename _Pins, typename _DmaChannel>
    #define ADC_TEMPLATE_QUALIFIER Adc<_Regs, _CommonRegs, _ClockCtrl, _Pins, _DmaChannel>

    ADC_TEMPLATE_ARGS
    template<ADC_TEMPLATE_QUALIFIER::AdcDivider divider>
    void ADC_TEMPLATE_QUALIFIER::Init()
    {
        _ClockCtrl::Enable();
        if (Enabled())
        {
            return;
        }

#if defined(ADC_TYPE_2)
        // ADCPRE is common to all converters. Leave it unchanged while a peer runs.
        if ((ADC1->CR2 & ADC_CR2_ADON) == 0
#if defined(ADC2)
            && (ADC2->CR2 & ADC_CR2_ADON) == 0
#endif
#if defined(ADC3)
            && (ADC3->CR2 & ADC_CR2_ADON) == 0
#endif
        )
        {
            _CommonRegs()->CCR = (_CommonRegs()->CCR & ~ADC_CCR_ADCPRE)
                | (static_cast<uint32_t>(divider) << ADC_CCR_ADCPRE_Pos);
        }
        PowerOn();
#elif defined(ADC_TYPE_1)
#if defined(ADC_CFGR2_CKMODE)
        _Regs()->CFGR2 = (_Regs()->CFGR2 & ~ADC_CFGR2_CKMODE)
            | (static_cast<uint32_t>(divider) << ADC_CFGR2_CKMODE_Pos);
#if defined(ADC_CFGR1_CHSELRMOD)
        _Regs()->CR |= ADC_CR_ADVREGEN;
        WaitUs<20>();
        _Regs()->CFGR1 &= ~ADC_CFGR1_CHSELRMOD;
#endif
#else
        if ((_CommonRegs()->CCR & ADC_CCR_CKMODE) == 0)
        {
            _CommonRegs()->CCR |= static_cast<uint32_t>(divider) << ADC_CCR_CKMODE_Pos;
        }

        _Regs()->CR &= ~ADC_CR_DEEPPWD;
        _Regs()->CR |= ADC_CR_ADVREGEN;
        WaitUs<20>();
        _Regs()->CFGR = (_Regs()->CFGR & ~(ADC_CFGR_JDISCEN | ADC_CFGR_JAUTO)) | ADC_CFGR_JQDIS;
#endif
        Calibrate();
#if defined(ADC_ISR_CCRDY)
        WaitUs<2>(); // Allow at least two ADC clocks before ADEN.
#endif

        _Regs()->ISR = ADC_ISR_ADRDY;
        _Regs()->CR |= ADC_CR_ADEN;
        // Hardware can clear ADEN during the first four ADC cycles after calibration.
        while ((_Regs()->ISR & ADC_ISR_ADRDY) == 0)
        {
            if ((_Regs()->CR & ADC_CR_ADEN) == 0)
            {
                _Regs()->CR |= ADC_CR_ADEN;
            }
        }
#endif
    }

#if defined(ADC_CR_ADCAL)
    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::Calibrate()
    {
        Disable();

#if defined(ADC_CR_ADCALDIF)
        _Regs()->CR &= ~ADC_CR_ADCALDIF;
#endif
        _Regs()->CR |= ADC_CR_ADCAL;
        while ((_Regs()->CR & ADC_CR_ADCAL) != 0)
        {
        }
    }
#endif

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::Disable()
    {
        if (Enabled())
        {
#if defined(ADC_JSQR_JL)
            StopInjected();
#endif
            StopRegular();
#if defined(ADC_TYPE_2)
            _Regs()->CR2 &= ~ADC_CR2_ADON;
#elif defined(ADC_TYPE_1)
            _Regs()->CR |= ADC_CR_ADDIS;
            while (Enabled())
            {
            }
#endif
        }
    }

    ADC_TEMPLATE_ARGS
    ADC_TEMPLATE_QUALIFIER::DataT ADC_TEMPLATE_QUALIFIER::SingleConversion(uint8_t channel)
    {
        if (channel >= ChannelCount || !Enabled())
        {
            _error = AdcError::NotReady;
            return 0;
        }
        StopRegular();
        _error = AdcError::NoError;

        SetAdcSequence<_Regs>({&channel, 1});
        StartConversion(false);
#if defined(ADC_TYPE_2)
        while ((_Regs()->SR & ADC_SR_EOC) == 0)
#elif defined(ADC_TYPE_1)
        while ((_Regs()->ISR & ADC_ISR_EOC) == 0)
#endif
        {
        }
        return static_cast<DataT>(_Regs()->DR);
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::StartRegular(std::span<const uint8_t> channels, std::span<DataT> dataBuffer)
    {
        static_assert(!std::is_same_v<_DmaChannel, void>, "StartRegular needs a DMA channel");

        _error = AdcError::ArgumentError;
        if (channels.empty() || channels.size() > MaxRegular
            || dataBuffer.empty() || dataBuffer.size() > UINT16_MAX || dataBuffer.size() % channels.size() != 0)
        {
            return false;
        }

        for (std::size_t i = 0; i < channels.size(); ++i)
        {
            if (channels[i] >= ChannelCount)
            {
                return false;
            }
        }

        _error = AdcError::NotReady;
        if (!RegularReady())
        {
            return false;
        }
        _DmaChannel::Module::Enable();
        if (_DmaChannel::Enabled())
        {
            return false;
        }

        if (!SetAdcSequence<_Regs>(channels))
        {
            _error = AdcError::ArgumentError;
            return false;
        }
        _error = AdcError::NoError;
        _DmaChannel::ClearFlags();
        _DmaChannel::SetTransferCallback(&DmaHandler);
        _DmaChannel::Transfer(
            _DmaChannel::Periph2Mem | _DmaChannel::MemIncrement | _DmaChannel::Circular
                | _DmaChannel::PSize16Bits | _DmaChannel::MSize16Bits,
            dataBuffer.data(), &_Regs()->DR, dataBuffer.size());

        StartConversion(true);
        return true;
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::StartRegular(std::initializer_list<uint8_t> channels, std::span<DataT> dataBuffer)
    {
        return StartRegular(std::span<const uint8_t>(channels), dataBuffer);
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::StopRegular()
    {
#if defined(ADC_TYPE_2)
        if ((_Regs()->CR2 & ADC_CR2_DMA) == 0)
        {
            return;
        }
        // Disable the trigger first. Power cycling F4 would also cancel an armed injected group.
        const bool powerCycle = _injected.data.empty();
        _Regs()->CR2 &= ~(ADC_CR2_EXTEN | ADC_CR2_EXTSEL | ADC_CR2_DMA | ADC_CR2_DDS
            | ADC_CR2_CONT | (powerCycle ? ADC_CR2_ADON : 0u));
#elif defined(ADC_TYPE_1)
        if ((_Regs()->CR & ADC_CR_ADSTART) != 0)
        {
            _Regs()->CR |= ADC_CR_ADSTP;
            while ((_Regs()->CR & ADC_CR_ADSTP) != 0)
            {
            }
        }
        auto& config = ConfigRegister();
        if ((config & DmaEnable) == 0)
        {
            return;
        }
        config &= ~(DmaMode | Continuous | TriggerMask);
#endif
        if constexpr (!std::is_same_v<_DmaChannel, void>)
        {
            _DmaChannel::Disable();
            _DmaChannel::ClearFlags();
            _DmaChannel::SetTransferCallback(nullptr);
        }
#if defined(ADC_TYPE_2)
        if (powerCycle)
        {
            PowerOn();
        }
#endif
    }

    ADC_TEMPLATE_ARGS
    uint16_t ADC_TEMPLATE_QUALIFIER::MeasureVdda()
    {
        auto cal = *reinterpret_cast<const volatile uint16_t*>(VRefIntCalAddress);

        StopRegular();
        EnableReferenceChannel();
        WaitUs<12>(); // tSTART_VREFINT
        uint32_t raw = ReadInternal(ReferenceChannel);

        if (raw != 0 && cal != 0 && cal != UINT16_MAX)
        {
            _vdda = static_cast<uint16_t>(CalibrationVdda * cal / raw);
        }

        return _vdda;
    }

    ADC_TEMPLATE_ARGS
    int16_t ADC_TEMPLATE_QUALIFIER::ReadTemperature()
    {
        auto cal1 = *reinterpret_cast<const volatile uint16_t*>(TempSensorCal1Address);
        if (!cal1 || cal1 == UINT16_MAX)
        {
            return 0;
        }

        StopRegular();
        EnableTempSensorChannel();
        WaitUs<120>(); // tSTART_TS
        int32_t raw = ReadInternal(TempSensorChannel);
        raw = raw * _vdda / static_cast<int32_t>(CalibrationVdda);

        if constexpr (TempSensorCal2Address == 0)
        {
            // STM32F030/F070 have only TS_CAL1 and a typical slope of -4.3 mV/°C.
            return TempSensorCal1Temp * 10 + (cal1 - raw) * 3300 * 100 / (4095 * 43);
        }

        auto cal2 = *reinterpret_cast<const volatile uint16_t*>(TempSensorCal2Address);
        if (cal2 == cal1 || cal2 == UINT16_MAX || !cal2)
        {
            return 0;
        }

        return static_cast<int16_t>(
            (raw - static_cast<int32_t>(cal1)) * (TempSensorCal2Temp - TempSensorCal1Temp) * 10
                / (static_cast<int32_t>(cal2) - static_cast<int32_t>(cal1))
            + TempSensorCal1Temp * 10);
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::DmaHandler(void* data, unsigned size, bool success)
    {
        if (!success)
        {
            StopRegular();
            _error = AdcError::TransferError;
        }

        if (_callback)
        {
            _callback({static_cast<DataT*>(data), size});
        }
    }

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::IrqHandler()
    {
#if defined(ADC_JSQR_JL)
        if (_injected.callback && InjectedReady())
        {
            FinishInjected(_injected.data);
        }
#endif
        if (Overrun())
        {
            _error = AdcError::Overflow;
#if defined(ADC_TYPE_2)
            _Regs()->SR = ~ADC_SR_OVR;
#elif defined(ADC_TYPE_1)
            _Regs()->ISR = ADC_ISR_OVR;
#endif
        }
    }

    ADC_TEMPLATE_ARGS
    template<unsigned us>
    void ADC_TEMPLATE_QUALIFIER::WaitUs()
    {
        const uint32_t frequency = Zhele::Clock::AhbClock::ClockFreq();
        const uint32_t cycles = ((frequency + 999999u) / 1000000u) * us;
        for (uint32_t i = 0; i < cycles; ++i)
        {
            __NOP();
        }
    }

    ADC_TEMPLATE_ARGS
    uint32_t ADC_TEMPLATE_QUALIFIER::ReadInternal(uint8_t channel)
    {
#if defined(ADC_SMPR_SMP)
        auto previous = _Regs()->SMPR;
#endif
        SetSampleTime(channel, static_cast<SampleTime>(7));
        uint32_t raw = SingleConversion(channel);
#if defined(ADC_SMPR_SMP)
        _Regs()->SMPR = previous;
#endif
        return raw << ResolutionShift();
    }
}
#endif

#if defined(ADC_JSQR_JL)
namespace Zhele::Private
{
    constexpr uint32_t InjectedSequence(std::span<const uint8_t> channels)
    {
        const auto count = channels.size();
        constexpr unsigned stride = ADC_JSQR_JSQ2_Pos - ADC_JSQR_JSQ1_Pos;
#if defined(ADC_TYPE_2)
        // F1/F4 right-align the sequence. A single conversion uses JSQ4.
        unsigned shift = ADC_JSQR_JSQ4_Pos - (count - 1) * stride;
#elif defined(ADC_TYPE_1)
        unsigned shift = ADC_JSQR_JSQ1_Pos;
#endif
        uint32_t sequence = static_cast<uint32_t>(count - 1) << ADC_JSQR_JL_Pos;
        for (unsigned i = 0; i < count; ++i, shift += stride)
        {
            sequence |= static_cast<uint32_t>(channels[i]) << shift;
        }
        return sequence;
    }

    template<typename Regs>
    bool MatchesInjectedSequence(std::span<const uint8_t> channels)
    {
        uint32_t sequence = Regs()->JSQR;
#if defined(ADC_JSQR_JEXTSEL)
        sequence &= ~(ADC_JSQR_JEXTSEL | ADC_JSQR_JEXTEN);
#endif
        return sequence == InjectedSequence(channels);
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::StartInjected(std::span<const uint8_t> channels, std::span<uint16_t> data, AdcCallbackType callback)
    {
        const auto count = channels.size();
        if (!count || count > MaxInjected || data.size() != count)
        {
            _error = AdcError::ArgumentError;
            return false;
        }
        for (unsigned i = 0; i < count; ++i)
        {
            if (channels[i] >= ChannelCount)
            {
                _error = AdcError::ArgumentError;
                return false;
            }
        }

#if defined(ADC_TYPE_2)
        const bool ready = (_Regs()->CR2 & (ADC_CR2_ADON | ADC_CR2_JSWSTART)) == ADC_CR2_ADON
            && (_Regs()->SR & ADC_SR_JSTRT) == 0;
#elif defined(ADC_TYPE_1)
        const bool ready = (_Regs()->CR & (ADC_CR_ADEN | ADC_CR_JADSTART)) == ADC_CR_ADEN;
#endif
        if (!ready || !_injected.data.empty())
        {
            _error = AdcError::NotReady;
            return false;
        }

#if defined(ADC_CR2_RSTCAL)
        for (unsigned i = 0; i < count; ++i)
        {
            if (channels[i] == TempSensorChannel || channels[i] == ReferenceChannel)
            {
                _Regs()->CR2 |= ADC_CR2_TSVREFE;
            }
            else
            {
                Pins::SetConfiguration(Pins::Configuration::Analog, 1u << channels[i]);
            }
        }
#endif
        const uint32_t trigger = Triggers::injected;
        _error = AdcError::NoError;
#if defined(ADC_TYPE_2)
        _Regs()->SR = ~(ADC_SR_JEOC | ADC_SR_JSTRT);
        _Regs()->CR1 &= ~(ADC_CR1_JEOCIE | ADC_CR1_JDISCEN | ADC_CR1_JAUTO);
        if (count > 1)
        {
            _Regs()->CR1 |= ADC_CR1_SCAN;
        }
        _Regs()->JSQR = InjectedSequence(channels);
#elif defined(ADC_TYPE_1)
        _Regs()->ISR = ADC_ISR_JEOC | ADC_ISR_JEOS;
        _Regs()->IER &= ~ADC_IER_JEOSIE;
        _Regs()->JSQR = InjectedSequence(channels) | trigger;
#endif
        _injected = {data, callback, trigger != 0};
        if (callback)
        {
#if defined(ADC_TYPE_2)
            _Regs()->CR1 |= ADC_CR1_JEOCIE;
#elif defined(ADC_TYPE_1)
            _Regs()->IER |= ADC_IER_JEOSIE;
#endif
            NVIC_EnableIRQ(Irq);
        }
#if defined(ADC_TYPE_2)
#if defined(ADC_CR2_JEXTTRIG)
        _Regs()->CR2 = (_Regs()->CR2 & ~(ADC_CR2_JEXTTRIG | ADC_CR2_JEXTSEL))
            | (trigger ? trigger : (ADC_CR2_JEXTTRIG | ADC_CR2_JEXTSEL));
#else
        _Regs()->CR2 = (_Regs()->CR2 & ~(ADC_CR2_JEXTEN | ADC_CR2_JEXTSEL)) | trigger;
#endif
        if (!trigger)
        {
            _Regs()->CR2 |= ADC_CR2_JSWSTART;
        }
#elif defined(ADC_TYPE_1)
        // JADSTART arms external detection when JEXTEN is nonzero.
        _Regs()->CR |= ADC_CR_JADSTART;
#endif
        return true;
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::StartInjected(uint8_t channel)
    {
        static uint16_t sample;
        return StartInjected({&channel, 1}, {&sample, 1});
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::InjectedReady()
    {
#if defined(ADC_TYPE_2)
        return (_Regs()->SR & ADC_SR_JEOC) != 0;
#elif defined(ADC_TYPE_1)
        // JEOC is raised for each rank. Only JEOS guarantees all JDRs are valid.
        return (_Regs()->ISR & ADC_ISR_JEOS) != 0;
#endif
    }

    inline constexpr unsigned InjectedTimeout = 100000;

    ADC_TEMPLATE_ARGS
    void ADC_TEMPLATE_QUALIFIER::StopInjected()
    {
#if defined(ADC_TYPE_2)
        _Regs()->CR1 &= ~ADC_CR1_JEOCIE;
#if defined(ADC_CR2_JEXTTRIG)
        _Regs()->CR2 &= ~ADC_CR2_JEXTTRIG;
#else
        _Regs()->CR2 &= ~ADC_CR2_JEXTEN;
#endif
        // F1/F4 cannot abort an injected conversion. Wait only if it has started.
        if (!_injected.data.empty() && (!_injected.external || (_Regs()->SR & ADC_SR_JSTRT)))
        {
            unsigned timeout = InjectedTimeout;
            while (!InjectedReady() && --timeout)
            {
            }
            if (!timeout)
            {
                _error = AdcError::HardwareError;
            }
        }
        _Regs()->SR = ~(ADC_SR_JEOC | ADC_SR_JSTRT);
#elif defined(ADC_TYPE_1)
        _Regs()->IER &= ~ADC_IER_JEOSIE;
        if (_Regs()->CR & ADC_CR_JADSTART)
        {
            _Regs()->CR |= ADC_CR_JADSTP;
            while (_Regs()->CR & ADC_CR_JADSTP)
            {
            }
        }
        _Regs()->ISR = ADC_ISR_JEOC | ADC_ISR_JEOS;
#endif
        _injected = {};
    }

    ADC_TEMPLATE_ARGS
    uint16_t ADC_TEMPLATE_QUALIFIER::FinishInjected(std::span<uint16_t> data)
    {
        const auto pending = _injected;
        const uint16_t first = _Regs()->JDR1;
        data[0] = first;
        if (data.size() > 1)
        {
            data[1] = _Regs()->JDR2;
        }
        if (data.size() > 2)
        {
            data[2] = _Regs()->JDR3;
        }
        if (data.size() > 3)
        {
            data[3] = _Regs()->JDR4;
        }

#if defined(ADC_TYPE_2)
        if (!pending.external)
        {
            _Regs()->CR1 &= ~ADC_CR1_JEOCIE;
        }
        _Regs()->SR = ~(ADC_SR_JEOC | ADC_SR_JSTRT);
#elif defined(ADC_TYPE_1)
        if (!pending.external)
        {
            _Regs()->IER &= ~ADC_IER_JEOSIE;
        }
        _Regs()->ISR = ADC_ISR_JEOC | ADC_ISR_JEOS;
#endif
        if (!pending.external)
        {
            _injected = {};
        }
        _error = AdcError::NoError;
        if (pending.callback)
        {
            pending.callback(data);
        }
        return first;
    }

    ADC_TEMPLATE_ARGS
    uint16_t ADC_TEMPLATE_QUALIFIER::ReadInjected()
    {
        return ReadInjectedInto(_injected.data);
    }

    ADC_TEMPLATE_ARGS
    uint16_t ADC_TEMPLATE_QUALIFIER::ReadInjectedInto(std::span<uint16_t> data)
    {
        if (_injected.data.empty() || _injected.callback || (_injected.external && !InjectedReady()))
        {
            _error = AdcError::NotReady;
            return UINT16_MAX;
        }
        unsigned timeout = InjectedTimeout;
        while (!InjectedReady() && --timeout)
        {
        }
        if (!timeout)
        {
            StopInjected();
            _error = AdcError::HardwareError;
            return UINT16_MAX;
        }
        return FinishInjected(data);
    }

    ADC_TEMPLATE_ARGS
    uint16_t ADC_TEMPLATE_QUALIFIER::ReadInjected(uint8_t channel)
    {
        if (_injected.data.size() == 1 && MatchesInjectedSequence<_Regs>({&channel, 1}))
        {
            return ReadInjected();
        }
        return StartInjected(channel) ? ReadInjected() : UINT16_MAX;
    }

    ADC_TEMPLATE_ARGS
    template<typename Pin>
    uint16_t ADC_TEMPLATE_QUALIFIER::ReadInjected()
    {
#if defined(ADC_CR2_RSTCAL)
        return ReadInjected(ChannelNum<Pin>());
#else
        SelectChannelPin<Pin>();
        return ReadInjected(Channel<Pin>);
#endif
    }

    ADC_TEMPLATE_ARGS
    bool ADC_TEMPLATE_QUALIFIER::ReadInjected(std::span<const uint8_t> channels, std::span<uint16_t> data)
    {
        const auto count = channels.size();
        if (!count || count > MaxInjected || data.size() != count)
        {
            _error = AdcError::ArgumentError;
            return false;
        }
        if (!_injected.data.empty())
        {
            if (_injected.callback || _injected.data.size() != count || !MatchesInjectedSequence<_Regs>(channels))
            {
                _error = AdcError::NotReady;
                return false;
            }
        }
        else if (Triggers::injected)
        {
            // An external conversion needs persistent storage supplied by StartInjected().
            _error = AdcError::NotReady;
            return false;
        }
        else if (!StartInjected(channels, data))
        {
            return false;
        }
        return ReadInjectedInto(data) != UINT16_MAX;
    }
}
#endif

#undef ADC_TEMPLATE_ARGS
#undef ADC_TEMPLATE_QUALIFIER
#endif //! ZHELE_PLATFORM_STM32_COMMON_IMPL_ADC_H