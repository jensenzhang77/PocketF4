# PocketF4

PocketF4 is a five-button handheld Snake game for the STM32 NUCLEO-F446RE. It uses STM32CubeF4 HAL and a 128 × 160 ST7735S color display.

## Hardware status

| Component | Status |
| --- | --- |
| Board and serial | Flashing and the 115200 baud, 8N1 heartbeat passed on hardware. |
| Display | The low-speed GPIO diagnostic passed on hardware. The screen displayed red, green, and blue bands with a blinking black-and-white square. |
| Game firmware | The menu rendered on hardware. A round was played on the device and confirmed steering, eating food, and starting another round. |
| Five buttons | All five buttons passed hardware verification. The serial monitor reported Up, Down, Left, Right, and Start in order. |

The first hardware SPI display test produced a white screen. The working diagnostic uses slower GPIO transfers and a different reset and initialization sequence. The game firmware now uses the same GPIO transport and display initialization sequence as the diagnostic. The display wiring stayed the same during the SPI and GPIO display tests. The cause of the white screen is still under investigation.

## Game speed

The snake starts at one move every 500 ms. Each food item shortens the interval by 4 ms, with a minimum of 300 ms per move. The desktop smoke test covers movement timing, pause and resume, and restarting a round.

## Setup and build

Follow the [bring-up guide](docs/getting-started.md) to test the board, display, and buttons in order. The [wiring and troubleshooting guide](docs/wiring-and-troubleshooting.md) lists power connections, connector pin numbers, and button mappings.

Install Python 3.10 or later on Windows, then run these commands from the repository root.

```powershell
python -m venv .venv
& .\.venv\Scripts\python.exe -m pip install platformio==6.1.19
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\PocketF4.ps1 -Action Build -Stage snake
```

Double-click `PocketF4.cmd` for the Windows menu. The `board`, `lcd`, and `snake` targets build the bare-board check, the display and button check, and the game. Each target writes `.pio/build/<target>/firmware.bin`. The project uses the `nucleo_f446re` board profile and pins `ststm32@20.0.0`. [PlatformIO STM32 platform](https://github.com/platformio/platform-ststm32/releases/tag/v20.0.0)

To reproduce the low-speed GPIO display test that passed on hardware, build this target. Its output is `.pio/build/white_screen/firmware.bin`.

```powershell
$env:PLATFORMIO_CORE_DIR = Join-Path (Get-Location) '.platformio'
& .\.venv\Scripts\python.exe -m platformio run -c diagnostics/white-screen.ini
```

## Source

| File or directory | Purpose |
| --- | --- |
| `firmware/src/main.c` | Firmware entry points, serial heartbeat, and display test |
| `firmware/src/board.c` | GPIO, USART2, SPI2, and 25 ms button debounce |
| `firmware/src/lcd.c` | ST7735S initialization, address windows, and RGB565 transfers |
| `firmware/src/gfx.c` | Outlines and bitmap text |
| `firmware/src/game.c` and `firmware/src/snake.c` | Game rendering, state, and Snake rules |
| `diagnostics/white-screen/` | Low-speed GPIO display diagnostic |

With a host C compiler, build and run the game-logic smoke test from the repository root.

```sh
cc -std=c11 -Wall -Wextra -Werror -Ifirmware/include firmware/src/snake.c firmware/src/game.c firmware/src/gfx.c firmware/test/snake_smoke.c -o snake_smoke
./snake_smoke
```
