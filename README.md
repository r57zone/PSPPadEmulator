[![EN](https://user-images.githubusercontent.com/9499881/33184537-7be87e86-d096-11e7-89bb-f3286f752bc6.png)](https://github.com/r57zone/PSPPadEmulator/) **English** | 
[![RU](https://user-images.githubusercontent.com/9499881/27683795-5b0fbac6-5cd8-11e7-929c-057833e01fb1.png)](README.RU.md) [Русский](README.RU.md)

# PSP Pad Emulator
A gamepad, keyboard, and mouse emulator for PC using a PSP. Supports DualSense, DualShock 3/4, Xbox 360/One, and a generic DInput-compatible joystick.

## Installation
Extract the `PSP.Pad.Emulator.1.0.zip` archive to the root of your memory stick. If you use the `Game Categories Lite` plugin, manually move the `PSPPadEmu` folder to the desired category.

## Screenshots
[![Screenshots](https://github.com/user-attachments/assets/bcc526ae-167f-4beb-aa36-1def7e19f357)](https://github.com/user-attachments/assets/de96d173-6d33-4cc1-a17f-724c0c852bbd)

## Devices
| Menu entry | USB ID | PC sees |
|---|---|---|
| DualSense | 054C:0CE6 | DualSense |
| DualShock 4 | 054C:09CC | DualShock 4 |
| DualShock 3 | 054C:0268 | DualShock 3, meant for a PS3 console |
| Xbox 360 | 045E:028E | XInput controller |
| Xbox One | 045E:028E | XInput controller, same as 360 |
| DInput | 054C:1D50 | generic HID gamepad |
| Keyboard + Mouse | 054C:1D51 | keyboard + mouse (one composite device) |

The PSP's USB driver always writes Sony's vendor ID; for the Xbox modes the
kernel module corrects it in memory right after activation. The PSP hardware cannot act as a real
USB hub, so keyboard and mouse are two interfaces of one device.

## Profiles
`profiles/<device>/*.ini`, up to 32 per device. `Default` is listed first.
Left side = PSP control, right side = emulated input. `+` combines inputs,
`NONE` disables one. Lines starting with `#` are comments.

Keyboard values: keys (`A`..`Z`, `0`..`9`, `F1`..`F12`, `ENTER`, `ESCAPE`,
`SPACE`, `CTRL`, `SHIFT`, `ALT`, `WIN`, arrows `UP`..., `NUMPAD0`...),
`MOUSE-LEFT/RIGHT/MIDDLE`, `MOUSE-WHEEL-UP/DOWN`,
`MOUSE-MOVE-UP/DOWN/LEFT/RIGHT`, media and browser keys, `VOLUME-UP/DOWN/MUTE`,
`COPY`, `PASTE`, `CUT`, `HIDE-APPS`, `SWITCH-APP`, `CLOSE-APP`, `GAMEBAR`, ...
`LS-MODE`: `WASD`, `ARROWS`, `NUMPAD-ARROWS`, `CUSTOM-BUTTONS` (bind `LS-UP`...),
`MOUSE-LOOK`, `MOUSE-WHEEL`. `SensitivityX/Y`: 1-300.

## Download
>Requires a PSP with custom firmware (CFW).

**[Download](https://github.com/r57zone/PSPPadEmulator/releases)**

## Building
Using [PSPSDK](https://github.com/pspdev/pspdev): run `make` (output is placed in `dist/`) or `make test` (runs tests on your computer).

Windows utility build command:

    x86_64-w64-mingw32-gcc -O2 -municode -static -s -o tools/isosplit.exe tools/isosplit.c -lcomdlg32

USB descriptor configuration is based on usbhostfs from PSPLINK. See driver/LICENSE-PSPLINK.txt.

## Limitations
- Read-only, single data track, 2048-byte sectors.
- The drive always reports itself as a single-layer DVD, even for dual-layer images and CD-sized images.

## Credits
- [Claude AI](https://claude.ai) - for development assistance.
- [OpenStickCommunity](https://github.com/OpenStickCommunity/GP2040-CE) - for technical information about controllers.
- [ChatGPT](https://chatgpt.com) - for consultations.

## Feedback
`r57zone@gmail.com`