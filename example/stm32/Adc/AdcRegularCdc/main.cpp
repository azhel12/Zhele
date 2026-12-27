#include <zhele/adc.h>
#include <zhele/clock.h>
#include <zhele/iopins.h>
#include <zhele/pinlist.h>
#include <zhele/timer.h>
#include <zhele/usb.h>

#include <array>
#include <cstdio> // For sprintf

using namespace Zhele;
using namespace Zhele::Clock;
using namespace Zhele::IO;
using namespace Zhele::Timers;
using namespace Zhele::Usb;

using CdcCommEndpointBase = InEndpointBase<1, EndpointType::Interrupt, 8, 0xff>;
using CdcDataEndpointBase = BidirectionalEndpointBase<2, EndpointType::Bulk, 32, 0>;

using EpInitializer = EndpointsInitializer<DefaultEp0, CdcCommEndpointBase, CdcDataEndpointBase>;
using Ep0 = EpInitializer::ExtendEndpoint<DefaultEp0>;

using CdcCommEndpoint = EpInitializer::ExtendEndpoint<CdcCommEndpointBase>;
using CdcDataEndpoint = EpInitializer::ExtendEndpoint<CdcDataEndpointBase>;

using CdcComm = DefaultCdcCommInterface<0, Ep0, CdcCommEndpoint>;
using CdcData = CdcDataInterface<1, 0, 0, 0, Ep0, CdcDataEndpoint>;

using Config = Configuration<0, 250, false, false, CdcComm, CdcData>;
using MyDevice = Device<0x0200, DeviceAndInterfaceClass::Comm, 0, 0, 0x0483, 0x5711, 0, Ep0, Config>;

using Led = IO::Pc13Inv;

void ConfigureClock();
void ConfigureTimer();

void AdcRegularCallback(std::span<uint16_t> data);

std::array<uint16_t, 3> Buffer;

int main()
{
    ConfigureClock();

    Zhele::IO::Porta::Enable();

    Adc1::Init<Adc1::AdcDivider::Div8>();

    MyDevice::Enable();

    while (!MyDevice::IsDeviceConfigured())
    {
    }

    Adc1::SetRegularCallback(AdcRegularCallback);

    for(;;)
    {
    }
}

#if defined (STM32F0) // F072RB
void ConfigureClock()
{
    PllClock::SelectClockSource<PllClock::ClockSource::External>();
    PllClock::SetMultiplier<12>();
    PllClock::SetDivider<2>();
    ApbClock::SetPrescaler<ApbClock::Div1>();
    SysClock::SelectClockSource<SysClock::Pll>();

    Zhele::Clock::Hsi48Clock::Enable();
    Zhele::Clock::SysCfgCompClock::Enable();
}
#elif defined (STM32F1) // F103C8
void ConfigureClock()
{
    PllClock::SelectClockSource<PllClock::ClockSource::External>();
    PllClock::SetMultiplier<9>();
    Apb1Clock::SetPrescaler<Apb1Clock::Div2>();
    SysClock::SelectClockSource<SysClock::Pll>();
    MyDevice::SelectClockSource<Zhele::Usb::ClockSource::PllDividedOneAndHalf>();
}
#elif defined (STM32F4) // F401CC
void ConfigureClock()
{
    PllClock::SelectClockSource<PllClock::ClockSource::External>();
    PllClock::SetDivider<25>();
    PllClock::SetMultiplier<336>();
    PllClock::SetSystemOutputDivider<PllClock::SystemOutputDivider::Div4>();
    PllClock::SetUsbOutputDivider<7>();
    Apb1Clock::SetPrescaler<Apb1Clock::Div2>();
    SysClock::SelectClockSource<SysClock::Pll>();
}
#else
    #error "No example"
#endif

template<>
void CdcDataEndpoint::HandleRx()
{
    Adc1::StartRegular({0, 1, 2}, Buffer);
    CdcDataEndpoint::SetRxStatus(EndpointStatus::Valid);
}

void AdcRegularCallback(std::span<uint16_t> data)
{
    std::array<char, 64> buffer;
    sprintf(buffer.data(), "Ch0:%d\r\nCh1:%d\r\nCh2:%d\r\n", data[0], data[1], data[2]);
    CdcDataEndpoint::SendData(buffer.data(), strlen(buffer.data()));
}

extern "C"
{
#if defined (STM32F0)
    void USB_IRQHandler() // F072RB
#elif defined (STM32F1) // F103C8
    void USB_LP_IRQHandler()
#elif defined (STM32F4) // F401CC
    void OTG_FS_IRQHandler()
#else
    #error "No example"
#endif
    {
        // Sorry, but you must write device`s CommonHandler call by yourself.
        MyDevice::CommonHandler();
    }

#if defined(STM32F1)
    void DMA1_Channel1_IRQHandler()
    {
        Zhele::Dma1Channel1::IrqHandler();
    }
#endif

    void ADC1_IRQHandler()
    {
        Adc1::IrqHandler();
    }
}