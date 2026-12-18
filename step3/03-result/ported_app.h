/*
 * AI-assisted 8051-to-PSC1M3 migration case study.
 *
 * Copyright (c) 2026 Hiroki Akaboshi
 *
 * This file is provided "AS IS", without warranty
 * of any kind, express or implied.
 *
 * No additional rights to modify, redistribute,
 * sublicense, or commercially exploit this file
 * are granted beyond permissions authorized
 * by the applicable rights holders.
 */
#ifndef PORTED_APP_H
#define PORTED_APP_H
/* Call once after successful cybsp_init(); does not return on fatal setup failure. */
void ported_app_init(void);
/* Main event loop, never returns. */
void ported_app_run(void);
#endif
