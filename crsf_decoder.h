/* CRSF receiver decoder. Copyright (c) 2024 AndiArvy. */
#ifndef INC_CRSF_DECODER_H_
#define INC_CRSF_DECODER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CRSF_MAX_FRAME_SIZE 64U
#define CRSF_SYNC_BYTE 0xC8U
#define CRSF_FRAMETYPE_LINK_STATISTICS 0x14U
#define CRSF_PACKET_RC_CHANNELS 0x16U
#define CRSF_NUM_CHANNELS 16U
#define CRSF_LINK_STATS_LENGTH 12U
#define CRSF_RC_LENGTH 24U

/* Original constants describe the frame length byte, including type and CRC. */
#define MAX_PACKET_SIZE CRSF_MAX_FRAME_SIZE
#define TELEM_SIZE CRSF_LINK_STATS_LENGTH
#define RC_CH_SIZE CRSF_RC_LENGTH

typedef enum {
    CRSF_SIGNAL_OK,
    CRSF_SIGNAL_LOST,
    CRSF_SIGNAL_FAILSAFE
} crsf_statusTypeDef;

typedef struct {
    uint8_t uplink_RSSI_ant1;
    uint8_t uplink_RSSI_ant2;
    uint8_t uplink_succes_rate;
    int8_t uplink_SNR;
    uint8_t diversity_active_ant;
    uint8_t RF_Mode;
    uint8_t uplink_TX_power;
    uint8_t downlink_RSSI;
    uint8_t downlink_succes_rate;
    int8_t downlink_SNR;
} CRSFLinkStatsFrame;

typedef enum {
    CRSF_FRAME_NONE,
    CRSF_FRAME_CHANNELS,
    CRSF_FRAME_LINK_STATS
} CRSF_FrameType;

typedef struct {
    uint16_t channels[CRSF_NUM_CHANNELS];
    CRSFLinkStatsFrame link;
    uint8_t _frame[CRSF_MAX_FRAME_SIZE];
    uint8_t _used;
} CRSF_Decoder;

/* Zero-initialize each decoder. Feed every byte in arrival order. */
CRSF_FrameType CRSF_Feed(CRSF_Decoder *decoder, uint8_t byte);
/* Discard a partial frame after a UART error or idle gap. Keep decoded data. */
void CRSF_ResetParser(CRSF_Decoder *decoder);

/* Single-receiver compatibility API. */
extern crsf_statusTypeDef crsf_signal_status;
extern CRSFLinkStatsFrame crsf_link;
extern uint16_t crsf_channels[18];
void crsf_handler(uint8_t *crsf_data);

#if defined(CRSF_LEGACY_CH)
#ifdef CH
#error "Enable only one legacy CH alias"
#endif
#define CH crsf_channels
#endif

#ifdef __cplusplus
}
#endif
#endif
