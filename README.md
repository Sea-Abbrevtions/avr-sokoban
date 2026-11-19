# AVR Sokoban

Sokoban game firmware written in C for the ATmega324A microcontroller.

## Platform

- ATmega324A target, with an 8 MHz CPU clock defined in the source.
- AVR GCC project for Atmel/Microchip Studio.
- LED matrix, push buttons, joystick, serial terminal, and sound support.
- Serial terminal initialization uses 19200 baud.

## Build and run

1. Open `AVR Progect.cproj` in a compatible Atmel/Microchip Studio installation with AVR GCC and ATmega324A device support.
2. Connect the matching hardware and an AVR programmer. Check the pin assignments in the source against your wiring.
3. Build the project and program the resulting firmware onto the ATmega324A.
4. Connect a compatible serial terminal at 19200 baud to use the terminal interface.

This repository contains embedded firmware. Running the game requires the target hardware or a compatible emulator.

## Source layout

- `project.c`: program entry point, hardware initialization, and main game loop.
- `game.c`, `game.h`: game state and Sokoban logic.
- `startscrn.*`: start screen.
- `ledmatrix.*`, `pixel_colour.h`, `spi.*`: LED matrix display and SPI support.
- `buttons.*`: push-button input.
- `serialio.*`, `terminalio.*`: serial communication and terminal display.
- `timer0.*`, `timer1.*`, `timer2.*`: timer support.

Generated build outputs are excluded from version control.

## Attribution

The original source-file author and modification notices are preserved. See the individual files for contributor credits.
