#include <zhele/delay.h>
#include <zhele/iopins.h>
#include <zhele/tsc.h>

using namespace Zhele;
using namespace Zhele::IO;

#if defined (STM32F0)
    // STM32F072B-DISCO: first segment of the linear sensor (G1_IO3), sampling capacitor on G1_IO4, LED PC6.
    // Reset clock is HSI 8 MHz: 8 MHz / 4 = 2 MHz, 2 periods = 1 us charge transfer pulse.
    using Key = Pa2;
    using SamplingCapacitor = Pa3;
    using Led = Pc6;
    constexpr auto prescaler = Tsc::Prescaler::Div4;
#elif defined (STM32L4)
    // Electrode on PB4 (G2_IO1), sampling capacitor (~10 nF to GND) on PB5 (G2_IO2), LED PA5 (Nucleo-L476RG).
    // Reset clock is MSI 4 MHz: 4 MHz / 2 = 2 MHz, 2 periods = 1 us charge transfer pulse.
    using Key = Pb4;
    using SamplingCapacitor = Pb5;
    using Led = Pa5;
    constexpr auto prescaler = Tsc::Prescaler::Div2;
#endif

// Touch adds capacitance to the electrode, so it needs less charge transfer cycles
// to fill the sampling capacitor: key is touched when value drops below baseline.
constexpr unsigned ThresholdPercent = 5;

int main()
{
    Led::Port::Enable();
    Led::SetConfiguration(Led::Configuration::Out);
    Led::SetDriverType(Led::DriverType::PushPull);

    Tsc::Init(prescaler);
    Tsc::SelectSamplingCapacitors<SamplingCapacitor>();
    Tsc::ConfigureChannels<Key>();

    // Sampling capacitor must be discharged before each acquisition. Idle TSC I/Os are
    // driven low (IODEF = output push-pull low after reset), so it is enough to wait a bit.
    auto acquire = [] {
        delay_ms<1>();
        return Tsc::Acquire<Key>();
    };

    uint32_t baseline = 0;
    constexpr unsigned CalibrationSamples = 16;
    for (unsigned i = 0; i < CalibrationSamples; ++i) {
        acquire();
        baseline += Tsc::GetValue<Key>();
    }
    baseline /= CalibrationSamples;

    for (;;)
    {
        if (!acquire())
            continue; // Max count error: no sampling capacitor or electrode is shorted

        uint32_t value = Tsc::GetValue<Key>();
        Led::Set(value * 100 < baseline * (100 - ThresholdPercent));
    }
}
