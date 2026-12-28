[![EN](https://user-images.githubusercontent.com/9499881/33184537-7be87e86-d096-11e7-89bb-f3286f752bc6.png)](https://github.com/r57zone/PSPPadEmulator/) [English](https://github.com/r57zone/PSPPadEmulator/) | ![RU](https://user-images.githubusercontent.com/9499881/27683795-5b0fbac6-5cd8-11e7-929c-057833e01fb1.png) **Русский**

# PSP Pad Emulator
Эмулятор геймпадов, клавиатуры и мыши для ПК с использованием PSP. Поддерживаются DualSense, DualShock 3/4, Xbox 360/One и простой DInput-совместимый джойстик.

## Установка
Распакуйте архив `PSP.Pad.Emulator.1.0.zip` в корень карты памяти. Если вы используете плагин `Game Categories Lite`, переместите папку `PSPPadEmu` в нужную категорию вручную.

## Скриншоты
[![Скриншот](https://github.com/user-attachments/assets/bcc526ae-167f-4beb-aa36-1def7e19f357)](https://github.com/user-attachments/assets/de96d173-6d33-4cc1-a17f-724c0c852bbd)

## Устройства
| Пункт меню | USB ID | Как определяется на ПК |
|---|---|---|
| DualSense | 054C:0CE6 | DualSense |
| DualShock 4 | 054C:09CC | DualShock 4 |
| DualShock 3 | 054C:0268 | DualShock 3, предназначен для консоли PS3 |
| Xbox 360 | 045E:028E | Контроллер XInput |
| Xbox One | 045E:028E | Контроллер XInput, аналогично Xbox 360 |
| DInput | 054C:1D50 | Универсальный HID-геймпад |
| Клавиатура + мышь | 054C:1D51 | Клавиатура + мышь (одно составное устройство) |

USB-драйвер PSP всегда записывает идентификатор производителя Sony (Vendor ID). Для режимов Xbox модуль ядра исправляет его непосредственно в памяти сразу после активации.

Аппаратная часть PSP не позволяет использовать настоящее USB-разветвление (USB Hub), поэтому клавиатура и мышь представлены двумя интерфейсами одного устройства.

**Для выхода из эмуляции геймпада нажмите** `PS + Select`.

## Профили
`profiles/<device>/*.ini` — до 32 профилей для каждого устройства. Профиль `Default` всегда отображается первым.

Левая сторона — кнопка управления PSP, правая — эмулируемый ввод. Символ `+` объединяет несколько вводов, `NONE` отключает отдельное назначение. Строки, начинающиеся с `#`, являются комментариями.

**Значения для клавиатуры:**

Клавиши (`A`..`Z`, `0`..`9`, `F1`..`F12`, `ENTER`, `ESCAPE`, `SPACE`, `CTRL`, `SHIFT`, `ALT`, `WIN`, стрелки `UP`... `NUMPAD0`...).

- `MOUSE-LEFT/RIGHT/MIDDLE` — левая, правая и средняя кнопки мыши.
- `MOUSE-WHEEL-UP/DOWN` — прокрутка колеса мыши вверх/вниз.
- `MOUSE-MOVE-UP/DOWN/LEFT/RIGHT` — перемещение мыши вверх/вниз/влево/вправо.
- Медиа- и браузерные клавиши.
- `VOLUME-UP/DOWN/MUTE` — увеличение, уменьшение и отключение громкости.
- `COPY`, `PASTE`, `CUT` — копирование, вставка и вырезание.
- `HIDE-APPS`, `SWITCH-APP`, `CLOSE-APP`, `GAMEBAR` и другие.

**Режимы левого стика (`LS-MODE`):**

- `WASD` — клавиши WASD.
- `ARROWS` — клавиши со стрелками.
- `NUMPAD-ARROWS` — стрелки цифрового блока.
- `CUSTOM-BUTTONS` — пользовательские кнопки (назначаются через `LS-UP` и другие).
- `MOUSE-LOOK` — управление обзором мышью.
- `MOUSE-WHEEL` — управление колесом мыши.

`SensitivityX/Y` — чувствительность по осям X/Y (от 1 до 300).

## Загрузка
>Требуется PSP с кастомной прошивкой

**[Загрузить](https://github.com/r57zone/PSPPadEmulator/releases)**

## Сборка
`./build.sh` (с использованием тулчейна PSPDev), тесты: `tests/run.sh`.

## Благодарности
- [Claude AI](https://claude.ai) — за разработку.
- [OpenStickCommunity](https://github.com/OpenStickCommunity/GP2040-CE) — за техническую информацию о контроллерах.
- [ChatGPT](https://chatgpt.com) — за консультации.

## Обратная связь
`r57zone@gmail.com`