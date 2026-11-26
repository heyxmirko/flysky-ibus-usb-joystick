# FlySky i-BUS USB Joystick

Fly FPV simulators with your FlySky transmitter. A Pro Micro reads the receiver and shows up on
the computer as a normal game controller, so it works in Liftoff, Velocidrone, Uncrashed, Tryp FPV
or any sim or game that supports one. No drivers needed.

You need:

- a FlySky transmitter (FS-i6X, FS-i6, ...)
- a receiver with an i-BUS port (FS-X6B, FS-iA6B, FS-iA10B, FS-A8S, ...)
- an Arduino Pro Micro 5V 16MHz (or Leonardo)

<img src="wiring.svg" alt="Wiring" width="600">

## Wiring

```
FS-X6B (i.BUS)      Pro Micro
GND           ->    GND
5V            ->    VCC
signal        ->    RX1
```

## Upload

1. Open `ibus-joystick/ibus-joystick.ino` in the Arduino IDE.
2. Board: **Arduino Leonardo**.
3. Upload.

If no port shows up, short RST to GND twice and upload right away.

To check it works, turn on the transmitter, press Win+R, run `joy.cpl`, open the
controller's Properties and move the sticks.

## Channels

CH1-8 are axes. Windows (DirectInput) only supports 8 axes per controller, so CH9-14 are
buttons, two per channel (low and high). Most sims only need 4 channels for the sticks, plus
one or two switches for arming or reset.

## i-BUS frame

```
byte:  0     1     2     3     4     5          28    29    30    31
     ┌─────┬─────┬─────┬─────┬─────┬─────┬ ... ┬─────┬─────┬─────┬─────┐
     │ 0x20│ 0x40│ DC  │ 05  │ E8  │ 03  │     │ DC  │ 05  │ xx  │ xx  │
     └─────┴─────┴─────┴─────┴─────┴─────┴ ... ┴─────┴─────┴─────┴─────┘
      └─ HEADER ─┘└─── CH1 ──┘└── CH2 ───┘     └── CH14 ──┘└ CHECKSUM ┘
        2 bytes    PAYLOAD: 14 channels x 2 bytes = 28 bytes   2 bytes
```

115200 baud, every 7 ms. Channel values are little-endian, 1000-2000.
Checksum is 0xFFFF minus the sum of bytes 0-29.

## Other boards

| Board | i-BUS | SBUS | CRSF (ELRS) |
|---|---|---|---|
| Pro Micro 5V 16MHz | yes | with inverter | no |
| Pro Micro 3.3V 8MHz | unreliable | with inverter | no |
| Arduino Uno / Nano | no (no native USB) | no | no |
| Raspberry Pi Pico | yes | yes | yes |

The Pro Micro and the Pico work because they have native USB and can act as a joystick.
The 8MHz Pro Micro reads 115200 baud 3.5% off (16MHz: 2.1%), which can corrupt bytes.
The Pico hits any baud rate almost exactly (including CRSF's 420000) and can invert its
inputs in hardware, so SBUS needs no extra parts. The code in this repo is for i-BUS on a
Pro Micro 5V 16MHz (or Leonardo). The other combinations in the table need different code.
