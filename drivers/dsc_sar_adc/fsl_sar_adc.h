/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef FSL_SAR_ADC_H_
#define FSL_SAR_ADC_H_

#include "fsl_common.h"

/*!
 * @addtogroup sar_adc_driver
 * @{
 */

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*! @name Driver version */
/*! @{ */
#define FSL_SAR_ADC_DRIVER_VERSION (MAKE_VERSION(2, 0, 0)) /*!< Version 2.0.0 */
/*! @} */

/*!
 * @brief NOP loop count used to hold CTRL[RSTA] asserted long enough
 *        for the software reset to take effect.
 *
 * CTRL[RSTA] is NOT self-clearing. The logic high level must be sustained for
 * more than 2 ADC functional clock cycles before the reset takes effect; the
 * bit must then be cleared explicitly by software. This macro controls how many
 * __NOP() iterations are executed between asserting and releasing the reset bit
 * in SARADC_Init, providing a portable hold time that scales with CPU clock speed.
 *
 * The required NOP count scales with the CPU-to-ADC clock frequency ratio:
 *   min_count = ceil(2 * f_CPU / f_ADC)
 * The default value of 20 covers ratios up to 10 (e.g., 150 MHz CPU with
 * 16 MHz ADC clock). Increase this value via Kconfig option
 * CONFIG_SARADC_RESET_DELAY when the CPU clock is much faster than the
 * ADC functional clock (large f_CPU/f_ADC ratio).
 */
#ifndef SARADC_RESET_DELAY
#ifdef CONFIG_SARADC_RESET_DELAY
#define SARADC_RESET_DELAY (uint32_t)CONFIG_SARADC_RESET_DELAY
#else
#define SARADC_RESET_DELAY (20UL)
#endif
#endif

/*!
 * @brief Max loop count waiting for each calibration step (STAT0[CAL_RDY], GCC[n][RDY]) to complete.
 *
 * Set via Kconfig option CONFIG_SARADC_CALIBRATION_TIMEOUT. Default 0 means wait forever.
 */
#ifndef SARADC_CALIBRATION_TIMEOUT
#ifdef CONFIG_SARADC_CALIBRATION_TIMEOUT
#define SARADC_CALIBRATION_TIMEOUT CONFIG_SARADC_CALIBRATION_TIMEOUT
#else
#define SARADC_CALIBRATION_TIMEOUT 0 /* Wait forever until calibration completes. */
#endif
#endif

/*!
 * @brief NOP loop count used to wait for at least 2 ADC functional clock cycles after
 *        STAT0[CAL_RDY] is asserted at the end of a calibration step.
 *
 * The reference manual requires software to wait 2 ADC clock cycles after polling
 * STAT0[CAL_RDY] and finding it set before proceeding. This macro controls how many
 * __NOP() iterations SARADC_DoCalibration executes to provide a portable hold time
 * that scales with CPU clock speed.
 *
 * The required NOP count scales with the CPU-to-ADC clock frequency ratio:
 *   min_count = ceil(2 * f_CPU / f_ADC)
 * The default value of 20 covers ratios up to 10 (e.g., 150 MHz CPU with 16 MHz ADC
 * clock). Increase this value via Kconfig option CONFIG_SARADC_CAL_RDY_DELAY when the
 * CPU clock is much faster than the ADC functional clock (large f_CPU/f_ADC ratio).
 */
#ifndef SARADC_CAL_RDY_DELAY
#ifdef CONFIG_SARADC_CAL_RDY_DELAY
#define SARADC_CAL_RDY_DELAY (uint32_t)CONFIG_SARADC_CAL_RDY_DELAY
#else
#define SARADC_CAL_RDY_DELAY (20UL)
#endif
#endif

/*!
 * @brief SARADC power configuration.
 *
 * Selects the power and maximum ADCK frequency trade-off.
 */
typedef enum _saradc_power_config
{
    kSARADC_LowPowerConfig  = 0U, /*!< Low power mode: maximum ADCK frequency 24 MHz (default). */
    kSARADC_HighPowerConfig = 1U, /*!< High power mode: maximum ADCK frequency 64 MHz. */
} saradc_power_config_t;

/*!
 * @brief SARADC voltage reference source selection.
 */
typedef enum _saradc_ref_voltage_src
{
    kSARADC_VrefH0 = 0U, /*!< VREFH0x - default reference. */
    kSARADC_VrefH1 = 1U, /*!< VREFH1x. */
    kSARADC_VrefH2 = 2U, /*!< VREFH2x. */
} saradc_ref_voltage_src_t;

/*!
 * @brief SARADC tune mode selection.
 *
 * @note Consult the device-specific reference manual for the effect of each value.
 */
typedef enum _saradc_tune_mode
{
    kSARADC_TuneMode0 = 0U, /*!< Tune mode 0. */
    kSARADC_TuneMode1 = 1U, /*!< Tune mode 1. */
    kSARADC_TuneMode2 = 2U, /*!< Tune mode 2. */
} saradc_tune_mode_t;

/*!
 * @brief Number of ADC conversions averaged during calibration routines.
 *
 * Applied to offset calibration (CTRL[CALOFS]), high-speed calibration (CTRL[CALHS]),
 * and gain calibration (CTRL[CAL_REQ]).
 * The recommended minimum is @ref kSARADC_CalibrationAverage256.
 */
typedef enum _saradc_calibration_averages
{
    kSARADC_CalibrationAverageSingle = 0U,  /*!< Single conversion - no averaging. */
    kSARADC_CalibrationAverage2      = 1U,  /*!< 2 conversions averaged. */
    kSARADC_CalibrationAverage4      = 2U,  /*!< 4 conversions averaged. */
    kSARADC_CalibrationAverage8      = 3U,  /*!< 8 conversions averaged. */
    kSARADC_CalibrationAverage16     = 4U,  /*!< 16 conversions averaged. */
    kSARADC_CalibrationAverage32     = 5U,  /*!< 32 conversions averaged. */
    kSARADC_CalibrationAverage64     = 6U,  /*!< 64 conversions averaged. */
    kSARADC_CalibrationAverage128    = 7U,  /*!< 128 conversions averaged. */
    kSARADC_CalibrationAverage256    = 8U,  /*!< 256 conversions averaged (RM recommended minimum). */
    kSARADC_CalibrationAverage512    = 9U,  /*!< 512 conversions averaged. */
    kSARADC_CalibrationAverage1024   = 10U, /*!< 1024 conversions averaged. */
} saradc_calibration_averages_t;

/*!
 * @brief SARADC trigger source selection for ADCA (CFG0[TRIGSEL]).
 */
typedef enum _saradc_trig_sel
{
    kSARADC_TrigSelTrigger0      = 0U,    /*!< Trigger0 input. */
    kSARADC_TrigSelTriggerSyncIn = 1U,    /*!< Trigger_sync_in input. */
} saradc_trig_sel_t;

/*!
 * @brief SARADC DMA trigger source selection (DE[DMASRCA]).
 */
typedef enum _saradc_dma_src
{
    kSARADC_DmaSrcEndOfScan   = 0U, /*!< DMA triggered by end-of-scan; cleared by DMA ack. */
    kSARADC_DmaSrcResultReady = 1U, /*!< DMA triggered by result-ready; cleared by reading RSLT. */
} saradc_dma_src_t;

/*!
 * @brief SARADC software trigger selection mask.
 *
 * The SARADC has a single ADC (ADCA); Trigger0 starts the ADCA conversion sequence.
 */
typedef enum _saradc_software_trigger
{
    kSARADC_SoftwareTrigger0 = SARADC_SWTRIG_SWT0_MASK, /*!< Software Trigger0: ADCA. */
} saradc_software_trigger_t;

/*!
 * @brief SARADC conversion resolution selection (CMD[MODE]).
 */
typedef enum _saradc_resolution
{
    kSARADC_ResolutionStandard = 0U, /*!< Standard: 12-bit single-ended or 13-bit differential. */
    kSARADC_ResolutionHigh     = 1U, /*!< High: 16-bit single-ended or differential. */
} saradc_resolution_t;

/*!
 * @brief SARADC sample time selection in ADCK cycles (CMD[STS]).
 */
typedef enum _saradc_sample_time
{
    kSARADC_SampleTime3_5   = 0U, /*!< 3.5 ADCK cycles (minimum sample time). */
    kSARADC_SampleTime5_5   = 1U, /*!< 5.5 ADCK cycles. */
    kSARADC_SampleTime7_5   = 2U, /*!< 7.5 ADCK cycles. */
    kSARADC_SampleTime11_5  = 3U, /*!< 11.5 ADCK cycles. */
    kSARADC_SampleTime19_5  = 4U, /*!< 19.5 ADCK cycles. */
    kSARADC_SampleTime35_5  = 5U, /*!< 35.5 ADCK cycles. */
    kSARADC_SampleTime67_5  = 6U, /*!< 67.5 ADCK cycles. */
    kSARADC_SampleTime131_5 = 7U, /*!< 131.5 ADCK cycles (maximum sample time). */
} saradc_sample_time_t;

/*!
 * @brief SARADC hardware averaging count for conversions (CMD[AVGS]).
 */
typedef enum _saradc_hardware_averages
{
    kSARADC_HardwareAverageSingle = 0U,  /*!< Single conversion, no averaging. */
    kSARADC_HardwareAverage2      = 1U,  /*!< 2 conversions averaged. */
    kSARADC_HardwareAverage4      = 2U,  /*!< 4 conversions averaged. */
    kSARADC_HardwareAverage8      = 3U,  /*!< 8 conversions averaged. */
    kSARADC_HardwareAverage16     = 4U,  /*!< 16 conversions averaged. */
    kSARADC_HardwareAverage32     = 5U,  /*!< 32 conversions averaged. */
    kSARADC_HardwareAverage64     = 6U,  /*!< 64 conversions averaged. */
    kSARADC_HardwareAverage128    = 7U,  /*!< 128 conversions averaged. */
    kSARADC_HardwareAverage256    = 8U,  /*!< 256 conversions averaged. */
    kSARADC_HardwareAverage512    = 9U,  /*!< 512 conversions averaged. */
    kSARADC_HardwareAverage1024   = 10U, /*!< 1024 conversions averaged. */
} saradc_hardware_averages_t;

/*!
 * @brief SARADC interrupt source selection mask for the IE register.
 *
 * Values may be OR'd together.
 */
typedef enum _saradc_interrupt
{
    kSARADC_InterruptEndOfScanA       = SARADC_IE_EOSIEA_MASK,         /*!< End of scan sequence for ADCA. */
    kSARADC_InterruptOverlapA         = SARADC_IE_OVERLAPIEA_MASK,     /*!< Trigger overlap interrupt for ADCA. */
    kSARADC_InterruptIntervalTimeErrA = SARADC_IE_INTVTIMEERRIEA_MASK, /*!< Average-with-timer interval error for ADCA. */
} saradc_interrupt_t;

/*!
 * @brief SARADC scan sequence completion status flag mask (STAT2[EOSI]).
 *
 * Used with @ref SARADC_GetScanSequenceStatusFlags and @ref SARADC_ClearScanSequenceStatusFlags.
 */
typedef enum _saradc_scan_seq_status_flag
{
    kSARADC_EndofScanAFlag = SARADC_STAT2_EOSIA_MASK, /*!< ADCA scan sequence complete. */
} saradc_scan_seq_status_flag_t;

/*!
 * @brief SARADC error status flag mask (STAT1).
 *
 * Used with @ref SARADC_GetErrorStatusFlags and @ref SARADC_ClearErrorStatusFlags.
 * Values may be OR'd together.
 */
typedef enum _saradc_error_status_flag
{
    kSARADC_OverlapAFlag = SARADC_STAT1_OVERLAP_FLAGA_MASK, /*!< ADCA Trigger overlap detected. */
    kSARADC_IntervalErrAFlag = SARADC_STAT1_INTVTIMEERR_FLAGA_MASK, /*!< ADCA Average-with-timer interval too short. */
} saradc_error_status_flag_t;

/*!
 * @brief SARADC general read-only status flag mask (STAT0 and STAT2[STARTUPSTS]).
 *
 * Used with @ref SARADC_GetStatusFlags. All flags are read-only and cannot be
 * cleared by software. Values may be OR'd together to test multiple flags at once.
 */
typedef enum _saradc_status_flag
{
    kSARADC_AdcActiveAFlag       = SARADC_STAT0_ADC_ACTIVEA_MASK, /*!< ADCA is actively converting. */
    kSARADC_CalibrationReadyFlag = SARADC_STAT0_CAL_RDY_MASK, /*!< Calibration complete. */

    kSARADC_StartupDoneAFlag = SARADC_STAT2_STARTUPSTSA_MASK, /*!< ADCA analog startup complete. */
} saradc_status_flag_t;

/*!
 * @brief SARADC command buffer bitmask values for RSLTRDY_IE and CMP_IE registers.
 *
 * Values may be OR'd together to address multiple command buffers simultaneously.
 */
typedef enum _saradc_cmd_mask
{
    kSARADC_Cmd1Mask  = (1UL << 0UL),  /*!< Command buffer 1. */
    kSARADC_Cmd2Mask  = (1UL << 1UL),  /*!< Command buffer 2. */
    kSARADC_Cmd3Mask  = (1UL << 2UL),  /*!< Command buffer 3. */
    kSARADC_Cmd4Mask  = (1UL << 3UL),  /*!< Command buffer 4. */
    kSARADC_Cmd5Mask  = (1UL << 4UL),  /*!< Command buffer 5. */
    kSARADC_Cmd6Mask  = (1UL << 5UL),  /*!< Command buffer 6. */
    kSARADC_Cmd7Mask  = (1UL << 6UL),  /*!< Command buffer 7. */
    kSARADC_Cmd8Mask  = (1UL << 7UL),  /*!< Command buffer 8. */
    kSARADC_Cmd9Mask  = (1UL << 8UL),  /*!< Command buffer 9. */
    kSARADC_Cmd10Mask = (1UL << 9UL),  /*!< Command buffer 10. */
    kSARADC_Cmd11Mask = (1UL << 10UL), /*!< Command buffer 11. */
    kSARADC_Cmd12Mask = (1UL << 11UL), /*!< Command buffer 12. */
    kSARADC_Cmd13Mask = (1UL << 12UL), /*!< Command buffer 13. */
    kSARADC_Cmd14Mask = (1UL << 13UL), /*!< Command buffer 14. */
    kSARADC_Cmd15Mask = (1UL << 14UL), /*!< Command buffer 15. */
    kSARADC_Cmd16Mask = (1UL << 15UL), /*!< Command buffer 16. */
    kSARADC_Cmd17Mask = (1UL << 16UL), /*!< Command buffer 17. */
    kSARADC_Cmd18Mask = (1UL << 17UL), /*!< Command buffer 18. */
    kSARADC_Cmd19Mask = (1UL << 18UL), /*!< Command buffer 19. */
    kSARADC_Cmd20Mask = (1UL << 19UL), /*!< Command buffer 20. */
} saradc_cmd_mask_t;

/*!
 * @brief SARADC conversion command configuration structure.
 *
 * Configure each command buffer entry and pass to @ref SARADC_ConfigConversionCommand.
 * Use @ref SARADC_GetDefaultConversionCommandConfig for safe defaults.
 */
typedef struct _saradc_cmd_config
{
    /*
     * CMD register fields are implemented as bit-fields to save memory. The bit-field
     * layout intentionally mirrors the SARADC CMD register so an entire command entry fits
     * in a single 32-bit word, including the CMD[CDIS] sequence-terminator bit.
     */
    uint32_t u32EnableCompare     : 1; /*!< CMPEN, bit 0: enable hardware compare for this command. */
    uint32_t u32EnableWaitTrigger : 1; /*!< WAIT_TRIG, bit 1: require trigger re-assertion before execution. */
    uint32_t reserved0            : 4; /*!< bit 2-5: reserved. */
    uint32_t u32ResolutionMode    : 1; /*!< MODE, bit 6: conversion resolution (@ref saradc_resolution_t). */
    uint32_t u32DisableCommand    : 1; /*!< CDIS, bit 7: mark this command as the sequence terminator. */
    uint32_t u32SampleTimeMode    : 3; /*!< STS, bit 8-10: input sample time (@ref saradc_sample_time_t). */
    uint32_t reserved2            : 1; /*!< bit 11: reserved. */
    uint32_t u32HardwareAverages  : 4; /*!< AVGS, bit 12-15: conversions averaged (@ref saradc_hardware_averages_t). */
    uint32_t u32ChannelNumber     : 5; /*!< ADCH, bit 16-20: A-side input channel select (0-31). */
    uint32_t reserved3            : 11; /*!< bit 21-31: reserved. */

    uint16_t u16CompareValueHigh; /*!< Compare value high (CVH); written to CV[n] when u32EnableCompare is set. */
    uint16_t u16CompareValueLow;  /*!< Compare value low (CVL); written to CV[n] when u32EnableCompare is set. */
} saradc_cmd_config_t;

/*!
 * @brief SARADC trigger control configuration structure (TCTRL register).
 *
 * Pass to @ref SARADC_ConfigTriggerControl. Applied by @ref SARADC_Init through the
 * @ref saradc_config_t member of the same type.
 */
typedef struct _saradc_trigger_config
{
    bool bEnableHardwareTrigger0;    /*!< Enable hardware Trigger0 for ADCA. */
    uint8_t u8Trigger0Delay;    /*!< Trigger0 delay select (0-15, raw count);
                                  delay time 2^u8Trigger0Delay ADCK cycles. */
} saradc_trigger_config_t;

/*!
 * @brief SARADC DMA configuration structure (DE register).
 *
 * Pass to @ref SARADC_ConfigDma. Applied by @ref SARADC_Init through the
 * @ref saradc_config_t member of the same type.
 */
typedef struct _saradc_dma_config
{
    bool bEnableDmaA;             /*!< Enable DMA request for ADCA. */
    saradc_dma_src_t eDmaSourceA; /*!< DMA trigger source for ADCA. */
} saradc_dma_config_t;

/*!
 * @brief SARADC conversion pause configuration structure (PAUSE register).
 *
 * Pass to @ref SARADC_ConfigPause. Applied by @ref SARADC_Init through the
 * @ref saradc_config_t member of the same type.
 */
typedef struct _saradc_pause_config
{
    bool bEnableConversionPause;     /*!< Insert a delay between consecutive conversions in a sequence. */
    uint16_t u16ConversionPauseDelay;  /*!< Pause delay count (0-511); delay = u16ConversionPauseDelay * 4 ADCK cycles. */
} saradc_pause_config_t;

/*!
 * @brief SARADC average-with-timer interval prescaler (ITCFG[PRESCALERA]).
 *
 * Interval = ITCFG[INTERVAL] * ADCK_period * 2^prescaler
 */
typedef enum _saradc_avgt_prescaler
{
    kSARADC_AvgtPrescaler1   = 0U, /*!< Prescaled by 1. */
    kSARADC_AvgtPrescaler2   = 1U, /*!< Prescaled by 2. */
    kSARADC_AvgtPrescaler4   = 2U, /*!< Prescaled by 4. */
    kSARADC_AvgtPrescaler8   = 3U, /*!< Prescaled by 8. */
    kSARADC_AvgtPrescaler16  = 4U, /*!< Prescaled by 16. */
    kSARADC_AvgtPrescaler32  = 5U, /*!< Prescaled by 32. */
    kSARADC_AvgtPrescaler64  = 6U, /*!< Prescaled by 64. */
    kSARADC_AvgtPrescaler128 = 7U, /*!< Prescaled by 128. */
} saradc_avgt_prescaler_t;

/*!
 * @brief SARADC average-with-timer configuration structure.
 *
 * The average-with-timer feature repeats a conversion sequence automatically at a
 * configurable interval. Pass to @ref SARADC_ConfigAverageTimer.
 * Use @ref SARADC_GetDefaultAverageTimerConfig for safe defaults.
 *
 * Interval formula: Interval = interval * ADCK_period * 2^prescaler
 */
typedef struct _saradc_avgt_config
{
    bool bEnableAvgTimerA;      /*!< Enable average-with-timer for ADCA. */
    uint16_t u16RepeatCountA;   /*!< Sequence repeat count for ADCA (1-512); stored as AVGTA_TIMES+1. */
    uint16_t u16IntervalA;      /*!< ADCA timer interval raw count (ITCFG[INTERVALA]). */
    saradc_avgt_prescaler_t ePrescalerA;   /*!< ADCA interval timer prescaler. */
} saradc_avgt_config_t;

/*!
 * @brief SARADC initialization configuration structure.
 *
 * Pass a populated instance of this structure to @ref SARADC_Init.
 * Use @ref SARADC_GetDefaultConfig to obtain safe reset-state defaults before
 * modifying individual fields.
 *
 * @note Calibration request bits (CTRL[CAL_REQ], CTRL[CALOFS], CTRL[CALHS]) are excluded
 *       from this structure and must be triggered through @ref SARADC_DoCalibration.
 * @note The average-with-timer, conversion-command sequence, interrupt enables and the
 *       final CTRL[ADCEN] state are all applied by @ref SARADC_Init using the members
 *       appended at the end of this structure.
 */
typedef struct _saradc_config
{
    /* CFG0 - Configuration 0 Register */
    saradc_power_config_t ePowerConfig;            /*!< Power and maximum ADCK frequency. */
    bool bEnableAnalogPreEnable;                   /*!< Pre-enable analog circuits for faster conversion startup. */
    saradc_ref_voltage_src_t eRefVoltageSource;    /*!< Voltage reference source. */
    uint8_t u8PowerUpDelayCount;                   /*!< Power-up delay count; must exceed device tADCSTUP. */
    saradc_trig_sel_t eTriggerSource;              /*!< Trigger source for ADCA (CFG0[TRIGSEL]). */

    /* CFG1 - Configuration 1 Register */
    bool bEnableLeftJustify;         /*!< Left-justify the 12-bit result in the result register. */
    bool bEnableHighSpeedMode;       /*!< Enable high-speed conversion mode. */
    bool bEnableHighSpeedExtra;      /*!< Add one extra conversion cycle in high-speed mode. */
    saradc_tune_mode_t eTuneMode;    /*!< Tune mode; see device reference manual. */

    /* CTRL - Control Register */
    bool bEnableDoze;                        /*!< ADC finishes current scan then goes inactive on doze entry. */
    bool bEnableLongCalSampleTime;           /*!< Use long (67.5 ADCK) sample time during calibration. */
    saradc_calibration_averages_t eCalibrationAverages;    /*!< Conversion averages during calibration routines. */

    /* PAUSE - Pause Register (see @ref saradc_pause_config_t) */
    saradc_pause_config_t sPauseConfig;       /*!< Conversion pause configuration applied during init. */

    /* TCTRL - Trigger Control Register (see @ref saradc_trigger_config_t) */
    saradc_trigger_config_t sTriggerConfig;   /*!< Trigger control configuration applied during init. */

    /* DE - DMA enable and trigger source (see @ref saradc_dma_config_t) */
    saradc_dma_config_t sDmaConfig;           /*!< DMA configuration applied during init. */

    /*
     * CMD[]/CV[] - Conversion command sequence configured as an array in one shot.
     * The array size is fixed by the register-header macro SARADC_CMD_COUNT (the CMD and CV
     * register arrays always have the same count). All entries are programmed; mark the
     * terminating command via its u32DisableCommand (CDIS) bit to end the scan sequence.
     */
    saradc_cmd_config_t sConvCmdConfig[SARADC_CMD_COUNT]; /*!< Conversion command entries.
                                                               sConvCmdConfig[0] maps to CMD1/CV1,
                                                               sConvCmdConfig[1] to CMD2/CV2, and so on. */

    /* AVGT_CTRL/ITCFG - Average-with-timer feature */
    saradc_avgt_config_t sAvgtConfig; /*!< Average-with-timer configuration applied during init. */

    /* IE/RSLTRDY_IE/CMP_IE - Interrupt enables */
    uint32_t u32InterruptMask;        /*!< IE mask, OR of @ref saradc_interrupt_t values. */
    uint32_t u32ResultReadyIntMask;   /*!< RSLTRDY_IE mask, OR of @ref saradc_cmd_mask_t values. */
    uint32_t u32CompareIntMask;       /*!< CMP_IE mask, OR of @ref saradc_cmd_mask_t values. */

    /* CTRL[ADCEN] - Final module enable state */
    bool bEnableAdc; /*!< Assert CTRL[ADCEN] at the end of SARADC_Init when true. */
} saradc_config_t;

/*!
 * @brief SARADC calibration value structure.
 */
typedef struct _saradc_calibration_value
{
    uint16_t u16OffsetTrimA;       /*!< OFSTRIM[OFSTRIMA]: ADCA offset trim (10-bit). */
    uint16_t u16HighSpeedTrimA;    /*!< HSTRIM[HSTRIMA]: ADCA high-speed trim (5-bit). */
    uint32_t u32Gcalr[SARADC_GCR_COUNT];        /*!< GCR[n].GCALR: 17-bit gain calibration result (RDY bit excluded). */
    uint16_t u16CalGar[SARADC_CAL_GAR_COUNT];   /*!< CAL_GAR[0..32]: linearity calibration values for ADCA. */
} saradc_calibration_value_t;

/*!
 * @brief SARADC conversion result structure.
 *
 * Both members are derived from a single RSLT register read. Use the member
 * that matches the conversion configuration.
 *
 * @note The raw values are not final ADC codes. In standard 12-bit mode (CMD[MODE]=0) the ADC
 *       code does not start at bit 0:
 *       - CFG1[JLEFT]=0: 12-bit code at bit[14:3]; right-shift by 3 to obtain the value.
 *       - CFG1[JLEFT]=1: 12-bit code at bit[15:4]; right-shift by 4 to obtain the value.
 *       In high-resolution 16-bit mode (CMD[MODE]=1) the result fills bit[15:0] and no shift
 *       is needed.
 *       When average-with-timer is enabled u32Result32 holds the sum of raw register values;
 *       apply the same right-shift before dividing by the repeat count.
 */
typedef struct _saradc_conversion_result
{
    uint16_t u16ResultLow;  /*!< bit[15:0]: single-ended or differential result. */
    uint32_t u32Result32;   /*!< bit[31:0]: full 32-bit summed result when average-with-timer is enabled. */
} saradc_conversion_result_t;

/*******************************************************************************
 * API
 ******************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @name Initialization and deinitialization
 * @{
 */

/*!
 * @brief Get the instance for SARADC module.
 *
 * @param base SARADC base address
 * @return Instance number if valid base address is provided, otherwise returns 0xFFFFFFFF
 */
uint32_t SARADC_GetInstance(SARADC_Type *base);

/*!
 * @brief Populate a @ref saradc_config_t with reset-state defaults.
 *
 * Defaults applied:
 * - Low power (max 24 MHz ADCK)
 * - Analog pre-enable disabled
 * - VREFH0x reference voltage
 * - Power-up delay count: 0x80 (adjust per device tADCSTUP specification)
 * - Right-justified result
 * - High-speed mode disabled
 * - Tune mode 1
 * - Doze: ADC continues converting through system low-power entry (DOZEN = 0)
 * - Normal calibration sample time (3.5 ADCK cycles)
 * - 256-average calibration (RM recommended minimum)
 *
 * @param config Pointer to the configuration structure to populate. Must not be NULL.
 */
void SARADC_GetDefaultConfig(saradc_config_t *config);

/*!
 * @brief Initialize the SARADC module.
 *
 * Initialization sequence:
 * 1. Enable the peripheral clock.
 * 2. Release the peripheral reset (if supported by the platform).
 * 3. Assert then release software reset for ADCA (CTRL[RSTA]).
 * 4. Configure CFG0 via read-modify-write.
 * 5. Configure CFG1 via read-modify-write.
 * 6. Configure CTRL fields (DOZEN, CST_LONG, CAL_AVGS) via read-modify-write.
 *
 * On return the ADC is enabled and ready for calibration or conversion.
 *
 * @param base   SARADC peripheral base address.
 * @param config Pointer to the initialization configuration. Must not be NULL.
 * @retval kStatus_Success           Initialization succeeded.
 * @retval kStatus_InvalidArgument   @p base is not a valid SARADC peripheral address.
 */
status_t SARADC_Init(SARADC_Type *base, const saradc_config_t *config);

/*!
 * @brief Deinitialize the SARADC module.
 *
 * Clears CTRL[ADCEN] to terminate any active conversion, gates the peripheral
 * clock, and asserts the peripheral reset (if supported by the platform).
 *
 * @param base SARADC peripheral base address.
 * @retval kStatus_Success           Deinitialization succeeded.
 * @retval kStatus_InvalidArgument   @p base is not a valid SARADC peripheral address.
 */
status_t SARADC_DeInit(SARADC_Type *base);

/*! @} */

/*!
 * @name Calibration
 * @{
 */

/*!
 * @brief Perform all SARADC calibration routines.
 *
 * Executes in order:
 * 1. Offset calibration (CTRL[CALOFS]) - updates OFSTRIM.
 * 2. High-speed calibration (CTRL[CALHS]) - only when CFG1[HS] is set; updates HSTRIM.
 * 3. Gain and linearity calibration (CTRL[CAL_REQ]) - polls GCC[0].RDY, computes
 *    the 17-bit fixed-point gain result, writes GCR[0], and waits for STAT0[CAL_RDY].
 *
 * Must be called after @ref SARADC_Enable to ensure ADC enabled.
 * CTRL[CAL_AVGS] (set in @ref SARADC_Init) applies to all three calibration steps.
 *
 * @param base SARADC peripheral base address.
 * @retval kStatus_Success  All calibration steps completed successfully.
 * @retval kStatus_Timeout  A calibration poll loop exceeded @ref SARADC_CALIBRATION_TIMEOUT
 *                          iterations (only possible when the timeout is non-zero).
 */
status_t SARADC_DoCalibration(SARADC_Type *base);

/*!
 * @brief Restore calibration registers from a previously saved @ref saradc_calibration_value_t.
 *
 * Writes OFSTRIM, HSTRIM, CAL_GAR[0..32], and GCR[0] from the supplied structure.
 * GCR[n].RDY is set automatically so the hardware uses the restored values.
 * CTRL[ADCEN] is cleared before writing and restored afterwards. No CAL_RDY polling is performed.
 *
 * @param base SARADC peripheral base address.
 * @param ptrCalibrationValue Pointer to the calibration value structure to restore. Must not be NULL.
 */
void SARADC_SetCalibrationValue(SARADC_Type *base, const saradc_calibration_value_t *ptrCalibrationValue);

/*!
 * @brief Read back the current calibration registers into a @ref saradc_calibration_value_t.
 *
 * Reads OFSTRIM, HSTRIM, CAL_GAR[0..32], and GCR[0] into the supplied structure so the values
 * can be stored and later restored with @ref SARADC_SetCalibrationValue.
 * The GCR[n].RDY bit is excluded; only the 17-bit GCALR field is captured. CTRL[ADCEN] is
 * cleared before reading and restored afterwards.
 *
 * @param base SARADC peripheral base address.
 * @param ptrCalibrationValue Pointer to the calibration value structure to populate. Must not be NULL.
 */
void SARADC_GetCalibrationValue(SARADC_Type *base, saradc_calibration_value_t *ptrCalibrationValue);

/*! @} */

/*!
 * @name Configuration
 * @{
 */

/*!
 * @brief Populate a @ref saradc_cmd_config_t with reset-state defaults.
 *
 * Defaults applied:
 * - Single-ended A-side conversion
 * - Standard resolution (12-bit)
 * - Minimum sample time (3.5 ADCK)
 * - No hardware averaging
 * - Channel 0
 * - Compare disabled, wait-trigger disabled
 *
 * @param config Pointer to the command configuration structure. Must not be NULL.
 */
void SARADC_GetDefaultConversionCommandConfig(saradc_cmd_config_t *config);

/*!
 * @brief Configure a SARADC conversion command buffer entry.
 *
 * The command's CDIS (sequence terminator) bit is programmed from
 * @ref saradc_cmd_config_t::u32DisableCommand together with the other CMD fields.
 *
 * @param base SARADC peripheral base address.
 * @param index Command buffer index, range 1-20 (maps to CMD[0]-CMD[19]).
 * @param config Pointer to the command configuration.
 */
void SARADC_ConfigConversionCommand(SARADC_Type *base, uint32_t index, const saradc_cmd_config_t *config);

/*!
 * @brief Populate a @ref saradc_avgt_config_t with reset-state defaults.
 *
 * Defaults: average-with-timer disabled for ADCA; repeat count 1;
 * interval 0; prescaler *1.
 *
 * @param config Pointer to the configuration structure to populate. Must not be NULL.
 */
void SARADC_GetDefaultAverageTimerConfig(saradc_avgt_config_t *config);

/*!
 * @brief Configure the average-with-timer feature.
 *
 * Writes AVGT_CTRL and ITCFG registers via read-modify-write.
 *
 * @param base   SARADC peripheral base address.
 * @param config Pointer to the average-with-timer configuration. Must not be NULL.
 */
void SARADC_ConfigAverageTimer(SARADC_Type *base, const saradc_avgt_config_t *config);

/*!
 * @brief Configure the conversion pause register (PAUSE).
 *
 * Programs the pause enable bit and the pause-delay field from @p psConfig. Must be
 * configured before CTRL[ADCEN] is asserted. Called internally by @ref SARADC_Init.
 *
 * @param base     SARADC peripheral base address.
 * @param psConfig Pointer to the pause configuration. Must not be NULL.
 */
void SARADC_ConfigPause(SARADC_Type *base, const saradc_pause_config_t *psConfig);

/*!
 * @brief Configure the trigger control register (TCTRL).
 *
 * Programs the hardware Trigger0 enable bit and its delay-select field from
 * @p psConfig. Called internally by @ref SARADC_Init and exposed for dynamic update.
 *
 * @param base     SARADC peripheral base address.
 * @param psConfig Pointer to the trigger control configuration. Must not be NULL.
 */
void SARADC_ConfigTriggerControl(SARADC_Type *base, const saradc_trigger_config_t *psConfig);

/*!
 * @brief Configure the DMA enable and DMA trigger source register (DE).
 *
 * Programs the ADCA DMA enable bit and its DMA trigger source select from
 * @p psConfig. Called internally by @ref SARADC_Init and exposed for dynamic update.
 *
 * @param base     SARADC peripheral base address.
 * @param psConfig Pointer to the DMA configuration. Must not be NULL.
 */
void SARADC_ConfigDma(SARADC_Type *base, const saradc_dma_config_t *psConfig);

/*! @} */

/*!
 * @name Dynamic Update
 * @{
 */

/*!
 * @brief Enable the SARADC module.
 *
 * Call this after @ref SARADC_Init when the application is ready to start the ADC.
 *
 * @param base SARADC peripheral base address.
 */
static inline void SARADC_Enable(SARADC_Type *base)
{
    base->CTRL |= SARADC_CTRL_ADCEN_MASK;
}

/*!
 * @brief Disable the SARADC module.
 *
 * The peripheral clock and configuration registers are preserved; call
 * @ref SARADC_Enable to restart the ADC without re-initializing.
 *
 * @param base SARADC peripheral base address.
 */
static inline void SARADC_Disable(SARADC_Type *base)
{
    base->CTRL &= ~SARADC_CTRL_ADCEN_MASK;
}

/*!
 * @brief Read the conversion result for a command buffer entry.
 *
 * Reads RSLT[index-1] once and populates both members of @p result.
 * Reading the result register automatically clears the corresponding
 * RSLTRDY_STAT bit.
 *
 * @param base   SARADC peripheral base address.
 * @param index  Command buffer index, range 1-20.
 * @param result Pointer to the result structure to populate. Must not be NULL.
 */
static inline void SARADC_GetConversionResult(SARADC_Type *base, uint32_t index, saradc_conversion_result_t *result)
{
    assert(NULL != result);
    assert(index >= 1U && index <= SARADC_RSLT_RSLT_32B_RSLT_COUNT);

    uint32_t u32Raw = base->RSLT[index - 1U];
    result->u32Result32   = u32Raw;
    result->u16ResultLow  = (uint16_t)(u32Raw & 0xFFFFUL);
}

/*!
 * @brief Read the full 32-bit raw conversion result for a command buffer entry.
 *
 * Returns RSLT[index-1] as a single uint32_t. This is the most efficient path
 * when the average-with-timer summed value is required.
 * Reading the result register automatically clears the corresponding RSLTRDY_STAT bit.
 *
 * @param base  SARADC peripheral base address.
 * @param index Command buffer index, range 1-20.
 * @return Raw 32-bit RSLT register value.
 */
static inline uint32_t SARADC_GetConversionResult32(SARADC_Type *base, uint32_t index)
{
    assert(index >= 1U && index <= SARADC_RSLT_RSLT_32B_RSLT_COUNT);
    return base->RSLT[index - 1U];
}

/*!
 * @brief Read the low 16-bit conversion result for a command buffer entry.
 *
 * Returns RSLT_16B[index-1].RSLT_L directly as a uint16_t, equivalent to
 * bit[15:0] of the RSLT register.
 * Reading the result register automatically clears the corresponding
 * RSLTRDY_STAT bit.
 *
 * @param base  SARADC peripheral base address.
 * @param index Command buffer index, range 1-20.
 * @return Low 16-bit result (bit[15:0] of RSLT).
 */
static inline uint16_t SARADC_GetConversionResultLow(SARADC_Type *base, uint32_t index)
{
    assert(index >= 1U && index <= SARADC_RSLT_RSLT_16B_RSLT_16B_COUNT);
    return base->RSLT_16B[index - 1U].RSLT_L;
}

/*!
 * @brief Assert the software trigger.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_software_trigger_t values.
 */
static inline void SARADC_SetSoftwareTrigger(SARADC_Type *base, uint32_t mask)
{
    base->SWTRIG = mask;
}

/*!
 * @brief Enable the DMA request for ADCA.
 *
 * @param base SARADC peripheral base address.
 */
static inline void SARADC_EnableDmaA(SARADC_Type *base)
{
    base->DE |= SARADC_DE_DMAENAA_MASK;
}

/*!
 * @brief Disable the DMA request for ADCA.
 * @param base SARADC peripheral base address.
 */
static inline void SARADC_DisableDmaA(SARADC_Type *base)
{
    base->DE &= ~SARADC_DE_DMAENAA_MASK;
}

/*!
 * @brief Assert the software reset for ADCA (CTRL[RSTA]).
 *
 * @note CTRL[RSTA] is NOT self-clearing. After asserting reset, the logic high level
 *       must be held for more than 2 ADC functional clock cycles before invoking
 *       @ref SARADC_ReleaseResetADCA to release it explicitly.
 *
 * @param base SARADC peripheral base address.
 */
static inline void SARADC_ResetADCA(SARADC_Type *base)
{
    base->CTRL |= SARADC_CTRL_RSTA_MASK;
}

/*!
 * @brief Release the software reset for ADCA by clearing CTRL[RSTA].
 *
 * @note Must be called after the reset has been held for more than 2 ADC functional
 *       clock cycles, see @ref SARADC_ResetADCA.
 *
 * @param base SARADC peripheral base address.
 */
static inline void SARADC_ReleaseResetADCA(SARADC_Type *base)
{
    base->CTRL &= ~SARADC_CTRL_RSTA_MASK;
}

/*! @} */

/*!
 * @name Interrupt and Status
 * @{
 */

/*!
 * @brief Enable SARADC interrupts in the IE register.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_interrupt_t values.
 */
static inline void SARADC_EnableInterrupts(SARADC_Type *base, uint32_t mask)
{
    base->IE |= mask;
}

/*!
 * @brief Disable SARADC interrupts in the IE register.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_interrupt_t values.
 */
static inline void SARADC_DisableInterrupts(SARADC_Type *base, uint32_t mask)
{
    base->IE &= ~mask;
}

/*!
 * @brief Enable result-ready interrupts for one or more command buffers.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_cmd_mask_t values.
 */
static inline void SARADC_EnableResultReadyInterrupts(SARADC_Type *base, uint32_t mask)
{
    base->RSLTRDY_IE |= mask;
}

/*!
 * @brief Disable result-ready interrupts for one or more command buffers.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_cmd_mask_t values.
 */
static inline void SARADC_DisableResultReadyInterrupts(SARADC_Type *base, uint32_t mask)
{
    base->RSLTRDY_IE &= ~mask;
}

/*!
 * @brief Enable compare interrupts for one or more command buffers.
 *
 * The compare interrupt fires when a command's conversion result satisfies the
 * compare condition (CMD[CMPEN] must also be set for that command buffer).
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_cmd_mask_t values.
 */
static inline void SARADC_EnableCompareInterrupts(SARADC_Type *base, uint32_t mask)
{
    base->CMP_IE |= mask;
}

/*!
 * @brief Disable compare interrupts for one or more command buffers.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_cmd_mask_t values.
 */
static inline void SARADC_DisableCompareInterrupts(SARADC_Type *base, uint32_t mask)
{
    base->CMP_IE &= ~mask;
}

/*!
 * @brief Get scan sequence completion status flags for ADCA (STAT2[EOSI]).
 *
 * Returns STAT2[EOSIA].
 * Test the return value against @ref kSARADC_EndofScanAFlag.
 *
 * @param base SARADC peripheral base address.
 * @return OR combination of asserted end-of-scan flag bits from @ref saradc_scan_seq_status_flag_t.
 */
static inline uint32_t SARADC_GetScanSequenceStatusFlags(SARADC_Type *base)
{
    return base->STAT2 & SARADC_STAT2_EOSIA_MASK;
}

/*!
 * @brief Clear scan sequence completion status flags for ADCA (STAT2[EOSI]).
 *
 * Writes 1 to the selected STAT2[EOSIA] bit to clear it.
 * Bits not present in @p mask are not affected.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref kSARADC_EndofScanAFlag.
 */
static inline void SARADC_ClearScanSequenceStatusFlags(SARADC_Type *base, uint32_t mask)
{
    base->STAT2 = mask & SARADC_STAT2_EOSIA_MASK;
}

/*!
 * @brief Get the result-ready flags for all command buffers.
 *
 * Each bit indicates a conversion result is available in the corresponding RSLT register.
 * Flags clear automatically when the associated RSLT register is read by @ref SARADC_GetConversionResult.
 *
 * @param base SARADC peripheral base address.
 * @return Bitmask of ready results; use @ref saradc_cmd_mask_t to check individual commands.
 */
static inline uint32_t SARADC_GetResultReadyFlags(SARADC_Type *base)
{
    return base->RSLTRDY_STAT;
}

/*!
 * @brief Get the compare status flags for all command buffers.
 * @param base SARADC peripheral base address.
 * @return Bitmask of compare results; use @ref saradc_cmd_mask_t to check individual commands.
 */
static inline uint32_t SARADC_GetCompareStatusFlags(SARADC_Type *base)
{
    return base->CMP_STAT;
}

/*!
 * @brief Clear compare status flags for one or more command buffers.
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_cmd_mask_t values to clear.
 */
static inline void SARADC_ClearCompareStatusFlags(SARADC_Type *base, uint32_t mask)
{
    base->CMP_STAT = mask;
}

/*!
 * @brief Get error status flags for ADCA (STAT1).
 *
 * Returns the OR-combination of STAT1[INTVTIMEERR_FLAGA] and STAT1[OVERLAP_FLAGA].
 * Test the return value against @ref kSARADC_OverlapAFlag and @ref kSARADC_IntervalErrAFlag.
 *
 * @param base SARADC peripheral base address.
 * @return OR combination of asserted error flag bits from @ref saradc_error_status_flag_t.
 */
static inline uint32_t SARADC_GetErrorStatusFlags(SARADC_Type *base)
{
    return base->STAT1 & (SARADC_STAT1_INTVTIMEERR_FLAGA_MASK | SARADC_STAT1_OVERLAP_FLAGA_MASK);
}

/*!
 * @brief Clear error status flags for ADCA (STAT1).
 *
 * Writes 1 to the selected STAT1[INTVTIMEERR_FLAG] and STAT1[OVERLAP_FLAG] bits to clear them.
 * Bits not present in @p mask are not affected.
 *
 * @param base SARADC peripheral base address.
 * @param mask OR combination of @ref saradc_error_status_flag_t values.
 */
static inline void SARADC_ClearErrorStatusFlags(SARADC_Type *base, uint32_t mask)
{
    base->STAT1 = mask & (SARADC_STAT1_INTVTIMEERR_FLAGA_MASK | SARADC_STAT1_OVERLAP_FLAGA_MASK);
}

/*!
 * @brief Get general read-only status flags for ADCA (STAT0 and STAT2[STARTUPSTS]).
 *
 * Returns the OR-combination of:
 *   - STAT0[ADC_ACTIVEA]  - conversion in progress indicator
 *   - STAT0[CAL_RDY]      - calibration complete
 *   - STAT2[STARTUPSTSA]  - analog startup complete
 *
 * All flags are read-only; none can be cleared by software.
 * Test the return value against @ref kSARADC_AdcActiveAFlag,
 * @ref kSARADC_CalibrationReadyFlag, and @ref kSARADC_StartupDoneAFlag.
 *
 * @param base SARADC peripheral base address.
 * @return OR combination of asserted general status flag bits from @ref saradc_status_flag_t.
 */
static inline uint32_t SARADC_GetStatusFlags(SARADC_Type *base)
{
    /* STAT0: ADC_ACTIVEA and CAL_RDY at natural bit positions. */
    uint32_t u32Reg = base->STAT0 & (SARADC_STAT0_ADC_ACTIVEA_MASK | SARADC_STAT0_CAL_RDY_MASK);

    /* STAT2: STARTUPSTSA at natural bit position. */
    u32Reg |= base->STAT2 & SARADC_STAT2_STARTUPSTSA_MASK;

    return u32Reg;
}

/*!
 * @brief Get the command buffer index currently executing in ADCA (0 = idle).
 * @param base SARADC peripheral base address.
 * @return Active command index for ADCA (0~20).
 */
static inline uint32_t SARADC_GetActiveCommandA(SARADC_Type *base)
{
    return (base->STAT0 & SARADC_STAT0_CMDACTA_MASK) >> SARADC_STAT0_CMDACTA_SHIFT;
}

/*!
 * @brief Get the average-with-timer remaining repeat count for ADCA.
 * @param base SARADC peripheral base address.
 * @return Remaining sequence repeat count for ADCA.
 */
static inline uint32_t SARADC_GetAvgTimerStatusA(SARADC_Type *base)
{
    return (base->STAT0 & SARADC_STAT0_AVGTSTSA_MASK) >> SARADC_STAT0_AVGTSTSA_SHIFT;
}

/*!
 * @brief Get the command index that was executing when a trigger overlap occurred for ADCA.
 * @note Valid only when @ref kSARADC_OverlapAFlag is asserted.
 * @param base SARADC peripheral base address.
 * @return Command index that was active during the overlap event (1~20).
 */
static inline uint32_t SARADC_GetOverlapCommandA(SARADC_Type *base)
{
    return (base->STAT1 & SARADC_STAT1_OVERLAP_CMDA_MASK) >> SARADC_STAT1_OVERLAP_CMDA_SHIFT;
}

/*!
 * @brief Get the command index executing when an interval timer error occurred for ADCA.
 * @note Valid only when @ref kSARADC_IntervalErrAFlag is asserted.
 * @param base SARADC peripheral base address.
 * @return Command index that was active during the interval error (1~20).
 */
static inline uint32_t SARADC_GetIntervalErrCommandA(SARADC_Type *base)
{
    return (base->STAT1 & SARADC_STAT1_INTVTIMEERR_CMDA_MASK) >> SARADC_STAT1_INTVTIMEERR_CMDA_SHIFT;
}

/*! @} */

#if defined(__cplusplus)
}
#endif

/*! @}*/

#endif /* FSL_SAR_ADC_H_ */
