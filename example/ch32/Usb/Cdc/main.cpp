/**
 * USB CDC: '1' turns LED on, '0' turns it off, the device answers with a message.
 *   V203: USBD on PA11 (DM) / PA12 (DP), or USBFS on PB6 / PB7 with ZHELE_CH32_USB_USBFS;
 *         HSE 8 MHz -> PLL 48 MHz, LED=PB2
 *   X035: USBFS on PC16 (DM) / PC17 (DP), HSI 48 MHz, LED=PB12
 */
#include <zhele/clock.h>
#include <zhele/iopins.h>
#include <zhele/usb.h>

using namespace Zhele;
using namespace Zhele::IO;
using namespace Zhele::Usb;

#if defined(CH32V203) && !defined(ZHELE_CH32_USB_USBFS)
using CdcCommEndpointBase = InEndpointBase<1, EndpointType::Interrupt, 8, 0xff>;
using CdcDataEndpointBase = BidirectionalEndpointBase<2, EndpointType::Bulk, 32, 0>;

using EpInitializer = EndpointsInitializer<DefaultEp0, CdcCommEndpointBase, CdcDataEndpointBase>;
using Ep0 = EpInitializer::ExtendEndpoint<DefaultEp0>;

using CdcCommEndpoint = EpInitializer::ExtendEndpoint<CdcCommEndpointBase>;
using CdcDataEndpoint = EpInitializer::ExtendEndpoint<CdcDataEndpointBase>;
#else
using Ep0 = ZeroEndpoint<>;
using CdcCommEndpoint = InEndpoint<1, EndpointType::Interrupt, 8, 0xff>;
using CdcDataEndpoint = BidirectionalEndpoint<2, EndpointType::Bulk, 32>;
#endif

using CdcComm = DefaultCdcCommInterface<0, Ep0, CdcCommEndpoint>;
using CdcData = CdcDataInterface<1, 0, 0, 0, Ep0, CdcDataEndpoint>;

using Config = Configuration<0, 250, false, false, CdcComm, CdcData>;
using MyDevice = Device<0x0200, DeviceAndInterfaceClass::Comm, 0, 0, 0x0483, 0x5711, 0, Ep0, Config>;

#if defined(CH32V203)
using Led = Pb2;
#else
using Led = Pb12;
#endif

#if defined(CH32V203) && !defined(ZHELE_CH32_USB_USBFS)
#  define USB_IRQHandler USB_LP_CAN1_RX0_IRQHandler
#else
#  define USB_IRQHandler USBFS_IRQHandler
#endif

int main()
{
#if defined(CH32V203)
    Clock::HseClock::Enable();
    Clock::PllClock::SelectClockSource<Clock::PllClock::External>();
    Clock::PllClock::SetMultiplier<6>();
    Clock::SysClock::SelectClockSource<Clock::SysClock::Pll>();
    MyDevice::SelectClockSource<ClockSource::Pll>();
#else
    Clock::AhbClock::SetPrescaler<Clock::AhbClock::Div1>();
#endif

    Led::Port::Enable();
    Led::SetConfiguration<Led::Configuration::Out>();
    Led::SetDriverType<Led::DriverType::PushPull>();
    Led::Clear();

    MyDevice::Enable();

    for (;;) {
    }
}

template<>
void CdcDataEndpoint::HandleRx()
{
    uint8_t* data = CdcDataEndpoint::RxBuffer;
    uint8_t size = CdcDataEndpoint::RxBufferCount::Get();

    if (size > 0) {
        if (data[0] == '0') {
            Led::Clear();
            CdcDataEndpoint::SendData("LED is turn off\r\n", 17);
        }
        if (data[0] == '1') {
            Led::Set();
            CdcDataEndpoint::SendData("LED is turn on\r\n", 16);
        }
    }
    CdcDataEndpoint::SetRxStatus(EndpointStatus::Valid);
}

#if defined(ZHELE_WCH_TOOLCHAIN)
extern "C" __attribute__((interrupt("WCH-Interrupt-fast"))) void USB_IRQHandler()
{
    MyDevice::CommonHandler();
}
#else
extern "C" __attribute__((naked)) void USB_IRQHandler()
{
    MyDevice::CommonHandler();
    __asm volatile ("mret");
}
#endif
