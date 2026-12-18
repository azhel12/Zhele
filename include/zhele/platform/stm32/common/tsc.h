/**
 * @file
 * @brief Implements TSC (touch sensing controller)
 * @date 2026
 * @author Alexey Zhelonkin
 * @license MIT
 */

#ifndef ZHELE_PLATFORM_STM32_COMMON_TSC_H
#define ZHELE_PLATFORM_STM32_COMMON_TSC_H

#include "ioreg.h"

#include <zhele/clock.h>
#include <zhele/common/template_utils/enum.h>

#include <bit>
#include <cstdint>
#include <type_traits>

namespace Zhele
{
    using TscCallbackType = std::add_pointer_t<void(bool success)>;

    namespace Private
    {
        /**
         * @brief Implements touch sensing controller
         *
         * @details
         * Every TSC I/O is hard-wired to a group and to an index inside the group, so
         * all I/O selection is done with pin types (e.g. @c SelectChannels<Pa1, Pa5>()).
         * In each used group one I/O carries the sampling capacitor and other ones
         * are electrodes (channels). Only one channel per group is measured at a time,
         * groups are measured in parallel.
         *
         * @tparam _Regs Registers
         * @tparam _ClockCtrl Clock control
         * @tparam _Pins TSC pins and alternate functions in G1_IO1..G8_IO4 order (pin index is the I/O bit in TSC registers)
         * @tparam _Groups Groups count
         * @tparam _IRQNumber TSC interrupt number
         */
        template <typename _Regs, typename _ClockCtrl, typename _Pins, unsigned _Groups, IRQn_Type _IRQNumber>
        class TscBase
        {
        public:
            using Pins = typename _Pins::io_pins;

        private:
            static inline TscCallbackType volatile _callback = nullptr;
            static constexpr unsigned IosPerGroup = 4;

            template <typename _Pin>
            static constexpr uint32_t IoMask()
            {
                constexpr int index = Pins::template IndexOf<_Pin>;
                static_assert(index >= 0, "Pin is not a TSC I/O");
                static_assert(index < 0 || index / IosPerGroup < _Groups, "TSC group is not present in this MCU");
                return 1u << index;
            }

            template <typename _Pin>
            static constexpr uint8_t AltFunc = _Pins::alt_functions[Pins::template IndexOf<_Pin>];

            static constexpr uint8_t GroupsMask(uint32_t ioMask);

        public:

            /// Charge transfer pulse high/low length (in pulse generator clock periods)
            enum class PulseLength : uint8_t
            {
                Cycles1 = 0x00, ///< 1 period
                Cycles2 = 0x01, ///< 2 periods
                Cycles3 = 0x02, ///< 3 periods
                Cycles4 = 0x03, ///< 4 periods
                Cycles5 = 0x04, ///< 5 periods
                Cycles6 = 0x05, ///< 6 periods
                Cycles7 = 0x06, ///< 7 periods
                Cycles8 = 0x07, ///< 8 periods
                Cycles9 = 0x08, ///< 9 periods
                Cycles10 = 0x09, ///< 10 periods
                Cycles11 = 0x0a, ///< 11 periods
                Cycles12 = 0x0b, ///< 12 periods
                Cycles13 = 0x0c, ///< 13 periods
                Cycles14 = 0x0d, ///< 14 periods
                Cycles15 = 0x0e, ///< 15 periods
                Cycles16 = 0x0f, ///< 16 periods
            };

            /// Pulse generator prescaler (AHB clock divider)
            enum class Prescaler : uint8_t
            {
                Div1 = 0x00, ///< fHCLK
                Div2 = 0x01, ///< fHCLK / 2
                Div4 = 0x02, ///< fHCLK / 4
                Div8 = 0x03, ///< fHCLK / 8
                Div16 = 0x04, ///< fHCLK / 16
                Div32 = 0x05, ///< fHCLK / 32
                Div64 = 0x06, ///< fHCLK / 64
                Div128 = 0x07, ///< fHCLK / 128
            };

            /// Max count value (acquisition stops with max count error when it is reached)
            enum class MaxCount : uint8_t
            {
                Count255 = 0x00, ///< 255
                Count511 = 0x01, ///< 511
                Count1023 = 0x02, ///< 1023
                Count2047 = 0x03, ///< 2047
                Count4095 = 0x04, ///< 4095
                Count8191 = 0x05, ///< 8191
                Count16383 = 0x06, ///< 16383
            };

            /// Spread spectrum prescaler
            enum class SpreadSpectrumPrescaler : uint8_t
            {
                Div1 = 0x00, ///< fHCLK
                Div2 = 0x01, ///< fHCLK / 2
            };

            /// Mode of unused TSC I/Os during acquisition
            enum class IoDefaultMode : uint8_t
            {
                OutputPushPullLow = 0x00, ///< Output push-pull low (recommended)
                InputFloating = 0x01, ///< Input floating
            };

            /// Acquisition start mode
            enum class AcquisitionMode : uint8_t
            {
                Normal = 0x00, ///< Started by software
                SyncFallingEdge = 0x01, ///< Started by START bit and falling edge on SYNC pin
                SyncRisingEdgeAndHigh = 0x03, ///< Started by START bit and rising edge + high level on SYNC pin
            };

            /// TSC interrupts
            enum class Interrupt : uint8_t
            {
                EndOfAcquisition = TSC_IER_EOAIE, ///< End of acquisition
                MaxCountError = TSC_IER_MCEIE, ///< Max count error
            };

            /**
             * @brief Init TSC (enable clock, set timings and enable controller)
             *
             * @details
             * Charge transfer pulse should be about 0.5..2 us: for example, HCLK 80 MHz,
             * prescaler Div64 and 2 periods give 1.6 us; HCLK 8 MHz, Div4 and 2 periods give 1 us.
             *
             * @param [in] prescaler Pulse generator prescaler
             * @param [in] pulseHigh Charge transfer pulse high length
             * @param [in] pulseLow Charge transfer pulse low length
             * @param [in] maxCount Max count value
             *
             * @par Returns
             *  Nothing
             */
            static void Init(Prescaler prescaler,
                PulseLength pulseHigh = PulseLength::Cycles2,
                PulseLength pulseLow = PulseLength::Cycles2,
                MaxCount maxCount = MaxCount::Count16383);

            /**
             * @brief Enable controller
             *
             * @par Returns
             *  Nothing
             */
            static void Enable();

            /**
             * @brief Disable controller and its clock
             *
             * @par Returns
             *  Nothing
             */
            static void Disable();

            /**
             * @brief Enable spread spectrum
             *
             * @param [in] deviation Deviation (0..127 spread spectrum clock periods)
             * @param [in] prescaler Spread spectrum prescaler
             *
             * @par Returns
             *  Nothing
             */
            static void EnableSpreadSpectrum(uint8_t deviation, SpreadSpectrumPrescaler prescaler = SpreadSpectrumPrescaler::Div1);

            /**
             * @brief Disable spread spectrum
             *
             * @par Returns
             *  Nothing
             */
            static void DisableSpreadSpectrum();

            /**
             * @brief Set mode of unused I/Os during acquisition
             *
             * @param [in] mode Mode
             *
             * @par Returns
             *  Nothing
             */
            static void SetIoDefaultMode(IoDefaultMode mode);

            /**
             * @brief Set acquisition mode (use SYNC pin or not)
             *
             * @param [in] mode Mode
             *
             * @par Returns
             *  Nothing
             */
            static void SetAcquisitionMode(AcquisitionMode mode);

            /**
             * @brief Configure sampling capacitor I/Os (one per used group)
             *
             * @details
             * Configures pins as alternate function open-drain, disables their hysteresis
             * and marks them as sampling I/Os.
             *
             * @tparam _CapacitorPins Sampling capacitor pins
             *
             * @par Returns
             *  Nothing
             */
            template <typename... _CapacitorPins>
            static void SelectSamplingCapacitors();

            /**
             * @brief Configure channel (electrode or shield) I/Os
             *
             * @details
             * Configures pins as alternate function push-pull and disables their hysteresis.
             * It does not select channels for acquisition, use @ref SelectChannels for this.
             *
             * @tparam _ChannelPins Channel pins
             *
             * @par Returns
             *  Nothing
             */
            template <typename... _ChannelPins>
            static void ConfigureChannels();

            /**
             * @brief Select channels for next acquisition (and enable their groups)
             *
             * @tparam _ChannelPins Channel pins (not more than one per group)
             *
             * @par Returns
             *  Nothing
             */
            template <typename... _ChannelPins>
            static void SelectChannels();

            /**
             * @brief Start acquisition of selected channels
             *
             * @details Sampling capacitors must be discharged before acquisition: keep
             * @ref IoDefaultMode::OutputPushPullLow (reset value) and wait some time (~1 ms)
             * after previous acquisition.
             *
             * @par Returns
             *  Nothing
             */
            static void StartAcquisition();

            /**
             * @brief Check end of acquisition flag
             *
             * @retval true Acquisition is complete (or aborted by max count error)
             * @retval false Acquisition is in progress
             */
            static bool IsAcquisitionComplete();

            /**
             * @brief Check max count error flag
             *
             * @retval true Max count value was reached
             * @retval false No error
             */
            static bool IsMaxCountError();

            /**
             * @brief Clear end of acquisition and max count error flags
             *
             * @par Returns
             *  Nothing
             */
            static void ClearFlags();

            /**
             * @brief Measure channels (blocking)
             *
             * @details Selects channels, starts acquisition and waits its end.
             * Read results with @ref GetValue
             *
             * @tparam _ChannelPins Channel pins (not more than one per group)
             *
             * @retval true Acquisition is complete
             * @retval false Max count error or an asynchronous acquisition is pending
             */
            template <typename... _ChannelPins>
            static bool Acquire();

            /**
             * @brief Start one non-blocking acquisition
             *
             * @details Call Tsc::IrqHandler() from the application TSC_IRQHandler.
             * The callback runs in interrupt context with true on success or false
             * on max count error. Read results with GetValue before the next scan.
             * Allow time for discharge as for Acquire. Do not mix with manual
             * acquisition or interrupt control while a scan is pending.
             * Disable cancels a pending callback.
             *
             * @retval true Acquisition started
             * @retval false Null callback, pending acquisition or manual interrupts enabled
             */
            template <typename... _ChannelPins>
            static bool AcquireAsync(TscCallbackType callback);

            /// Dispatch completion of an AcquireAsync request from TSC_IRQHandler.
            static void IrqHandler();

            /**
             * @brief Check that acquisition of channel`s group is complete
             *
             * @tparam _Pin Channel pin
             *
             * @retval true Group acquisition is complete
             * @retval false Group acquisition is in progress (or group is not enabled)
             */
            template <typename _Pin>
            static bool IsComplete();

            /**
             * @brief Returns last acquisition result of channel`s group
             *
             * @details Value is the count of charge transfer cycles: the bigger the
             * electrode capacitance (touch), the smaller the value.
             *
             * @tparam _Pin Channel pin
             *
             * @returns Counter value
             */
            template <typename _Pin>
            static uint16_t GetValue();

            /**
             * @brief Enable interrupt(s)
             *
             * @param [in] interrupt Interrupt mask
             *
             * @par Returns
             *  Nothing
             */
            static void EnableInterrupt(Interrupt interrupt = Interrupt::EndOfAcquisition);

            /**
             * @brief Disable interrupt(s)
             *
             * @param [in] interrupt Interrupt mask
             *
             * @par Returns
             *  Nothing
             */
            static void DisableInterrupt(Interrupt interrupt = Interrupt::EndOfAcquisition);
        };
    } // namespace Private
} // namespace Zhele

#include "impl/tsc.h"

#endif //! ZHELE_PLATFORM_STM32_COMMON_TSC_H
