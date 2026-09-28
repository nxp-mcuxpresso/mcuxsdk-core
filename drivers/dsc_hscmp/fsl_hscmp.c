/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_hscmp.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/* Component ID definition, used by tools. */
#ifndef FSL_COMPONENT_ID
#define FSL_COMPONENT_ID "platform.drivers.hscmp"
#endif

#if defined(HSCMP_RSTS)
#define HSCMP_RESETS_ARRAY HSCMP_RSTS
#endif

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Variables
 ******************************************************************************/
/*! @brief Pointers to HSCMP bases for each instance. */
static HSCMP_Type *const s_hscmpBases[] = HSCMP_BASE_PTRS;

#if !(defined(FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL) && FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL)
/*! @brief Pointers to HSCMP clocks for each instance. */
static const clock_ip_name_t s_hscmpClocks[] = HSCMP_CLOCKS;
#endif /* FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL */

#if defined(HSCMP_RESETS_ARRAY)
/* Reset array */
static const reset_ip_name_t s_hscmpResets[] = HSCMP_RESETS_ARRAY;
#endif

/*******************************************************************************
 * Codes
 ******************************************************************************/
/*!
 * @brief Get instance number for HSCMP module.
 *
 * @param base HSCMP peripheral base address
 * @return Instance number if valid base address is provided, otherwise returns 0xFFFFFFFF
 */
uint32_t HSCMP_GetInstance(HSCMP_Type *base)
{
    uint32_t instance;

    /* Find the instance index from base address mappings. */
    for (instance = 0; instance < ARRAY_SIZE(s_hscmpBases); instance++)
    {
        if (MSDK_REG_NONSECURE_ADDR(s_hscmpBases[instance]) == MSDK_REG_NONSECURE_ADDR(base))
        {
            break;
        }
    }

    if (instance == ARRAY_SIZE(s_hscmpBases))
    {
        instance = 0xFFFFFFFFUL; /* Return 0xFFFFFFFF if invalid base address is provided. */
    }

    return instance;
}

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
void HSCMP_Init(HSCMP_Type *base, const hscmp_config_t *config)
{
    assert(config != NULL);

    uint32_t u32Reg;
    uint32_t u32Instance = HSCMP_GetInstance(base);

    if (u32Instance >= ARRAY_SIZE(s_hscmpBases))
    {
        /* Invalid instance, do not attempt to initialize */
        return;
    }

#if !(defined(FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL) && FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL)
    /* Enable the clock. */
    CLOCK_EnableClock(s_hscmpClocks[u32Instance]);
#endif /* FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL */

#if defined(HSCMP_RESETS_ARRAY)
    RESET_ReleasePeripheralReset(s_hscmpResets[u32Instance]);
#endif

    /* CCR0 register, disable comparator. */
    u32Reg = base->CCR0;
    u32Reg &= ~(HSCMP_CCR0_CMP_STOP_EN_MASK | HSCMP_CCR0_CMP_EN_MASK);
    u32Reg |= config->bEnableStopMode ? HSCMP_CCR0_CMP_STOP_EN_MASK : 0UL;
    base->CCR0 = u32Reg;

    /* CCR1 register. */
    u32Reg = base->CCR1;
    u32Reg &= ~(HSCMP_CCR1_COUT_PEN_MASK | HSCMP_CCR1_COUT_SEL_MASK | HSCMP_CCR1_COUT_INV_MASK |
                HSCMP_CCR1_FUNC_CLK_SEL_MASK | HSCMP_CCR1_DMA_EN_MASK);
    u32Reg |= config->bEnableOutputPin ? HSCMP_CCR1_COUT_PEN_MASK : 0UL;
    u32Reg |= config->bUseUnfilteredOutput ? HSCMP_CCR1_COUT_SEL_MASK : 0UL;
    u32Reg |= config->bEnableInvertOutput ? HSCMP_CCR1_COUT_INV_MASK : 0UL;
    u32Reg |= config->bEnableDma ? HSCMP_CCR1_DMA_EN_MASK : 0UL;
    u32Reg |= HSCMP_CCR1_FUNC_CLK_SEL(config->eFuncClockSel);
    base->CCR1 = u32Reg;

    /* CCR2 register. */
    u32Reg = base->CCR2;
    u32Reg &= ~HSCMP_CCR2_HYSTCTR_MASK;
    u32Reg |= HSCMP_CCR2_HYSTCTR(config->eHysteresisMode);
    base->CCR2 = u32Reg;

    /* Apply the filter, window, round-robin, DAC, input-channel and interrupt configurations. */
    HSCMP_ConfigFilter(base, &config->sFilterConfig);
    HSCMP_ConfigWindow(base, &config->sWindowConfig);
    HSCMP_ConfigRoundRobin(base, &config->sRoundRobinConfig);
    HSCMP_ConfigDAC(base, &config->sDacConfig);
    HSCMP_SetInputChannels(base, config->u32PositiveChannel, config->u32NegativeChannel);
    HSCMP_EnableInterrupts(base, config->u32InterruptMask);

    /* Enable the HSCMP module optionally. */
    if (config->bEnableComparator)
    {
        base->CCR0 |= HSCMP_CCR0_CMP_EN_MASK;
    }
    else
    {
        base->CCR0 &= ~HSCMP_CCR0_CMP_EN_MASK;
    }
}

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
void HSCMP_Deinit(HSCMP_Type *base)
{
    uint32_t instance = HSCMP_GetInstance(base);

    if (instance >= ARRAY_SIZE(s_hscmpBases))
    {
        /* Invalid instance, do not attempt to initialize */
        return;
    }

#if !(defined(FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL) && FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL)
    /* Disable the clock. */
    CLOCK_DisableClock(s_hscmpClocks[instance]);
#endif /* FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL */

#if defined(HSCMP_RESETS_ARRAY)
    RESET_PeripheralReset(s_hscmpResets[instance]);
#endif
}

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
void HSCMP_GetDefaultConfig(hscmp_config_t *config)
{
    assert(config != NULL);

    /* Initializes the configure structure to zero. */
    (void)memset(config, 0, sizeof(*config));

    config->bEnableComparator    = true;
    config->bEnableStopMode      = false;
    config->bEnableOutputPin     = false;
    config->bUseUnfilteredOutput = false;
    config->bEnableInvertOutput  = false;
    config->eHysteresisMode      = kHSCMP_HysteresisLevel0;
    config->eFuncClockSel        = kHSCMP_FuncClockSource0;
    config->u32PositiveChannel   = 0UL;
    config->u32NegativeChannel   = 0UL;
    config->u32InterruptMask     = 0UL;

    /* Filter sub-configuration. */
    config->sFilterConfig.bEnableSample       = false;
    config->sFilterConfig.u8FilterSampleCount = 0U;
    config->sFilterConfig.u8FilterSamplePeriod = 0U;

    /* Window sub-configuration. */
    config->sWindowConfig.bEnableWindowMode         = false;
    config->sWindowConfig.bEnableWindowInvert       = false;
    config->sWindowConfig.bEnableWindowCloseByEvent = false;
    config->sWindowConfig.eWindowEventSelect        = kHSCMP_WindowEventRisingEdge;
    config->sWindowConfig.bEnableCoutaOwenMode      = false;
    config->sWindowConfig.bCoutaOwLevel             = false;

    /* Round-robin sub-configuration. */
    config->sRoundRobinConfig.bEnableRoundRobin    = false;
    config->sRoundRobinConfig.u8SampleClockCount   = 0U;
    config->sRoundRobinConfig.u8InitDelayModulus   = 0U;
    config->sRoundRobinConfig.eFixedPort           = kHSCMP_RoundRobinFixedPlusPort;
    config->sRoundRobinConfig.u8FixedChannel       = 0U;
    config->sRoundRobinConfig.u32ChannelEnableMask = 0UL;
    config->sRoundRobinConfig.bEnableRRTimer       = false;
    config->sRoundRobinConfig.u32TimerReloadValue  = 0UL;
    config->sRoundRobinConfig.eTriggerSelect       = kHSCMP_RoundRobinExternalTrigger;
    config->sRoundRobinConfig.eRRClockSel          = kHSCMP_RoundRobinClockSource0;
    config->sRoundRobinConfig.u8SampleCount        = 0U;
    config->sRoundRobinConfig.u8SampleThreshold    = 0U;

    /* DAC sub-configuration. */
    config->sDacConfig.bEnableDac = false;
    config->sDacConfig.u8DacValue = 0U;
}

/*!
 * @brief Select the input channels for HSCMP. This function determines which input
 *        is selected for the negative and positive Analog Mux.
 *
 * @param base HSCMP peripheral base address.
 * @param u32PositiveChannel Positive side Analog Mux input channel number. Available range is 0-7.
 * @param u32NegativeChannel Negative side Analog Mux input channel number. Available range is 0-7.
 */
void HSCMP_SetInputChannels(HSCMP_Type *base, uint32_t u32PositiveChannel, uint32_t u32NegativeChannel)
{
    uint32_t u32Reg;

    u32Reg = base->CCR2;
    u32Reg &= ~(HSCMP_CCR2_PSEL_MASK | HSCMP_CCR2_MSEL_MASK);
    u32Reg |= HSCMP_CCR2_PSEL(u32PositiveChannel);
    u32Reg |= HSCMP_CCR2_MSEL(u32NegativeChannel);
    base->CCR2 = u32Reg;
}

/*!
 * @brief Configure the window mode with full control over all window-related options.
 *
 * Configures CCR1 window-related bits: WINDOW_EN, WINDOW_INV, WINDOW_CLS, EVT_SEL,
 * COUTA_OWEN, and COUTA_OW. All other CCR1 bits are preserved.
 *
 * @param base   HSCMP peripheral base address.
 * @param config Pointer to "hscmp_window_config_t" structure.
 */
void HSCMP_ConfigWindow(HSCMP_Type *base, const hscmp_window_config_t *config)
{
    assert(config != NULL);

    uint32_t u32Reg;

    u32Reg = base->CCR1;
    u32Reg &= ~(HSCMP_CCR1_WINDOW_EN_MASK | HSCMP_CCR1_WINDOW_INV_MASK | HSCMP_CCR1_WINDOW_CLS_MASK |
                HSCMP_CCR1_EVT_SEL_MASK | HSCMP_CCR1_COUTA_OWEN_MASK | HSCMP_CCR1_COUTA_OW_MASK);

    u32Reg |= config->bEnableWindowMode ? HSCMP_CCR1_WINDOW_EN_MASK : 0UL;
    u32Reg |= config->bEnableWindowInvert ? HSCMP_CCR1_WINDOW_INV_MASK : 0UL;
    u32Reg |= config->bEnableWindowCloseByEvent ? HSCMP_CCR1_WINDOW_CLS_MASK : 0UL;
    u32Reg |= HSCMP_CCR1_EVT_SEL(config->eWindowEventSelect);
    u32Reg |= config->bEnableCoutaOwenMode ? HSCMP_CCR1_COUTA_OWEN_MASK : 0UL;
    u32Reg |= config->bCoutaOwLevel ? HSCMP_CCR1_COUTA_OW_MASK : 0UL;

    base->CCR1 = u32Reg;
}

/*!
 * @brief Configures the filter.
 *
 * @param base HSCMP peripheral base address.
 * @param config Pointer to "hscmp_filter_config_t" structure.
 */
void HSCMP_ConfigFilter(HSCMP_Type *base, const hscmp_filter_config_t *config)
{
    assert(config != NULL);

    uint32_t u32Reg;

    u32Reg = base->CCR1;
    u32Reg &= ~(HSCMP_CCR1_FILT_PER_MASK | HSCMP_CCR1_FILT_CNT_MASK | HSCMP_CCR1_SAMPLE_EN_MASK);
    u32Reg |= config->bEnableSample ? HSCMP_CCR1_SAMPLE_EN_MASK : 0UL;
    u32Reg |= HSCMP_CCR1_FILT_PER(config->u8FilterSamplePeriod);
    u32Reg |= HSCMP_CCR1_FILT_CNT(config->u8FilterSampleCount);
    base->CCR1 = u32Reg;
}

/*!
 * @brief Configure the internal DAC module.
 *
 * @param base HSCMP peripheral base address.
 * @param config Pointer to "hscmp_dac_config_t" structure.
 */
void HSCMP_ConfigDAC(HSCMP_Type *base, const hscmp_dac_config_t *config)
{
    assert(config != NULL);

    uint32_t u32Reg;

    u32Reg = base->DCR;
    u32Reg &= ~(HSCMP_DCR_DAC_EN_MASK | HSCMP_DCR_DAC_DATA_MASK);
    u32Reg |= HSCMP_DCR_DAC_DATA(config->u8DacValue);
    u32Reg |= config->bEnableDac ? HSCMP_DCR_DAC_EN_MASK : 0UL;
    base->DCR = u32Reg;
}

/*!
 * @brief Configure the round-robin comparison mode.
 *
 * Configures RRCR0 (enable, sample clocks, init delay), RRCR1 (channel enable mask,
 * fixed port, fixed channel), and RRCR2 (internal timer).
 *
 * @param base   HSCMP peripheral base address.
 * @param config Pointer to "hscmp_roundrobin_config_t" structure.
 */
void HSCMP_ConfigRoundRobin(HSCMP_Type *base, const hscmp_roundrobin_config_t *config)
{
    assert(config != NULL);

    uint32_t u32Reg;

    /* RRCR0: enable, sample clocks, initialization delay modulus. */
    u32Reg = base->RRCR0;
    u32Reg &= ~(HSCMP_RRCR0_RR_EN_MASK | HSCMP_RRCR0_RR_NSAM_MASK | HSCMP_RRCR0_RR_INITMOD_MASK |
                HSCMP_RRCR0_RR_TRG_SEL_MASK | HSCMP_RRCR0_RR_CLK_SEL_MASK | HSCMP_RRCR0_RR_SAMPLE_CNT_MASK |
                HSCMP_RRCR0_RR_SAMPLE_THRESHOLD_MASK);
    u32Reg |= config->bEnableRoundRobin ? HSCMP_RRCR0_RR_EN_MASK : 0UL;
    u32Reg |= HSCMP_RRCR0_RR_NSAM(config->u8SampleClockCount);
    u32Reg |= HSCMP_RRCR0_RR_INITMOD(config->u8InitDelayModulus);
    u32Reg |= HSCMP_RRCR0_RR_TRG_SEL(config->eTriggerSelect);
    u32Reg |= HSCMP_RRCR0_RR_CLK_SEL(config->eRRClockSel);
    u32Reg |= HSCMP_RRCR0_RR_SAMPLE_CNT(config->u8SampleCount);
    u32Reg |= HSCMP_RRCR0_RR_SAMPLE_THRESHOLD(config->u8SampleThreshold);
    base->RRCR0 = u32Reg;

    /* RRCR1: per-channel enable mask, fixed port, fixed channel. */
    u32Reg = base->RRCR1;
    u32Reg &= ~(HSCMP_RRCR1_RR_CHEN_MASK | HSCMP_RRCR1_FIXP_MASK | HSCMP_RRCR1_FIXCH_MASK);
    u32Reg |= (config->u32ChannelEnableMask & HSCMP_RRCR1_RR_CHEN_MASK) << HSCMP_RRCR1_RR_CHEN_SHIFT;
    u32Reg |= (config->eFixedPort == kHSCMP_RoundRobinFixedMinusPort) ? HSCMP_RRCR1_FIXP_MASK : 0UL;
    u32Reg |= HSCMP_RRCR1_FIXCH(config->u8FixedChannel);
    base->RRCR1 = u32Reg;

    /* RRCR2: internal timer reload value and enable. */
    u32Reg = base->RRCR2;
    u32Reg &= ~(HSCMP_RRCR2_RR_TIMER_RELOAD_MASK | HSCMP_RRCR2_RR_TIMER_EN_MASK);
    u32Reg |= HSCMP_RRCR2_RR_TIMER_RELOAD(config->u32TimerReloadValue);
    u32Reg |= config->bEnableRRTimer ? HSCMP_RRCR2_RR_TIMER_EN_MASK : 0UL;
    base->RRCR2 = u32Reg;
}
