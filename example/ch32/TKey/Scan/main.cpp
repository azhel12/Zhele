// CH32X035C8. Connect electrodes to PA0/PA1 and a USB-UART receiver to PA2.
#include <zhele/delay.h>
#include <zhele/tsc.h>
#include <zhele/usart.h>

using namespace Zhele;
using namespace Zhele::IO;
using Touch = Ch32::TKey<Pa0, Pa1>;
static_assert(touch_controller<Touch>);

static void WriteRaw(uint32_t value)
{
    char digits[10];
    unsigned count = 0;
    do {
        digits[count++] = '0' + value % 10;
        value /= 10;
    } while (value);
    while (count)
        Usart2::Write(digits[--count]);
}

int main()
{
    Usart2::Init(115200);
    Usart2::SelectTxRxPins<Pa2, Pa3>();
    Touch::Init();

    for (;;) {
        if (Touch::Scan(20, delay_ms<1>) == TscScanStatus::Success) {
            WriteRaw(*Touch::ReadRaw(0));
            Usart2::Write(',');
            WriteRaw(*Touch::ReadRaw(1));
            Usart2::Write('\r');
            Usart2::Write('\n');
        } else {
            Usart2::Write("timeout\r\n", 9);
        }
        delay_ms<100>();
    }
}
