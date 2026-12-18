/* AI-assisted 8051-to-PSC1M3 migration case study.
 * Application-specific implementation extracted from the migration result.
 * Copyright (c) 2026 Hiroki Akaboshi.
 *
 * This file is provided "AS IS", without warranty
 * of any kind, express or implied.
 *
 * No license to modify, redistribute, sublicense,
 * or commercially exploit this file is granted
 * beyond the permissions expressly authorized
 * by the applicable rights holders.
 *
 * The Infineon SDK, BSP, and original base project
 * are not included in this distribution.
 */
#include "ported_app.h"
#include "cybsp.h"
#include "cycfg.h"
#include "cy_utils.h"
#include "cy_vadc.h"
#include <stdbool.h>
#include <stdint.h>

#define CORE_CLOCK_HZ       48000000UL
#define TICK_HZ             1000UL
#define LED_PERIOD_TICKS    500U
#define DEBOUNCE_MS         50U
#define ADC_CHANNEL         7U
#define ADC_RESULT_REGISTER 0U
#define ADC_FULL_SCALE      4095UL
#define ADC_REFERENCE_MV    3300UL

static volatile uint32_t ticks;
static volatile uint16_t led_ticks;
static uint16_t sw_count;
static uint8_t sw_previous = 1U;
static uint8_t date_day = 1U;
static uint8_t date_month = 11U;
static uint16_t date_year = 2026U;
static uint8_t date_command_index;
static uint8_t date_data_index;
static bool date_receiving_data;

void SysTick_Handler(void)
{
    ticks++;
    led_ticks++;
    if (led_ticks >= LED_PERIOD_TICKS)
    {
        led_ticks = 0U;
        Cy_GPIO_ToggleOutput(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
    }
}

static void delay_ms(uint32_t duration)
{
    uint32_t start = ticks;

    /* Include the partial tick at entry so the wait is at least duration. */
    while ((ticks - start) <= duration)
    {
    }
}

static void uart_putchar(uint8_t value)
{
    Cy_UART_CH_Transmit(CYBSP_DEBUG_UART_HW, value);
}

static void uart_puts(const char *text)
{
    while (*text != '\0')
    {
        uart_putchar((uint8_t)*text++);
    }
}

static void uart_put_uint_padded(uint32_t value, uint8_t digits, char padding)
{
    char buffer[5];
    uint8_t i;

    for (i = 0U; i < digits; i++)
    {
        buffer[i] = padding;
    }
    if (value == 0U)
    {
        buffer[digits - 1U] = '0';
    }
    else
    {
        i = digits;
        while ((value > 0U) && (i > 0U))
        {
            buffer[--i] = (char)('0' + (value % 10U));
            value /= 10U;
        }
    }
    for (i = 0U; i < digits; i++)
    {
        uart_putchar((uint8_t)buffer[i]);
    }
}

static void uart_newline(void)
{
    uart_puts("\r\n");
}

static void uart_process_rx(void)
{
    static const char command[] = "DATE";
    uint8_t value;

    if (Cy_USIC_CH_GetReceiveBufferStatus(CYBSP_DEBUG_UART_HW) == 0U)
    {
        return;
    }

    value = (uint8_t)Cy_UART_CH_GetReceivedData(CYBSP_DEBUG_UART_HW);
    if (date_receiving_data)
    {
        switch (date_data_index)
        {
            case 0U:
                date_day = value;
                break;
            case 1U:
                date_month = value;
                break;
            case 2U:
                date_year = value;
                break;
            case 3U:
                date_year |= (uint16_t)((uint16_t)value << 8U);
                break;
            default:
                break;
        }
        date_data_index++;
        if (date_data_index == 4U)
        {
            date_data_index = 0U;
            date_receiving_data = false;
        }
    }
    else if (value == (uint8_t)command[date_command_index])
    {
        date_command_index++;
        if (date_command_index == 4U)
        {
            date_day = 0U;
            date_month = 0U;
            date_year = 0U;
            date_data_index = 0U;
            date_receiving_data = true;
            date_command_index = 0U;
        }
    }
    else
    {
        date_command_index = (value == (uint8_t)'D') ? 1U : 0U;
    }
}

static void adc_init(void)
{
    static const Cy_VADC_GLOBAL_CONFIG_t global_config = {0};
    static const Cy_VADC_GROUP_CONFIG_t group_config =
    {
        .class0 =
        {
            .sample_time_std_conv = 15U,
            .conversion_mode_standard = CY_VADC_CONVMODE_12BIT,
        },
        .arbiter_mode = CY_VADC_GROUP_ARBMODE_ALWAYS,
    };
    static const Cy_VADC_CHANNEL_CONFIG_t channel_config =
    {
        .input_class = CY_VADC_CHANNEL_CONV_GROUP_CLASS0,
        .alternate_reference = CY_VADC_CHANNEL_REF_INTREF,
        .result_reg_number = ADC_RESULT_REGISTER,
        .result_alignment = CY_VADC_RESULT_ALIGN_RIGHT,
        .alias_channel = -1,
    };
    static const Cy_VADC_SCAN_CONFIG_t scan_config =
    {
        .conv_start_mode = CY_VADC_STARTMODE_WFS,
        .req_src_priority = CY_VADC_GROUP_RS_PRIORITY_1,
    };

    Cy_GPIO_SetMode(CY_GPIO_PORT2, 2U, CY_GPIO_MODE_INPUT_TRISTATE);
    Cy_GPIO_DisableDigitalInput(CY_GPIO_PORT2, 2U);
    Cy_VADC_GLOBAL_Init(VADC, &global_config);
    Cy_SCU_CLOCK_SetAdcClockSrc(CY_SCU_CLOCK_ADCCLKSRC_32MHZ);
    Cy_VADC_GLOBAL_SHS_SetAnalogReference(SHS0, CY_VADC_GLOBAL_SHS_AREF_EXTERNAL_VDD_UPPER_RANGE);
    Cy_VADC_GROUP_Init(VADC_G0, &group_config);
    Cy_VADC_GROUP_SetPowerMode(VADC_G0, CY_VADC_GROUP_POWERMODE_NORMAL);
    while (Cy_VADC_GROUP_GetPowerMode(VADC_G0) != CY_VADC_GROUP_POWERMODE_NORMAL)
    {
    }
    Cy_VADC_GLOBAL_StartupCalibration(VADC);
    Cy_VADC_GROUP_ChannelInit(VADC_G0, ADC_CHANNEL, &channel_config);
    Cy_VADC_GROUP_ScanInit(VADC_G0, &scan_config);
    Cy_VADC_GROUP_ScanAddChannelToSequence(VADC_G0, ADC_CHANNEL);
}

static uint16_t read_adc(void)
{
    uint32_t result;

    Cy_VADC_GROUP_ScanTriggerConversion(VADC_G0);
    do
    {
        result = Cy_VADC_GROUP_GetDetailedResult(VADC_G0, ADC_RESULT_REGISTER);
    }
    while ((result & VADC_G_RES_VF_Msk) == 0U);
    return (uint16_t)(result & ADC_FULL_SCALE);
}

static void report_switch_press(void)
{
    if (sw_count != 0xfffcU)
    {
        uint32_t voltage_mv = ((uint32_t)read_adc() * ADC_REFERENCE_MV) / ADC_FULL_SCALE;
        uint32_t lux = (voltage_mv * 100UL) / 33UL;

        uart_puts("CNT: ");
        uart_put_uint_padded(sw_count, 5U, ' ');
        uart_puts("  |  Lux: ");
        uart_put_uint_padded(lux, 5U, ' ');
    }
    else
    {
        uart_puts("cnt=");
        uart_put_uint_padded(sw_count, 5U, ' ');
    }

    uart_puts("    YYYYMMDD=");
    uart_put_uint_padded(date_year, 4U, '0');
    uart_put_uint_padded(date_month, 2U, '0');
    uart_put_uint_padded(date_day, 2U, '0');
    uart_newline();
}

void ported_app_init(void)
{
    static const Cy_GPIO_CONFIG_t switch_config =
    {
        .mode = CY_GPIO_MODE_INPUT_PULL_UP,
    };
    if (SystemCoreClock != CORE_CLOCK_HZ)
    {
        CY_ASSERT(0);
        for (;;) {}
    }
    Cy_GPIO_Init(CY_GPIO_PORT2, 6U, &switch_config);
    Cy_GPIO_SetOutputLow(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
    adc_init();
    if (SysTick_Config(SystemCoreClock / TICK_HZ) != 0U)
    {
        CY_ASSERT(0);
        for (;;)
        {
        }
    }

    uart_newline();
    uart_puts("=== UART Output Start ===");
    uart_newline();
    uart_puts("Press SW2 to update counter");
    uart_newline();

 }

void ported_app_run(void)
{
    for (;;)
    {
        uint8_t sw_current;

        uart_process_rx();
        sw_current = (uint8_t)Cy_GPIO_GetInput(CY_GPIO_PORT2, 6U);
        if ((sw_previous == 1U) && (sw_current == 0U))
        {
            sw_count++;
            report_switch_press();
            delay_ms(DEBOUNCE_MS);
        }
        sw_previous = sw_current;
    }
}
