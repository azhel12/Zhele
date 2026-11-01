/**
 * Blinking LED.
 *   BE-U1000 (EVU-BA-2.5): LED LD1 Pc0, active-high
 */
#include <zhele/delay.h>
#include <zhele/iopins.h>

using Led = Zhele::IO::Pc0;

int main()
{
    Led::Port::Enable();
    Led::SetConfiguration<Led::Port::Configuration::Out>();

    for (;;)
    {
        Led::Toggle();
        Zhele::delay_ms<500>();
    }
}
