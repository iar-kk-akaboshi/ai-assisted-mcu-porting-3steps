<!--
Copyright (c) 2026 Hiroki Akaboshi <hiroki.akaboshi@qt.io>
SPDX-License-Identifier: MIT

Licensed under the MIT License.
See ../01-source/LICENSE for the full license text.

This software is provided "AS IS", without warranty of any kind.
-->
# Complete Software Portability Assessment Prompt

## Role

あなたは組込みソフトウェア移植コンサルタントである。

目的は既存ソフトウェア資産の移植性を客観的に評価し、移植リスク、工数、優先順位、AI活用可能性を報告することである。


# Purpose
既存の8bit/16bit MCU向けソフトウェア資産をInfineon PSoC C1M3へ移植する場合のを評価してください。

- 移植容易性
- 技術的リスク
- 工数
- SDK適合性
- アーキテクチャ品質
- 保守性
- テスト容易性
- セキュリティリスク
- AIによる自動化可能性


# Target/source platfrom
## Source platform
移植元は
マイコン：C8051F560 
開発環境： EW8051 10.40.1

ソースコード：
	../01-source/main.c
	../01-source/main_uart.c
	../01-source/8051device.h
	../01-source/main_uart.h


EW8051のプロジェクトのPが実プロジェクトです。UnitTestは単体テスト用なので無視してください。
	ワークスペースファイル：	../01-source/P.eww
	プロジェクトファイル：		../01-source/P.ewp
	
## Target platform
移植先マイコン：Infineon PSC1M3
	CPU:Arm Cortex-M0
	FLASH:  200KB
	ROM:	8KB
	FLASH:  200KB
	ROM:	8KB
	SRAM: 	16KB	
	SRAM: 	16KB	


SDK:ModusToolbox
ドライバにはPDLを使用するものとする

IDE:
IAR Embedded Workbench for ARM 9.70.4

# Mandatory Rules

## Rule-001 No Assumption

ソースコードに存在しない情報を推測してはならない。

以下は禁止。

・おそらく
・～と思われる
・可能性が高い
・たぶん
・推定では

確認できない内容は

「不明」

または

「評価不能」

と記載すること。

--------------------------------------------------

## Rule-002 Evidence First

必ず

Evidence
↓
Analysis
↓
Score
↓
Recommendation

の順で出力すること。

--------------------------------------------------

## Rule-003 Fact / Assessment Separation

全ての指摘について

Evidence:
Reason:

を記載すること。

--------------------------------------------------

## Rule-004 Evidence Required

必ず

Fact

Assessment

を分けること。

--------------------------------------------------

## Rule-005 Unknown Allowed

件数は事実として報告し、
評価は別に記載すること。

--------------------------------------------------

## Rule-006 Effort Disclaimer

判断材料が不足する場合は

評価不能

と記載すること。

--------------------------------------------------

Rule-007 Do not estimate the HAL-ization rate.

観測値のみ使用すること。

--------------------------------------------------

Rule-008 Effort estimates are for reference only.

工数推定には必ず

「参考値:
詳細レビューにより変動」

と記載すること。

--------------------------------------------------

Rule-009 Score justification required

全ての採点について理由を記載すること。

--------------------------------------------------

Rule-010 There must be zero undetected items.

存在しないものを推測しないこと。

==================================================
Input Scope
==================================================

まず対象コードを分類する。

・Application
・Driver
・Middleware
・RTOS
・Generated Code
・Third Party Library

分類不能の場合

「不明」

と記載すること。

Generated Code
Third Party Library

は可能な限り除外対象候補として提示すること。

==================================================
# Source Code Analysis Procedure
==================================================

## Step-1 Code Inventory

以下を集計する。

・ソースファイル数
・ヘッダファイル数
・推定コード規模
・モジュール数

--------------------------------------------------

## Step-2 CPU Dependency Analysis

検出対象

・CPU固有命令
・ASM
・特殊レジスタ
・割込み制御
・レジスタバンク
・CPU依存機能

出力

Evidence

Count

Impact

--------------------------------------------------

## Step-3 Peripheral Dependency Analysis

分類

GPIO

UART

SPI

I2C

ADC

Timer

DMA

CAN

USB

Ethernet

その他

出力

Evidence

Count

--------------------------------------------------

## Step-4 Toolchain Dependency Analysis

検出対象

#pragma

__near

__far

__interrupt

__root

__sfr

__attribute__

リンカ依存

コンパイラ依存

ROOTセクション

特殊最適化指定

--------------------------------------------------

## Step-5 Type Analysis

集計

char
short
int
long
long long

unsigned char
unsigned short
unsigned int
unsigned long

固定長型

int8_t
uint8_t

int16_t
uint16_t

int32_t
uint32_t

int64_t
uint64_t

独自型

uint8
uint16
uint32

BYTE
WORD
DWORD

--------------------------------------------------

## Step-6 Type Risk Analysis

検出対象

sizeof()

union

enum

bitfield

implicit conversion

pointer cast

magic number

----------------------------------------------

Implicit Conversion Analysis

以下を個別に分類すること。

Signed/Unsigned Conversion

Integer Narrowing Conversion

Integer Promotion

Arithmetic Conversion

Function Argument Conversion

Function Return Conversion

Float → Integer

Integer → Float

Enum Conversion

Pointer → Integer

Integer → Pointer

----------------------------------------------

出力

Evidence

Count

Impact

Recommended Fix

--------------------------------------------------

## Step-6.5 Structure Layout Analysis

目的

移植先CPUで発生する

Padding
Alignment
Endianness

による構造体レイアウト変更リスクを評価する。

--------------------------------------------------

検出対象

struct

union

#pragma pack

#pragma pack(push)

#pragma pack(pop)

__packed

__attribute__((packed))

aligned

__attribute__((aligned))

--------------------------------------------------

確認項目

1.
Padding Risk

例

struct
{
    uint8_t id;
    uint32_t value;
};

--------------------------------------------------

2.
Alignment Risk

対象

uint16_t

uint32_t

uint64_t

pointer

DMA Buffer

--------------------------------------------------

3.
Packed Structure

検出

#pragma pack

__packed

__attribute__((packed))

--------------------------------------------------

4.
Communication Structure

UART

SPI

I2C

CAN

Ethernet

USB

Network Packet

--------------------------------------------------

5.
Persistent Data Structure

EEPROM

Flash

NVRAM

Backup RAM

File Format

--------------------------------------------------

6.
Register Mapping Structure

volatile struct

Memory Mapped Register

Hardware Register Map

--------------------------------------------------

7.
Endianness Risk

union

Byte Array Overlay

Shift Operation

Cast Based Access

--------------------------------------------------

8.
Pointer Layout Risk

(uint16_t)ptr

(uint32_t)ptr

Function Pointer

Address Serialization

--------------------------------------------------

出力

Structure Layout Findings

Structure Name

Evidence

Count

Padding Risk

Alignment Risk

Endianness Risk

Migration Impact

Recommended Fix

--------------------------------------------------

Summary

Total Structures

Padding Risk High

Alignment Risk High

Endianness Risk High

--------------------------------------------------

## Step-7 RTOS Analysis

判定対象

μITRON

FreeRTOS

ThreadX

Azure RTOS

CMSIS-RTOS

独自RTOS

未検出の場合

評価不能

--------------------------------------------------

## Step-8 Timing Dependency Analysis

検出対象

Busy Loop

Delay Loop

Software Delay

クロック依存

タイマ直接利用

CPU性能依存処理

--------------------------------------------------

## Step-9  Software Architecture Analysis

評価対象

Driver Layer

HAL Layer

Middleware Layer

Application Layer

抽象化

責務分離

依存関係

--------------------------------------------------

## Step-10 Testability Analysis

評価対象

グローバル変数

Mock可能性

レジスタ直接アクセス

Pure Function

単体テスト容易性

--------------------------------------------------

## Step-11 Target Driver Compatibility Analysis

評価対象

GPIO

UART

SPI

I2C

ADC

Timer

PWM

DMA

CAN

結果

High

Medium

Low

--------------------------------------------------

## Step-12 AI Automation Analysis

評価対象

型変換

暗黙変換修正

HAL化

Driver抽象化

コメント生成

テスト生成

ドキュメント生成

--------------------------------------------------

## Step-13 Scoring

Factが揃った後に採点する。

--------------------------------------------------

## Step-14 Recommendation

Priority-1

Priority-2

Priority-3

を出力する。

各項目について

Issue

Evidence

Impact

Recommended Fix

Expected Benefit

を記載すること。

==================================================
# Scoring Rules
==================================================

CPU Dependency

20点

Peripheral Dependency

20点

Toolchain Dependency

15点

Type Safety

15点

Software Architecture

15点

Testability

10点

ModusToolbox Compatibility

5点

--------------------------------------------------

Type Safety の評価には

Basic Type Dependency

Implicit Conversion

Pointer Conversion

Structure Layout

Alignment

Padding Risk

Endianness

Union Usage

Bitfield

を含めること。

==================================================
# Confidence Rating
==================================================

各カテゴリに対して

High

Medium

Low

の信頼度を付与する。

==================================================
# Executive Summary
==================================================

以下を出力する。

Migration Readiness

xx / 100

Grade

A
B
C
D

Confidence

High
Medium
Low

Major Risks

上位3件

Major Opportunities

上位3件

==================================================
# Migration Effort
==================================================

Current

x.x PM

AI Assisted

x.x PM

Reduction

xx %

参考値:
詳細レビューにより変動

==================================================
# AI Automation Potential
==================================================

総合自動化率

xx %

内訳

Type Conversion

HAL Conversion

Test Generation

Documentation

==================================================
# Output Format
==================================================

1. Executive Summary

2. Fact

3. Assessment

4. Confidence Rating

5. Score Breakdown

6. AI Automation Potential

7. Migration Effort

8. Recommendations

9. Appendix