#include "OTProtocol.h"

uint8_t OTProtocol::getMessageIDIndex(OpenThermMessageID id, OTMessage* foundMessage)  {
    OTMessage message;

    const uint8_t rawId = static_cast<uint8_t>(id);
    size_t low = 0;
    size_t high = OT_MESSAGES_SIZE;
    while (low < high) {
        const size_t middle = low + (high - low) / 2;
        memcpy_P(&message, &OT_MESSAGES[middle], sizeof(message));
        const uint8_t messageId = static_cast<uint8_t>(message.id);
        if (messageId < rawId) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }

    if (low == OT_MESSAGES_SIZE) {
        return OT_MESSAGES_SIZE;
    }
    memcpy_P(&message, &OT_MESSAGES[low], sizeof(message));
    if (message.id != id ) {
        return OT_MESSAGES_SIZE;
    }
    if (foundMessage != nullptr) {
        *foundMessage = message;
    }

    return low;
}