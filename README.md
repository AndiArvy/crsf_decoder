# CRSF UART Receiver Decoder

[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE) ![UART](https://img.shields.io/badge/STM32-UART-1769aa) [![Sponsor AndiArvy](https://img.shields.io/badge/GitHub%20Sponsors-AndiArvy-ea4aaa?logo=githubsponsors)](https://github.com/sponsors/AndiArvy)

Decode 16 packed RC channels and 10 link-statistics fields from a CRSF receiver. The parser handles partial input across calls and validates the CRC before changing decoded values. Each receiver can keep its own state.

## Wiring and configuration

1. Add `crsf_decoder.c` and this include directory to the firmware build.
2. Connect the receiver's TX to STM32 UART RX and share ground. Use logic levels appropriate for the receiver and MCU. The decoder consumes receiver-to-controller frames with address `0xC8`.
3. Set the UART to the receiver's configured baud rate. Team BlackSheep specifies 416666 baud, 8 data bits, no parity, and one stop bit for the receiver-to-flight-controller link. Some receivers use 420000 baud. [Team BlackSheep CRSF specification](https://github.com/tbs-fpv/tbs-crsf-spec/blob/main/crsf.md)
4. Feed received bytes in order, for example from UART DMA chunks or a circular receive buffer.

## Consume UART data

```c
#include "main.h"
#include "crsf_decoder.h"
#include <stdbool.h>
#include <stddef.h>

static CRSF_Decoder receiver;
static bool have_channels;
static uint32_t last_channels_ms;

void Receiver_Consume(const uint8_t *data, size_t length)
{
    for (size_t i = 0; i < length; ++i) {
        if (CRSF_Feed(&receiver, data[i]) == CRSF_FRAME_CHANNELS) {
            have_channels = true;
            last_channels_ms = HAL_GetTick();
        }
    }
}

bool Receiver_HasRecentChannels(uint32_t timeout_ms)
{
    return have_channels && HAL_GetTick() - last_channels_ms < timeout_ms;
}
```

Call `Receiver_Consume()` at the point where the application owns the UART bytes. Call `CRSF_ResetParser(&receiver)` after a framing error, overrun, or an idle gap that proves a packet was abandoned. Use a single owner for each decoder, or synchronize snapshots shared with another task or interrupt.

## Results and migration

| Event | Data updated |
| --- | --- |
| `CRSF_FRAME_CHANNELS` | `receiver.channels[0..15]`, 11-bit raw ticks, 0–2047 |
| `CRSF_FRAME_LINK_STATS` | `receiver.link`, including signed SNR, RSSI magnitudes, and link quality |
| `CRSF_FRAME_NONE` | No result available. Includes partial, invalid, and unsupported frames |

The decoder accepts frame type `0x16` with a 22-byte packed channel payload and `0x14` with a 10-byte link-statistics payload. The frame-length byte counts the type, payload, and CRC. A valid `0xC8` inside the payload is treated as data.

Track the age of channel frames in your application. A receiver can stop sending channel frames during failsafe. The compatibility `crsf_handler()` accepts one UART byte per call and updates `crsf_channels`, `crsf_link`, and `crsf_signal_status`. The status starts at `CRSF_SIGNAL_LOST` and reports `CRSF_SIGNAL_OK` after a valid channel frame. It has no timer.

Replace the old global `CH` with `crsf_channels` or define `CRSF_LEGACY_CH=1` in a source using only one legacy channel alias. The CRSF and S.Bus libraries can now link into the same firmware.

## Sponsorship and license

Support maintenance through [GitHub Sponsors](https://github.com/sponsors/AndiArvy). The source is available under the [MIT license](LICENSE).
