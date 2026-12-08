# Системные файлы

Для воспроизводимой сборки в репозиторий включены необходимые файлы Cortex-M4 и STM32F429 из системного набора исходного проекта и ранее опубликованного автором Laboratory_Practice.

- CMSIS/Include/ — core_cm4.h, cmsis_compiler.h, cmsis_gcc.h, cmsis_version.h, mpu_armv7.h.
- CMSIS/Devices/STM32F4xx/Inc/ — stm32f4xx.h, system_stm32f4xx.h и подкаталог STM32F429xx с заголовком конкретного микроконтроллера.
- CMSIS/Devices/STM32F4xx/Src/ — system_stm32f4xx.c.
- STMDevices/STM32F429xx/ — startup_stm32f429xx.s, STM32F429ZITx_FLASH.ld и STM32F429.svd.

Компиляция ориентирована на GNU Arm GCC, а не на IAR или Keil. Заголовки для других микроконтроллеров и других компиляторов не включены.

В заголовке stm32f429xx.h исправлено подключение core_cm4.h: вместо регистрозависимого относительного пути используется имя заголовка; Makefile содержит соответствующий include path. Исходные уведомления правообладателей сохранены.

Отдельно на компьютер устанавливаются GNU Arm Toolchain (включая newlib-nano), GNU Make и OpenOCD. Они не входят в репозиторий. См. [сборку](build.md) и [уведомления о лицензиях](../THIRD_PARTY_NOTICES.md).
