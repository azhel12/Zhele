#ifndef ZHELE_PLATFORM_CH32_X0_TKEY_H
#define ZHELE_PLATFORM_CH32_X0_TKEY_H

#include <zhele/common/touch_scan.h>
#include <zhele/common/template_utils/type_list.h>
#include <zhele/delay.h>
#include <zhele/iopins.h>

#include <array>

namespace Zhele::Ch32::Private
{
    struct TKeyAdc
    {
        using Channel = uint8_t;
        static inline uint8_t DischargeCycles;

        static void Begin(uint8_t chargeOffset, uint8_t dischargeCycles)
        {
            DischargeCycles = dischargeCycles;
            ADC1->CTLR2 = ADC_ADON;
            delay_us<10>(); // ADC power-up stabilization
            ADC1->CTLR1 = ADC_TKENABLE;
            ADC1->STATR = 0;
            ADC1->IDATAR1 = chargeOffset; // CHGOFFSET on write
        }

        static void Start(Channel channel)
        {
            ADC1->RSQR3 = channel;
            ADC1->RDATAR = DischargeCycles; // ACT_DCG on write
        }

        static bool Ready() { return (ADC1->STATR & ADC_EOC) != 0; }

        static std::optional<uint32_t> Read(Channel)
        {
            return static_cast<uint16_t>(ADC1->RDATAR); // reading clears EOC
        }

        static void End(bool)
        {
            ADC1->CTLR1 = 0;
            ADC1->CTLR2 = 0; // also aborts an unfinished conversion
            ADC1->STATR = 0;
        }
    };

    using TKeyPins = template_utils::type_list<
        IO::Pa0, IO::Pa1, IO::Pa2, IO::Pa3, IO::Pa4, IO::Pa5, IO::Pa6, IO::Pa7,
        IO::Pb0, IO::Pb1, IO::Pc0, IO::Pc1, IO::Pc2, IO::Pc3>;
}

namespace Zhele::Ch32
{
    /// CH32X035 touch electrodes in ReadRaw index order. ADC1 is dedicated to TKey.
    template <typename... Pins>
    class TKey : public Zhele::Private::TouchScan<Private::TKeyAdc>
    {
        static_assert(sizeof...(Pins) > 0, "At least one touch electrode is required");
        static_assert(((Private::TKeyPins::search<Pins>() >= 0) && ...), "Pin has no TKEY channel");
        static_assert(template_utils::type_list<Pins...>::is_unique(), "Duplicate touch electrode");
        static constexpr std::array<uint8_t, sizeof...(Pins)> Channels{
            static_cast<uint8_t>(Private::TKeyPins::search<Pins>())...
        };
        static inline std::array<std::optional<uint32_t>, sizeof...(Pins)> _results{};
        using Engine = Zhele::Private::TouchScan<Private::TKeyAdc>;
        static constexpr Engine::Sequence _sequence{Channels, _results, 0}; // hardware times the discharge
        static inline uint8_t _chargeOffset;
        static inline uint8_t _dischargeCycles;

        static void Begin()
        {
            Private::TKeyAdc::Begin(_chargeOffset, _dischargeCycles);
        }

    public:
        /// Call during board setup before scanning. Defaults follow WCH's TKey example.
        /// ADCCLK = HCLK/6, charge time = 11 + chargeOffset ADC clocks.
        static void Init(uint8_t chargeOffset = 0x80, uint8_t dischargeCycles = 8)
        {
            (Pins::Port::Enable(), ...);
            (Pins::template SetConfiguration<Pins::Configuration::Analog>(), ...);
            Clock::Apb2PeriphClockEnable::Or(RCC_ADC1EN);
            ADC1->CTLR2 = 0;
            ADC1->CTLR1 = 0;
            ADC1->CTLR3 = 0x25; // CLK_DIV encoding for HCLK/6
            ADC1->RSQR1 = 0; // one regular conversion
            for (auto channel : Channels) {
                auto& times = channel < 10 ? ADC1->SAMPTR2 : ADC1->SAMPTR1;
                times = times | (7u << (3 * (channel % 10))); // TKCG = 7: 11 cycles
            }
            _chargeOffset = chargeOffset;
            _dischargeCycles = dischargeCycles;
            _results = {};
        }

        static TscScanStatus Scan(uint32_t timeoutMs, void (&waitOneMs)())
        {
            return Engine::ScanBlocking(_sequence, timeoutMs, waitOneMs, Begin);
        }

        static TscScanStatus ScanAsync(uint32_t timeoutMs, TscCallback callback = nullptr)
        {
            return Engine::StartAsync(_sequence, timeoutMs, callback, Begin);
        }

        static std::optional<uint32_t> ReadRaw(std::size_t channel)
        {
            return Engine::Sample(_results, channel);
        }
    };
}

#endif // ZHELE_PLATFORM_CH32_X0_TKEY_H
