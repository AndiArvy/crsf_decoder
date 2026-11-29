/* CRSF receiver decoder. Copyright (c) 2024 AndiArvy. */
#include "crsf_decoder.h"
#include <stddef.h>
#include <string.h>

crsf_statusTypeDef crsf_signal_status = CRSF_SIGNAL_LOST;
CRSFLinkStatsFrame crsf_link;
uint16_t crsf_channels[18];

static uint8_t crc8(const uint8_t *bytes, size_t count)
{
    uint8_t crc = 0;
    for (size_t i = 0; i < count; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8U; ++bit) {
            uint8_t polynomial = (crc & 0x80U) != 0U ? 0xd5U : 0U;
            crc = (uint8_t)((crc << 1) ^ polynomial);
        }
    }
    return crc;
}

static void decode_channels(uint16_t *channels, const uint8_t *payload)
{
    uint32_t bits = 0;
    unsigned available = 0;
    for (size_t ch = 0; ch < CRSF_NUM_CHANNELS; ++ch) {
        while (available < 11U) {
            bits |= (uint32_t)*payload++ << available;
            available += 8U;
        }
        channels[ch] = (uint16_t)(bits & 0x07ffU);
        bits >>= 11;
        available -= 11U;
    }
}

static int8_t signed_byte(uint8_t byte)
{
    return (int8_t)((int)byte - ((byte & 0x80U) != 0U ? 256 : 0));
}

static CRSF_FrameType decode_frame(CRSF_Decoder *decoder)
{
    const uint8_t *frame = decoder->_frame;
    uint8_t length = frame[1];
    if (crc8(frame + 2, length - 1U) != frame[length + 1U]) {
        return CRSF_FRAME_NONE;
    }

    const uint8_t *payload = frame + 3;
    if (frame[2] == CRSF_PACKET_RC_CHANNELS && length == CRSF_RC_LENGTH) {
        decode_channels(decoder->channels, payload);
        return CRSF_FRAME_CHANNELS;
    }
    if (frame[2] == CRSF_FRAMETYPE_LINK_STATISTICS && length == CRSF_LINK_STATS_LENGTH) {
        decoder->link = (CRSFLinkStatsFrame){
            .uplink_RSSI_ant1 = payload[0],
            .uplink_RSSI_ant2 = payload[1],
            .uplink_succes_rate = payload[2],
            .uplink_SNR = signed_byte(payload[3]),
            .diversity_active_ant = payload[4],
            .RF_Mode = payload[5],
            .uplink_TX_power = payload[6],
            .downlink_RSSI = payload[7],
            .downlink_succes_rate = payload[8],
            .downlink_SNR = signed_byte(payload[9])
        };
        return CRSF_FRAME_LINK_STATS;
    }
    return CRSF_FRAME_NONE;
}

void CRSF_ResetParser(CRSF_Decoder *decoder)
{
    if (decoder != NULL) {
        decoder->_used = 0;
    }
}

CRSF_FrameType CRSF_Feed(CRSF_Decoder *decoder, uint8_t byte)
{
    if (decoder == NULL) {
        return CRSF_FRAME_NONE;
    }

    if (decoder->_used == 1U && (byte < 2U || byte > CRSF_MAX_FRAME_SIZE - 2U)) {
        decoder->_used = 0;
    }
    if (decoder->_used == 0U && byte != CRSF_SYNC_BYTE) {
        return CRSF_FRAME_NONE;
    }

    decoder->_frame[decoder->_used++] = byte;
    if (decoder->_used < 2U || decoder->_used < decoder->_frame[1] + 2U) {
        return CRSF_FRAME_NONE;
    }

    decoder->_used = 0;
    return decode_frame(decoder);
}

void crsf_handler(uint8_t *crsf_data)
{
    static CRSF_Decoder decoder;
    if (crsf_data == NULL) {
        return;
    }

    switch (CRSF_Feed(&decoder, *crsf_data)) {
    case CRSF_FRAME_CHANNELS:
        memcpy(crsf_channels, decoder.channels, sizeof(decoder.channels));
        crsf_signal_status = CRSF_SIGNAL_OK;
        break;
    case CRSF_FRAME_LINK_STATS:
        crsf_link = decoder.link;
        break;
    default:
        break;
    }
}
