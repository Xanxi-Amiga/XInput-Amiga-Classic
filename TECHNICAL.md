# Technical notes

## Legacy Poseidon ABI

Poseidon 4.4 classes expose six binding vectors before GetAttrsA, SetAttrsA and DoMethodA (LVO -66/-72/-78). Modern x360w-class uses a different seven-vector layout. XInput Classic implements the historical thirteen-vector layout. The resident tables in Poseidon 4.4, hid.class and rawwrap.class were checked against historical public API documentation. The historical SDK is not redistributable and is not included.

| Public API | LVO | Input registers |
|---|---:|---|
| psdAllocVec | -30 | d0 |
| psdFreeVec | -36 | a1 |
| psdDelayMS | -66 | d0 |
| psdGetAttrsA | -132 | d0/a0/a1 |
| psdSetAttrsA | -138 | d0/a0/a1 |
| psdAllocPipe | -144 | a0/a1/a2 |
| psdFreePipe | -150 | a1 |
| psdPipeSetup | -156 | a1/d0/d1/d2/d3 |
| psdSendPipe | -168 | a1/a0/d0 |
| psdAbortPipe | -174 | a1 |
| psdWaitPipe | -180 | a1 |
| psdGetPipeActual | -186 | a1 |
| psdSpawnSubTask | -234 | a0/a1/a2 |
| psdFindEndpointA | -402 | a0/a2/a1 |
| psdCheckPipe | -426 | a1 |

psdPipeSetup converts wValue and wIndex to little endian; psdSendPipe supplies wLength. Do not swap these fields manually.

The library is opened without a minimum version and checked for a negative vector table size of at least 426 bytes, corresponding to the last required LVO. This is a bounds check, not an ABI detector. The driver targets the classic Poseidon 4.x class ABI; 4.4 is tested, other releases are not verified, and Poseidon 6.x/Neptune must not be used.

## USB initialization and recovery

The class arms the interrupt IN pipe and issues an optional Xbox 360 vendor-interface IN request (C1/01, wValue 0100, wIndex 0000, length 20), as documented by the Linux xpad implementation ([reference](https://android.googlesource.com/kernel/common/+/dc99c0ff53f588bb210b1e8b3314c7581cde68a2/drivers/input/joystick/xpad.c)). Only protocol parameters are used. Rejection of the optional request does not stop input. An IN STALL may trigger a single recovery using the actual endpoint address. No forced reset or SET_CONFIGURATION is issued. The exact contribution of the initialization request to 8BitDo compatibility has not been isolated experimentally.

## Diagnostic events

XInputControl reads a snapshot under Forbid/Permit. Codes -100 and -101 denote local timeout/stop, -102 an operation not run, and -103 the startup guard. Positive codes come from usbhardware (4 STALL, 6 no ACK, 9 runt packet, 10 NAK timeout).

- `pipe readback`: a = device address << 16 | endpoint; b = maximum packet size << 16 | NAK timeout flag; result = attribute count.
- `magic`: a = actual response length; b = first four bytes.
- `get configuration` / `get interface`: a = length; b = value.
- `endpoint status`: a = endpoint address; b = status or FFFFFFFF if unavailable.

## Test scope

The decoder tests run on a host C compiler. `tests/check_abi.py` checks fifteen public offsets and three historical resident tables against local SDK files and binaries. Neither test substitutes for target compilation, physical USB transfers or validation of concurrent 68k execution. See README.md for hardware validation and supported software.
