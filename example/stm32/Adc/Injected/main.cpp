#include <zhele/adc.h>
#include <zhele/timer.h>

#include <array>

using namespace Zhele;
using TriggerTimer = Timers::Timer2;
#if defined(STM32F1)
using Converter = Adc1;
#else
using Converter = Adc1NoDma;
#endif
using Input1 = IO::Pa0;
using Input2 = IO::Pa1;

volatile uint16_t firstSample;
std::array<uint16_t, 2> samples;
volatile unsigned completedScans;
volatile Converter::AdcError error;

int main()
{
#if defined(STM32F1)
    IO::Porta::Enable();
#endif
    Converter::Init();

    firstSample = Converter::ReadInjected<Input1>();

#if defined(STM32F1)
    constexpr std::array<uint8_t, 2> channels = {Converter::ChannelNum<Input1>(), Converter::ChannelNum<Input2>()};
#else
    Converter::SelectChannelPin<Input2>();
    constexpr std::array<uint8_t, 2> channels = {Converter::Channel<Input1>, Converter::Channel<Input2>};
#endif

    TriggerTimer::Enable();
    TriggerTimer::SetPrescaler(TriggerTimer::GetClockFreq() / 10000 - 1);
    TriggerTimer::SetPeriodAndUpdate(100 - 1);
    TriggerTimer::SetMasterMode(TriggerTimer::MasterMode::Update);
    Converter::SetInjectedTrigger(Converter::InjectedTrigger::Timer2TRGO, Converter::TriggerMode::Rising);
    if (!Converter::StartInjected(channels, samples, [](std::span<uint16_t>) {
        completedScans = completedScans + 1;
    })) {
        error = Converter::GetError();
    }
    else {
        TriggerTimer::Start();
    }

    for (;;) {
    }
}

extern "C" {
#if defined(STM32F4)
    void ADC_IRQHandler()
#else
    void ADC1_2_IRQHandler()
#endif
    {
        Converter::IrqHandler();
    }
}