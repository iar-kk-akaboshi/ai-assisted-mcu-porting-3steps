# Ported application (8051 to PSC1M3)

This folder contains the application-specific implementation extracted from the AI migration result. The original Infineon `main.c` template is **not** included.

## Integration into the original project

1. Obtain the PSOC Control C1 Empty Application and its matching PSC1M3 BSP/PDL from Infineon under their applicable licenses. Use the IAR Embedded Workbench for Arm 9.70.4 project configured for KIT-PSC1M3-EVK.
2. Add `ported_app.c` and `ported_app.h` to the IAR project (ensure their include path is configured).
3. In your locally obtained original `main.c`, add `#include "ported_app.h"`.
4. **After** `cybsp_init()` has returned `CY_RSLT_SUCCESS`, replace the original empty `for (;;)` with:

   ```c
   ported_app_init();
   ported_app_run();
   ```

5. Ensure the target project includes `cycfg.h`, PDL v1.0.0, UART BSP configuration, VADC support, and the correct pin assignments: P4.4 LED, P2.6 switch, P2.2 ADC, P1.2/P1.3 UART.
6. Build the Debug configuration, then test LED timing, switch edge detection, UART 115200 8N1, DATE byte order, ADC conversion, and debounce.

## Important

- `SysTick_Handler` is defined by `ported_app.c`. Remove or resolve any competing handler in the base project.
- `ported_app_init()` requires a successfully initialized BSP and 48 MHz core clock.
- The extracted code is a structural refactoring of the supplied migration result, **not a verified build or hardware-tested release**. The original migration result was not changed in algorithm, but separation can expose dependencies.

### License and Disclaimer

The application source files are distributed for reference purposes only.

All files are provided "AS IS", without warranty of any kind, express or implied.

No additional rights to modify, redistribute, sublicense, or commercially exploit the files are granted by this repository.

The Infineon SDK, BSP, and original base project are not included.