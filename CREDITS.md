# Credits

- Xanxi - XInput Classic, legacy Poseidon ABI integration, USB engine, controller initialization, error handling and diagnostics.
- Serkan - original MIT-licensed xbox360w project, copyright (c) 2026 Serkan. [Aminet original](https://aminet.net/package/driver/input/Poseidon_xbox360w).
- mariuszk911 - [x360w-class fork](https://github.com/mariuszk911/x360w-class), upstream source snapshot 381692eab8fd83fcc6ed6cbbb983ab634e94340d (0.9.2). Resident library structure, lowlevel.library hook/chain and controller mapping were adapted from the upstream project. The upstream MIT license is retained verbatim.
- Chris Hodges - original Poseidon USB stack and public API/ABI documentation. The historical SDK and proprietary Amiga binaries are not included.
- Linux xpad contributors - reference for the Xbox 360 vendor-interface initialization request (protocol parameters, reimplemented with Poseidon calls rather than importing Linux driver code). [Reference](https://android.googlesource.com/kernel/common/+/dc99c0ff53f588bb210b1e8b3314c7581cde68a2/drivers/input/joystick/xpad.c).

XInput Classic is independent of the above projects and is not an official product of their authors or of the controller manufacturers.
