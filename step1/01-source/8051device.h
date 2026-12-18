/*
 * File: 8051device.h
 * Copyright (c) 2026 hiroki.akaboshi@qt.io
 * SPDX-License-Identifier: MIT
 *
 * Released under the MIT License.
 * See LICENSE file in the project root for full license information.
 * This software is provided "AS IS", without warranty of any kind.
 */
#ifndef DEVICE_8051_H
#define DEVICE_8051_H

#pragma language=save
#pragma language=extended

__sfr __no_init volatile unsigned char P0       @ 0x80;
__sfr __no_init volatile unsigned char P1       @ 0x90;
__sfr __no_init volatile unsigned char P0MDOUT @ 0xA4;
__sfr __no_init volatile unsigned char P1MDOUT @ 0xA5;
__sfr __no_init volatile unsigned char P2MDOUT @ 0xA6;
__sfr __no_init volatile unsigned char P0MDIN  @ 0xF1;
__sfr __no_init volatile unsigned char P1MDIN  @ 0xF2;
__sfr __no_init volatile unsigned char P2MDIN  @ 0xF3;
__sfr __no_init volatile unsigned char P2SKIP  @ 0xD6;
__sfr __no_init volatile unsigned char XBR0    @ 0xE1;
__sfr __no_init volatile unsigned char XBR2    @ 0xC7;
__sfr __no_init volatile unsigned char SFRPAGE @ 0xA7;
__sfr __no_init volatile unsigned char PCA0MD  @ 0xD9;
__sfr __no_init volatile unsigned char OSCICN  @ 0xA1;
__sfr __no_init volatile unsigned char CLKSEL  @ 0x8F;
__sfr __no_init volatile unsigned char CKCON   @ 0x8E;
__sfr __no_init volatile unsigned char REF0CN  @ 0xD1;
__sfr __no_init volatile unsigned char ADC0MX  @ 0xBB;
__sfr __no_init volatile unsigned char ADC0CF  @ 0xBC;
__sfr __no_init volatile unsigned char ADC0L   @ 0xBD;
__sfr __no_init volatile unsigned char ADC0H   @ 0xBE;
__sfr __no_init volatile unsigned char TMR2RLL @ 0xCA;
__sfr __no_init volatile unsigned char TMR2RLH @ 0xCB;
__sfr __no_init volatile unsigned char TMR2L   @ 0xCC;
__sfr __no_init volatile unsigned char TMR2H   @ 0xCD;
__sfr __no_init volatile unsigned char SBUF0    @ 0x99;
__sfr __no_init volatile unsigned char SMOD0    @ 0xA9;
__sfr __no_init volatile unsigned char SBCON0  @ 0xAB;
__sfr __no_init volatile unsigned char SBRLL0  @ 0xAC;
__sfr __no_init volatile unsigned char SBRLH0  @ 0xAD;

__sfr __no_init volatile union {
    unsigned char SCON0;
    struct {
        unsigned char RI0 : 1;
        unsigned char TI0 : 1;
        unsigned char : 6;
    } SCON0_bit;
} @ 0x98;

__sfr __no_init volatile union {
    struct {
        unsigned char : 2;
        unsigned char TR2 : 1;
        unsigned char : 4;
        unsigned char TF2H : 1;
    } TMR2CN_bit;
} @ 0xC8;

__sfr __no_init volatile union {
    struct {
        unsigned char : 5;
        unsigned char ET2 : 1;
        unsigned char : 1;
        unsigned char EA : 1;
    } IE_bit;
} @ 0xA8;

__sfr __no_init volatile union {
    unsigned char ADC0CN;
    struct {
        unsigned char : 4;
        unsigned char AD0BUSY : 1;
        unsigned char AD0INT : 1;
        unsigned char : 2;
    } ADC0CN_bit;
} @ 0xE8;

#pragma language=restore
#endif
