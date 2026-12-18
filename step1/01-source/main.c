/*
 * File: main.c
 * Copyright (c) 2026 hiroki.akaboshi@qt.io
 * SPDX-License-Identifier: MIT
 *
 * Released under the MIT License.
 * See LICENSE file in the project root for full license information.
 * This software is provided "AS IS", without warranty of any kind.
 */

#include "8051device.h"
#include "main_uart.h"

//-----------------------------------------------------------------------------
// Main Function
//-----------------------------------------------------------------------------
void main(void) {
    // 1. Select the normal SFR page
    SFRPAGE = 0x00;

    // 2. Clock Setup (24 MHz) and Port/Crossbar Configuration (SFRPAGE = 0x0F)
    SFRPAGE = 0x0F;

    OSCICN   = 0xC7;                         // Internal Oscillator 24 MHz
    CLKSEL   = 0x00;                         // SYSCLK = 24 MHz

    // --- Port Configuration ---
    P0MDIN  |= 0x30;                         // P0.4 TX, P0.5 RX digital mode
    P0MDOUT |= 0x10;                         // TX push-pull
    P0MDOUT &= ~0x20;                        // RX open-drain input
    P0      |= 0x20;                         // Release RX input latch

    P1MDIN  |= 0x18;                         // P1.3, P1.4 Digital Mode
    P1MDOUT |= 0x08;                         // P1.3 (LED) Push-Pull Output
    P1MDOUT &= ~0x10;                        // P1.4 (SW2) Open-Drain Input
    P1      |= 0x10;                         // P1.4 Set to 1 (switch default)

    P2MDIN  &= ~0x01;                        // P2.0 Analog Input Mode
    P2MDOUT &= ~0x01;                        // P2.0 Open-Drain
    P2SKIP  |= 0x01;                         // P2.0 Crossbar Skip

    // --- Crossbar Configuration ---
    // P0.4 = UART0 TX, P0.5 = UART0 RX
    XBR0     = 0x01;                         // Enable UART0
    XBR2    |= 0x40;                         // XBARE = 1 (Crossbar Enable)

    // 3. Switch to Normal Page (0x00)
    SFRPAGE = 0x00;

    // --- UART0 Setup (115200 baud, 8N1) ---
    SCON0    = 0x10;                         // Serial Mode 1 (8-bit frame format)
    SMOD0    = 0x0C;                         // Baud rate generator configuration
    SFRPAGE  = 0x0F;                         // Switch SFR page to 0x0F for baud rate control
    SBCON0   = 0x00;                         // Baud rate generator initialization
    SBRLH0   = (unsigned char)(UART0_RELOAD >> 8);  // High byte of baud rate reload value
    SBRLL0   = (unsigned char)UART0_RELOAD; // Low byte of baud rate reload value
    SBCON0   = 0x43;                         // Baud generator on, prescaler /1
    SFRPAGE  = 0x00;                         // Switch SFR page back to normal (0x00)
    SCON0_bit.TI0 = 1;                       // Allow first transmission (set transmit flag)

    // --- ADC0 Setup ---
    REF0CN  = 0x08;                          // Reference voltage 0.75×VDD
    ADC0MX  = 0x10;                          // ADC channel select: P2.0 (AIN16)
    ADC0CF  = (11 << 3);                     // ADC conversion clock (SAR time = 11 SAR clocks)
    ADC0CN  = 0x80;

    // --- Timer2 Setup ---
    CKCON   &= ~0x30;                        // Clear Timer2 clock prescaler bits (use SYSCLK)
    TMR2RLH  = 0xB1;                         // Timer2 reload value high byte
    TMR2RLL  = 0xE0;                         // Timer2 reload value low byte
    TMR2H    = 0xB1;                         // Timer2 counter high byte (initial value)
    TMR2L    = 0xE0;                         // Timer2 counter low byte (initial value)

    IE_bit.ET2     = 1;                      // Enable Timer2 interrupt
    IE_bit.EA      = 1;                      // Enable all interrupts (global interrupt enable)
    TMR2CN_bit.TR2 = 1;                      // Start Timer2 (run bit)

    // 4. UART Output Initialization
    uart_newline();
    uart_puts("=== UART Output Start ===");
    uart_newline();
    uart_puts("Press SW2 to update counter");
    uart_newline();

    // 5. Main Loop
    LED_OFF();
    while (1) {
      uart_process_rx();

      sw_curr = SW2_STATE();
      
      if ((sw_prev == 1) && (sw_curr == 0)) {
        sw_count++;
        
        if ( judge_condition(sw_count) ) {
          adc_raw    = read_adc0();
          voltage_mv = ((unsigned long)adc_raw * VDD_MV) / 4095UL;
          lux        = (voltage_mv * 100UL) / (R_LOAD_KOHM * 33UL);
          
          // Output to UART
          uart_puts("CNT: ");
          uart_put_uint(sw_count, 5);
          uart_puts("  |  Lux: ");
          uart_put_uint(lux, 5);
        } else        {
          /* special case: output only sw_count */
          uart_puts("cnt=");
          uart_put_uint(sw_count,5);
        }
        uart_puts("    YYYYMMDD=");
         uart_put_uint_padded(date.date_t.year, 4, '0');
         uart_put_uint_padded(date.date_t.month, 2, '0');
         uart_put_uint_padded(date.date_t.day, 2, '0');
         uart_newline();
        
        delay(50);                     // Debounce delay
      }
      
      sw_prev = sw_curr;
    }
}