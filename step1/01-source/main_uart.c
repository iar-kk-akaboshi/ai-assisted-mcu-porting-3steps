/*
 * File: main_uart.c
 * Copyright (c) 2026 hiroki.akaboshi@qt.io
 * SPDX-License-Identifier: MIT
 *
 * Released under the MIT License.
 * See LICENSE file in the project root for full license information.
 * This software is provided "AS IS", without warranty of any kind.
 */

#include "8051device.h"


#define LED_TOGGLE()   (P1 ^= 0x08)          // P1.3: LED Toggle
#define LED_OFF()      (P1 &= ~0x08)         // P1.3: LED Off
#define SW2_STATE()    ((P1 & 0x10) ? 1 : 0) // P1.4: Push Switch (0 when pressed)

#define VDD_MV         3300UL                // Supply voltage [mV] (3.3V)
#define R_LOAD_KOHM    1UL                   // Emitter resistance [kΩ] (1kΩ)
#define UART0_RELOAD   (65536UL - ((24000000UL + 115200UL) / (2UL * 115200UL)))


//-----------------------------------------------------------------------------
// Low-level initialization function for the 8051 microcontroller.
// This function is called before the main() function and is used to
// configure essential hardware settings, such as disabling the watchdog timer.
// Returning 1 indicates that the C runtime should continue with the normal
//  initialization process.
//-----------------------------------------------------------------------------
__near_func __root char __low_level_init(void) {
    SFRPAGE = 0x00;
    PCA0MD &= ~0x40;  // Disable watchdog timer
    return 1;
}

volatile unsigned int ms10_count = 0;
unsigned int sw_count = 0;

unsigned char sw_prev = 1;
unsigned char sw_curr = 1;
unsigned int  adc_raw;
unsigned long voltage_mv;
unsigned long lux;

union {
    unsigned long alldata;
    struct {
        unsigned char day;
        unsigned char month;
        unsigned short year;
    } date_t;
} date ={    .date_t = { .day = 1, .month = 11, .year = 2026 }};


unsigned char date_command_index = 0;
unsigned char date_data_index = 0;
unsigned char date_receiving_data = 0;

char uart_put_buf[20];  // Global buffer exposed for testing

//-----------------------------------------------------------------------------
// Wait Function (24 MHz clock)
//-----------------------------------------------------------------------------
void delay(unsigned int ms) {
    volatile unsigned int i;
    while (ms--) {
        for (i = 0; i < 2000; i++) {
          
        }
    }
}

//-----------------------------------------------------------------------------
// UART0 Output Functions
//-----------------------------------------------------------------------------

void uart_putchar(unsigned char c);

#ifndef TEST_MODE
void uart_putchar(unsigned char c) {
    while (!SCON0_bit.TI0);  // Wait for UART transmit flag
    SCON0_bit.TI0 = 0;  // Clear transmit interrupt flag
    SBUF0 = c;  // Write character to UART transmit buffer
}
#endif

void uart_puts(const char *s) {
    while (*s) {
        uart_putchar(*s++);
    }
}

void uart_put_uint_padded(unsigned long val, unsigned char digits, char padding) {
    unsigned char i;

    for (i = 0; i < digits; i++) {
        uart_put_buf[i] = padding;
    }

    if (val == 0) {
        uart_put_buf[digits - 1] = '0';
    } else {
        i = digits;
        while ((val > 0) && (i > 0)) {
            uart_put_buf[--i] = (val % 10) + '0';
            val /= 10;
        }
    }

    for (i = 0; i < digits; i++) {
        uart_putchar(uart_put_buf[i]);
    }
}

void uart_put_uint(unsigned long val, unsigned char digits) {
    uart_put_uint_padded(val, digits, ' ');
}

void uart_newline(void) {
    uart_putchar('\r');
    uart_putchar('\n');
}

//-----------------------------------------------------------------------------
// UART0 Input Functions
//-----------------------------------------------------------------------------
void uart_process_rx(void) {
    static const char date_command[] = "DATE";
    unsigned char rx_byte;

    if (!SCON0_bit.RI0) {  // Check UART receive interrupt flag
        return;
    }

    rx_byte = SBUF0;  // Read character from UART receive buffer
    SCON0_bit.RI0 = 0;  // Clear receive interrupt flag

    if (date_receiving_data) {
        date.alldata |= (unsigned long)rx_byte << (date_data_index * 8);
        date_data_index++;
        if (date_data_index == 4) {
            date_data_index = 0;
            date_receiving_data = 0;
        }
        return;
    }

    if (rx_byte == (unsigned char)date_command[date_command_index]) {
        date_command_index++;
        if (date_command_index == 4) {
            date.alldata = 0;
            date_data_index = 0;
            date_receiving_data = 1;
            date_command_index = 0;
        }
    } else {
        date_command_index = (rx_byte == 'D') ? 1 : 0;
    }
}

//-----------------------------------------------------------------------------
// Timer2 Interrupt Service Routine (10ms interval @ 24 MHz)
//-----------------------------------------------------------------------------
#pragma vector = 0x2B
__interrupt void Timer2_ISR(void) {
    unsigned char sfrpage_save = SFRPAGE;
    SFRPAGE = 0x00;

    TMR2CN_bit.TF2H = 0;  // Clear Timer 2 overflow flag

    ms10_count++;
    if (ms10_count >= 50) {
        ms10_count = 0;
        LED_TOGGLE();  // Toggle LED on P1.3
    }

    SFRPAGE = sfrpage_save;
}

//-----------------------------------------------------------------------------
// ADC0 Single Conversion Function
//-----------------------------------------------------------------------------
unsigned int read_adc0(void) {
    unsigned int result;

    ADC0CN_bit.AD0INT = 0;  // Clear ADC conversion complete flag
    ADC0CN_bit.AD0BUSY = 1;  // Start ADC conversion
    while (!ADC0CN_bit.AD0INT);  // Wait for conversion to complete

    result  = ((unsigned int)ADC0H << 8);  // Read ADC result high byte
    result |= ADC0L;  // Read ADC result low byte
    return result;
}


// ----------------------------------------------------------------------------
// Judge the condition based on the input value 'a'.
// ----------------------------------------------------------------------------
int judge_condition(unsigned int a) {
  if (~a == 0x0003) {
        return 0;
    } else {
        return 1; 
    }
}



