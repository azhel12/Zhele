#include <zhele/common/touch_scan.h>
#include <array>
#include <cstdlib>

namespace
{
    using Status = Zhele::TscScanStatus;

    void Check(bool condition)
    {
        if (!condition)
            std::abort();
    }

    struct Peripheral
    {
        using Channel = unsigned;
        static inline bool ready;
        static inline unsigned selected, starts;
        static inline std::optional<uint32_t> result;
        static void Start(Channel channel)
        {
            selected = channel;
            ready = false;
            ++starts;
        }
        static bool Ready() { return ready; }
        static std::optional<uint32_t> Read(Channel channel)
        {
            Check(selected == channel);
            ready = false;
            return result;
        }
        static void End(bool) { ready = false; }
    };

    struct Scan : Zhele::Private::TouchScan<Peripheral>
    {
        static constexpr std::array<unsigned, 2> channels{13, 4};
        static inline std::array<std::optional<uint32_t>, 2> results;
        static constexpr Sequence immediate{channels, results, 0};
        static constexpr Sequence delayed{channels, results, 1};
        static constexpr Sequence single{
            std::span{channels}.first<1>(), std::span{results}.first<1>(), 1};
        static void Configure() {}
        using TouchScan::StartAsync;
        using TouchScan::ScanBlocking;
    };

    unsigned callbacks;
    Status lastStatus;
    void Complete(Status status)
    {
        ++callbacks;
        lastStatus = status;
    }

    void CompleteAndRestart(Status status)
    {
        Complete(status);
        Check(Scan::results[0] == 0 && Scan::results[1] == 400);
        Check(Scan::StartAsync(Scan::immediate, 1, Complete, Scan::Configure) == Status::Success);
    }

    void CompleteAfterOneMs()
    {
        Peripheral::ready = true;
        Peripheral::result = Peripheral::selected;
    }

    void Deliver(std::optional<uint32_t> value)
    {
        Peripheral::result = value;
        Peripheral::ready = true;
    }
}

int main()
{
    Check(Scan::StartAsync(Scan::immediate, 4, CompleteAndRestart, Scan::Configure) == Status::Success);
    Check(Scan::StartAsync(Scan::delayed, 4, Complete, Scan::Configure) == Status::Busy);
    Check(Peripheral::selected == 13);
    Deliver(0);
    Check(!Scan::results[0] && Peripheral::selected == 13);
    Scan::Tick();
    Check(Peripheral::selected == 4 && !Scan::results[1]);
    Deliver(400);
    Check(callbacks == 0);
    Scan::Tick();
    Check(callbacks == 1 && lastStatus == Status::Success);

    Deliver(42);
    Scan::Tick();
    Scan::Tick();
    Check(callbacks == 2 && lastStatus == Status::Timeout);
    Check(Scan::results[0] == 42 && !Scan::results[1]);
    Check(Scan::StartAsync(Scan::immediate, 0, Complete, Scan::Configure) == Status::Timeout);
    Check(callbacks == 2 && Scan::results[0] == 42);

    Peripheral::selected = 99;
    Check(Scan::StartAsync(Scan::delayed, 8, Complete, Scan::Configure) == Status::Success);
    Check(Peripheral::selected == 99);
    Scan::Tick(); // first full discharge period elapsed
    Check(Peripheral::selected == 13);
    Deliver(std::nullopt);
    Scan::Tick(); // collect the first result before starting the next discharge
    Check(Peripheral::selected == 13);
    Scan::Tick();
    Check(Peripheral::selected == 4);
    Deliver(18);
    Scan::Tick();
    Check(callbacks == 3 && lastStatus == Status::MeasurementError);
    Check(!Scan::results[0] && Scan::results[1] == 18);

    Check(Scan::ScanBlocking(Scan::immediate, 2, CompleteAfterOneMs, Scan::Configure) == Status::Success);
    Check(Scan::results[0] == 13 && Scan::results[1] == 4);

    const auto starts = Peripheral::starts;
    Check(Scan::ScanBlocking(Scan::single, 2, CompleteAfterOneMs, Scan::Configure) == Status::Success);
    Check(Peripheral::starts == starts + 1 && Scan::results[0] == 13);
}
