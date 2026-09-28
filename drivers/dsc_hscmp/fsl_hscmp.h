/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef FSL_HSCMP_H_
#define FSL_HSCMP_H_

#include "fsl_common.h"

/*!
 * @addtogroup dsc_hscmp_driver
 * @{
 */

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*! @name Driver version */
/*! @{ */
/*! @brief HSCMP driver version 2.0.0. */
#define FSL_HSCMP_DRIVER_VERSION (MAKE_VERSION(2, 0, 0))
/*! @} */

#define HSCMP_RRCR1_RR_CHEN_MASK (HSCMP_RRCR1_RR_CH0EN_MASK | HSCMP_RRCR1_RR_CH1EN_MASK | \
                                  HSCMP_RRCR1_RR_CH2EN_MASK | HSCMP_RRCR1_RR_CH3EN_MASK | \
                                  HSCMP_RRCR1_RR_CH4EN_MASK | HSCMP_RRCR1_RR_CH5EN_MASK | \
                                  HSCMP_RRCR1_RR_CH6EN_MASK | HSCMP_RRCR1_RR_CH7EN_MASK)
#define HSCMP_RRCR1_RR_CHEN_SHIFT (0UL)

/*!
 * @brief HSCMP status falgs mask.
 */
enum _hscmp_status_flags
{
    kHSCMP_OutputRisingEventFlag  = HSCMP_CSR_CFR_MASK,  /*!< Rising-edge on the comparison output has occurred. */
    kHSCMP_OutputFallingEventFlag = HSCMP_CSR_CFF_MASK,  /*!< Falling-edge on the comparison output has occurred. */
    kHSCMP_RoundRobinEventFlag    = HSCMP_CSR_RRF_MASK,  /*!< Round-Robin comparison result changed for a channel. */
    kHSCMP_OutputAssertEventFlag  = HSCMP_CSR_COUT_MASK, /*!< Return the current value of the analog comparator output.
                                                              The flag does not support W1C. */
};

/*!
 * @brief HSCMP interrupt enable/disable mask.
 */
enum _hscmp_interrupt_enable
{
    kHSCMP_OutputRisingInterruptEnable  = HSCMP_IER_CFR_IE_MASK, /*!< Comparator interrupt enable rising. */
    kHSCMP_OutputFallingInterruptEnable = HSCMP_IER_CFF_IE_MASK, /*!< Comparator interrupt enable falling. */
    kHSCMP_RoundRobinInterruptEnable    = HSCMP_IER_RRF_IE_MASK, /*!< Round-Robin interrupt enable: assert when comparison
                                                                       result changes for a channel. */
};

/*!
 * @brief HSCMP hysteresis mode. See chip data sheet to get the actual hystersis
 *        value with each level
 */
typedef enum _hscmp_hysteresis_mode
{
    kHSCMP_HysteresisLevel0 = 0U, /*!< The hard block output has level 0 hysteresis internally. */
    kHSCMP_HysteresisLevel1 = 1U, /*!< The hard block output has level 1 hysteresis internally. */
    kHSCMP_HysteresisLevel2 = 2U, /*!< The hard block output has level 2 hysteresis internally. */
    kHSCMP_HysteresisLevel3 = 3U, /*!< The hard block output has level 3 hysteresis internally. */
    kHSCMP_HysteresisLevel4 = 4U, /*!< The hard block output has level 4 hysteresis internally. */
    kHSCMP_HysteresisLevel5 = 5U, /*!< The hard block output has level 5 hysteresis internally. */
    kHSCMP_HysteresisLevel6 = 6U, /*!< The hard block output has level 6 hysteresis internally. */
    kHSCMP_HysteresisLevel7 = 7U, /*!< The hard block output has level 7 hysteresis internally. */
} hscmp_hysteresis_mode_t;

/*!
 * @brief Functional clock source selection for HSCMP.
 */
typedef enum _hscmp_func_clock
{
    kHSCMP_FuncClockSource0 = 0U, /*!< Select functional clock source 0. */
    kHSCMP_FuncClockSource1 = 1U, /*!< Select functional clock source 1. */
    kHSCMP_FuncClockSource2 = 2U, /*!< Select functional clock source 2. */
    kHSCMP_FuncClockSource3 = 3U, /*!< Select functional clock source 3. */
} hscmp_func_clock_t;

/*!
 * @brief HSCMP window COUT event select for closing the window.
 */
typedef enum _hscmp_window_event_select
{
    kHSCMP_WindowEventRisingEdge  = 0U, /*!< Rising edge of COUT can close the window. */
    kHSCMP_WindowEventFallingEdge = 1U, /*!< Falling edge of COUT can close the window. */
    kHSCMP_WindowEventBothEdges   = 2U, /*!< Both edges of COUT can close the window. */
} hscmp_window_event_select_t;

/*!
 * @brief Round-Robin fixed port selection (RRCR1.FIXP).
 */
typedef enum _hscmp_roundrobin_fixed_port
{
    kHSCMP_RoundRobinFixedPlusPort  = 0U, /*!< Fix the Plus port; sweep only the Minus port inputs. */
    kHSCMP_RoundRobinFixedMinusPort = 1U, /*!< Fix the Minus port; sweep only the Plus port inputs. */
} hscmp_roundrobin_fixed_port_t;

/*!
 * @brief Round-Robin channel bitmask.
 *
 * Use OR combinations of these values for:
 * - @ref hscmp_roundrobin_config_t::u32ChannelEnableMask (RRCR1 channel enables)
 * - @ref HSCMP_SetRoundRobinPresetState  (RRCSR preset comparison results)
 * - @ref HSCMP_GetRoundRobinLastResult   (RRCSR last comparison results)
 * - @ref HSCMP_GetRoundRobinChannelFlags (RRSR channel-changed flags)
 * - @ref HSCMP_ClearRoundRobinChannelFlags (RRSR clear flags)
 */
typedef enum _hscmp_roundrobin_channel_mask
{
    kHSCMP_RoundRobinChannel0Mask  = (1UL << 0UL), /*!< Channel 0 mask. */
    kHSCMP_RoundRobinChannel1Mask  = (1UL << 1UL), /*!< Channel 1 mask. */
    kHSCMP_RoundRobinChannel2Mask  = (1UL << 2UL), /*!< Channel 2 mask. */
    kHSCMP_RoundRobinChannel3Mask  = (1UL << 3UL), /*!< Channel 3 mask. */
    kHSCMP_RoundRobinChannel4Mask  = (1UL << 4UL), /*!< Channel 4 mask. */
    kHSCMP_RoundRobinChannel5Mask  = (1UL << 5UL), /*!< Channel 5 mask. */
    kHSCMP_RoundRobinChannel6Mask  = (1UL << 6UL), /*!< Channel 6 mask. */
    kHSCMP_RoundRobinChannel7Mask  = (1UL << 7UL), /*!< Channel 7 mask. */
} hscmp_roundrobin_channel_mask_t;

/*!
 * @brief Round-Robin trigger source selection.
 */
typedef enum _hscmp_roundrobin_trig_sel
{
    kHSCMP_RoundRobinExternalTrigger = 0U, /*!< External trigger drives round-robin scanning. */
    kHSCMP_RoundRobinInternalTrigger = 1U, /*!< Internal trigger drives round-robin scanning. */
} hscmp_roundrobin_trig_sel_t;

/*!
 * @brief Round-Robin sampling clock source selection.
 */
typedef enum _hscmp_roundrobin_clk_sel
{
    kHSCMP_RoundRobinClockSource0 = 0U, /*!< Round-Robin clock source 0. */
    kHSCMP_RoundRobinClockSource1 = 1U, /*!< Round-Robin clock source 1. */
    kHSCMP_RoundRobinClockSource2 = 2U, /*!< Round-Robin clock source 2. */
    kHSCMP_RoundRobinClockSource3 = 3U, /*!< Round-Robin clock source 3. */
} hscmp_roundrobin_clk_sel_t;

/*!
 * @brief Configures the round-robin comparison mode.
 *
 * This sub-configuration is embedded in @ref hscmp_config_t and applied by @ref HSCMP_Init
 * through @ref HSCMP_ConfigRoundRobin.
 */
typedef struct _hscmp_roundrobin_config
{
    bool bEnableRoundRobin;       /*!< Enable round-robin mode. */
    uint8_t u8SampleClockCount;   /*!< Number of sample clocks after mux switch before sampling (0-3). */
    uint8_t u8InitDelayModulus;   /*!< Initialization delay modulus in bus clock cycles (1-63; 0 means 63). */
    hscmp_roundrobin_fixed_port_t eFixedPort; /*!< Fixed port select: sweeps Minus inputs or Plus inputs. */
    uint8_t u8FixedChannel;       /*!< Fixed channel select (0-7). */
    uint32_t u32ChannelEnableMask; /*!< Bitmask of channels enabled for round-robin scanning.
                                       Use OR combinations of @ref hscmp_roundrobin_channel_mask_t values. */
    bool bEnableRRTimer;          /*!< Enable the round-robin internal timer to auto-trigger scanning (RRCR2). */
    uint32_t u32TimerReloadValue; /*!< Timer reload value in bus clock cycles (28-bit, valid range 0-0x0FFFFFFFUL). */
    hscmp_roundrobin_trig_sel_t eTriggerSelect; /*!< Round-Robin trigger source select. */
    hscmp_roundrobin_clk_sel_t eRRClockSel;     /*!< Round-Robin sampling clock source select. */
    uint8_t u8SampleCount;        /*!< Number of samples for one channel. */
    uint8_t u8SampleThreshold;    /*!< For one channel, when (RR_SAMPLE_THRESHOLD+1) sample results are "1",
                                       the final result is "1"; otherwise the final result is "0".
                                       This value must not be larger than u8SampleCount. */
} hscmp_roundrobin_config_t;

/*!
 * @brief Configures HSCMP window mode.
 *
 * This sub-configuration is embedded in @ref hscmp_config_t and applied by @ref HSCMP_Init
 * through @ref HSCMP_ConfigWindow.
 *
 * @note Window mode and Sampling mode are mutually exclusive in hardware. Whenever window mode is
 * enabled (WINDOW_EN = 1), SAMPLE_EN is always 0; the two cannot be set at the same time. Per the
 * reference manual, if both WINDOW_EN and SAMPLE_EN are written to 1 only SAMPLE_EN takes effect.
 * Therefore the filter's bEnableSample (SAMPLE_EN) must be left false when using window mode.
 */
typedef struct _hscmp_window_config
{
    bool bEnableWindowMode;          /*!< Enable window mode. When true, COUTA is clocked by bus clock when WINDOW=1.
                                          When window mode is enabled, SAMPLE_EN is always 0 (see the note above). */
    bool bEnableWindowInvert;        /*!< Invert the WINDOW/SAMPLE input signal. */
    bool bEnableWindowCloseByEvent;  /*!< Allow a COUT edge event (selected by eWindowEventSelect) to close window. */
    hscmp_window_event_select_t eWindowEventSelect; /*!< COUT edge event that can close the window. Only effective when
                                                          bEnableWindowCloseByEvent is true. */
    bool bEnableCoutaOwenMode;       /*!< Enable COUTA output-override mode: COUTA is defined by bCoutaOwLevel when the
                                          window is closed instead of holding the last sampled value. */
    bool bCoutaOwLevel;              /*!< COUTA output level while window is closed (when bEnableCoutaOwenMode is true).
                                          false=0, true=1. */
} hscmp_window_config_t;

/*!
 * @brief Configure the filter.
 *
 * This sub-configuration is embedded in @ref hscmp_config_t and applied by @ref HSCMP_Init
 * through @ref HSCMP_ConfigFilter.
 *
 * @note The filter settings here drive the Continuous, Sampled (non-filtered) and Sampled/Filtered
 * modes, all of which require WINDOW_EN = 0. Window mode and these sampling/filter modes are
 * mutually exclusive in hardware, so whenever any continuous/sampled/filtered configuration is used
 * WINDOW_EN is always 0 (window mode must stay disabled).
 */
typedef struct _hscmp_filter_config
{
    bool bEnableSample;         /*!< Sampling clock source select (CCR1.SAMPLE_EN). It selects which clock samples
                                     the comparator output; it does not by itself enable or disable the filter.
                                     - true:  the external SAMPLE pin provides the sampling clock.
                                              u8FilterSamplePeriod is then ignored (the external signal defines the
                                              sampling period), while u8FilterSampleCount still sets how many samples
                                              are required.
                                     - false: an internal sampling clock is used, whose period is set by
                                              u8FilterSamplePeriod. */
    uint8_t u8FilterSampleCount;  /*!< Filter Sample Count (CCR1.FILT_CNT): number of consecutive samples that must
                                       agree before the filtered output COUT updates. Available range is 1-7. This is
                                       the master switch of the filter: a value of 0 bypasses the filter entirely
                                       (COUT = COUTA), in which case bEnableSample and u8FilterSamplePeriod have no
                                       effect. */
    uint8_t u8FilterSamplePeriod; /*!< Filter Sample Period (CCR1.FILT_PER): divider applied to the bus clock to
                                       generate the internal sampling clock. Available range is 0-255. It is only
                                       meaningful when the filter is enabled (u8FilterSampleCount != 0) and the 
                                       internal sampling clock is used (bEnableSample is false); otherwise it is
                                       ignored. */
} hscmp_filter_config_t;

/*!
 * @brief configure the internal DAC.
 *
 * This sub-configuration is embedded in @ref hscmp_config_t and applied by @ref HSCMP_Init
 * through @ref HSCMP_ConfigDAC. The internal DAC is enabled or disabled by the bEnableDac
 * structure member rather than by passing a NULL configuration.
 */
typedef struct _hscmp_dac_config
{
    bool bEnableDac;              /*!< Enable or disable the internal DAC. */
    uint8_t u8DacValue;           /*!< Value for the DAC Output Voltage. Available range is 0-255.
                                       DAC output formula: DACO = (Vin / 256) * DAC_DATA. */
} hscmp_dac_config_t;

/*!
 * @brief Configures the comparator.
 *
 * The filter, window, round-robin, DAC, input-channel and interrupt configurations are embedded
 * here and applied by @ref HSCMP_Init.
 */
typedef struct _hscmp_config
{
    bool bEnableComparator;    /*!< Decide whether to enable the comparator. */
    bool bEnableStopMode;      /*!< Decide whether to enable the comparator when in STOP modes. */
    bool bEnableDma;           /*!< Decide whether to enable the DMA request for rising/falling events. */
    bool bEnableOutputPin;     /*!< Decide whether to enable the comparator is available in selected pin. */
    bool bUseUnfilteredOutput; /*!< Decide whether to use unfiltered output. */
    bool bEnableInvertOutput;  /*!< Decide whether to inverts the comparator output. */
    hscmp_hysteresis_mode_t eHysteresisMode; /*!< HSCMP hysteresis mode. */
    hscmp_func_clock_t eFuncClockSel;        /*!< Functional clock source for the comparator core. */
    uint32_t u32PositiveChannel; /*!< Positive side Analog Mux input channel number. Available range is 0-7. */
    uint32_t u32NegativeChannel; /*!< Negative side Analog Mux input channel number. Available range is 0-7. */
    uint32_t u32InterruptMask;   /*!< Interrupts to enable. OR combinations of @ref _hscmp_interrupt_enable values. */
    hscmp_filter_config_t sFilterConfig;         /*!< Filter configuration. */
    hscmp_window_config_t sWindowConfig;         /*!< Window mode configuration. */
    hscmp_roundrobin_config_t sRoundRobinConfig; /*!< Round-robin comparison mode configuration. */
    hscmp_dac_config_t sDacConfig;               /*!< Internal DAC configuration. */
} hscmp_config_t;

/*******************************************************************************
 * API
 ******************************************************************************/

/*!
 * @name Initialization
 * @{
 */
/*!
 * @brief Get instance number for HSCMP module.
 *
 * @param base HSCMP peripheral base address
 * @return Instance number if valid base address is provided, otherwise returns 0xFFFFFFFF
 */
uint32_t HSCMP_GetInstance(HSCMP_Type *base);

/*!
 * @brief Initialize the HSCMP
 *
 * This function initializes the HSCMP module. The operations included are:
 * - Enabling the clock for HSCMP module.
 * - Configuring the comparator.
 * - Enabling the HSCMP module optionally.
 * @note For some devices, multiple HSCMP instance share the same clock gate. In this case, to enable the clock for
 * any instance enables all the HSCMPs. Check the chip reference manual for the clock assignment of the HSCMP.
 *
 * @param base HSCMP peripheral base address.
 * @param config Pointer to "hscmp_config_t" structure.
 */
void HSCMP_Init(HSCMP_Type *base, const hscmp_config_t *config);

/*!
 * @brief De-initializes the HSCMP module.
 *
 * This function de-initializes the HSCMP module. The operations included are:
 * - Disabling the HSCMP module.
 * - Disabling the clock for HSCMP module.
 *
 * This function disables the clock for the HSCMP.
 * @note For some devices, multiple HSCMP instance shares the same clock gate. In this case, before disabling the
 * clock for the HSCMP, ensure that all the HSCMP instances are not used.
 *
 * @param base HSCMP peripheral base address.
 */
void HSCMP_Deinit(HSCMP_Type *base);

/*!
 * @brief Gets an available pre-defined settings for the comparator's configuration.
 *
 * This function initializes the comparator configuration structure to these default values:
 * @code
 *   config->bEnableComparator    = true;
 *   config->bEnableStopMode      = false;
 *   config->bEnableOutputPin     = false;
 *   config->bUseUnfilteredOutput = false;
 *   config->bEnableInvertOutput  = false;
 *   config->eHysteresisMode      = kHSCMP_HysteresisLevel0;
 *   config->eFuncClockSel        = kHSCMP_FuncClockSource0;
 * @endcode
 * @param config Pointer to "hscmp_config_t" structure.
 */
void HSCMP_GetDefaultConfig(hscmp_config_t *config);

/*!
 * @brief Enable the HSCMP module.
 *
 * @param base HSCMP peripheral base address.
 */
static inline void HSCMP_Enable(HSCMP_Type *base)
{
    base->CCR0 |= HSCMP_CCR0_CMP_EN_MASK;
}

/*!
 * @brief Disable the HSCMP module.
 *
 * @param base HSCMP peripheral base address.
 */
static inline void HSCMP_Disable(HSCMP_Type *base)
{
    base->CCR0 &= ~HSCMP_CCR0_CMP_EN_MASK;
}

/*!
 * @brief Enable the DMA request for rising/falling events.
 *        Normally, the HSCMP generates a CPU interrupt if there is a rising/falling event. When
 *        DMA support is enabled and the rising/falling interrupt is enabled, the rising/falling
 *        event forces a DMA transfer request rather than a CPU interrupt instead.
 *
 * @param base HSCMP peripheral base address.
 */
static inline void HSCMP_EnableDMA(HSCMP_Type *base)
{
    base->CCR1 |= HSCMP_CCR1_DMA_EN_MASK;
}

/*!
 * @brief Disable the DMA request for rising/falling events.
 *
 * @param base HSCMP peripheral base address.
 */
static inline void HSCMP_DisableDMA(HSCMP_Type *base)
{
    base->CCR1 &= ~HSCMP_CCR1_DMA_EN_MASK;
}

/*!
 * @brief Enable window mode. When any windowed mode is active, COUTA is clocked by
 *        the bus clock whenever WINDOW = 1. The last latched value is held when WINDOW = 0.
 *        The optionally inverted comparator output COUT_RAW is sampled on every bus clock
 *        when WINDOW=1 to generate COUTA.
 *
 * @param base HSCMP peripheral base address.
 */
static inline void HSCMP_EnableWindowMode(HSCMP_Type *base)
{
    base->CCR1 |= HSCMP_CCR1_WINDOW_EN_MASK;
}

/*!
 * @brief Disable window mode.
 *
 * @param base HSCMP peripheral base address.
 */
static inline void HSCMP_DisableWindowMode(HSCMP_Type *base)
{
    base->CCR1 &= ~HSCMP_CCR1_WINDOW_EN_MASK;
}

/*!
 * @brief Select the input channels for HSCMP. This function determines which input
 *        is selected for the negative and positive Analog Mux.
 *
 * @param base HSCMP peripheral base address.
 * @param u32PositiveChannel Positive side Analog Mux input channel number. Available range is 0-7.
 * @param u32NegativeChannel Negative side Analog Mux input channel number. Available range is 0-7.
 */
void HSCMP_SetInputChannels(HSCMP_Type *base, uint32_t u32PositiveChannel, uint32_t u32NegativeChannel);

/*!
 * @brief Configure the window mode with full control over all window-related options.
 *
 * This function configures CCR1 window-related bits: WINDOW_EN, WINDOW_INV, WINDOW_CLS,
 * EVT_SEL, COUTA_OWEN, and COUTA_OW.
 *
 * @param base   HSCMP peripheral base address.
 * @param config Pointer to @ref hscmp_window_config_t structure.
 */
void HSCMP_ConfigWindow(HSCMP_Type *base, const hscmp_window_config_t *config);

/*!
 * @brief Configures the filter.
 *
 * @param base HSCMP peripheral base address.
 * @param config Pointer to "hscmp_filter_config_t" structure.
 */
void HSCMP_ConfigFilter(HSCMP_Type *base, const hscmp_filter_config_t *config);

/*!
 * @brief Configure the internal DAC module.
 *
 * @param base HSCMP peripheral base address.
 * @param config Pointer to "hscmp_dac_config_t" structure.
 */
void HSCMP_ConfigDAC(HSCMP_Type *base, const hscmp_dac_config_t *config);

/*!
 * @brief Dynamically update the DAC output voltage.
 *
 * DAC output formula: DACO = (Vin / 256) * DAC_DATA.
 *
 * @param base  HSCMP peripheral base address.
 * @param value New DAC output voltage code. Available range is 0-255.
 */
static inline void HSCMP_SetDACValue(HSCMP_Type *base, uint8_t value)
{
    uint32_t tmp32 = base->DCR;
    tmp32 &= ~HSCMP_DCR_DAC_DATA_MASK;
    tmp32 |= HSCMP_DCR_DAC_DATA(value);
    base->DCR = tmp32;
}

/*! @name Round Robin
 * @{
 */

/*!
 * @brief Configure the round-robin comparison mode.
 *
 * This function configures RRCR0, RRCR1, and RRCR2 registers.
 *
 * @param base   HSCMP peripheral base address.
 * @param config Pointer to @ref hscmp_roundrobin_config_t structure.
 */
void HSCMP_ConfigRoundRobin(HSCMP_Type *base, const hscmp_roundrobin_config_t *config);

/*!
 * @brief Get the round-robin last comparison results for each channel.
 *
 * Returns the RRCSR register. Each bit[n] reflects the latest comparison output for channel n
 * after the round-robin sweep. Use @ref hscmp_roundrobin_channel_mask_t to decode the result.
 *
 * @param base HSCMP peripheral base address.
 * @return Bitmask of last comparison results. See @ref hscmp_roundrobin_channel_mask_t.
 */
static inline uint32_t HSCMP_GetRoundRobinLastResult(HSCMP_Type *base)
{
    return base->RRCSR;
}

/*!
 * @brief Set the round-robin preset comparison state for each channel.
 *
 * Writes the RRCSR register to set the reference comparison results. The hardware compares each
 * new sweep result against this preset; if a channel result differs, the corresponding flag in
 * RRSR is set. Call this before enabling round-robin to establish the initial reference state.
 * Use @ref hscmp_roundrobin_channel_mask_t values.
 *
 * @param base HSCMP peripheral base address.
 * @param mask Bitmask of channels whose preset comparison output is high (1).
 *             See @ref hscmp_roundrobin_channel_mask_t.
 */
static inline void HSCMP_SetRoundRobinPresetState(HSCMP_Type *base, uint32_t mask)
{
    base->RRCSR = mask & 0xFFUL;
}

/*!
 * @brief Get the round-robin channel changed flags.
 *
 * Returns the RRSR register. A flag bit is set when the comparison result for that channel
 * differs from the previous round. Use @ref hscmp_roundrobin_channel_mask_t to decode.
 *
 * @param base HSCMP peripheral base address.
 * @return Bitmask of channel-changed flags. See @ref hscmp_roundrobin_channel_mask_t.
 */
static inline uint32_t HSCMP_GetRoundRobinChannelFlags(HSCMP_Type *base)
{
    return base->RRSR;
}

/*!
 * @brief Clear the round-robin channel changed flags.
 *
 * @param base HSCMP peripheral base address.
 * @param mask Bitmask of flags to clear. See @ref hscmp_roundrobin_channel_mask_t.
 */
static inline void HSCMP_ClearRoundRobinChannelFlags(HSCMP_Type *base, uint32_t mask)
{
    base->RRSR = mask;
}

/*! @} */

/*!
 * @brief Enable the interrupts.
 *
 * @param base HSCMP peripheral base address.
 * @param mask Mask value for interrupts. See "_hscmp_interrupt_enable".
 */
static inline void HSCMP_EnableInterrupts(HSCMP_Type *base, uint32_t mask)
{
    base->IER |= mask;
}

/*!
 * @brief Disable the interrupts.
 *
 * @param base HSCMP peripheral base address.
 * @param mask Mask value for interrupts. See "_hscmp_interrupt_enable".
 */
static inline void HSCMP_DisableInterrupts(HSCMP_Type *base, uint32_t mask)
{
    base->IER &= ~mask;
}

/*!
 * @brief Get the HSCMP status flags.
 *
 * @param base HSCMP peripheral base address.
 *
 * @return Mask value for the asserted flags. See "_hscmp_status_flags".
 */
static inline uint32_t HSCMP_GetStatusFlags(HSCMP_Type *base)
{
    return base->CSR;
}

/*!
 * @brief Clear the HSCMP status flags
 *
 * @param base HSCMP peripheral base address.
 * @param mask Mask value for the flags. See "_hscmp_status_flags".
 */
static inline void HSCMP_ClearStatusFlags(HSCMP_Type *base, uint32_t mask)
{
    base->CSR = mask;
}

/*! @} */

/*! @} */

#endif /* FSL_HSCMP_H_ */
