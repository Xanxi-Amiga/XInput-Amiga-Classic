# XInput for Amiga Classic 1.0

First public release of `xinput.class`, a native 68k USB driver for Xbox 360-compatible XInput controllers on AmigaOS 3.x and Poseidon 4.x.

Originally developed to use my new 8BitDo Arcade Stick with my XACP arcade game ports for the ZZ9000. The stick now works in XInput mode over its 2.4 GHz wireless connection. The driver is independent of XACP, the ZZ9000 and PiStorm.

Tested driver code on A4000/68060 with Deneb and A1200/Vampire with Subway, both with Poseidon 4.4. Other Poseidon 4.x versions and compatible controllers are welcome test candidates.

CD32 joypad emulation through `lowlevel.library`, automatic binding and the `XInputControl` utility for diagnostics and port assignment.

Install `xinput.class` in `SYS:Classes/USB/`, add it in Trident and save. See the README for instructions.

GPL-2.0-or-later, retaining the original MIT notices for code adapted from Serkan's xbox360w and mariuszk911's x360w-class fork.
