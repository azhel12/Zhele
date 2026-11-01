/**
 * @file
 * @brief Implements GPIO ports for Baikal MCU
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_BAIKAL_COMMON_IOPORTS_GPIO_H
#define ZHELE_PLATFORM_BAIKAL_COMMON_IOPORTS_GPIO_H

#include <bmcu_common.h>

#include <cstdint>
#include <limits>

namespace Zhele::IO
{
    class NativePortBase
    {
    public:
        using DataType = uint16_t;

        enum Configuration
        {
            Analog = 0,
            In = 1,
            Out = 2,
            AltFunc = 3
        };

        enum PullMode
        {
            NoPull = 0,
            PullUp = 1,
            PullDown = 2
        };

        enum DriverType
        {
            PushPull = 0
        };

        // Pad drive strength (CRU IODSCRx).
        enum Speed
        {
            Slow = 0,
            Medium = 1,
            Fast = 2,
            Fastest = 3
        };
    };

    class NullPort : public NativePortBase
    {
    public:
        static void Write(DataType) {}
        template <DataType>
        static void Write() {}

        static DataType Read() { return DataType{}; }

        static void Clear(DataType) {}
        template <DataType>
        static void Clear() {}

        static void Set(DataType) {}
        template <DataType>
        static void Set() {}

        static void ClearAndSet(DataType, DataType) {}
        template <DataType, DataType>
        static void ClearAndSet() {}

        static void Toggle(DataType) {}
        template <DataType>
        static void Toggle() {}

        static DataType PinRead() { return DataType{}; }

        static void SetConfiguration(Configuration, DataType = std::numeric_limits<DataType>::max()) {}
        template <Configuration, DataType = std::numeric_limits<DataType>::max()>
        static void SetConfiguration() {}

        static void SetDriverType(DriverType, DataType = std::numeric_limits<DataType>::max()) {}
        template <DriverType, DataType = std::numeric_limits<DataType>::max()>
        static void SetDriverType() {}

        static void SetPullMode(PullMode, DataType = std::numeric_limits<DataType>::max()) {}
        template <PullMode, DataType = std::numeric_limits<DataType>::max()>
        static void SetPullMode() {}

        static void SetSpeed(Speed, DataType = std::numeric_limits<DataType>::max()) {}
        template <Speed, DataType = std::numeric_limits<DataType>::max()>
        static void SetSpeed() {}

        static void AltFuncNumber(uint8_t, DataType = std::numeric_limits<DataType>::max()) {}
        template <uint8_t, DataType = std::numeric_limits<DataType>::max()>
        static void AltFuncNumber() {}

        static void Enable() {}
        static void Disable() {}

        enum { Id = '-' };
    };

    namespace Private
    {
        /**
         * @brief DesignWare APB GPIO port with its pads configured in CRU.
         *
         * @tparam _Regs GPIO registers wrapper
         * @tparam _Clock Port reset control
         * @tparam _CruPort Port index in the CRU pad registers (A = 0)
         * @tparam ID Port letter
         *
         * DR has no set/clear aliases, so Set/Clear/Toggle are read-modify-write.
         */
        template <typename _Regs, typename _Clock, uint8_t _CruPort, uint8_t ID>
        class PortImplementation : public NativePortBase
        {
        public:
            static DataType Read() { return static_cast<DataType>(_Regs()->DR); }
            static void Write(DataType value) { _Regs()->DR = value; }
            static void Set(DataType value) { _Regs()->DR |= value; }
            static void Clear(DataType value) { _Regs()->DR &= ~static_cast<uint32_t>(value); }
            static void Toggle(DataType value) { _Regs()->DR ^= value; }
            static void ClearAndSet(DataType clearMask, DataType setMask)
            {
                _Regs()->DR = (_Regs()->DR & ~static_cast<uint32_t>(clearMask)) | setMask;
            }
            static DataType PinRead() { return static_cast<DataType>(_Regs()->EXT); }

            template <DataType value>
            static void Write() { Write(value); }
            template <DataType value>
            static void Set() { Set(value); }
            template <DataType value>
            static void Clear() { Clear(value); }
            template <DataType value>
            static void Toggle() { Toggle(value); }
            template <DataType clearMask, DataType setMask>
            static void ClearAndSet() { ClearAndSet(clearMask, setMask); }

            // In/Out return the pad to AF0 (GPIO); AltFunc keeps the number set by AltFuncNumber.
            // The input buffer stays on for Out so IsSet() reads the pad back.
            static void SetConfiguration(Configuration cfg, DataType mask = std::numeric_limits<DataType>::max())
            {
                switch (cfg)
                {
                    case Analog:
                        _Regs()->DDR &= ~static_cast<uint32_t>(mask);
                        ModifyAfcr(mask, AfcrAll, 0);
                        break;
                    case In:
                        _Regs()->DDR &= ~static_cast<uint32_t>(mask);
                        ModifyAfcr(mask, AfcrAll, AfcrInputEnable);
                        break;
                    case Out:
                        _Regs()->DDR |= mask;
                        ModifyAfcr(mask, AfcrAll, AfcrInputEnable);
                        break;
                    case AltFunc:
                        ModifyAfcr(mask, AfcrInputEnable, AfcrInputEnable);
                        break;
                }
            }
            template <Configuration cfg, DataType mask = std::numeric_limits<DataType>::max()>
            static void SetConfiguration() { SetConfiguration(cfg, mask); }

            static void SetDriverType(DriverType, DataType = std::numeric_limits<DataType>::max()) {}
            template <DriverType, DataType = std::numeric_limits<DataType>::max()>
            static void SetDriverType() {}

            static void SetPullMode(PullMode mode, DataType mask = std::numeric_limits<DataType>::max())
            {
                constexpr unsigned shift = 16u * (_CruPort & 1u);
                volatile uint32_t& pu = (&CRU->IOPUCR0)[_CruPort >> 1];
                volatile uint32_t& pd = (&CRU->IOPDCR0)[_CruPort >> 1];
                const uint32_t m = static_cast<uint32_t>(mask) << shift;
                pu = (mode == PullUp) ? (pu | m) : (pu & ~m);
                pd = (mode == PullDown) ? (pd | m) : (pd & ~m);
            }
            template <PullMode mode, DataType mask = std::numeric_limits<DataType>::max()>
            static void SetPullMode() { SetPullMode(mode, mask); }

            static void SetSpeed(Speed speed, DataType mask = std::numeric_limits<DataType>::max())
            {
                volatile uint32_t& ds = (&CRU->IODSCR0)[_CruPort];
                const uint32_t m = Expand2Bit(mask);
                ds = (ds & ~m) | (m / 3u * static_cast<uint32_t>(speed));
            }
            template <Speed speed, DataType mask = std::numeric_limits<DataType>::max()>
            static void SetSpeed() { SetSpeed(speed, mask); }

            // AF0 is GPIO, AF1..AF5 are peripherals.
            static void AltFuncNumber(uint8_t number, DataType mask = std::numeric_limits<DataType>::max())
            {
                ModifyAfcr(mask, AfcrAltFunc, number);
            }
            template <uint8_t number, DataType mask = std::numeric_limits<DataType>::max()>
            static void AltFuncNumber() { AltFuncNumber(number, mask); }

            static void Enable() { _Clock::Enable(); }
            static void Disable() { _Clock::Disable(); }

            enum { Id = ID };

        private:
            // IOAFCR: 4 bits per pin, ALT[2:0] + IE[3]; two registers per port (pins 0-7, 8-15).
            static constexpr uint32_t AfcrAltFunc = CRU_IOAFCR0_ALT0_Msk;
            static constexpr uint32_t AfcrInputEnable = CRU_IOAFCR0_IE0_Msk;
            static constexpr uint32_t AfcrAll = AfcrAltFunc | AfcrInputEnable;

            static void ModifyAfcr(DataType mask, uint32_t field, uint32_t value)
            {
                volatile uint32_t* afcr = &CRU->IOAFCR0 + 2u * _CruPort;
                const uint32_t low = Expand4Bit(static_cast<uint8_t>(mask));
                const uint32_t high = Expand4Bit(static_cast<uint8_t>(mask >> 8));
                if (low)
                    afcr[0] = (afcr[0] & ~(low / 0xfu * field)) | (low / 0xfu * value);
                if (high)
                    afcr[1] = (afcr[1] & ~(high / 0xfu * field)) | (high / 0xfu * value);
            }

            static constexpr uint32_t Expand4Bit(uint8_t mask)
            {
                uint32_t m = mask;
                m = (m | (m << 12)) & 0x000f000fu;
                m = (m | (m << 6)) & 0x03030303u;
                m = (m | (m << 3)) & 0x11111111u;
                return m * 0xfu;
            }

            static constexpr uint32_t Expand2Bit(uint16_t mask)
            {
                uint32_t m = mask;
                m = (m | (m << 8)) & 0x00ff00ffu;
                m = (m | (m << 4)) & 0x0f0f0f0fu;
                m = (m | (m << 2)) & 0x33333333u;
                m = (m | (m << 1)) & 0x55555555u;
                return m * 3u;
            }
        };
    }
}

#endif // ZHELE_PLATFORM_BAIKAL_COMMON_IOPORTS_GPIO_H
