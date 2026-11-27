#include <zhele/delay.h>
#include <zhele/iopins.h>
#include <zhele/tsc.h>

using namespace Zhele;
using namespace Zhele::IO;
using namespace Zhele::Stm32;

#if defined (STM32F0)
    // STM32F072B-DISCO: first segment of the linear sensor (G1_IO3), sampling capacitor on G1_IO4, LED PC6.
    // Reset clock is HSI 8 MHz: 8 MHz / 4 = 2 MHz, 2 periods = 1 us charge transfer pulse.
    using Key = Pa2;
    using SamplingCapacitor = Pa3;
    using Led = Pc6;
#elif defined (STM32L4)
    // Electrode on PB4 (G2_IO1), sampling capacitor (~10 nF to GND) on PB5 (G2_IO2), LED PA5 (Nucleo-L476RG).
    // Reset clock is MSI 4 MHz: 4 MHz / 2 = 2 MHz, 2 periods = 1 us charge transfer pulse.
    using Key = Pb4;
    using SamplingCapacitor = Pb5;
    using Led = Pa5;
#endif

using Touch = Tsc<Electrodes<Key>, SamplingCaps<SamplingCapacitor>>;
static_assert(touch_controller<Touch>);

#if defined (STM32F0)
    constexpr auto prescaler = Touch::Prescaler::Div4;
#elif defined (STM32L4)
    constexpr auto prescaler = Touch::Prescaler::Div2;
#endif
constexpr uint32_t ScanTimeoutMs = 50;

// Touch adds capacitance to the electrode, so it needs less charge transfer cycles
// to fill the sampling capacitor: key is touched when value drops below baseline.
constexpr unsigned ThresholdPercent = 5;

void OnScan(TscScanStatus)
{
    static uint32_t baseline = 0;
    static unsigned calibrationSamples = 0;
    constexpr unsigned CalibrationSamples = 16;

    if (const auto value = Touch::ReadRaw(0))
    {
        if (calibrationSamples < CalibrationSamples)
        {
            baseline += *value;
            if (++calibrationSamples == CalibrationSamples)
                baseline /= CalibrationSamples;
        }
        else
            Led::Set(*value * 100 < baseline * (100 - ThresholdPercent));
    }

    Touch::ScanAsync(ScanTimeoutMs, OnScan);
}

int main()
{
    Led::Port::Enable();
    Led::SetConfiguration(Led::Configuration::Out);
    Led::SetDriverType(Led::DriverType::PushPull);

    Touch::Init(prescaler);
    Touch::ScanAsync(ScanTimeoutMs, OnScan);
    for (;;) {
        delay_ms<1>();
        Touch::Tick();
    }
}
