# Уведомления о сторонних компонентах

Лицензия MIT в корне относится к оригинальному прикладному коду автора проекта и его документации. Сторонние файлы сохраняют собственные условия лицензирования и уведомления об авторских правах.

| Компонент | Расположение | Условия / источник |
|---|---|---|
| Arm CMSIS Core | CMSIS/Include/ | Apache License 2.0, Copyright Arm Limited; [текст лицензии](LICENSES/Apache-2.0.txt), [исходный проект](https://github.com/ARM-software/CMSIS_5) |
| ST CMSIS Device F4, system и startup | CMSIS/Devices/STM32F4xx/, STMDevices/STM32F429xx/startup_stm32f429xx.s | Уведомления STMicroelectronics в файлах; [лицензия опубликованного компонента CMSIS Device F4](LICENSES/ST-CMSIS-LICENSE.md), [источник](https://github.com/STMicroelectronics/cmsis-device-f4) |
| Linker script STM32F429ZITx | STMDevices/STM32F429xx/STM32F429ZITx_FLASH.ld | Условия перераспространения и отказ от гарантий приведены в самом файле STMicroelectronics |
| STM32F429.svd | STMDevices/STM32F429xx/STM32F429.svd | Apache License 2.0, Copyright STMicroelectronics; [текст лицензии](LICENSES/Apache-2.0.txt) |

Системные файлы перенесены из ранее опубликованного автором [Laboratory_Practice](https://github.com/konstantin323/Laboratory_Practice) и сверены с архивом проекта. Точное происхождение версии каждого системного файла до формирования первоначального набора отдельно не устанавливалось. В архиве отсутствовали отдельные тексты лицензий; добавлены опубликованные тексты лицензий Arm CMSIS и ST CMSIS Device F4. Исходные заголовки об авторских правах не удалялись.

Единственное целевое изменение файла стороннего кода при подготовке — исправление директивы include core_cm4.h в stm32f429xx.h для переносимости между Windows и Linux. Прикладная логика не менялась.
