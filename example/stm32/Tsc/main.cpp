#include <zhele/delay.h>
#include <zhele/iopins.h>
#include <zhele/pinlist.h>
#include <zhele/tsc.h>

using namespace Zhele;
using namespace Zhele::IO;

#if defined(STM32F0)
    // STM32F072B-DISCO. Both ends of LS1 share PA2.
    using Key1 = Pa2;
    using Key2 = Pa6;
    using Key3 = Pb0;
    using Cap1 = Pa3;
    using Cap2 = Pa7;
    using Cap3 = Pb1;
    using Led1 = Pc6;
    using Led2 = Pc7;
    using Led3 = Pc8;
#elif defined(STM32L4)
    // Nucleo-L476RG. Connect three electrodes, capacitors to GND and two external LEDs.
    using Key1 = Pb4;
    using Key2 = Pb12;
    using Key3 = Pc6;
    using Cap1 = Pb5;
    using Cap2 = Pb13;
    using Cap3 = Pc7;
    using Led1 = Pa5;
    using Led2 = Pa6;
    using Led3 = Pa7;
#endif

constexpr int Threshold = 80; // TSC counts

int main()
{
    using Leds = PinList<Led1, Led2, Led3>;
    Leds::Enable();
    Leds::SetConfiguration<Leds::Configuration::Out>();

    Tsc::Init(F_CPU == 8000000 ? Tsc::Prescaler::Div4 : Tsc::Prescaler::Div2);
    Tsc::SelectSamplingCapacitors<Cap1, Cap2, Cap3>();
    Tsc::ConfigureChannels<Key1, Key2, Key3>();

    // Leave the keys untouched at reset.
    do {
        delay_ms<1>();
    } while (!Tsc::Acquire<Key1, Key2, Key3>());

    const auto idle1 = Tsc::GetValue<Key1>();
    const auto idle2 = Tsc::GetValue<Key2>();
    const auto idle3 = Tsc::GetValue<Key3>();

    for (;;)
    {
        delay_ms<1>(); // Discharge the sampling capacitors.
        if (!Tsc::Acquire<Key1, Key2, Key3>())
            continue;

        Led1::Set(idle1 - Tsc::GetValue<Key1>() > Threshold);
        Led2::Set(idle2 - Tsc::GetValue<Key2>() > Threshold);
        Led3::Set(idle3 - Tsc::GetValue<Key3>() > Threshold);
    }
}
