#include <zhele/adc.h>
#if defined(STM32G4)
#include <zhele/dmamux.h>
#endif
#include <zhele/timer.h>
#include <zhele/usart.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <span>
#include <string_view>

using namespace Zhele;
#if defined(STM32G4)
using Input = IO::Pa0;
using Dma = Dma1Channel1;
using Serial = Usart2<Dma1Channel2>;
using Tx = IO::Pa2;
using Rx = IO::Pa3;
#else
using Input = IO::Pa4; // ALS-PT19-315C on STM32L476RC
using Dma = Dma1Stream1Channel0;
using Serial = Usart3;
using Tx = IO::Pc4;
using Rx = IO::Pc5;
#endif
using Converter = Adc1<Dma>;
using RegularTimer = Timers::Timer3;
using InjectedTimer = Timers::Timer2;

constexpr uint8_t input = Converter::Channel<Input>;
constexpr uint8_t reference = Converter::ReferenceChannel;
constexpr std::array<uint8_t, 2> regularChannels = {input, reference};
constexpr std::array<uint8_t, 2> injectedChannels = {reference, input};
std::array<uint16_t, 20> regular;
std::array<uint16_t, 2> injected;

struct Result
{
    uint16_t signal;
    uint16_t vref;
    unsigned scans;
};
volatile Result regularResult, injectedResult;
volatile unsigned errors;
volatile unsigned ticks;

Result Snapshot(const volatile Result& result)
{
    // Each callback updates scans last. Retry if it interrupted the copy.
    Result copy;
    do {
        copy.scans = result.scans;
        copy.signal = result.signal;
        copy.vref = result.vref;
    } while (copy.scans != result.scans);
    return copy;
}

void Output(std::string_view text)
{
    Serial::WriteAsync(text.data(), text.size());
}

void Report()
{
    const auto r = Snapshot(regularResult);
    const auto j = Snapshot(injectedResult);
    const unsigned failures = errors;

    static std::array<char, 128> line;
    char* end = line.data();
    auto append = [&](std::string_view label, unsigned value) {
        end = std::copy(label.begin(), label.end(), end);
        end = std::to_chars(end, line.data() + line.size(), value).ptr;
    };
    append("R=", Converter::ToVolts(r.signal) / 10);
    append("mV J=", Converter::ToVolts(j.signal) / 10);
    append("mV VrefRaw=", r.vref);
    append("/", j.vref);
    append(" scans=", r.scans);
    append("/", j.scans);
    append(" err=", failures);
    *end++ = '\r';
    *end++ = '\n';
    Output({line.data(), end});
}

template<typename Timer>
void SetupTimer(unsigned ticks)
{
    Timer::Enable();
    Timer::SetPrescaler(Timer::GetClockFreq() / 100000 - 1);
    Timer::SetPeriodAndUpdate(ticks - 1);
    Timer::SetMasterMode(Timer::MasterMode::Update);
}

int main()
{
#if defined(STM32L4)
    if (Clock::SysClock::SelectClockSource<Clock::SysClock::Internal>() != Clock::SysClock::Success) {
        return 1;
    }
#else
    Clock::DmaMux1Clock::Enable();
    DmaMux1Channel1::SelectRequestInput(DmamuxRequestInput::AdcReq1);
    DmaMux1Channel2::SelectRequestInput(DmamuxRequestInput::Usart2Tx);
#endif
    Dma1::Enable();
    Serial::SelectTxRxPins<Tx, Rx>();
    Rx::SetPullMode<Rx::PullMode::PullUp>();
    Serial::Init(115200);
    Output("ADC1 regular + injected\r\n");

    Converter::Init();
    Converter::MeasureVdda();
    Converter::SelectChannelPin<Input>();
    Converter::SetSampleTime(input, Converter::SampleTime::Cycles640_5);
    Converter::SetSampleTime(reference, Converter::SampleTime::Cycles247_5);

    SetupTimer<RegularTimer>(100);   // 1 kHz
    SetupTimer<InjectedTimer>(1000); // 100 Hz
    // First injected edge about 40 us into a 163 us input conversion at 4 MHz.
    InjectedTimer::SetCounterValue(1000 - 104);
    Converter::SetRegularTrigger(Converter::RegularTrigger::Timer3TRGO, Converter::TriggerMode::Rising);
    Converter::SetInjectedTrigger(Converter::InjectedTrigger::Timer2TRGO, Converter::TriggerMode::Rising);
    Converter::SetRegularCallback([](std::span<uint16_t> data) {
        if (Converter::GetError() != Converter::AdcError::NoError) {
            errors = errors + 1;
            return;
        }
        regularResult.signal = data[data.size() - 2];
        regularResult.vref = data.back();
        regularResult.scans = regularResult.scans + data.size() / 2;
    });
    if (!Converter::StartRegular(regularChannels, regular)) {
        Output("StartRegular failed\r\n");
        return 1;
    }
    if (!Converter::StartInjected(injectedChannels, injected, [](std::span<uint16_t> data) {
        injectedResult.vref = data[0];
        injectedResult.signal = data[1];
        injectedResult.scans = injectedResult.scans + 1;
    })) {
        Output("StartInjected failed\r\n");
        return 1;
    }

    RegularTimer::Start();
    InjectedTimer::Start();
    SysTick_Config(Clock::AhbClock::ClockFreq() / 2);
    unsigned lastReport = 0;
    for (;;) {
        const unsigned now = ticks;
        // Keep the report buffer intact until DMA has finished reading it.
        if (Serial::WriteReady() && (now != lastReport || (Serial::ReadReady() && Serial::Read() == '?'))) {
            lastReport = now;
            Report();
        }
    }
}

extern "C" {
    void SysTick_Handler()
    {
        ticks = ticks + 1;
    }

    void DMA1_Channel1_IRQHandler()
    {
        Dma::IrqHandler();
    }

    void ADC1_2_IRQHandler()
    {
        Converter::IrqHandler();
        if (Converter::GetError() == Converter::AdcError::Overflow) {
            errors = errors + 1;
        }
    }
}