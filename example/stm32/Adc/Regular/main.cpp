#include <zhele/adc.h>
#include <zhele/timer.h>
#if defined(STM32G0) || defined(STM32G4)
#include <zhele/dmamux.h>
#include <zhele/usart.h>
#endif

#include <array>
#if defined(STM32G0) || defined(STM32G4)
#include <algorithm>
#include <charconv>
#include <span>
#include <string_view>
#endif

using namespace Zhele;
using TriggerTimer = Timers::Timer3;
using Input = IO::Pa0;
#if defined(STM32L4)
using Dma = Dma1Stream1Channel0;
static_assert(Adc1NoDma::Channel<Input> == 5);
#elif defined(STM32F4)
using Dma = Dma2Stream0Channel0;
static_assert(Adc1NoDma::Channel<Input> == 0);
#else
using Dma = Dma1Channel1;
#if defined(STM32F0) || defined(STM32G0)
static_assert(Adc1NoDma::Channel<Input> == 0);
#else
static_assert(Adc1NoDma::Channel<Input> == 1);
#endif
#endif
using Converter = Adc1<Dma>;

std::array<uint16_t, 64> samples;
volatile uint16_t supplyMv;
volatile int16_t temperatureTenths;
volatile unsigned inputMv;
volatile unsigned completedBuffers;
volatile Converter::AdcError error;

#if defined(STM32G4)
using Serial = Usart2<Dma1Channel2, Dma1Channel3>;
uint8_t command;
volatile unsigned requests;

void ReceiveCommand(void*, unsigned, bool success)
{
    if (success && command == '?') {
        requests = requests + 1;
    }
    Serial::EnableAsyncRead(&command, 1, ReceiveCommand);
}
#elif defined(STM32G0)
using Serial = Usart2<Dma1Channel2>;
#endif

#if defined(STM32G0) || defined(STM32G4)
void PrintVoltage(unsigned millivolts, bool requested = false)
{
    static std::array<char, 24> line{"? PA0="};
    auto end = std::to_chars(line.data() + 6, line.data() + 16, millivolts).ptr;
    constexpr std::string_view suffix = " mV\r\n";
    end = std::copy(suffix.begin(), suffix.end(), end);
    const std::span message(line.data() + (requested ? 0 : 2), end);
    Serial::WriteAsync(message.data(), message.size());
}
#endif

int main()
{
#if defined(STM32G0)
    Serial::Init(115200, Serial::UsartMode::TxEnable);
    Serial::SelectTxRxPins<IO::Pa2>();
    Clock::Dma1Clock::Enable();
    DmaMux1Channel1::SelectRequestInput(DmamuxRequestInput::Adc);
    DmaMux1Channel2::SelectRequestInput(DmamuxRequestInput::Usart2Tx);
#elif defined(STM32G4)
    Clock::DmaMux1Clock::Enable();
    DmaMux1Channel1::SelectRequestInput(DmamuxRequestInput::AdcReq1);
    Dma1::Enable();
    DmaMux1Channel2::SelectRequestInput(DmamuxRequestInput::Usart2Tx);
    DmaMux1Channel3::SelectRequestInput(DmamuxRequestInput::Usart2Rx);
    Serial::SelectTxRxPins<IO::Pa2, IO::Pa3>();
    IO::Pa3::SetPullMode<IO::Pa3::PullMode::PullUp>();
    Serial::Init(115200);
    Serial::EnableAsyncRead(&command, 1, ReceiveCommand);
    unsigned handledRequests = 0;
#endif
    Converter::Init();
    supplyMv = Converter::MeasureVdda();
    temperatureTenths = Converter::ReadTemperature();

#if defined(STM32F0)
    constexpr auto time = Converter::SampleTime::Cycles239_5;
#elif defined(STM32G0)
    constexpr auto time = Converter::SampleTime::Cycles79_5;
#elif defined(STM32F4)
    constexpr auto time = Converter::SampleTime::Cycles56;
#else
    constexpr auto time = Converter::SampleTime::Cycles47_5;
#endif
    Converter::SetSampleTime(Converter::Channel<Input>, time);
    inputMv = Converter::ToVolts(Converter::SingleConversion<Input>()) / 10;

#if defined(STM32G0) || defined(STM32G4)
    PrintVoltage(inputMv);
    unsigned lastReport = 0;
#endif

    Converter::SetRegularCallback([](std::span<uint16_t> data) {
        inputMv = Converter::ToVolts(data[0]) / 10;
        error = Converter::GetError();
        if (error == Converter::AdcError::NoError) {
            completedBuffers = completedBuffers + 1;
        }
    });
    TriggerTimer::Enable();
    TriggerTimer::SetPrescaler(TriggerTimer::GetClockFreq() / 10000 - 1);
    TriggerTimer::SetPeriodAndUpdate(10 - 1);
    TriggerTimer::SetMasterMode(TriggerTimer::MasterMode::Update);
    Converter::SetRegularTrigger(Converter::RegularTrigger::Timer3TRGO, Converter::TriggerMode::Rising);
    if (!Converter::StartRegular({Converter::Channel<Input>, Converter::ReferenceChannel}, samples)) {
        error = Converter::GetError();
    }
    else {
        TriggerTimer::Start();
    }

    for (;;) {
#if defined(STM32G0) || defined(STM32G4)
        if (!Serial::WriteReady()) {
            continue;
        }
#if defined(STM32G4)
        const unsigned pending = requests;
        if (pending != handledRequests) {
            handledRequests = pending;
            PrintVoltage(inputMv, true);
            continue;
        }
#endif
        const unsigned completed = completedBuffers;
        if (completed - lastReport >= 8) {
            lastReport = completed;
            PrintVoltage(inputMv);
        }
#endif
    }
}

extern "C" {
#if defined(STM32F4)
    void DMA2_Stream0_IRQHandler()
#else
    void DMA1_Channel1_IRQHandler()
#endif
    {
        Dma::IrqHandler();
    }

#if defined(STM32G4)
    void DMA1_Channel3_IRQHandler()
    {
        Serial::DmaRx::IrqHandler();
    }
#endif
}