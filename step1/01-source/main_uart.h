/*
 * File: main_uart.h
 * Copyright (c) 2026 hiroki.akaboshi@qt.io
 * SPDX-License-Identifier: MIT
 *
 * Released under the MIT License.
 * See LICENSE file in the project root for full license information.
 * This software is provided "AS IS", without warranty of any kind.
 */

#ifndef MAIN_UART_H
#define MAIN_UART_H

//-----------------------------------------------------------------------------
// Macro Definitions
//-----------------------------------------------------------------------------
#define LED_TOGGLE()   (P1 ^= 0x08)          // P1.3: LED Toggle
#define LED_OFF()      (P1 &= ~0x08)         // P1.3: LED Off
#define SW2_STATE()    ((P1 & 0x10) ? 1 : 0) // P1.4: Push Switch (0 when pressed)

#define VDD_MV         3300UL                // Supply voltage [mV] (3.3V)
#define R_LOAD_KOHM    1UL                   // Emitter resistance [kΩ] (1kΩ)
#define UART0_RELOAD   (65536UL - ((24000000UL + 115200UL) / (2UL * 115200UL)))

//-----------------------------------------------------------------------------
// Global Variables (extern)
//-----------------------------------------------------------------------------
extern volatile unsigned int ms10_count;
extern unsigned int sw_count;
extern unsigned char sw_prev;
extern unsigned char sw_curr;
extern unsigned int adc_raw;
extern unsigned long voltage_mv;
extern unsigned long lux;
extern union {
    unsigned long alldata;
    struct {
        unsigned char day;
        unsigned char month;
        unsigned short year;
    } date_t;
} date;

extern unsigned char date_command_index;
extern unsigned char date_data_index;
extern unsigned char date_receiving_data;

extern char uart_put_buf[20];

//-----------------------------------------------------------------------------
// Function Prototypes
//-----------------------------------------------------------------------------
void uart_putchar(unsigned char c);
void delay(unsigned int ms);
void uart_puts(const char *s);
void uart_put_uint_padded(unsigned long val, unsigned char digits, char padding);
void uart_put_uint(unsigned long val, unsigned char digits);
void uart_newline(void);
void uart_process_rx(void);
unsigned int read_adc0(void);
int judge_condition(unsigned int a);

#endif // MAIN_UART_H
