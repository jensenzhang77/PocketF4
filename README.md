# PocketF4

PocketF4 是一个基于 STM32 NUCLEO-F446RE 的五键掌上贪吃蛇项目，使用 STM32CubeF4 HAL 和 128×160 ST7735S 彩屏。

## 当前进度

| 项目 | 状态 |
| --- | --- |
| 裸板与串口 | 已实机验证烧录和 115200 8N1 串口心跳 |
| 彩屏 | 已用低速 GPIO 诊断固件点亮。实机显示红、绿、蓝色带和黑白闪动方块 |
| 游戏固件 | 已通过构建和桌面逻辑测试。游戏画面和整局流程仍在实机验证 |
| 五个按键 | 已加入 GPIO 与消抖代码。逐键实机验收待完成 |

硬件 SPI 测试固件首次上板时出现白屏。后续诊断固件使用低速 GPIO，并调整了复位和初始化时序。同一接线显示正常，白屏的具体触发条件仍在排查。

## 接线与构建

按 [上手指南](开始这里.md) 的顺序验证裸板、彩屏和按键。屏幕供电、排针位置和五键对应关系见 [接线图与排错](docs/接线图与排错.md)。

在 Windows 安装 Python 3.10 或更新版本后，从仓库根目录运行下面的 PowerShell 命令。

```powershell
python -m venv .venv
& .\.venv\Scripts\python.exe -m pip install platformio==6.1.19
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\PocketF4.ps1 -Action Build -Stage snake
```

也可以双击 `PocketF4.cmd` 打开菜单。`board`、`lcd`、`snake` 对应裸板、屏幕和游戏。构建输出位于 `.pio/build/<版本>/firmware.bin`。工程使用 `ststm32@20.0.0` 和 `nucleo_f446re`。[PlatformIO STM32 平台](https://github.com/platformio/platform-ststm32/releases/tag/v20.0.0)

复现已点亮的低速 GPIO 诊断版时，执行以下命令。构建产物位于 `.pio/build/white_screen/firmware.bin`。

```powershell
$env:PLATFORMIO_CORE_DIR = Join-Path (Get-Location) '.platformio'
& .\.venv\Scripts\python.exe -m platformio run -c diagnostics/white-screen.ini
```

## 源码

| 文件或目录 | 职责 |
| --- | --- |
| `firmware/src/main.c` | 固件入口、串口心跳和屏幕测试 |
| `firmware/src/board.c` | GPIO、USART2、SPI2、25 ms 按键消抖 |
| `firmware/src/lcd.c` | ST7735S 初始化、地址窗口和 RGB565 传输 |
| `firmware/src/gfx.c` | 描边和小字库 |
| `firmware/src/game.c` 与 `snake.c` | 游戏画面、状态与贪吃蛇规则 |
| `diagnostics/white-screen/` | 已实机点亮彩屏的低速 GPIO 诊断版 |

有本机 C 编译器时，可以从根目录编译并运行桌面逻辑测试。

```sh
cc -std=c11 -Wall -Wextra -Werror -Ifirmware/include firmware/src/snake.c firmware/src/game.c firmware/src/gfx.c firmware/test/snake_smoke.c -o snake_smoke
./snake_smoke
```
