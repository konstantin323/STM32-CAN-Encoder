/* Host-side check of the actual firmware payload layout (little-endian host). */
#include <assert.h>
#include <stddef.h>
#include <string.h>
#include "protocol.h"
_Static_assert(sizeof(data_t) == 6, "Unexpected payload size");
_Static_assert(sizeof(tx_packet_t) == 8, "Unexpected union size");
_Static_assert(offsetof(data_t, speed) == 4, "Unexpected speed offset");
_Static_assert(CAN_ID_ENCODER == 0x123 && LEN_FRAME == 6, "Unexpected CAN metadata");
int main(void)
{
    const uint8_t positive[6] = {0x58, 0x02, 0x00, 0x00, 0x78, 0x00};
    const uint8_t negative[6] = {0xA8, 0xFD, 0xFF, 0xFF, 0x88, 0xFF};
    tx_packet_t packet = {0};
    packet.data.pos = 600;
    packet.data.speed = 120;
    assert(memcmp(packet.raw_bytes, positive, LEN_FRAME) == 0);
    assert(packet.raw_words[0] == 600 && packet.raw_words[1] == 120);
    packet.data.pos = -600;
    packet.data.speed = -120;
    assert(memcmp(packet.raw_bytes, negative, LEN_FRAME) == 0);
    memset(&packet, 0, sizeof packet);
    memcpy(packet.raw_bytes, negative, LEN_FRAME);
    assert(packet.data.pos == -600 && packet.data.speed == -120);
    return 0;
}
