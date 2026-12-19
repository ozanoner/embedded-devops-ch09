# sensor-stub

The fixed peer of the Chapter 9 bench. It plays a fan controller with a
temperature sensor and answers three frames: a poll gets a temperature report, a
fan command gets the state it applied, anything else is logged and ignored.

The reading reacts to the fan. It starts at 21 degrees, falls one degree per poll
while the fan is on until it reaches 17, and climbs one degree per poll while the
fan is off until it reaches 26. It moves only when it is polled.

## Target and wiring

Built for the ESP32-C3. The link is UART1 at 115200 8N1, crossed with fan-app:

| Stub | Fan-app |
|---|---|
| TX, GPIO4 | RX |
| RX, GPIO5 | TX |
| GND | GND |

Both pins are set at the top of `main/stub_link.c`. Change them there, not in the
build configuration.

## Fault injection mode

Press the BOOT button (GPIO9) to switch between normal and fault injection mode.
Entering fault mode prints the fault table, then the stub reconfigures its UART every
10 seconds, walking through the entries in `main/faults.c`: baud 95, 90 and 85 percent
of 115200, then 7 data bits, even parity, 2 stop bits, and inverted TX. While fault mode is active the stub does not parse its input: any
bytes it reads are answered with a temperature report. After the last entry the stub
returns to normal mode on its own; a button press at any time also cancels fault mode
and restores 115200 8N1 with no inversion.

## Stress mode

Press and hold the BOOT button (GPIO9) to switch between normal and stress mode.
Entering stress mode prints the table stored in `main/stress.c`, then the stub sends
temperature reports without being polled at 100, 200, 400, 800 and 1400 frames per
second, 10 seconds each. Polls from the application are still answered while it
streams. After the last step it returns to normal mode on its own; holding the button again cancels
stress mode at any time.

## Build and flash

```bash
idf.py set-target esp32c3
idf.py build
idf.py -p /dev/ttyUSB1 flash monitor
```

There is nothing to configure. The stub never speaks on its own; it only replies.

## Check it without fan-app

Put a USB to serial adapter on GPIO4 and GPIO5, open a terminal at 115200, and
send a poll followed by its checksum:

```
$400B5
```

The stub answers with a temperature report such as `$103181xx`, and prints both
lines to its own console. Send `$2011F4` to switch the fan on and `$2010F3` to
switch it off; each is answered with the state it applied.
