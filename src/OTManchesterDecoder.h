/** 
 * OTManchesterDecoder
 * Author: Alex Bratchik (@abratchik)
 * 
 * Manchester decoding of the OT frame
 */
#ifndef OT_MANCHESTER_DECODER_H
#define OT_MANCHESTER_DECODER_H

class OTManchesterDecoder {
public:
    enum class Result : uint8_t {
        NONE,
        FRAME,
        INVALID_FRAME
    };

    explicit OTManchesterDecoder(bool inverted = false)
        : inverted(inverted) {}

    void setInverted(bool value) {
        inverted = value;
        reset();
    }

    void reset() {
        capturing = false;
        pendingHalfCells = 0;
        bitCount = 0;
        frame = 0;
        parity = false;
    }

    Result feedEdge(uint32_t timestamp, bool level, uint32_t& decodedFrame) {
        if (!capturing) {
            startFrame(timestamp, level);
            return Result::NONE;
        }

        const uint32_t elapsed = timestamp - previousTimestamp;
        const uint8_t halfCells = getHalfCellCount(elapsed);
        if (halfCells == 0) {
            if (elapsed >= FRAME_GAP_US) {
                startFrame(timestamp, level);
            } else {
                reset();
            }
            return Result::NONE;
        }

        pendingHalfCells += halfCells;
        Result result = Result::NONE;
        if (pendingHalfCells >= 2U) {
            pendingHalfCells = 0;
            result = consumeBit((previousLevel && !level) != inverted, decodedFrame);
        }

        previousTimestamp = timestamp;
        previousLevel = level;
        return result;
    }

private:
    static const uint16_t HALF_BIT_US = 500;
    static const uint16_t EDGE_TOLERANCE_US = 180;
    static const uint16_t FRAME_GAP_US = 1500;

    bool inverted;
    bool capturing = false;
    bool previousLevel = false;
    uint8_t pendingHalfCells = 0;
    uint8_t bitCount = 0;
    uint32_t previousTimestamp = 0;
    uint32_t frame = 0;
    bool parity = false;

    void startFrame(uint32_t timestamp, bool level) {
        reset();
        if (level != inverted) {
            return;
        }

        capturing = true;
        previousTimestamp = timestamp;
        previousLevel = level;
        bitCount = 1;
    }

    Result consumeBit(bool bit, uint32_t& decodedFrame) {
        if (bitCount == 0) {
            return Result::NONE;
        }

        if (bitCount <= 32U) {
            frame = (frame << 1U) | static_cast<uint32_t>(bit);
            parity ^= bit;
        } else {
            const bool valid = bit && !parity;
            decodedFrame = frame;
            reset();
            return valid ? Result::FRAME : Result::INVALID_FRAME;
        }

        ++bitCount;
        return Result::NONE;
    }

    static uint8_t getHalfCellCount(uint32_t elapsed) {
        const uint32_t oneHalfBitError =
            elapsed > HALF_BIT_US ? elapsed - HALF_BIT_US : HALF_BIT_US - elapsed;
        if (oneHalfBitError <= EDGE_TOLERANCE_US) {
            return 1;
        }

        const uint32_t twoHalfBitError =
            elapsed > (2U * HALF_BIT_US)
                ? elapsed - (2U * HALF_BIT_US)
                : (2U * HALF_BIT_US) - elapsed;
        if (twoHalfBitError <= EDGE_TOLERANCE_US) {
            return 2;
        }

        return 0;
    }
};

#endif
