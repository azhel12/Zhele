
/**
 * @file
 * @brief Implements ADC
 * @date 2016
 * @author Konstantin Chizhov, Aleksei Zhelonkin, Damir Bakiev
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_STM32_COMMON_ADC_H
#define ZHELE_PLATFORM_STM32_COMMON_ADC_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <type_traits>

#if defined(ADC_CR_ADEN)
#define ADC_TYPE_1
#elif defined(ADC_CR2_ADON)
#define ADC_TYPE_2
#else
#error "Unsupported STM32 ADC register layout"
#endif

namespace Zhele
{
    using AdcCallbackType = void (*)(std::span<uint16_t> data);

    namespace Private
    {
        template<typename Regs>
        bool SetAdcSequence(std::span<const uint8_t> channels);

        template<typename Regs>
        void SetAdcSampleTime(uint8_t channel, uint32_t value);

        template<typename Regs, typename Sources>
        class AdcTriggers
        {
        public:
            using RegularTrigger = typename Sources::RegularTrigger;
            enum class TriggerMode : uint8_t
            {
                Disabled = 0,
                Rising = 1,
#if !defined(ADC_CR2_EXTTRIG)
                Falling = 2,
                RisingFalling = 3,
#endif
            };

            /// Apply to the next StartRegular(). Disabled restores software start.
            static void SetRegularTrigger(RegularTrigger source, TriggerMode edge)
            {
                const uint32_t selection = static_cast<uint32_t>(source);
                const uint32_t mode = static_cast<uint32_t>(edge);
#if defined(ADC_CR2_EXTTRIG)
                regular = mode ? (selection << ADC_CR2_EXTSEL_Pos) | ADC_CR2_EXTTRIG : 0;
#elif defined(ADC_CR2_EXTEN)
                regular = mode ? (selection << ADC_CR2_EXTSEL_Pos) | (mode << ADC_CR2_EXTEN_Pos) : 0;
#elif defined(ADC_CFGR1_EXTEN)
                regular = mode ? (selection << ADC_CFGR1_EXTSEL_Pos) | (mode << ADC_CFGR1_EXTEN_Pos) : 0;
#else
                regular = mode ? (selection << ADC_CFGR_EXTSEL_Pos) | (mode << ADC_CFGR_EXTEN_Pos) : 0;
#endif
            }

#if defined(ADC_JSQR_JL)
            using InjectedTrigger = typename Sources::InjectedTrigger;

            /// Apply to the next StartInjected(). StopInjected() disarms the current sequence.
            static void SetInjectedTrigger(InjectedTrigger source, TriggerMode edge)
            {
                const uint32_t selection = static_cast<uint32_t>(source);
                const uint32_t mode = static_cast<uint32_t>(edge);
#if defined(ADC_CR2_JEXTTRIG)
                injected = mode ? (selection << ADC_CR2_JEXTSEL_Pos) | ADC_CR2_JEXTTRIG : 0;
#elif defined(ADC_CR2_JEXTEN)
                injected = mode ? (selection << ADC_CR2_JEXTSEL_Pos) | (mode << ADC_CR2_JEXTEN_Pos) : 0;
#else
                injected = mode ? (selection << ADC_JSQR_JEXTSEL_Pos) | (mode << ADC_JSQR_JEXTEN_Pos) : 0;
#endif
            }
#endif

        protected:
            inline static uint32_t regular = 0;
#if defined(ADC_JSQR_JL)
            inline static uint32_t injected = 0;
#endif
        };

#if defined(ADC_JSQR_JL)
        struct InjectedConversion
        {
            std::span<uint16_t> data;
            AdcCallbackType callback = nullptr;
            bool external = false;
        };
#endif

#if defined(ADC_CR2_RSTCAL)
        /**
         * @brief Implements common code for ADC
         */
        class AdcCommon
        {
        public:
            using DataT = uint16_t;

            static const unsigned MaxRegular = 16;

            /// Nominal reference voltage (3.3v)
            static const unsigned VRefNominal = 33000;
            
            /// Possible adc results
            enum class AdcError
            {
                NoError, //< No error
                Overflow, //< Overflow
                TransferError, //< Transfer error
                HardwareError, //< Hardware error
                ArgumentError, //< Argument error
                RegularError, //< Regular error
                NotReady //< Adc not ready
            };
            
            static const uint8_t ChannelCount = 18;

            enum class Reference
            {
                External = 0, //< External source
                VCC = 0 //< MCU power VCC
            };

            static const uint8_t TempSensorChannel = 16;
            static const uint8_t ReferenceChannel = 17;
        };

        /**
         * @brief
         * Implements ADC data structure
         */
        struct AdcData
        {
            /**
             * @brief
             * Constructor
             */
            AdcData()
                : regularCallback(nullptr),
                vRef(0)
            {
            }

            AdcCallbackType regularCallback;
            uint16_t vRef;
        };

        template<typename Clock>
        inline constexpr IRQn_Type AdcIrq = ADC1_IRQn;
#ifdef ADC3
        template<>
        inline constexpr IRQn_Type AdcIrq<Clock::Adc3Clock> = ADC3_IRQn;
#endif

        template <typename _Regs, typename _ClockCtrl, typename _InputPins, typename _DmaChannel, typename _Sources = AdcTriggerSources>
        class AdcBase : public AdcCommon, public AdcTriggers<_Regs, _Sources>
        {
            using Triggers = AdcTriggers<_Regs, _Sources>;
            // Maximum ADC convertion time MaxCockDivider * AdcConvertionCycles / cpu cycle per wait loop
            static const unsigned AdcTimeoutCycles = 2048 * 28 / 4;
        public:
            static const uint8_t ResolutionBits = 12;

            using Clock = _ClockCtrl;
            using Pins = _InputPins;

            using AdcDivider = typename _ClockCtrl::Prescaler;
            using ClockSource = typename _ClockCtrl::ClockSource;

            /// Conversion mode
            enum class ConversionMode : uint8_t
            {
                Single, //< Single (discontinuous) conversion mode
                Continuous //< Continuous conversion mode
            };

            static const ClockSource AdcClock = _ClockCtrl::Apb2;
            static const ClockSource MainClock = _ClockCtrl::Apb2;

            /**
             * @brief Set adc clock source
             * 
             * @tparam clockSource Clock source
             * 
             * @par Returns
             *  Nothing
             */
            template<ClockSource clockSource>
            static void SelectClockSource();

            /**
             * @brief Set adc referenve voltage source
             * 
             * @param [in] reference Reference voltage source
             * 
             * @par Returns
             *  Nothing
             */
            static void SetReference(Reference reference);

            /**
             * @brief Set adc clock divider
             * 
             * @tparam divider Clock divider
             * 
             * @par Returns
             *  Nothing
             */
            template<AdcDivider divider>
            static void SetDivider();

            /**
             * @brief Set sample time
             * 
             * @param [in] channel Channel
             * @param [in] sampleTime Sample time for given channel
             * 
             * @par Returns
             *  Nothing
             */
            static void SetSampleTime(uint8_t channel, unsigned sampleTime);

            /**
             * @brief Init adc
             * 
             * @param [in] divider Clock divider
             * @param [in] clockSource Clock source
             * @param [in] reference Reference volatage source
             * 
             * @par Returns
             *  Nothing
             */
            template<AdcDivider divider = AdcDivider::Div2, ClockSource clockSource = AdcClock>
            static void Init(Reference reference = Reference::External);
            
            /**
             * @brief Set adc resolution
             * 
             * @param [in] resolutino Resolution (bits count)
             * 
             * @returns Result resolution
             */
            static uint8_t SetResolution(uint8_t resolution);

            /**
             * @brief Set conversion mode
             * 
             * @param [in] mode Conversion mode
             * 
             * @par Returns
             *  Nothing
             */
            static void SetConversionMode(ConversionMode mode);

            /**
             * @brief Disable adc
             * 
             * @par Returns
             *  Nothing
             */
            static void Disable();

            
            static constexpr uint8_t MaxInjected = 4;

            /// Configure pins first. Keep one result per channel alive until completion or StopInjected().
            /// External triggers repeat until StopInjected(). Callbacks require forwarding the ADC IRQ to IrqHandler().
            static bool StartInjected(std::span<const uint8_t> channels, std::span<uint16_t> data, AdcCallbackType callback = nullptr);
            static bool StartInjected(uint8_t channel);

            /// True when all injected results are ready to read.
            static bool InjectedReady();
            static void StopInjected();

            /// Waits for software conversions. External triggers are polled without blocking.
            /// @returns First sample or UINT16_MAX on error (NotReady if still waiting for a trigger).
            static uint16_t ReadInjected();
            static uint16_t ReadInjected(uint8_t channel);

            template<typename Pin>
            static uint16_t ReadInjected();

            /// Collect into data for this call only. Arm external triggers with StartInjected() first.
            /// Returns NotReady until the next external conversion completes.
            static bool ReadInjected(std::span<const uint8_t> channels, std::span<uint16_t> data);

        private:
            inline static InjectedConversion _injected;
            static uint16_t ReadInjectedInto(std::span<uint16_t> data);
            static uint16_t FinishInjected(std::span<uint16_t> data);

        public:

            /**
             * @brief Set callback for regular measurement complete
             * 
             * @param [in] callback Pointer to callback function
             * 
             * @par Returns
             * 	Nothing
             */
            static void SetRegularCallback(AdcCallbackType callback);

            /**
             * @brief Returns state for regular measurement
             * 
             * @retval true ADC ready for regular measurement
             * @retval false ADC does not ready for regular measurement
             */
            static bool RegularReady();

            /// Discontinuous scans require an external trigger. Each edge converts the specified number of ranks.
            enum class Discontinuous : uint8_t { Disabled, One, Two, Three, Four, Five, Six, Seven, Eight };

            /**
             * @brief Start regular measurement
             * @details Software scans stop at buffer completion. External triggers use
             * circular DMA until StopRegular(), with one scan per edge by default.
             * 
             * @param [in] channels Array with channels
             * @param [out] dataBuffer Storage for one or more complete scans (up to 65535 samples)
             * @param [in] discontinuous Conversions per trigger
             * 
             * @retval true Success measurement
             * @retval false Measurement fail
             */
            static bool StartRegular(std::span<const uint8_t> channels, std::span<uint16_t> dataBuffer, Discontinuous discontinuous = Discontinuous::Disabled);
            /**
             * @brief Start regular measurement
             * 
             * @param [in] channels Channels as initializer_list
             * @param [out] dataBuffer Storage for one or more complete scans (up to 65535 samples)
             * @param [in] discontinuous Conversions per trigger
             * 
             * @retval true Success measurement
             * @retval false Measurement fail
             */
            static bool StartRegular(std::initializer_list<uint8_t> channels, std::span<uint16_t> dataBuffer, Discontinuous discontinuous = Discontinuous::Disabled);

            /**
             * @brief Start regular measurement
             * @details Software scans stop at buffer completion. External triggers use
             * circular DMA until StopRegular(), with one scan per edge by default.
             * 
             * @tparam _Pins Variadic templates with inputs pins
             * @param [out] dataBuffer Storage for one or more complete scans (up to 65535 samples)
             * 
             * @retval true Success measurement
             * @retval false Measurement fail
             */
            template <typename... _Pins>
            static bool StartRegular(std::span<uint16_t> dataBuffer);

            /**
             * @brief Stop regular measurement
             * 
             * @par Returns
             * 	Nothing
             */
            static void StopRegular();

            /**
             * @brief Convert GPIO pin to ADC channel number
             * 
             * @tparam [in] Pin GPIO pin
             * 
             * @returns Appropriate channel number
             */
            template <typename _Pin>
            constexpr static unsigned ChannelNum();

            /**
             * @brief Get error of last operation
             * 
             * @returns Error code
             */
            static AdcError GetError();

            /**
             * @brief Converts measurement result to voltage
             * 
             * @param [in] value Measurement result
             * 
             * @returns Result as voltage in 10E-4 uints
             */
            static unsigned ToVolts(uint16_t value);

            /**
             * @brief Returns ADC source clock frequence
             * 
             * @returns Source clock frequence
             */
            static unsigned ClockFreq();

            /**
             * @brief Returns convertion times (in cycles) for channel
             * 
             * @param [in] channel Target channel
             * 
             * @returns Convertion time (in cycles)
             */
            static unsigned ConvertionTimeCycles(uint8_t channel);

            /**
             * @brief Returns convertion time (in 10us units) for channel
             * 
             * @param [in] channel Target channel
             * 
             * @returns Convertion time (in cycles)
             */
            static unsigned AdcPeriodUs10(uint8_t channel);

            /**
             * @brief Measure temperature from temp channel
             * 
             * @returns Temperature
             */
            static int16_t ReadTemperature();

            /**
             * @brief Dma handler
             * 
             * @param [in] data Data
             * @param [in] size Data size
             * @param [in] success Is dma operation success
             * 
             * @par Returns
             *  Nothing
             */
            static void DmaHandler(void *data, size_t size, bool success);

            /**
             * @brief Adc irq handler
             * 
             * @par Returns
             *  Nothing
             */
            static void IrqHandler();
            
        protected:
            static bool VerifyReady(unsigned);
            static unsigned SampleTimeToReg(unsigned sampleTime);
            static AdcData _adcData;
            inline static volatile AdcError _error = AdcError::NoError;
            static constexpr IRQn_Type Irq = AdcIrq<_ClockCtrl>;
        };
#else
        /**
         * @brief Values shared by every ADC instance
         */
        class AdcCommon : public AdcCalibration
        {
        public:
            using DataT = uint16_t;

            /// Nominal reference voltage, in units of 0.1 mV (3.3 V)
            static const unsigned VRefNominal = 33000;

            /// Maximum number of conversions in one regular sequence
            static const unsigned MaxRegular = 16;

            /// Marks an internal channel that is not wired to the instance
            static const uint8_t NoChannel = 0xFF;

            /// Number of external + internal channels
#if defined(ADC_CHSELR_CHSEL0) && !defined(ADC_CCR_VBATEN)
            static const uint8_t ChannelCount = 18;
#else
            static const uint8_t ChannelCount = 19;
#endif

#if defined(ADC_CFGR1_RES)
            static constexpr unsigned ResolutionPosition = ADC_CFGR1_RES_Pos;
            enum class SampleTime
            {
#if defined(ADC_SMPR_SMPSEL0)
                Cycles1_5, Cycles3_5, Cycles7_5, Cycles12_5, Cycles19_5, Cycles39_5, Cycles79_5, Cycles160_5
#else
                Cycles1_5, Cycles7_5, Cycles13_5, Cycles28_5, Cycles41_5, Cycles55_5, Cycles71_5, Cycles239_5
#endif
            };
            enum class AdcDivider { Div2 = 1, Div4 = 2 };
#elif defined(ADC_CR1_RES)
            static constexpr unsigned ResolutionPosition = ADC_CR1_RES_Pos;
            enum class SampleTime
            {
                Cycles3, Cycles15, Cycles28, Cycles56, Cycles84, Cycles112, Cycles144, Cycles480
            };
            enum class AdcDivider { Div2, Div4, Div6, Div8 };
#else
            static constexpr unsigned ResolutionPosition = ADC_CFGR_RES_Pos;
            enum class SampleTime
            {
                Cycles2_5, Cycles6_5, Cycles12_5, Cycles24_5, Cycles47_5, Cycles92_5, Cycles247_5, Cycles640_5
            };
            enum class AdcDivider { Div1 = 1, Div2 = 2, Div4 = 3 };
#endif
            enum class Resolution
            {
                Bit12 = 0u << ResolutionPosition,
                Bit10 = 1u << ResolutionPosition,
                Bit8 = 2u << ResolutionPosition,
                Bit6 = 3u << ResolutionPosition
            };

            /// Error codes reported by GetError()
            enum class AdcError
            {
                NoError,        ///< No error
                Overflow,       ///< Overrun
                TransferError,  ///< DMA transfer error
                NotReady,       ///< ADC not ready
                ArgumentError,  ///< Invalid channel list or result buffer
                HardwareError   ///< Conversion timeout
            };

        protected:
            inline static uint16_t _vdda = VRefNominal / 10;
        };

        /**
         * @brief Returns ADC channel of a pin from a pin map
         */
        template<typename _Pins, typename Pin>
        constexpr uint8_t AdcPinChannel()
        {
            constexpr int index = _Pins::io_pins::template IndexOf<Pin>;
            static_assert(index >= 0, "Pin is not an input of this ADC");
            return _Pins::channels[index];
        }

        /**
         * @brief Implements one ADC
         *
         * @tparam _Regs ADC registers
         * @tparam _CommonRegs Shared ADC registers
         * @tparam _ClockCtrl ADC clock control
         * @tparam _Pins Pin map: `io_pins` list, `channels` array (channel of each pin) and internal channels
         * @tparam _DmaChannel DMA channel used for regular conversions (or void)
         */
        template<typename _Regs, typename _CommonRegs, typename _ClockCtrl, typename _Pins, typename _DmaChannel>
        class Adc : public AdcCommon, public AdcTriggers<_Regs, _Pins>
        {
            using Triggers = AdcTriggers<_Regs, _Pins>;
            inline static AdcCallbackType _callback = nullptr;
            inline static volatile AdcError _error = AdcError::NoError;

        public:
            /// Internal channels of this instance (NoChannel if not wired)
            static const uint8_t TempSensorChannel = _Pins::TempSensorChannel; ///< VSENSE
            static const uint8_t VBatChannel = _Pins::VBatChannel;             ///< VBAT
            static const uint8_t ReferenceChannel = _Pins::ReferenceChannel;   ///< VREFINT

            /// ADC channel number of a pin
            template<typename Pin>
            static constexpr uint8_t Channel = AdcPinChannel<_Pins, Pin>();

            /**
             * @brief Power up the converter and calibrate it when supported
             *
             * @details
             * Startup delays use the current AHB clock frequency.
             * The first Init() selects the divider for each shared clock domain.
             */
            template<AdcDivider divider = AdcDivider::Div4>
            static void Init();

#if defined(ADC_CR_ADCAL)
            /**
             * @brief Run single-ended calibration
             *
             * @details
             * Must be done with the ADC disabled but the regulator running.
             */
            static void Calibrate();
#endif

#if defined(ADC_JSQR_JL)
            static constexpr uint8_t MaxInjected = 4;

            /// Configure pins first. Keep one result per channel alive until completion or StopInjected().
            /// External triggers repeat until StopInjected(). Callbacks require forwarding the ADC IRQ to IrqHandler().
            static bool StartInjected(std::span<const uint8_t> channels, std::span<uint16_t> data, AdcCallbackType callback = nullptr);
            static bool StartInjected(uint8_t channel);

            /// True when all injected results are ready to read.
            static bool InjectedReady();
            static void StopInjected();

            /// Waits for software conversions. External triggers are polled without blocking.
            /// @returns First sample or UINT16_MAX on error (NotReady if still waiting for a trigger).
            static uint16_t ReadInjected();
            static uint16_t ReadInjected(uint8_t channel);

            template<typename Pin>
            static uint16_t ReadInjected();

            /// Collect into data for this call only. Arm external triggers with StartInjected() first.
            /// Returns NotReady until the next external conversion completes.
            static bool ReadInjected(std::span<const uint8_t> channels, std::span<uint16_t> data);

        private:
            inline static InjectedConversion _injected;
            static uint16_t ReadInjectedInto(std::span<uint16_t> data);
            static uint16_t FinishInjected(std::span<uint16_t> data);

        public:
#endif
            /// Disable the converter
            static void Disable();

            /**
             * @brief Set conversion resolution
             *
             * @param [in] resolution Resolution
             */
            static void SetResolution(Resolution resolution)
            {
                auto& reg = ConfigRegister();
                reg = (reg & ~(3u << ResolutionPosition)) | static_cast<uint32_t>(resolution);
            }

            /**
             * @brief Set sampling time for one channel
             *
             * @note F0 shares one sampling time. G0 shares one per group (external or internal).
             * @param [in] channel Channel number
             * @param [in] sampleTime Sampling time
             */
            static void SetSampleTime(uint8_t channel, SampleTime sampleTime)
            {
                if (channel >= ChannelCount)
                {
                    return;
                }
                SetAdcSampleTime<_Regs>(channel, static_cast<uint32_t>(sampleTime));
            }

            /// Enable the internal reference voltage channel (shared within the common block)
            static void EnableReferenceChannel()
            {
                static_assert(ReferenceChannel != NoChannel, "VREFINT is not connected to this ADC");
                _CommonRegs()->CCR |= ReferenceMask;
            }

            /// Disable the internal reference voltage channel
            static void DisableReferenceChannel()
            {
                _CommonRegs()->CCR &= ~ReferenceMask;
            }

            /// Enable the internal temperature sensor channel (shared within the common block)
            static void EnableTempSensorChannel()
            {
                static_assert(TempSensorChannel != NoChannel, "Temperature sensor is not connected to this ADC");
#if defined(ADC_CCR_TSVREFE)
                if constexpr (TempSensorChannel == VBatChannel)
                {
                    _CommonRegs()->CCR &= ~BatteryMask;
                }
#endif
                _CommonRegs()->CCR |= SensorMask;
            }

            /// Disable the internal temperature sensor channel
            static void DisableTempSensorChannel()
            {
                _CommonRegs()->CCR &= ~SensorMask;
            }

            /// Enable the VBAT monitoring channel (shared within the common block)
            static void EnableVBatChannel()
            {
                static_assert(VBatChannel != NoChannel, "VBAT is not connected to this ADC");
#if defined(ADC_CCR_TSVREFE)
                if constexpr (TempSensorChannel == VBatChannel)
                {
                    _CommonRegs()->CCR &= ~SensorMask;
                }
#endif
                _CommonRegs()->CCR |= BatteryMask;
            }

            /// Disable the VBAT monitoring channel
            static void DisableVBatChannel()
            {
                _CommonRegs()->CCR &= ~BatteryMask;
            }

            /**
             * @brief Configure a pin as an analog ADC input
             *
             * @details
             * Init() does not touch pins: a pin map lists pins shared with other peripherals.
             *
             * @tparam Pin Target pin
             */
            template<typename Pin>
            static void SelectChannelPin()
            {
                static_assert(_Pins::io_pins::template IndexOf<Pin> >= 0, "Pin is not an input of this ADC");
                Pin::Port::Enable();
                Pin::template SetConfiguration<Pin::Port::Configuration::Analog>();
#if defined (GPIO_ASCR_ASC0)
                // STM32L47x/L48x: the pin reaches the ADC only through its analog switch
                reinterpret_cast<GPIO_TypeDef*>(GPIOA_BASE + (Pin::Port::Id - 'A') * (GPIOB_BASE - GPIOA_BASE))->ASCR |= 1u << Pin::Number;
#endif
            }

            /**
             * @brief Convert one channel and return the result
             *
             * @details
             * Stops any active regular scan, starts a single conversion and waits.
             * Returns zero and sets NotReady for a disabled ADC or invalid channel.
             *
             * @param [in] channel Channel number
             *
             * @returns Conversion result
             */
            static DataT SingleConversion(uint8_t channel);

            /**
             * @brief Convert the channel of a pin (switches the pin to analog mode first)
             *
             * @tparam Pin Input pin
             *
             * @returns Conversion result
             */
            template<typename Pin>
            static DataT SingleConversion()
            {
                SelectChannelPin<Pin>();
                return SingleConversion(Channel<Pin>);
            }

            /**
             * @brief Set the callback invoked when a regular sequence completes
             *
             * @param [in] callback Callback
             */
            static void SetRegularCallback(AdcCallbackType callback)
            {
                _callback = callback;
            }

            /**
             * @brief Returns true when a new regular sequence may be started
             *
             * @retval true Ready
             * @retval false Conversion in progress
             */
            static bool RegularReady()
            {
#if defined(ADC_TYPE_2)
                return Enabled() && (_Regs()->CR2 & (ADC_CR2_DMA | ADC_CR2_CONT | ADC_CR2_SWSTART)) == 0;
#elif defined(ADC_TYPE_1)
                return Enabled() && (_Regs()->CR & ADC_CR_ADSTART) == 0;
#endif
            }

            /**
             * @brief Start a continuous, DMA-fed regular sequence
             *
             * @details
             * Each external edge starts one scan. Software start scans continuously. Results are
             * written into @p dataBuffer by circular DMA. Route the DMA interrupt to
             * the channel's IrqHandler() even when no callback is installed.
             * Select the ADC request on DMAMUX when present. CHSELR hardware
             * accepts strictly ascending or strictly descending channel lists only.
             * Configure the input pins with SelectChannelPin() first.
             *
             * @param [in] channels Channel numbers, in conversion order
             * @param [out] dataBuffer Storage for one or more complete scans (up to 65535 samples)
             *
             * @retval true Started
             * @retval false ADC busy or arguments invalid
             */
            static bool StartRegular(std::span<const uint8_t> channels, std::span<DataT> dataBuffer);

            /**
             * @brief Start a continuous, DMA-fed regular sequence
             *
             * @param [in] channels Channel numbers, in conversion order
             * @param [out] dataBuffer Storage for one or more complete scans (up to 65535 samples)
             *
             * @retval true Started
             * @retval false ADC busy or arguments invalid
             */
            static bool StartRegular(std::initializer_list<uint8_t> channels, std::span<DataT> dataBuffer);

            /// Stop the regular sequence
            static void StopRegular();

            /**
             * @brief Returns the last error
             *
             * @returns Error code
             */
            static AdcError GetError()
            {
                if (Overrun())
                {
                    return AdcError::Overflow;
                }

                return _error;
            }

            /**
             * @brief Measure VDDA through VREFINT and its factory calibration
             *
             * @details
             * The result is cached and used by ToVolts() and ReadTemperature()
             * (nominal 3.3 V until the first measurement).
             *
             * @returns VDDA, mV
             */
            static uint16_t MeasureVdda();

            /**
             * @brief Convert a raw result to units of 0.1 mV
             *
             * @details
             * Uses VDDA measured by MeasureVdda(), nominal 3.3 V otherwise.
             *
             * @param [in] value Raw conversion result
             *
             * @returns Voltage, in units of 0.1 mV
             */
            static unsigned ToVolts(DataT value)
            {
                return static_cast<unsigned>(value) * _vdda * 10u / (4095u >> ResolutionShift());
            }

            /**
             * @brief Read the internal temperature sensor, in tenths of a degree
             *
             * @details
             * Uses the factory calibration points stored in system memory
             * at the family-specific calibration voltage.
             * The raw value is scaled to that VDDA using MeasureVdda() result.
             *
             * @returns Temperature in 0.1 degrees Celsius, or zero for missing calibration data
             */
            static int16_t ReadTemperature();

            /**
             * @brief DMA transfer complete handler
             *
             * @param [in] data Data buffer
             * @param [in] size Buffer size
             * @param [in] success Transfer result
             */
            static void DmaHandler(void* data, unsigned size, bool success);

            /// ADC IRQ handler
            static void IrqHandler();

        private:
#if defined(ADC_JSQR_JL)
            static constexpr IRQn_Type Irq = _Pins::Irq;
#endif
            template<unsigned us>
            static void WaitUs();

            static unsigned ResolutionShift()
            {
                return 2 * ((ConfigRegister() >> ResolutionPosition) & 3u);
            }

            static uint32_t ReadInternal(uint8_t channel);

#if defined(ADC_CCR_TSVREFE)
            static constexpr uint32_t ReferenceMask = ADC_CCR_TSVREFE;
            static constexpr uint32_t SensorMask = ADC_CCR_TSVREFE;
            static constexpr uint32_t BatteryMask = ADC_CCR_VBATE;
#elif defined(ADC_CCR_VSENSESEL)
            static constexpr uint32_t ReferenceMask = ADC_CCR_VREFEN;
            static constexpr uint32_t SensorMask = ADC_CCR_VSENSESEL;
            static constexpr uint32_t BatteryMask = ADC_CCR_VBATSEL;
#else
            static constexpr uint32_t ReferenceMask = ADC_CCR_VREFEN;
            static constexpr uint32_t SensorMask = ADC_CCR_TSEN;
#if defined(ADC_CCR_VBATEN)
            static constexpr uint32_t BatteryMask = ADC_CCR_VBATEN;
#else
            static constexpr uint32_t BatteryMask = 0;
#endif
#endif
#if defined(ADC_TYPE_2)
            static bool Enabled() { return _Regs()->CR2 & ADC_CR2_ADON; }
            static bool Overrun() { return _Regs()->SR & ADC_SR_OVR; }
            static volatile uint32_t& ConfigRegister() { return _Regs()->CR1; }

            static void PowerOn()
            {
                _Regs()->CR2 |= ADC_CR2_ADON;
                WaitUs<10>();
            }

            static void StartConversion(bool dma)
            {
                _Regs()->SR = ~(ADC_SR_EOC | ADC_SR_STRT | ADC_SR_OVR);
                const uint32_t trigger = dma ? Triggers::regular : 0;
                uint32_t control = _Regs()->CR2 & ~(ADC_CR2_EXTSEL | ADC_CR2_EXTEN | ADC_CR2_CONT);
                if (dma)
                {
                    _Regs()->CR1 |= ADC_CR1_SCAN;
                    control |= ADC_CR2_DMA | ADC_CR2_DDS | (trigger ? trigger : ADC_CR2_CONT);
                }
                else if (_injected.data.size() < 2)
                {
                    _Regs()->CR1 &= ~ADC_CR1_SCAN;
                }
                _Regs()->CR2 = control;
                if (!trigger)
                {
                    _Regs()->CR2 |= ADC_CR2_SWSTART;
                }
            }
#elif defined(ADC_TYPE_1)
            static bool Enabled() { return _Regs()->CR & ADC_CR_ADEN; }
            static bool Overrun() { return _Regs()->ISR & ADC_ISR_OVR; }
#if defined(ADC_CFGR1_DMAEN)
            static volatile uint32_t& ConfigRegister() { return _Regs()->CFGR1; }
            static constexpr uint32_t DmaEnable = ADC_CFGR1_DMAEN;
            static constexpr uint32_t DmaMode = DmaEnable | ADC_CFGR1_DMACFG;
            static constexpr uint32_t Continuous = ADC_CFGR1_CONT;
            static constexpr uint32_t TriggerMask = ADC_CFGR1_EXTSEL | ADC_CFGR1_EXTEN;
#else
            static volatile uint32_t& ConfigRegister() { return _Regs()->CFGR; }
            static constexpr uint32_t DmaEnable = ADC_CFGR_DMAEN;
            static constexpr uint32_t DmaMode = DmaEnable | ADC_CFGR_DMACFG;
            static constexpr uint32_t Continuous = ADC_CFGR_CONT;
            static constexpr uint32_t TriggerMask = ADC_CFGR_EXTSEL | ADC_CFGR_EXTEN;
#endif
            static void StartConversion(bool dma)
            {
                auto& config = ConfigRegister();
                uint32_t value = config & ~(TriggerMask | Continuous | DmaMode);
                if (dma)
                {
                    value |= DmaMode | (Triggers::regular ? Triggers::regular : Continuous);
                }
                config = value;
                _Regs()->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR;
                _Regs()->CR |= ADC_CR_ADSTART;
            }
#endif
        };
#endif
    } // namespace Private
} // namespace Zhele

#include "impl/adc.h"

#endif //! ZHELE_PLATFORM_STM32_COMMON_ADC_H