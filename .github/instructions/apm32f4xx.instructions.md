---
description: "Use when working with APM32F405 firmware, Geehy StdPeriph drivers, or peripheral configuration."
applyTo: "**/*.{c,h}"
---

# APM32F405 peripheral development

- Use the Geehy APM32F4xx StdPeriphDriver included in the workspace as the source of truth. Check the relevant `inc/apm32f4xx_*.h` declarations and `src/apm32f4xx_*.c` implementation before suggesting peripheral APIs, parameters, constants, or register behavior.
- Do not substitute STM32 HAL or STM32 StdPeriph function names or assume equivalent behavior. Confirm that APIs and peripherals are available for `APM32F405xx`.
- Follow existing project initialization patterns, including clock enables, GPIO configuration, and peripheral-specific initialization. Verify pin alternate functions, clocks, timing, and interrupt behavior against the device documentation and board wiring.
- For SPI, use the SDK's `SPI_Config_T`, `SPI_ConfigStructInit`, `SPI_Config`, `SPI_Enable`, and `SPI_I2S_*` APIs where appropriate. Determine SPI instance, pins, chip select, polarity, phase, data width, and speed from the hardware and peripheral requirements; do not guess them.
- Do not assume comments describe hardware behavior correctly. For timer-triggered ADC sampling, validate the actual timer output-compare mode and trigger edge.
