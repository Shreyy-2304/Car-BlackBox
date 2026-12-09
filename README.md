# Car Black Box (PIC16F877A)

A car black box built on the **PIC16F877A** in embedded C. It works like an event data recorder: it shows a live dashboard, records driving events with the time and speed, keeps them in external EEPROM, and lets an authorised user log in to view the log, set the time, or download the log over UART.

The project is based on the Emertxe "Car Black Box" training specification. It is simulated in **PICSimLab** (PICGenios board).

---

## Features

- **Dashboard:** live time (DS1307 RTC), latest event, and vehicle speed on a 16x2 LCD.
- **Event capture:** gear up, gear down, collision, and power on. Events are captured on every screen, in real time.
- **Log storage:** each event is saved with its time and speed in an external I2C EEPROM (AT24C02). The log keeps the latest 10 events and survives a reset.
- **Password login:** a 4-press password using the UP and DOWN keys. Each press shows a `*`. Three wrong tries lock the login for 15 minutes. A 3 second pause returns to the dashboard.
- **Main menu:** View Log, Set Time, and Download Log. Short presses move the arrow. A long press enters or logs out. The menu logs out after 5 seconds of no key press.
- **View Log:** scroll through the saved events with UP and DOWN, with roll-over.
- **Set Time:** the selected field blinks. UP adds 1, DOWN picks the next field, and a long press of UP saves the time to the RTC.
- **Log download:** sends the log over UART (9600 baud) to a virtual terminal, which can write it to a text file.
- **Non-blocking design:** no long delays in the main loop. All timeouts and long presses use a Timer0 interrupt tick.

---

## Hardware and tools

| Item | Details |
|---|---|
| Microcontroller | PIC16F877A, 20 MHz |
| Display | 16x2 character LCD, 8-bit mode (data on PORTD, RS on RE2, EN on RE1) |
| RTC | DS1307 on I2C (address 0x68) |
| EEPROM | AT24C02 on I2C (address 0x50) |
| Speed input | Potentiometer P1 on AN0 (10-bit ADC) |
| Keys | DKS1 = UP (RB0), DKS2 = DOWN (RB1), SW3 = gear up, SW4 = gear down, SW5 = collision |
| UART | RC6 (TX) and RC7 (RX), 9600 baud, 8-N-1 |
| IDE and compiler | MPLAB X IDE 6.30, XC8 4.00 |
| Simulator | PICSimLab, PICGenios board, with the IO Virtual term (VTerm) spare part |

---

## How it works

### Screens

| Screen | How to reach it | Keys |
|---|---|---|
| Dashboard | Power on, reset, or logout | Any UP or DOWN press opens login |
| Login | UP or DOWN on the dashboard | 4 presses of UP or DOWN. Default password: UP, UP, DOWN, DOWN |
| Main menu | Correct password | UP and DOWN move the arrow. Long UP enters. Long DOWN logs out |
| View Log | Menu, then long UP | UP is the previous entry, DOWN is the next. Long UP goes back. Long DOWN logs out |
| Set Time | Menu, then long UP | UP adds 1. DOWN picks the field. Long UP saves and goes back |
| Download Log | Menu, then long UP | Sends the log to the terminal |

A long press is 2 seconds.

### Events

| Key | Event |
|---|---|
| Reset or power on | `ON` |
| SW3 | Gear up: `GR`, `GN`, `G1`, `G2`, `G3`, `G4`, `G5` |
| SW4 | Gear down |
| SW5 | Collision: `C` |

The gear starts at `GN`. A gear key that cannot move the gear (for example, gear up at `G5`) makes no event.

### Log format on the LCD

```
# TIME     E  SP
0 10:00:07 ON 00
```

Index, time, event, speed.

### Log format over UART

```
# EV TIME     SP
0 ON 10:00:07 00
1 G1 10:01:20 40
```

### EEPROM layout

```
Address 0   : header = [next slot] [count]
Address 8   : record 0 (8 bytes)
Address 16  : record 1
...
Address 80  : record 9
```

Each record is 8 bytes: `event[2] | hh | mm | ss | speed | 0 | 0`. Time is stored as BCD.

The AT24C02 writes in 8-byte pages. Records are 8 bytes and start on page boundaries, so a write never crosses a page and never wraps over the wrong bytes. The log is circular: when all 10 slots are used, the oldest record is replaced.

---

## Design notes

- **Timer0 as a 1 ms tick.** Prescaler 1:32 and preload 100 give about 1 ms. The ISR counts milliseconds and seconds. The main loop uses them for long-press detection, timeouts, and the 15 minute lockout.
- **No function calls in the ISR.** The ISR only reloads Timer0 and increments counters. The PIC16F877A has an 8-level hardware call stack, so the code keeps call chains short.
- **Key handling.** The key module reports `UP short`, `UP long`, `DOWN short`, or `DOWN long`. A short press is reported on release. A long press is reported after 2 seconds, while the key is still held. A 30 ms debounce ignores contact bounce.
- **Screen state machine.** One `switch` runs the current screen: dashboard, login, menu, view log, set time, and a short message screen. Events, speed, and time keep updating in every loop.
- **I2C.** The hardware MSSP module runs in master mode at 100 kHz. The EEPROM driver polls for the end of the internal write cycle.
- **ADC.** 10-bit result, scaled to a speed of 0 to 99.

---

## Project structure

```
main.c            main loop: speed, time, events, keys, screens
ui.c / ui.h       screen state machine (dashboard, login, menu, view log, set time)
clcd.c / clcd.h   LCD driver (8-bit mode)
adc.c / adc.h     ADC driver (speed from the potentiometer)
dkp.c / dkp.h     digital keypad driver (level and edge read)
keypad.c / .h     short and long press detection
timer.c / .h      Timer0 setup, millisecond and second counters
isr.c             interrupt service routine
i2c.c / i2c.h     I2C master driver
ds1307.c / .h     RTC driver (read and set time)
ext_eeprom.c / .h AT24C02 driver (page-safe write, sequential read)
log.c / log.h     circular event log in EEPROM, log download
events.c / .h     event capture from the keys
uart.c / uart.h   UART driver (9600 baud)
```

---

## Build and run

1. Open the project in **MPLAB X IDE** (device PIC16F877A, compiler XC8).
2. Make sure all `.c` files are listed under **Source Files**.
3. Click **Clean and Build**.
4. Open **PICSimLab**, choose the **PICGenios** board with the **PIC16F877A**, and set the clock to **20 MHz**.
5. Load the generated `.hex` file.
6. To use the log download, open **Modules, then Spare parts**, add the **IO Virtual term**, and set its RX to **RC6** and its TX to **RC7**. Use a speed of 9600. The VTerm has a "Log to File" option that saves the received text.

### Quick test

1. After reset, the dashboard shows the time, `ON`, and the speed. Turn the P1 pot to change the speed.
2. Press SW3, SW4, and SW5 to make events.
3. Tap DKS1, then enter the password: DKS1, DKS1, DKS2, DKS2.
4. Use the menu to view the log, set the time, or download the log.

---

## Assumptions and limits

- The original specification uses a PIC18F4580 with a **CAN bus** for events and speed. The PIC16F877A has no CAN, so this version **simulates** speed with the potentiometer and events with keys.
- The specification does not list the event names, the password, or the log size. The event names, the password (UP, UP, DOWN, DOWN), and the log size (10 entries) are design choices and can be changed in the code (`events.c`, `ui.c`, `log.h`).
- **Download Log** is an extra menu item that is not in the original specification. Set `MENU_ITEMS` to 2 in `ui.c` to remove it.
- Tested in simulation only (PICSimLab). It has not been run on real hardware.

---

## Screenshots

Add your screenshots here, for example:

- Dashboard
<img width="475" height="218" alt="image" src="https://github.com/user-attachments/assets/2b48e808-7c80-4c4a-802b-2af987ada37f" />

- Login screen
<img width="472" height="211" alt="image" src="https://github.com/user-attachments/assets/60de7f4b-910a-4d2c-9415-465f1b4e429b" />

- Main menu
<img width="467" height="212" alt="image" src="https://github.com/user-attachments/assets/906b58ae-c596-4c55-95cd-809953e493a6" />

- View Log
<img width="472" height="215" alt="image" src="https://github.com/user-attachments/assets/6ee2ec30-a96e-4a40-92f5-7915161fa019" />

- Log downloaded in the virtual terminal
<img width="660" height="507" alt="image" src="https://github.com/user-attachments/assets/fc695fa7-9482-46e6-af59-d115177be82e" />

---

## Author

Shreya

---

Add a license of your choice (for example MIT) before you publish the repository.
