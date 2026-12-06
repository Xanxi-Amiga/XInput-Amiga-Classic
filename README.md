# XInput for Amiga Classic 1.0

**Modern Xbox 360-compatible XInput controllers for AmigaOS 3.x and Poseidon 4.x.**

## About

I recently bought an 8BitDo Arcade Stick to enjoy my arcade game ports for the MNT ZZ9000 and XACP, especially ZZCPS1, ZZStrider and ZZRastan. Having successfully used other 8BitDo controllers on my Amiga, I was disappointed to find that my new Arcade Stick did not work with the original Poseidon USB stack.

Since existing XInput drivers target newer versions of Poseidon, I decided to develop a driver for the classic Amiga USB stack. The result is `xinput.class`: my 8BitDo Arcade Stick now works in XInput mode over its 2.4 GHz wireless connection.

The driver is designed to support other controllers exposing the standard Xbox 360 USB input protocol, not just the 8BitDo Arcade Stick. XInput Classic is independent of XACP and requires neither a ZZ9000 nor PiStorm.

## Compatibility

Tested with the 8BitDo Arcade Stick on:

| Amiga | USB controller | Poseidon |
| --- | --- | --- |
| Amiga 4000, CyberStorm MK II 68060 | Deneb (DMA) | 4.4 |
| Amiga 1200, Vampire | Subway | 4.4 |

Wireless 2.4 GHz operation has been successfully tested, including in ZZCPS1 on the A4000. Reports from users of other Xbox 360-compatible controllers and USB hardware are welcome.

## Requirements

- AmigaOS 3.x, 68020 or newer.
- Classic Poseidon 4.x (tested with 4.4). Other 4.x versions are expected to work but remain untested. This driver is not for Poseidon 6.x/Neptune.
- `lowlevel.library` V40 or newer.
- A compatible USB controller in XInput mode.

Games and applications using `lowlevel.library` can read the emulated CD32 joypad. Games that read the physical joystick ports directly cannot use this emulation.

## Installation

1. Unplug the controller or its USB receiver. If an earlier `xinput.class` is installed, remove it in Trident first and reboot if necessary.
2. Copy `xinput.class` to `SYS:Classes/USB/`.
3. In Trident, open the Classes tab, add `SYS:Classes/USB/xinput.class` and save the configuration.
4. Set the 8BitDo Arcade Stick to X mode, plug in its 2.4 GHz receiver and turn on the stick. The driver binds automatically to the XInput interface.
5. Test the controller on port 1 using JoyPortTest or a compatible game.

## Controls

The first controller defaults to joystick port 1. The driver maps the XInput controls to a CD32 joypad:

| XInput | CD32 |
| --- | --- |
| D-pad / left stick | Directions |
| A / B / X / Y | Red / Blue / Green / Yellow |
| LB or LT | Reverse |
| RB or RT | Forward |
| Start | Play |

## XInputControl

The optional Shell utility `XInputControl` can be copied to `C:`. Use it to check the driver, diagnose controller input and change logical port assignments.

```text
XInputControl STATUS
XInputControl WATCH 20
XInputControl PORT 1 2
XInputControl PORT 1 1
XInputControl PORT 1 OFF
```

`PORT` takes a controller slot (1–4) and a logical port (0–3 or `OFF`). Port changes are temporary. Close games before removing the USB class; reboot if it cannot be unloaded safely.

## Build

For developers: the offline build uses Python 3 and the Amiga GCC toolchain at `C:/amiga-gcc/bin/m68k-amigaos-gcc` under Windows/MSYS.

```sh
sh build_all.sh
```

The binaries and checksums are generated in `Output/`, and the release archives in `Dist/`. Technical details are in [docs/TECHNICAL.md](docs/TECHNICAL.md).

## Credits and license

XInput Classic was developed by Xanxi, adapting parts of the MIT-licensed [xbox360w driver by Serkan](https://aminet.net/package/driver/input/Poseidon_xbox360w) and the [x360w-class fork by mariuszk911](https://github.com/mariuszk911/x360w-class). The classic Poseidon ABI support, USB communication, initialization, error handling and diagnostics were developed for this project.

Thanks to Chris Hodges for Poseidon and to the Linux xpad contributors for protocol reference information. See [CREDITS.md](CREDITS.md) for details.

Released under the [GPL-2.0-or-later](LICENSE), with the original [MIT copyright and license notice](LICENSE-MIT) retained for inherited code.
