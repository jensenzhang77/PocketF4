# PocketF4 Wiring and Troubleshooting

Bring up the **bare board, then the TFT display, then the buttons**. Unplug the board and wait for the red `LD3` power LED to turn off before changing jumper wires. The [bring-up guide](getting-started.md) covers flashing and the expected output for each check.

## 1. Identify the hardware

- **Board.** Find the `NUCLEO-F446RE` label. Place the board component side up with the onboard ST-LINK Mini-USB connector toward the top. The blue button is `USER`. The black button is `RESET`.
- **Display.** Find the eight pins labeled `GND VCC SCL SDA RES DC CS BL`. Read the labels directly from the module. Turning it over reverses the apparent order. If the module differs from this pinout, identify its version before connecting it.
- **Bare-board check.** Use a Mini-USB data cable. The red `LD3` (`PWR`) LED should light and Windows should enumerate ST-LINK. After flashing `board`, the green `LD2` LED should blink about once per second and the serial monitor should repeat `BOARD alive`. `LD1` (`COM`) indicates debugger communication.

## 2. Wire the display

Unplug USB first. Find the `3V3` label by the black female `CN6` power header on the left. `CN10` is the exposed double-row header at the far right. The display labels `SCL` and `SDA` carry SPI clock and serial data input.

### CN10 pin numbering

Look down at the component side with USB at the top. Count from the USB end. The left column is nearer the board center and has the odd pins. The right column is nearer the edge and has the even pins. A dash marks a pin unused for this step.

```text
                USB
         CN10 left   CN10 right
01          1 -          2 -
02          3 -          4 DC  (PC6)
03          5 -          6 -
04          7 -          8 -
05          9 -         10 -
06         11 -         12 -
07         13 -         14 -
08         15 -         16 CS  (PB12)
09         17 -         18 -
10         19 RES       20 GND
11         21 -         22 -
12         23 -         24 -
13         25 -         26 SDA (PB15)
14         27 -         28 -
15         29 -         30 SCL (PB13)
16         31 -         32 -
17         33 -         34 -
18         35 -         36 -
19         37 -         38 -
```

| Display pin | Nucleo connection | Position |
| --- | --- | --- |
| `GND` | `CN10-20` | Row 10, right. `CN6-6` and `CN6-7` also provide ground. |
| `VCC` | `CN6-4` (`3V3`) | Left power header, beside the `5V` position. Use `3V3`. |
| `SCL` | `CN10-30` (`PB13`) | Row 15, right |
| `SDA` | `CN10-26` (`PB15`) | Row 13, right |
| `RES` | `CN10-19` (`PC7`) | Row 10, left. Arduino `D9` carries the same signal. Use one position. |
| `DC` | `CN10-4` (`PC6`) | Row 2, right |
| `CS` | `CN10-16` (`PB12`) | Row 8, right |
| `BL` | Leave open for the initial test | This display module has a backlight control pull-up. |

Use female-to-female jumpers between the exposed display and CN10 pins. Use a male-to-female jumper from the display to a CN6 socket, with the male end at the Nucleo. Trace the seven wires end to end, especially `VCC`, `GND`, and the adjacent `RES` and `GND` pins on row 10. Power the board from USB and the screen from the board's 3.3 V output.

The hardware SPI test draws a white border with corner marks and red, green, and blue bands. For a white screen, try the low-speed GPIO diagnostic from the [bring-up guide](getting-started.md#b-verify-the-display). If you notice smoke, a burning smell, or unusual heat, disconnect USB immediately.

## 3. Wire the five buttons

Unplug USB before adding the buttons. Place each four-leg tactile switch across the breadboard center gap. Each switch has two pairs of internally connected legs. Pressing the switch joins the two pairs.

1. With the board unplugged, test two legs in continuity mode. Choose a pair that beeps when pressed and is open when released. A continuous beep means both probes are on the same internal contact.
2. Put a jumper into an open hole electrically connected to each selected leg. On common breadboards, `A–E` are connected within a row, and `F–J` form a separate group on the other side of the gap. Check the breadboard layout.
3. Connect one side of each switch to its GPIO and the other to the shared ground rail. Link that rail to `CN6-6` or `CN6-7` on the board. If the rail is split, bridge the sections you use or keep all five grounds on one section.

Without a meter, start with one switch across the gap and try a diagonal pair. Use the `lcd` firmware and look for the corresponding `KEY` event. Unplug USB before rotating the switch or moving wires.

```text
Arduino Dx ----[ closes when pressed ]---- breadboard GND rail ---- CN6 GND
```

| Button | Arduino label | STM32 pin | Nucleo socket |
| --- | --- | --- | --- |
| Up | `D8` | `PA9` | `CN5-1`, bottom of the upper socket |
| Down | `D4` | `PB5` | `CN9-5` |
| Left | `D6` | `PB10` | `CN9-7` |
| Right | `D7` | `PA8` | `CN9-8`, top of the lower socket |
| Start | `D2` | `PA10` | `CN9-3` |

`CN5` and `CN9` are the single-column black sockets just to the left of `CN10`. Match the Arduino labels at those sockets. Male-to-male jumpers can connect the sockets to the breadboard. The GPIO internal pull-ups hold the inputs high when released. Pressing a switch pulls its input low.

Reconnect USB and open the serial monitor while running `snake` or `lcd`. Press each button for about half a second and release it. The expected events are `KEY UP`, `KEY DOWN`, `KEY LEFT`, `KEY RIGHT`, and `KEY START`. In Snake, test a turn perpendicular to the current direction. The game ignores a 180-degree reversal.

## 4. Troubleshooting

| Symptom | First checks |
| --- | --- |
| `LD3` is off and Windows shows no device | Disconnect the peripherals. Reseat the USB connector, use a confirmed data cable, and try another direct USB port. Check for loose board jumpers. |
| `LD3` is on and the flash tool cannot find ST-LINK | Compare Device Manager before and after reconnecting USB. Check the driver in the [bring-up guide](getting-started.md#flash-using-the-st-link-virtual-disk). If ST-LINK is present but cannot connect to the MCU, check both `CN2` SWD jumpers and `JP6`. |
| Flashing succeeds and the serial monitor shows nothing | Identify the COM port that disappears and reappears with USB. Close other programs using that port, open it at 115200 baud, 8N1, and press the black `RESET` button. |
| The display stays dark | Unplug USB and verify `VCC` at `3V3` and `GND` at ground. If a meter is available, measure about 3.3 V between the module's `VCC` and `GND` after powering up. Only try connecting `BL` to the same 3.3 V rail after confirming the exact module has the documented backlight control circuit. Unplug USB before changing the connection. |
| The backlight turns on and the picture stays white | Confirm that `lcd` was flashed and check its startup log. Unplug USB and trace `RES`, `DC`, `CS`, `SCL`, and `SDA`, particularly the CN10 rows and the display labels. Try the low-speed GPIO diagnostic. |
| Red and blue are swapped, the image is inverted, or an edge is missing | Record the visible color order, affected edge or corner, and display markings. Some modules need LCD driver adjustments for color order, orientation, or window offset. |
| One button fails | Unplug USB. Check the `D` pin, continuity across the two switch contacts when pressed, and the ground connection. Test with a known working switch to see whether the fault follows the switch or stays with the GPIO path. |
| All five buttons fail | Check the ground from CN6, continuity across any split on the ground rail, and whether the firmware reads buttons. |

## 5. Optional SPI capture with PulseView

After the display and button checks pass, unplug the board and analyzer before attaching probes. Probe only the verified 3.3 V digital signals. Use a shared ground such as the spare `CN10-9` pin. For Windows analyzer driver troubleshooting, connect the analyzer by itself and verify its entry in Device Manager. [PulseView downloads](https://sigrok.org/wiki/Downloads#Windows)

| Analyzer | Signal | Nucleo pin |
| --- | --- | --- |
| `CH0` | `SCLK` | `CN10-30` |
| `CH1` | `MOSI` | `CN10-26` |
| `CH2` | `CS` | `CN10-16` |
| `CH3` | `DC` | `CN10-4` |

Use breadboard junctions if the display jumpers occupy the header pins. Configure the SPI decoder for mode 3 (`CPOL=1`, `CPHA=1`), MSB first, 8-bit words, and active-low CS. Leave MISO disconnected. The hardware SPI firmware uses about 2 MHz. Select 24 MS/s if your analyzer supports it. `DC` is low for commands and high for parameters or pixels. Trigger on the CS falling edge and press the black `RESET` button. If the capture misses initialization, trigger during a display update. The commands `0x2A`, `0x2B`, and `0x2C` set the column range, set the row range, and write pixels.

## References

- Figure 24 on page 36 shows the Nucleo pinout. Tables 19 and 29 list the Arduino and CN10 connections. The manual also covers power, status LEDs, and the USART2 virtual COM port. [ST UM1724 user manual](https://www.st.com/resource/en/user_manual/um1724-stm32-nucleo64-boards-mb1136-stmicroelectronics.pdf#page=36)
- Table 11 lists STM32F446 alternate functions, including SPI2. [STM32F446 datasheet](https://www.st.com/resource/en/datasheet/stm32f446re.pdf)
- Pages 6–9 of the ZJY180S0800TG01 display specification cover the backlight circuit, pinout, and SPI timing.
