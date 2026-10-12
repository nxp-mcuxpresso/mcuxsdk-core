/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_sar_adc.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/* Component ID definition, used by tools. */
#ifndef FSL_COMPONENT_ID
#define FSL_COMPONENT_ID "platform.drivers.sar_adc"
#endif

#if defined(ADC_RSTS)
#define SARADC_RESETS_ARRAY ADC_RSTS
#elif defined(ADC_RSTS_N)
#define SARADC_RESETS_ARRAY ADC_RSTS_N
#endif

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*!
 * @brief Calculate the gain calculation result from the gain calibration value.
 *
 * Gain_Adj = 131072 / (131072 - u32GainCalValue), encoded into the 17-bit GCR register field as Q1.16.
 *
 * @param u32GainCalValue Raw gain calibration value read from the GCC register.
 * @return Gain adjustment calculation result to be written into the GCR register.
 */
static uint32_t SARADC_CalculateGainResult(uint32_t u32GainCalValue);

/*******************************************************************************
 * Variables
 ******************************************************************************/

/*! @brief Array to map SARADC u32Instance number to base pointer. */
static SARADC_Type *const s_saradcBases[] = SARADC_BASE_PTRS;

#if !(defined(FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL) && FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL)
/*! @brief Pointers to SARADC clocks for each SARADC submodule. */
static const clock_ip_name_t s_saradcClocks[] = ADC_CLOCKS;
#endif /* FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL */

#if defined(SARADC_RESETS_ARRAY)
/* Reset array */
static const reset_ip_name_t s_saradcResets[] = SARADC_RESETS_ARRAY;
#endif

/*******************************************************************************
 * Code
 ******************************************************************************/
/*!
 * @brief Get the u32Instance for SARADC module.
 *
 * @param base SARADC base address
 * @return Instance number if valid base address is provided, otherwise returns 0xFFFFFFFF
 */
uint32_t SARADC_GetInstance(SARADC_Type *base)
{
    uint32_t u32Instance;

    /* Find the u32Instance index from base address mappings. */
    for (u32Instance = 0; u32Instance < ARRAY_SIZE(s_saradcBases); u32Instance++)
    {
        if (MSDK_REG_NONSECURE_ADDR(s_saradcBases[u32Instance]) == MSDK_REG_NONSECURE_ADDR(base))
        {
            break;
        }
    }

    if (u32Instance == ARRAY_SIZE(s_saradcBases))
    {
        u32Instance = 0xFFFFFFFFUL; /* Return 0xFFFFFFFF if invalid base address is provided. */
    }

    return u32Instance;
}

/*!
 * @brief Populate a saradc_config_t with reset-state defaults.
 *
 * @param config Pointer to the configuration structure to populate.
 */
void SARADC_GetDefaultConfig(saradc_config_t *config)
{
    assert(NULL != config);

    /* CFG0 - Configuration 0 Register */
    config->ePowerConfig             = kSARADC_LowPowerConfig;
    config->bEnableAnalogPreEnable   = false;
    config->eRefVoltageSource        = kSARADC_VrefH0;
    config->u8PowerUpDelayCount      = 0x80U;
    config->eTriggerSource           = kSARADC_TrigSelTrigger0;

    /* CFG1 - Configuration 1 Register */
    config->bEnableLeftJustify       = false;
    config->bEnableHighSpeedMode     = false;
    config->bEnableHighSpeedExtra    = false;
    config->eTuneMode                = kSARADC_TuneMode1;

    /* CTRL - Control Register */
    config->bEnableDoze              = false;
    config->bEnableLongCalSampleTime = false;
    config->eCalibrationAverages     = kSARADC_CalibrationAverage256;

    /* PAUSE - Pause Register */
    config->sPauseConfig.bEnableConversionPause = false;
    config->sPauseConfig.u16ConversionPauseDelay  = 0U;

    /* TCTRL - Trigger Control Register */
    config->sTriggerConfig.bEnableHardwareTrigger0 = false;
    config->sTriggerConfig.u8Trigger0Delay = 0U;

    /* DE - DMA enable and trigger source */
    config->sDmaConfig.bEnableDmaA = false;
    config->sDmaConfig.eDmaSourceA = kSARADC_DmaSrcEndOfScan;

    /* Sequence and feature configuration applied by SARADC_Init. */
    for (uint16_t u16CmdIndex = 0U; u16CmdIndex < (uint16_t)SARADC_CMD_COUNT; u16CmdIndex++)
    {
        SARADC_GetDefaultConversionCommandConfig(&config->sConvCmdConfig[u16CmdIndex]);
    }

    config->u32InterruptMask      = 0UL;
    config->u32ResultReadyIntMask = 0UL;
    config->u32CompareIntMask     = 0UL;

    config->bEnableAdc            = true;

    /* Average-with-timer defaults (disabled). */
    SARADC_GetDefaultAverageTimerConfig(&config->sAvgtConfig);
}

/*!
 * @brief Initialize the SARADC module.
 *
 * @param base   SARADC peripheral base address.
 * @param config Pointer to the initialization configuration.
 * @retval kStatus_Success           Initialization succeeded.
 * @retval kStatus_InvalidArgument   @p base is not a valid SARADC peripheral address.
 */
status_t SARADC_Init(SARADC_Type *base, const saradc_config_t *config)
{
    assert(NULL != config);

    uint32_t u32Instance = SARADC_GetInstance(base);
    uint32_t u32Reg;

    if (u32Instance >= ARRAY_SIZE(s_saradcBases))
    {
        return kStatus_InvalidArgument;
    }

#if !(defined(FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL) && FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL)
    /* Ungate the SARADC submodule clock. */
    CLOCK_EnableClock(s_saradcClocks[u32Instance]);
#endif

#if defined(SARADC_RESETS_ARRAY)
    RESET_ReleasePeripheralReset(s_saradcResets[u32Instance]);
#endif

    /* Disable the module before setting configuration. */
    base->CTRL &= ~SARADC_CTRL_ADCEN_MASK;

    /* Assert the software reset for ADCA. */
    base->CTRL |= SARADC_CTRL_RSTA_MASK;

    /* Add a short delay to ensure reset completion. */
    for (uint32_t u32Index = 0; u32Index < SARADC_RESET_DELAY; u32Index++)
    {
        __NOP();
    }

    /* Release the software reset for ADCA. */
    base->CTRL &= ~SARADC_CTRL_RSTA_MASK;

    /* Configure CFG0: power, analog pre-enable, voltage reference, power-up delay, trigger source. */
    u32Reg = base->CFG0;
    u32Reg &= ~(SARADC_CFG0_TRIGSEL_MASK | SARADC_CFG0_PWRSEL_MASK |
                SARADC_CFG0_PWREN_MASK | SARADC_CFG0_REFSEL_MASK | SARADC_CFG0_PUDLY_MASK);
    u32Reg |= SARADC_CFG0_PWRSEL(config->ePowerConfig) |
              SARADC_CFG0_REFSEL(config->eRefVoltageSource) |
              SARADC_CFG0_PUDLY(config->u8PowerUpDelayCount) |
              SARADC_CFG0_TRIGSEL(config->eTriggerSource);
    u32Reg |= config->bEnableAnalogPreEnable ? SARADC_CFG0_PWREN_MASK : 0U;
    base->CFG0 = u32Reg;

    /* Configure CFG1: result justification, high-speed mode, extra cycle, tune mode. */
    u32Reg = base->CFG1;
    u32Reg &= ~(SARADC_CFG1_JLEFT_MASK | SARADC_CFG1_HS_MASK | SARADC_CFG1_HSEXTRA_MASK | SARADC_CFG1_TUNE_MASK);
    u32Reg |= SARADC_CFG1_TUNE(config->eTuneMode);
    u32Reg |= config->bEnableLeftJustify ? SARADC_CFG1_JLEFT_MASK : 0U;
    u32Reg |= config->bEnableHighSpeedMode ? SARADC_CFG1_HS_MASK : 0U;
    u32Reg |= config->bEnableHighSpeedExtra ? SARADC_CFG1_HSEXTRA_MASK : 0U;
    base->CFG1 = u32Reg;

    /*
     * Configure CTRL: doze behavior, calibration sample time, calibration averages.
     * Calibration request bits (CAL_REQ, CALOFS, CALHS) are left at zero; ADCEN is excluded here.
     */
    u32Reg = base->CTRL;
    u32Reg &= ~(SARADC_CTRL_DOZEN_MASK | SARADC_CTRL_CST_LONG_MASK | SARADC_CTRL_CAL_AVGS_MASK);
    u32Reg |= SARADC_CTRL_CAL_AVGS(config->eCalibrationAverages);
    u32Reg |= config->bEnableDoze ? SARADC_CTRL_DOZEN_MASK : 0U;
    u32Reg |= config->bEnableLongCalSampleTime ? SARADC_CTRL_CST_LONG_MASK : 0U;
    base->CTRL = u32Reg;

    /* Configure PAUSE, trigger control and DMA through their dedicated helpers. */
    SARADC_ConfigPause(base, &config->sPauseConfig);
    SARADC_ConfigTriggerControl(base, &config->sTriggerConfig);
    SARADC_ConfigDma(base, &config->sDmaConfig);

    /* Configure the average-with-timer feature. */
    SARADC_ConfigAverageTimer(base, &config->sAvgtConfig);

    /*
     * Program the whole conversion command sequence in one shot. Every command buffer entry
     * (SARADC_CMD_COUNT total) is written; each entry carries its own CDIS (u32DisableCommand) bit,
     * so the caller marks the terminating command directly in the array to end the scan.
     */
    for (uint16_t u16CmdIndex = 0U; u16CmdIndex < (uint16_t)SARADC_CMD_COUNT; u16CmdIndex++)
    {
        /* Command buffer index is 1-based in SARADC_ConfigConversionCommand. */
        SARADC_ConfigConversionCommand(base, (uint32_t)u16CmdIndex + 1UL,
                                       &config->sConvCmdConfig[u16CmdIndex]);
    }

    /* Enable the configured interrupts. */
    if (config->u32InterruptMask != 0UL)
    {
        SARADC_EnableInterrupts(base, config->u32InterruptMask);
    }
    if (config->u32ResultReadyIntMask != 0UL)
    {
        SARADC_EnableResultReadyInterrupts(base, config->u32ResultReadyIntMask);
    }
    if (config->u32CompareIntMask != 0UL)
    {
        SARADC_EnableCompareInterrupts(base, config->u32CompareIntMask);
    }

    /* Optionally enable the ADC as the final initialization step. */
    if (config->bEnableAdc)
    {
        base->CTRL |= SARADC_CTRL_ADCEN_MASK;
    }

    return kStatus_Success;
}

/*!
 * @brief Deinitialize the SARADC module.
 *
 * @param base SARADC peripheral base address.
 * @retval kStatus_Success           Deinitialization succeeded.
 * @retval kStatus_InvalidArgument   @p base is not a valid SARADC peripheral address.
 */
status_t SARADC_DeInit(SARADC_Type *base)
{
    uint32_t u32Instance = SARADC_GetInstance(base);

    if (u32Instance >= ARRAY_SIZE(s_saradcBases))
    {
        /* Invalid u32Instance, do not attempt to deinitialize */
        return kStatus_InvalidArgument;
    }

#if !(defined(FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL) && FSL_SDK_DISABLE_DRIVER_CLOCK_CONTROL)
    /* Gate the SARADC submodule clock. */
    CLOCK_DisableClock(s_saradcClocks[u32Instance]);
#endif

#if defined(SARADC_RESETS_ARRAY)
    RESET_PeripheralReset(s_saradcResets[u32Instance]);
#endif

    return kStatus_Success;
}

/*!
 * @brief Populate a saradc_cmd_config_t with reset-state defaults.
 *
 * @param config Pointer to the command configuration structure to populate.
 */
void SARADC_GetDefaultConversionCommandConfig(saradc_cmd_config_t *config)
{
    assert(NULL != config);

    config->u32ResolutionMode    = (uint32_t)kSARADC_ResolutionStandard;
    config->u32SampleTimeMode    = (uint32_t)kSARADC_SampleTime3_5;
    config->u32HardwareAverages  = (uint32_t)kSARADC_HardwareAverageSingle;
    config->u32ChannelNumber     = 0U;
    config->u32EnableCompare     = (uint32_t)false;
    config->u32EnableWaitTrigger = (uint32_t)false;
    config->u32DisableCommand    = (uint32_t)false;
    config->u16CompareValueHigh  = 0U;
    config->u16CompareValueLow   = 0U;
}

/*!
 * @brief Configure a SARADC conversion command buffer entry.
 *
 * @param base SARADC peripheral base address.
 * @param index Command buffer index, range 1-20 (maps to CMD[0]-CMD[19]).
 * @param config Pointer to the command configuration.
 */
void SARADC_ConfigConversionCommand(SARADC_Type *base, uint32_t index, const saradc_cmd_config_t *config)
{
    assert(NULL != config);
    assert(index >= 1U && index <= SARADC_CMD_COUNT);

    uint32_t u32Reg;

    index--; /* Convert to zero-based index for CMD/CV arrays. */

    /*
     * Configure CMD register via read-modify-write, including the CDIS sequence-terminator bit.
     * The command configuration structure uses bit-fields that mirror the CMD register layout,
     * so each field is read directly from the structure and re-encoded through the register macros.
     */
    u32Reg = base->CMD[index];
    u32Reg &= ~(SARADC_CMD_CMPEN_MASK | SARADC_CMD_WAIT_TRIG_MASK |
                SARADC_CMD_MODE_MASK | SARADC_CMD_CDIS_MASK | SARADC_CMD_STS_MASK |
                SARADC_CMD_AVGS_MASK | SARADC_CMD_ADCH_MASK);
    u32Reg |= SARADC_CMD_MODE(config->u32ResolutionMode) |
              SARADC_CMD_STS(config->u32SampleTimeMode) |
              SARADC_CMD_AVGS(config->u32HardwareAverages) |
              SARADC_CMD_ADCH(config->u32ChannelNumber);
    u32Reg |= (config->u32EnableCompare != 0U) ? SARADC_CMD_CMPEN_MASK : 0UL;
    u32Reg |= (config->u32EnableWaitTrigger != 0U) ? SARADC_CMD_WAIT_TRIG_MASK : 0UL;
    u32Reg |= (config->u32DisableCommand != 0U) ? SARADC_CMD_CDIS_MASK : 0UL;
    base->CMD[index] = u32Reg;

    /* Write compare values to the corresponding CV register when compare is enabled. */
    if (config->u32EnableCompare != 0U)
    {
        assert(index < SARADC_CV_COUNT);
        base->CV[index] = SARADC_CV_CVL(config->u16CompareValueLow) | SARADC_CV_CVH(config->u16CompareValueHigh);
    }
}

/*!
 * @brief Populate a saradc_avgt_config_t with reset-state defaults.
 *
 * @param config Pointer to the configuration structure to populate.
 */
void SARADC_GetDefaultAverageTimerConfig(saradc_avgt_config_t *config)
{
    assert(NULL != config);

    config->bEnableAvgTimerA = false;
    config->u16RepeatCountA  = 1U;
    config->u16IntervalA     = 0U;
    config->ePrescalerA      = kSARADC_AvgtPrescaler1;
}

/*!
 * @brief Configure the average-with-timer feature.
 *
 * @param base   SARADC peripheral base address.
 * @param config Pointer to the average-with-timer configuration.
 */
void SARADC_ConfigAverageTimer(SARADC_Type *base, const saradc_avgt_config_t *config)
{
    assert(NULL != config);
    assert(config->u16RepeatCountA >= 1U && config->u16RepeatCountA <= 512U);

    uint32_t u32Reg;

    /* Configure AVGT_CTRL: enable flag and repeat count for ADCA. */
    u32Reg = base->AVGT_CTRL;
    u32Reg &= ~(SARADC_AVGT_CTRL_AVGTA_EN_MASK | SARADC_AVGT_CTRL_AVGTA_TIMES_MASK);
    u32Reg |= SARADC_AVGT_CTRL_AVGTA_TIMES((uint32_t)config->u16RepeatCountA - 1UL);
    u32Reg |= config->bEnableAvgTimerA ? SARADC_AVGT_CTRL_AVGTA_EN_MASK : 0U;
    base->AVGT_CTRL = u32Reg;

    /* Configure ITCFG: interval count and prescaler for ADCA. */
    u32Reg = base->ITCFG;
    u32Reg &= ~(SARADC_ITCFG_PRESCALERA_MASK | SARADC_ITCFG_INTERVALA_MASK);
    u32Reg |= SARADC_ITCFG_PRESCALERA(config->ePrescalerA) |
              SARADC_ITCFG_INTERVALA(config->u16IntervalA);
    base->ITCFG = u32Reg;
}

/*!
 * @brief Configure the conversion pause register (PAUSE).
 *
 * @param base     SARADC peripheral base address.
 * @param psConfig Pointer to the pause configuration.
 */
void SARADC_ConfigPause(SARADC_Type *base, const saradc_pause_config_t *psConfig)
{
    assert(NULL != psConfig);

    uint32_t u32Reg;

    /* Configure PAUSE; this must be done before CTRL[ADCEN] is asserted. */
    u32Reg = base->PAUSE;
    u32Reg &= ~(SARADC_PAUSE_PAUSEEN_MASK | SARADC_PAUSE_PAUSEDLY_MASK);
    u32Reg |= psConfig->bEnableConversionPause ? SARADC_PAUSE_PAUSEEN_MASK : 0UL;
    u32Reg |= SARADC_PAUSE_PAUSEDLY(psConfig->u16ConversionPauseDelay);
    base->PAUSE = u32Reg;
}

/*!
 * @brief Configure the trigger control register (TCTRL).
 *
 * @param base     SARADC peripheral base address.
 * @param psConfig Pointer to the trigger control configuration.
 */
void SARADC_ConfigTriggerControl(SARADC_Type *base, const saradc_trigger_config_t *psConfig)
{
    assert(NULL != psConfig);

    uint32_t u32Reg;

    /* Configure TCTRL: hardware trigger enable and trigger delay for Trigger0. */
    u32Reg = base->TCTRL;
    u32Reg &= ~(SARADC_TCTRL_HTEN0_MASK | SARADC_TCTRL_TDLY0_MASK);
    u32Reg |= SARADC_TCTRL_TDLY0(psConfig->u8Trigger0Delay);
    u32Reg |= psConfig->bEnableHardwareTrigger0 ? SARADC_TCTRL_HTEN0_MASK : 0UL;
    base->TCTRL = u32Reg;
}

/*!
 * @brief Configure the DMA enable and DMA trigger source register (DE).
 *
 * @param base     SARADC peripheral base address.
 * @param psConfig Pointer to the DMA configuration.
 */
void SARADC_ConfigDma(SARADC_Type *base, const saradc_dma_config_t *psConfig)
{
    assert(NULL != psConfig);

    uint32_t u32Reg;

    /* Configure DE: DMA enable and trigger source for ADCA. */
    u32Reg = base->DE;
    u32Reg &= ~(SARADC_DE_DMAENAA_MASK | SARADC_DE_DMASRCA_MASK);
    u32Reg |= SARADC_DE_DMASRCA(psConfig->eDmaSourceA);
    u32Reg |= psConfig->bEnableDmaA ? SARADC_DE_DMAENAA_MASK : 0UL;
    base->DE = u32Reg;
}

/*!
 * @brief Calculate the gain calculation result from the gain calibration value.
 *
 * Gain_Adj = 131072 / (131072 - u32GainCalValue), encoded into the 17-bit GCR register field as Q1.16.
 *
 * @param u32GainCalValue Raw gain calibration value read from the GCC register.
 * @return Gain adjustment calculation result to be written into the GCR register.
 */
static uint32_t SARADC_CalculateGainResult(uint32_t u32GainCalValue)
{
    uint32_t u32GainConvResult;
    int32_t i32Denominator;
    int32_t i32SignedGainCalValue;
    uint32_t u32SignedGainCalValue;

    /*
     * Sign-extend bit 15 to fill bits [31:16]. Perform the sign-extend arithmetic entirely in
     * unsigned domain first, store the result in a single unsigned object, then cast that single
     * object (not a composite expression) to signed.
     */
    u32SignedGainCalValue = (u32GainCalValue ^ 0x8000UL) - 0x8000UL;
    i32SignedGainCalValue = (int32_t)u32SignedGainCalValue;
    i32Denominator = 131072L - i32SignedGainCalValue;

    /*
     * Fixed point formula equivalent to 131072.0 / (131072.0 - gainCalValue).
     * Numerator is 131072 * 16384 = 2147483648 exactly; uint32_t division yields Q17.14.
     * Shifting left by 2 converts it to the Q1.16 encoding of the 17-bit GCR field; its two
     * LSBs stay zero.
     */
    u32GainConvResult = 2147483648UL / (uint32_t)i32Denominator; /* Q17.14 */

    return ((u32GainConvResult << 2UL) & 0x1FFFFUL);   /* Q1.16 */
}

/*!
 * @brief Perform all SARADC calibration routines.
 *
 * Must be called after @ref SARADC_Enable to ensure ADC enabled.
 *
 * @param base SARADC peripheral base address.
 * @retval kStatus_Success  All calibration steps completed successfully.
 * @retval kStatus_Timeout  A calibration poll loop exceeded @ref SARADC_CALIBRATION_TIMEOUT
 *                          iterations (only possible when the u32Timeout is non-zero).
 */
status_t SARADC_DoCalibration(SARADC_Type *base)
{
    uint32_t u32Gcca;
    uint32_t u32Gcra;
#if SARADC_CALIBRATION_TIMEOUT
    uint32_t u32Timeout;
#endif
    bool bAdcEnabled = ((base->CTRL & SARADC_CTRL_ADCEN_MASK) != 0U);

    /* Enable ADC before calibration routines. */
    if (!bAdcEnabled)
    {
        base->CTRL |= SARADC_CTRL_ADCEN_MASK;
    }

    /* Step 1: Offset calibration - hardware updates OFSTRIM automatically. */
    base->CTRL |= SARADC_CTRL_CALOFS_MASK;
#if SARADC_CALIBRATION_TIMEOUT
    u32Timeout = SARADC_CALIBRATION_TIMEOUT;
#endif
    while ((base->STAT0 & SARADC_STAT0_CAL_RDY_MASK) == 0U)
    {
#if SARADC_CALIBRATION_TIMEOUT
        if (--u32Timeout == 0U)
        {
            return kStatus_Timeout;
        }
#endif
    }

    /* Wait 2 ADC clock cycles after STAT0[CAL_RDY] is set. */
    for (uint32_t u32Index = 0; u32Index < SARADC_CAL_RDY_DELAY; u32Index++)
    {
        __NOP();
    }

    /* Step 2: High-speed calibration - only required when CFG1[HS] is set. */
    if ((base->CFG1 & SARADC_CFG1_HS_MASK) != 0U)
    {
        base->CTRL |= SARADC_CTRL_CALHS_MASK;
#if SARADC_CALIBRATION_TIMEOUT
        u32Timeout = SARADC_CALIBRATION_TIMEOUT;
#endif
        while ((base->STAT0 & SARADC_STAT0_CAL_RDY_MASK) == 0U)
        {
#if SARADC_CALIBRATION_TIMEOUT
            if (--u32Timeout == 0U)
            {
                return kStatus_Timeout;
            }
#endif
        }
    }

    /* Wait 2 ADC clock cycles after STAT0[CAL_RDY] is set. */
    for (uint32_t u32Index = 0; u32Index < SARADC_CAL_RDY_DELAY; u32Index++)
    {
        __NOP();
    }

    /* Step 3: Gain and linearity calibration. */
    /* Initiate calibration; CAL_REQ auto-clears when accepted by hardware. */
    base->CTRL |= SARADC_CTRL_CAL_REQ_MASK;

    /* Wait for hardware to complete ADCA gain calibration. */
#if SARADC_CALIBRATION_TIMEOUT
    u32Timeout = SARADC_CALIBRATION_TIMEOUT;
#endif
    while ((base->GCC[0] & SARADC_GCC_RDY_MASK) == 0U)
    {
#if SARADC_CALIBRATION_TIMEOUT
        if (--u32Timeout == 0U)
        {
            return kStatus_Timeout;
        }
#endif
    }

    /* Read u32Raw GAIN_CAL from the GCC register. */
    u32Gcca = (base->GCC[0] & SARADC_GCC_GAIN_CAL_MASK) >> SARADC_GCC_GAIN_CAL_SHIFT;

    u32Gcra = SARADC_CalculateGainResult(u32Gcca);

    /* Calculate gain adjustment and write 17-bit fixed-point result to GCR. */
    base->GCR[0] = (u32Gcra | SARADC_GCR_RDY_MASK);

    /* Wait for final CAL_RDY to confirm full calibration is complete. */
#if SARADC_CALIBRATION_TIMEOUT
    u32Timeout = SARADC_CALIBRATION_TIMEOUT;
#endif
    while ((base->STAT0 & SARADC_STAT0_CAL_RDY_MASK) == 0U)
    {
#if SARADC_CALIBRATION_TIMEOUT
        if (--u32Timeout == 0U)
        {
            return kStatus_Timeout;
        }
#endif
    }

    /* Wait 2 ADC clock cycles after STAT0[CAL_RDY] is set. */
    for (uint32_t u32Index = 0; u32Index < SARADC_CAL_RDY_DELAY; u32Index++)
    {
        __NOP();
    }

    /* Restore ADC enable state after calibration routines. */
    if (!bAdcEnabled)
    {
        base->CTRL &= ~SARADC_CTRL_ADCEN_MASK;
    }

    return kStatus_Success;
}

/*!
 * @brief Restore calibration registers from a previously saved calibration value structure.
 *
 * @param base SARADC peripheral base address.
 * @param ptrCalibrationValue Pointer to the calibration value structure.
 */
void SARADC_SetCalibrationValue(SARADC_Type *base, const saradc_calibration_value_t *ptrCalibrationValue)
{
    assert(NULL != ptrCalibrationValue);

    uint32_t u32Index;
    bool bAdcEnabled = ((base->CTRL & SARADC_CTRL_ADCEN_MASK) != 0U);

    /* Disable ADC to make calibration registers read write accessible. */
    if (bAdcEnabled)
    {
        base->CTRL &= ~SARADC_CTRL_ADCEN_MASK;
    }

    /* Restore offset trim value for ADCA. */
    base->OFSTRIM = SARADC_OFSTRIM_OFSTRIMA(ptrCalibrationValue->u16OffsetTrimA);

    /* Restore high-speed trim value for ADCA. */
    base->HSTRIM = SARADC_HSTRIM_HSTRIMA(ptrCalibrationValue->u16HighSpeedTrimA);

    /* Restore linearity calibration table for ADCA. */
    for (u32Index = 0U; u32Index < (uint32_t)SARADC_CAL_GAR_COUNT; u32Index++)
    {
        base->CAL_GAR[u32Index] = ptrCalibrationValue->u16CalGar[u32Index];
    }

    /* Restore gain calibration result and mark it valid so hardware uses it. */
    base->GCR[0] = SARADC_GCR_GCALR(ptrCalibrationValue->u32Gcalr[0]) | SARADC_GCR_RDY_MASK;

    if (bAdcEnabled)
    {
        base->CTRL |= SARADC_CTRL_ADCEN_MASK;
    }
}

/*!
 * @brief Read back the current calibration registers into a calibration value structure.
 *
 * @param base SARADC peripheral base address.
 * @param ptrCalibrationValue Pointer to the calibration value structure to populate.
 */
void SARADC_GetCalibrationValue(SARADC_Type *base, saradc_calibration_value_t *ptrCalibrationValue)
{
    assert(NULL != ptrCalibrationValue);

    uint32_t u32Index;
    bool bAdcEnabled = ((base->CTRL & SARADC_CTRL_ADCEN_MASK) != 0U);

    /* Disable ADC to make calibration registers read write accessible. */
    if (bAdcEnabled)
    {
        base->CTRL &= ~SARADC_CTRL_ADCEN_MASK;
    }

    /* Read back offset trim value for ADCA. */
    ptrCalibrationValue->u16OffsetTrimA =
        (uint16_t)((base->OFSTRIM & SARADC_OFSTRIM_OFSTRIMA_MASK) >> SARADC_OFSTRIM_OFSTRIMA_SHIFT);

    /* Read back high-speed trim value for ADCA. */
    ptrCalibrationValue->u16HighSpeedTrimA =
        (uint16_t)((base->HSTRIM & SARADC_HSTRIM_HSTRIMA_MASK) >> SARADC_HSTRIM_HSTRIMA_SHIFT);

    /* Read back linearity calibration table for ADCA. */
    for (u32Index = 0U; u32Index < (uint32_t)SARADC_CAL_GAR_COUNT; u32Index++)
    {
        ptrCalibrationValue->u16CalGar[u32Index] =
            (uint16_t)(base->CAL_GAR[u32Index] & SARADC_CAL_GAR_CAL_GAR_VAL_MASK);
    }

    /* Read back gain calibration result; the RDY bit is excluded, only GCALR is kept. */
    ptrCalibrationValue->u32Gcalr[0] = (base->GCR[0] & SARADC_GCR_GCALR_MASK) >> SARADC_GCR_GCALR_SHIFT;

    if (bAdcEnabled)
    {
        base->CTRL |= SARADC_CTRL_ADCEN_MASK;
    }
}
