# Сборка, прошивка и отладка

Проект написан на C с использованием CMSIS и прямого доступа к регистрам STM32F429ZI. HAL, CubeMX и RTOS для его сборки не требуются. Код TX и RX общий; роль выбирается параметром Makefile.

## 1. Установка инструментов

| Инструмент | Для чего нужен |
|---|---|
| [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) | Компилятор arm-none-eabi-gcc, ассемблер, линковщик, objcopy, size и GDB |
| GNU Make | Выполнение Makefile |
| [OpenOCD](https://openocd.org/) | Прошивка и отладка через встроенный ST-LINK |
| [Visual Studio Code](https://code.visualstudio.com/) | Редактирование и отладка (необязательно для сборки из терминала) |

Для Arm GNU Toolchain выберите вариант bare-metal **arm-none-eabi** с инструментами и библиотекой newlib-nano (файл nano.specs). Не выбирайте компилятор arm-linux-gnueabi.

В Windows установите GNU Make (например, пакет make в MSYS2), добавьте каталоги с исполняемыми файлами GCC, Make и OpenOCD в PATH. Если терминал MSYS2 используется для сборки, убедитесь, что вызов Windows-команд mkdir/rmdir из Makefile работает; сборку можно запускать из PowerShell с доступными инструментами в PATH. После изменения PATH перезапустите VS Code.

В Linux инструменты также доступны через системный менеджер пакетов (например, gcc-arm-none-eabi, binutils-arm-none-eabi, libnewlib-arm-none-eabi, make, openocd в Debian/Ubuntu). Убедитесь, что установленная сборка GCC включает nano.specs.

Проверьте в новом терминале:

```bash
arm-none-eabi-gcc --version
arm-none-eabi-gdb --version
arm-none-eabi-objcopy --version
make --version
openocd --version
arm-none-eabi-gcc -print-file-name=nano.specs
```

Последняя команда должна найти файл nano.specs в установленном toolchain. Для работы через ST-LINK в Windows при необходимости установите драйвер STMicroelectronics; в Linux настройте права доступа к USB-устройству согласно документации OpenOCD. Не требуется запускать IDE от имени администратора.

## 2. Получение проекта

```bash
git clone https://github.com/konstantin323/STM32-CAN-Encoder.git
cd STM32-CAN-Encoder
```

Вместо Git можно скачать ZIP через Code → Download ZIP и распаковать. Открывать в VS Code нужно каталог с Makefile. Системные файлы находятся в CMSIS/ и STMDevices/ — рядом с Makefile.

## 3. Сборка

```bash
make ROLE=TX
make ROLE=RX
```

| Роль | Каталог | Результат |
|---|---|---|
| TX | build_TX/ | CAN.elf, CAN.hex, CAN.bin |
| RX | build_RX/ | CAN.elf, CAN.hex, CAN.bin |

ELF используется для отладки и прошивки; HEX и BIN — альтернативные форматы. Отдельные каталоги не позволяют смешивать объекты разных ролей. В исходниках роль задаётся макросами BOARD_ROLE_TX и BOARD_ROLE_RX. Выбирать оба одновременно нельзя.

Для очистки:

```bash
make clean
```

Не требуется редактировать Makefile для выбора роли. При изменении расположения инструментов можно переопределить PREFIX, CMSIS_PATH и STMDEVICES_PATH; для стандартного расположения это не нужно.

## 4. Подключение плат

Перед прошивкой проверьте [схему подключения](images/wiring_diagram.svg) и [аппаратную часть](hardware.md). Маркируйте платы TX и RX, чтобы не перепутать прошивки. Обе платы подключаются к компьютеру через встроенные ST-LINK. MCP2551 должен получать питание 5 В; не подключайте его к 3,3 В. Проверьте уровни энкодера и сигнального выхода CRX/RXD, общую землю и терминаторы CAN.

## 5. Прошивка

Каждая плата имеет уникальный серийный номер ST-LINK. Его можно узнать в STM32CubeProgrammer при выборе ST-LINK либо из списка USB-адаптеров. Подключите платы по очереди, запишите номера и сопоставьте их с TX/RX. Не используйте чужие номера.

```bash
make flash ROLE=TX SERIAL=ВАШ_НОМЕР_TX
make flash ROLE=RX SERIAL=ВАШ_НОМЕР_RX
```

Подставьте реальные серийные номера без пробелов. OpenOCD прошивает ELF, проверяет запись и перезапускает микроконтроллер.

## 6. VS Code

Установите рекомендованные расширения C/C++ (ms-vscode.cpptools) и Cortex-Debug (marus25.cortex-debug). Для сборки используйте Terminal → Run Task → Build TX или Build RX.

В Run and Debug доступны Debug TX, Debug RX и составная конфигурация Debug TX + RX. Введите серийный номер соответствующего ST-LINK в появившемся запросе. SVD включён в проект. Если автоматическое определение toolchain или OpenOCD не сработало, укажите путь к установленному инструменту в локальных настройках Cortex-Debug. Не публикуйте личные пути и номера адаптеров.

Во время отладки продолжите выполнение после остановки в main. В Cortex Live Watch на TX добавьте enc_pos, speed и send_result; на RX — rx_data.data.pos, rx_data.data.speed и enc_angle. Проверяйте сначала неподвижный энкодер, затем медленное вращение в обе стороны.

## 7. Если сборка или связь не работает

- **make / arm-none-eabi-gcc not found:** проверьте PATH, затем перезапустите терминал.
- **nano.specs not found:** установите полный bare-metal toolchain с newlib-nano.
- **Не найден заголовок:** убедитесь, что открыта корневая папка и присутствует CMSIS/.
- **Не найден ST-LINK:** проверьте USB-кабель, драйвер, серийный номер и не занят ли адаптер другим отладчиком.
- **Нет CAN-связи:** проверьте CANH↔CANH, CANL↔CANL, землю, питание, терминаторы и одинаковую битовую скорость.
- **RX показывает другое значение при вращении:** окна Live Watch опрашиваются асинхронно; сравните значения при остановке.

## Статус проверки

В среде подготовки выполнена компиляция ARM-объектов с Clang и тест формата пакета. Полная линковка GNU Arm GCC и прошивка двух физических плат именно из этой публикации не выполнялись. См. [проверку работы](verification.md).
