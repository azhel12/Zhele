#ifndef ZHELE_PLATFORM_STM32_COMMON_TSC_SCAN_H
#define ZHELE_PLATFORM_STM32_COMMON_TSC_SCAN_H

#include <zhele/common/touch_scan.h>

#include <array>
#include <optional>

namespace Zhele::Stm32
{
    /// Channel order determines the indices used by ReadRaw.
    template <typename... Pins>
    struct Electrodes {};

    /// One sampling capacitor per active TSC group.
    template <typename... Pins>
    struct SamplingCaps {};
}

namespace Zhele::Private
{
    template <typename Peripheral>
    struct Stm32TouchHardware
    {
        struct Channel
        {
            void (*Select)();
            uint16_t (*Read)();
        };

        static void Start(Channel channel)
        {
            channel.Select();
            Peripheral::StartAcquisition();
        }

        static bool Ready() { return Peripheral::IsMaxCountError() || Peripheral::IsAcquisitionComplete(); }

        static std::optional<uint32_t> Read(Channel channel)
        {
            std::optional<uint32_t> result;
            if (!Peripheral::IsMaxCountError())
                result = channel.Read();
            Peripheral::ClearFlags();
            return result;
        }

        static void End(bool abort)
        {
            if (abort) {
                Peripheral::Disable();
                Peripheral::Enable();
                Peripheral::ClearFlags();
            }
        }
    };

    template <typename Peripheral, typename Channels, typename Capacitors, uint32_t DischargeTimeMs>
    class TscScan;

    template <typename Peripheral, uint32_t DischargeTimeMs, typename... Channels, typename... Capacitors>
    class TscScan<Peripheral, Stm32::Electrodes<Channels...>, Stm32::SamplingCaps<Capacitors...>, DischargeTimeMs>
        : public TouchScan<Stm32TouchHardware<Peripheral>>
    {
        static_assert(sizeof...(Channels) > 0, "At least one touch channel is required");
        static_assert(DischargeTimeMs > 0, "A TSC scan requires time to discharge");

        using Hardware = Stm32TouchHardware<Peripheral>;
        using Engine = TouchScan<Hardware>;
        static constexpr std::array _channels{
            typename Hardware::Channel{&Peripheral::template SelectChannels<Channels>,
                &Peripheral::template GetValue<Channels>}...
        };
        static inline std::array<std::optional<uint32_t>, sizeof...(Channels)> _samples{};
        static constexpr typename Engine::Sequence _sequence{_channels, _samples, DischargeTimeMs};

    public:
        using Prescaler = typename Peripheral::Prescaler;

        static void Init(Prescaler prescaler)
        {
            Peripheral::ValidateScanPins(IO::PinList<Capacitors...>{}, IO::PinList<Channels...>{});
            Peripheral::Init(prescaler);
            Peripheral::SetIoDefaultMode(Peripheral::IoDefaultMode::OutputPushPullLow);
            Peripheral::SetAcquisitionMode(Peripheral::AcquisitionMode::Normal);
            Peripheral::template SelectSamplingCapacitors<Capacitors...>();
            Peripheral::template ConfigureChannels<Channels...>();
            _samples = {};
        }

        static TscScanStatus Scan(uint32_t timeoutMs, void (&waitOneMs)())
        {
            return Engine::ScanBlocking(_sequence, timeoutMs, waitOneMs, [] {});
        }

        static TscScanStatus ScanAsync(uint32_t timeoutMs, TscCallback callback = nullptr)
        {
            return Engine::StartAsync(_sequence, timeoutMs, callback, [] {});
        }

        static std::optional<uint32_t> ReadRaw(std::size_t channel)
        {
            return Engine::Sample(_samples, channel);
        }
    };
}

#endif // ZHELE_PLATFORM_STM32_COMMON_TSC_SCAN_H
