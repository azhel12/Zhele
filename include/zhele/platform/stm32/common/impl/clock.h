/**
 * @file
 * Clock methods implementation
 * 
 * @author Konstantin Chizhov
 * @date 2018
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_IMPL_CLOCK_H
#define ZHELE_PLATFORM_STM32_COMMON_IMPL_CLOCK_H

#if !defined  (HSE_VALUE) 
    #warning HSE_VALUE not defined. Will be used HSE_VALUE equals 8 MHZ.
    #define HSE_VALUE    ((uint32_t)8000000)
#endif //! HSE_VALUE

#if !defined  (HSI_VALUE)
    #warning HSI_VALUE not defined. Will be used HSI_VALUE equals 8 MHZ.
    #define HSI_VALUE    ((uint32_t)8000000)
#endif //! HSI_VALUE

namespace Zhele::Clock
{
    template <typename _Regs>
    bool ClockBase<_Regs>::EnableClockSource(unsigned turnMask, unsigned waitReadyMask)
    {
        uint32_t timeoutCounter = 0;
        _Regs::Or(turnMask);
        while(((_Regs::Get() & waitReadyMask) == 0) && (timeoutCounter < ClockStartTimeout))
        {
            timeoutCounter++;
        }
        return (_Regs::Get() & waitReadyMask) != 0;  
    }

    template <typename _Regs>
    bool ClockBase<_Regs>::DisableClockSource(unsigned turnMask, unsigned waitReadyMask)
    {
        uint32_t timeoutCounter = 0;
        _Regs::And(~turnMask);
        while(((_Regs::Get() & waitReadyMask) != 0) && (timeoutCounter < ClockStartTimeout))
        {
            timeoutCounter++;
        }
        return (_Regs::Get() & waitReadyMask) == 0;
    }

    template<typename _SrcClock, typename _PrescalerBitField>
    ClockFrequenceT BusClock<_SrcClock, _PrescalerBitField>::SrcClockFreq()
    {
        return _SrcClock::ClockFreq();
    }

    template<typename _SrcClock, typename _PrescalerBitField>
    template<typename PrescalerType>
    void BusClock<_SrcClock, _PrescalerBitField>::SetPrescaler(PrescalerType prescaler)
    {
        _PrescalerBitField::Set(static_cast<ClockFrequenceT>(prescaler));
    }

    template<typename _Reg, unsigned _Mask, typename _ClockSrc>
    void ClockControl<_Reg, _Mask, _ClockSrc>::Enable()
    {
        _Reg::Or(_Mask);
    }

    template<typename _Reg, unsigned _Mask, typename _ClockSrc>
    void ClockControl<_Reg, _Mask, _ClockSrc>::Disable()
    {
        _Reg::And(~_Mask);
    }

    inline bool HseClock::Enable()
    {
        return ClockBase::EnableClockSource(RCC_CR_HSEON, RCC_CR_HSERDY);
    }

    inline bool HseClock::Disable()
    {
        return ClockBase::DisableClockSource(RCC_CR_HSEON, RCC_CR_HSERDY);
    }

    inline bool HsiClock::Enable()
    {
        return ClockBase::EnableClockSource(RCC_CR_HSION, RCC_CR_HSIRDY);
    }

    inline bool HsiClock::Disable()
    {
        return ClockBase::DisableClockSource(RCC_CR_HSION, RCC_CR_HSIRDY);
    }

    constexpr ClockFrequenceT HseClock::SrcClockFreq() { return HSE_VALUE; }
    constexpr unsigned HseClock::GetDivider() { return 1; }
    constexpr unsigned HseClock::GetMultipler() { return 1; }
    constexpr ClockFrequenceT HseClock::ClockFreq() { return SrcClockFreq(); }


    constexpr ClockFrequenceT HsiClock::SrcClockFreq() { return HSI_VALUE; }
    constexpr unsigned HsiClock::GetMultipler() { return 1; }
#if !defined (STM32C0) && !defined (STM32H5)
    constexpr unsigned HsiClock::GetDivider() { return 1; }
    constexpr ClockFrequenceT HsiClock::ClockFreq() { return SrcClockFreq(); }
#endif

#if defined(RCC_CR_MSIRGSEL) && defined(RCC_CSR_MSISRANGE)
    inline bool MsiClock::Enable()
    {
        return ClockBase::EnableClockSource(RCC_CR_MSION, RCC_CR_MSIRDY);
    }

    inline bool MsiClock::Disable()
    {
        return ClockBase::DisableClockSource(RCC_CR_MSION, RCC_CR_MSIRDY);
    }

    inline ClockFrequenceT MsiClock::SrcClockFreq()
    {
        constexpr ClockFrequenceT Frequencies[] = {
            100000, 200000, 400000, 800000, 1000000, 2000000,
            4000000, 8000000, 16000000, 24000000, 32000000, 48000000
        };
        const auto control = RccCrReg::Get();
        const auto range = (control & RCC_CR_MSIRGSEL)
            ? (control & RCC_CR_MSIRANGE) >> RCC_CR_MSIRANGE_Pos
            : (RccCsrReg::Get() & RCC_CSR_MSISRANGE) >> RCC_CSR_MSISRANGE_Pos;
        return range < sizeof(Frequencies) / sizeof(Frequencies[0]) ? Frequencies[range] : 0;
    }

    constexpr unsigned MsiClock::GetDivider() { return 1; }
    constexpr unsigned MsiClock::GetMultipler() { return 1; }
    inline ClockFrequenceT MsiClock::ClockFreq() { return SrcClockFreq(); }
#endif

// PLL bodies are gated on RCC_CFGR_SWS_PLL: families without a PLL (e.g. C0) leave it
#if defined(RCC_CFGR_SWS_PLL)
    inline ClockFrequenceT PllClock::SrcClockFreq()
    {
#if defined(RCC_PLLCFGR_PLLSRC_MSI) && defined(RCC_CR_MSIRGSEL) && defined(RCC_CSR_MSISRANGE)
        switch (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC)
        {
            case RCC_PLLCFGR_PLLSRC_MSI: return MsiClock::ClockFreq();
            case RCC_PLLCFGR_PLLSRC_HSI: return HsiClock::ClockFreq();
            case RCC_PLLCFGR_PLLSRC_HSE: return HseClock::ClockFreq();
        }
        return 0;
#else
        return GetClockSource() == External
            ? HseClock::ClockFreq()
            : HsiClock::ClockFreq();
#endif
    }

    inline ClockFrequenceT PllClock::ClockFreq()
    {
        return SrcClockFreq() / GetDivider() * GetMultipler();
    }

    inline bool PllClock::Enable()
    {
        if (GetClockSource() == Internal)
        {
            if (!HsiClock::Enable())
                return false;
        }
        else
        {
            if (!HseClock::Enable())
                return false;
        }
        return ClockBase::EnableClockSource(RCC_CR_PLLON, RCC_CR_PLLRDY);
    }

    inline void PllClock::Disable()
    {
        ClockBase::DisableClockSource(RCC_CR_PLLON, RCC_CR_PLLRDY);
    }
#endif

#if defined (RCC_CSR_LSION)
    inline bool LsiClock::Enable()
    {
        return ClockBase::EnableClockSource(RCC_CSR_LSION, RCC_CSR_LSIRDY);
    }

    inline bool LsiClock::Disable()
    {
        return ClockBase::DisableClockSource(RCC_CSR_LSION, RCC_CSR_LSIRDY);
    }
#endif

#if defined (STM32L4) && !defined (PWR_CR5_R1MODE)
    namespace Detail
    {
        inline bool PrepareL4Voltage(ClockFrequenceT frequence);
    }
#endif

    template<SysClock::ClockSource clockSource>
    inline SysClock::ErrorCode SysClock::SelectClockSource()
    {
        uint32_t clockStatusValue;
        uint32_t clockSelectMask;
        uint32_t resultFrequence;

        if constexpr(clockSource == Internal)
        {
            clockStatusValue = RCC_CFGR_SWS_HSI;
            clockSelectMask = RCC_CFGR_SW_HSI;
            if (!HsiClock::Enable())
                return ClockSourceFailed;
            resultFrequence = HsiClock::ClockFreq();
        }
        else if constexpr(clockSource == External)
        {
            clockStatusValue = RCC_CFGR_SWS_HSE;
            clockSelectMask = RCC_CFGR_SW_HSE;
            if (!HseClock::Enable())
                return ClockSourceFailed;
            resultFrequence = HseClock::ClockFreq();
        }
#if defined(RCC_CFGR_SWS_PLL)
        else if constexpr(clockSource == Pll)
        {
            clockStatusValue = RCC_CFGR_SWS_PLL;
            clockSelectMask = RCC_CFGR_SW_PLL;
            if (!PllClock::Enable())
                return ClockSourceFailed;
            resultFrequence = PllClock::ClockFreq() / PllClock::GetSystemOutputDivider();
        }
#endif
        else {
            static_assert(false, "Invalid clock source");
        }

#if defined (STM32L4) && !defined (PWR_CR5_R1MODE)
        if (!Detail::PrepareL4Voltage(resultFrequence))
            return ClockSelectFailed;
#endif

        Flash::ConfigureFrequence(resultFrequence);

#if defined (STM32L4) && !defined (PWR_CR5_R1MODE)
        if (!Private::WaitForL4FlashLatency(resultFrequence))
            return ClockSelectFailed;
#endif

#if defined (STM32G4)
        // RM0440 §7.2.7: when switching SYSCLK above 80 MHz, HCLK must go through /2 for at least 1 us
        const bool ahbStep = resultFrequence > 80000000u && (RccCfgrReg::Get() & RCC_CFGR_HPRE) == 0;
        if (ahbStep)
            RccCfgrReg::Set(RccCfgrReg::Get() | RCC_CFGR_HPRE_3); // 1000: /2
#endif

        RccCfgrReg::Set((RccCfgrReg::Get() & ~static_cast<uint32_t>(RCC_CFGR_SW)) | clockSelectMask);

        uint32_t timeout = 10000;
        while (((RccCfgrReg::Get() & RCC_CFGR_SWS) != clockStatusValue) && --timeout)
            ;

#if defined (STM32G4)
        if (ahbStep)
        {
            // >= 1 us at HCLK <= 85 MHz
            for (unsigned i = 0; i < 100; ++i)
                __NOP();
            RccCfgrReg::Set(RccCfgrReg::Get() & ~static_cast<uint32_t>(RCC_CFGR_HPRE));
        }
#endif

        if(timeout == 0)
        {
            return ClockSelectFailed;
        }
        return Success;
    }

    inline ClockFrequenceT SysClock::ClockFreq()
    {
        uint32_t clockSrc = RccCfgrReg::Get() & RCC_CFGR_SWS;
        switch (clockSrc)
        {
#if defined(RCC_CFGR_SWS_MSI) && defined(RCC_CR_MSIRGSEL) && defined(RCC_CSR_MSISRANGE)
            case RCC_CFGR_SWS_MSI: return MsiClock::ClockFreq();
#endif
            case RCC_CFGR_SWS_HSI: return HsiClock::ClockFreq();
            case RCC_CFGR_SWS_HSE: return HseClock::ClockFreq();
#if defined(RCC_CFGR_SWS_PLL)
            case RCC_CFGR_SWS_PLL: return PllClock::ClockFreq() / PllClock::GetSystemOutputDivider();
#endif
        }
        return 0;
    }

    inline ClockFrequenceT SysClock::SrcClockFreq()
    {
        return ClockFreq();
    }

#if defined (RCC_CSR_LSION)
    constexpr ClockFrequenceT LsiClock::SrcClockFreq()
    {
        return 32768;
    }

    constexpr unsigned LsiClock::GetDivider() { return 1; }

    constexpr unsigned LsiClock::GetMultipler() { return 1; }

    constexpr ClockFrequenceT LsiClock::ClockFreq()
    {
        return SrcClockFreq();
    }
#endif
}

#endif //! ZHELE_PLATFORM_STM32_COMMON_IMPL_CLOCK_H
