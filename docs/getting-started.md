# PocketF4 Hardware Bring-Up

Test the bare board first, then connect the display and the five buttons before trying the game. Unplug the board and wait for its LEDs to turn off before changing any wiring. See the [README](../README.md) for tool setup and the [wiring guide](wiring-and-troubleshooting.md) for connector pinouts.

## Windows menu

Open the project folder and double-click `PocketF4.cmd`. Keep the USB cable connected during flashing.

| Key | Action |
| --- | --- |
| **1** | Check tools, USB devices, and serial ports |
| **2**, **3**, **4** | Build and flash `board`, `lcd`, or `snake` |
| **5** | Open the serial monitor at 115200 baud, 8N1 |
| **6**, **7**, **8** | Build `board`, `lcd`, or `snake` |
| **Q** | Quit |

## A. Verify the bare board

1. Find the `NUCLEO-F446RE` label. With the board component side up, the upper Mini-USB connector belongs to the onboard ST-LINK.
2. Leave the display, buttons, and analyzer disconnected. Plug the board into the computer with a Mini-USB data cable.
3. Run menu option **1**. Note the ST-LINK device and the virtual COM port. The red `LD3` LED indicates power. Enumeration confirms the USB data connection.
4. Flash `board` with option **2** and wait for the write and verify steps to finish. The green `LD2` LED should blink about once per second.
5. Open option **5**, enter the COM port if prompted, and confirm that `BOARD alive` repeats. Press the black `RESET` button (B2) once to see `PocketF4 BOARD CHECK` at startup. Use `Ctrl+C` to exit the monitor before flashing again.

Record the COM port, LED behavior, and heartbeat. If flashing fails, keep the full error and check the [troubleshooting table](wiring-and-troubleshooting.md#4-troubleshooting).

## B. Verify the display

1. Unplug USB and put the display on a nonconductive surface. Match the pins to their printed labels. Connect the seven wires listed in [Wire the display](wiring-and-troubleshooting.md#2-wire-the-display). Double-check `VCC` at `3V3`, `GND` at ground, and the two columns of CN10. Leave `BL` open for this module.
2. Reconnect USB and use option **3** to flash `lcd`. The hardware SPI test should show a white border, four corner markers, and bands labeled `RED`, `GREEN`, and `BLUE` from top to bottom.
3. Check the actual colors and border on the panel. For startup logs, open the monitor and press the black `RESET` button. `SPI sent` confirms that the MCU sent the data.
4. If the panel stays white, build the [low-speed GPIO diagnostic](../README.md#setup-and-build) and flash its binary using the virtual-disk method below. The diagnostic that passed on hardware shows red, green, and blue bands and a small square that alternates between black and white.

Record which firmware produced the image and any color, orientation, or border issues. Unplug USB immediately if you find a power wiring error or detect unusual heat or a burning smell.

## C. Verify the five buttons

1. Unplug USB, keep the verified display wiring in place, and connect the buttons using the [button wiring table](wiring-and-troubleshooting.md#3-wire-the-five-buttons).
2. Reconnect USB and keep `snake` if the game menu is already visible. Either `snake` or `lcd` reports button presses. Open the serial monitor, then press and release each button in order. Expect one event per press: `KEY UP`, `KEY DOWN`, `KEY LEFT`, `KEY RIGHT`, and `KEY START`.
3. Hold one button briefly to check that it produces one event on the initial press. If a button produces no event or reports a press on power-up, unplug the board and check the two contacts and the shared ground connection.

## D. Play a complete round

1. If the board is running a different test image, close the serial monitor and use option **4** to flash `snake`.
2. When the game menu appears, press **Start** and use the direction buttons to steer. The score rises when the snake eats. Hitting a wall or its own body ends the round.
3. Press **Start** during play to pause, and again to resume. After a game over, press **Start** to begin a new round. The black B2 button resets the board to the startup screen.
4. Verify all four directions, eating, pausing, resuming, a collision, and restarting. Power-cycle the board once and check that the menu returns.

## Flash using the ST-LINK virtual disk

When Windows mounts the verified ST-LINK virtual disk, copy the selected `firmware.bin` from `.pio/build/<target>/` to the disk. Confirm that the drive belongs to the Nucleo before copying. Wait for flashing to finish, check for `FAIL.TXT`, and verify the result using the LED, serial heartbeat, or display. [ST Nucleo-64 user manual, section 7.4](https://www.st.com/resource/en/user_manual/dm00105823.pdf#page=18)

If Device Manager marks ST-LINK with a yellow warning symbol, record the device name and check the driver. [ST Windows driver](https://www.st.com/en/development-tools/stsw-link009.html)

## Read the firmware

Start with `firmware/src/main.c` for the startup sequence. Follow `board.c` for the 25 ms debounce, `lcd.c` for RGB565 address windows, and `game.c` and `snake.c` for input, game state, movement, and collisions. To try a small change, adjust the LED timing in `main.c`, rebuild `board`, and check the blink rate after flashing.
