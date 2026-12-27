// CH32X035 USBFS on PC16 (DM) and PC17 (DP), active-high LED on PB12.
#include <zhele/clock.h>
#include <zhele/iopins.h>
#include <zhele/usb.h>

using namespace Zhele;
using namespace Zhele::Usb;

using Led = IO::Pb12;
using Ep0 = ZeroEndpoint<>;
using Notifications = InEndpoint<1, EndpointType::Interrupt, 16, 16>;
using Echo = BidirectionalEndpoint<2, EndpointType::Bulk, 64>;
using LedReports = BidirectionalEndpoint<3, EndpointType::Interrupt, 64, 10>;

using Comm = DefaultCdcCommInterface<0, Ep0, Notifications>;
struct CdcControl : Comm
{
    static consteval auto GetDescriptor()
    {
        // Interface association descriptor groups interfaces 0 and 1 as CDC ACM.
        constexpr auto comm = Comm::GetDescriptor();
        std::array<uint8_t, 8 + comm.size()> result{8, 0x0b, 0, 2, 2, 2, 1, 0};
        std::copy(comm.begin(), comm.end(), result.begin() + 8);
        return result;
    }
};
using CdcData = CdcDataInterface<1, 0, 0, 0, Ep0, Echo>;

template<>
void Echo::HandleRx()
{
    // SendData re-enables RX after the echo (including any terminating ZLP).
    SendData(RxBuffer, RxBufferCount::Get());
}

// One byte per report, no report ID. Output sets PB12, input returns its state.
using Report = HidReport<
    0x06, 0x00, 0xff,  // Vendor usage page 0xff00
    0x09, 0x01, 0xa1, 0x01, // Application collection
    0x15, 0x00, 0x25, 0x01, // Logical range 0..1
    0x75, 0x08, 0x95, 0x01, // One 8-bit field
    0x09, 0x02, 0x91, 0x02, // Output
    0x09, 0x03, 0x81, 0x02, // Input
    0xc0>;

using LedHid = HidInterface<2, 0, 0, 0, HidImpl<0x0111, Report>, Ep0, LedReports>;

static uint8_t ledState;

template<>
std::span<const uint8_t> LedHid::GetReport(HidReportType type, uint8_t id)
{
    if (type == HidReportType::Input && id == 0) {
        return {&ledState, 1};
    }
    return {};
}

template<>
bool LedHid::SetReport(HidReportType type, uint8_t id, std::span<const uint8_t> data)
{
    if (type != HidReportType::Output || id != 0 || data.size() != 1 || data[0] > 1) {
        return false;
    }
    ledState = data[0];
    ledState ? Led::Set() : Led::Clear();
    return true;
}

template<>
void LedReports::HandleRx()
{
    if (LedHid::SetReport(HidReportType::Output, 0, {RxBuffer, RxBufferCount::Get()})) {
        SendData(&ledState, 1, nullptr);
    }
    SetRxStatus(EndpointStatus::Valid);
}

using Config = Configuration<1, 50, false, false, CdcControl, CdcData, LedHid>;
// Example VID/PID only.
using Composite = Device<0x0200, DeviceAndInterfaceClass::Miscellaneous, 2, 1,
                         0x0483, 0x5712, 0x0100, Ep0, Config>;

int main()
{
    Clock::AhbClock::SetPrescaler<Clock::AhbClock::Div1>();
    Led::Port::Enable();
    Led::Clear();
    Led::SetConfiguration<Led::Configuration::Out>();
    Led::SetDriverType<Led::DriverType::PushPull>();
    Composite::Enable();
    for (;;) {}
}

#if defined(ZHELE_WCH_TOOLCHAIN)
extern "C" __attribute__((interrupt("WCH-Interrupt-fast"))) void USBFS_IRQHandler()
{
    Composite::CommonHandler();
}
#else
extern "C" __attribute__((interrupt("machine"))) void USBFS_IRQHandler()
{
    Composite::CommonHandler();
}
#endif
