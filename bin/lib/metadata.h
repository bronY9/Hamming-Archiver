#pragma once
#include "hamming.h"
#include <vector>
#include <cstdint>

class MetadataCodec {
private:
    Hamming codec_;
    static uint8_t BitsToByte(const std::vector<uint8_t>& bits) {
        uint8_t byte = 0;
        const uint32_t n = bits.size();
        for (uint32_t i = 0; i < n && i < 8; ++i) {
            if (bits[i]) {
                byte |= 1 << i;
            }
        }
        return byte;
    }
    static std::vector<uint8_t> ByteToBits(uint8_t byte, uint32_t count) {
        std::vector<uint8_t> bits(count, 0);
        for (uint32_t i = 0; i < count; ++i) {
            bits[i] = (byte >> i) & 1;
        }
        return bits;
    }

public:
    MetadataCodec()
        : codec_(3) {}

    std::vector<uint8_t> EncodeByte(uint8_t byte) {
        std::vector<uint8_t> first_bits(4), second_bits(4);
        for (int i = 0; i < 4; ++i) {
            first_bits[i] = (uint8_t)((byte >> i) & 1);
            second_bits[i] = (uint8_t)((byte >> (i + 4)) & 1);
        }

        std::vector<uint8_t> encoded_first = codec_.Encode(first_bits);
        std::vector<uint8_t> encoded_second = codec_.Encode(second_bits);

        uint8_t encoded_first_byte = BitsToByte(encoded_first);
        uint8_t encoded_second_byte = BitsToByte(encoded_second);

        return {encoded_first_byte, encoded_second_byte};
    }

    bool DecodeByte(const std::vector<uint8_t>& encoded_data, uint8_t& res) {
        if (encoded_data.size() < 2) {
            res = 0;
            return false;
        }
        std::vector<uint8_t> first_bits  = ByteToBits(encoded_data[0], 8);
        std::vector<uint8_t> second_bits = ByteToBits(encoded_data[1], 8);
        bool correctable = true;
        std::vector<uint8_t> decoded_first = codec_.Decode(first_bits, correctable);
        std::vector<uint8_t> decoded_second = codec_.Decode(second_bits, correctable);
        uint8_t value = 0;
        for (int i = 0; i < 4; ++i) {
            if (decoded_first[i]) {
                value |= 1 << i;
            }
            if (decoded_second[i]) {
                value |= 1 << (i + 4);
            }
        }
        res = value;
        return true;
    }
    std::vector<uint8_t> EncodeUint64(uint64_t value) {
        std::vector<uint8_t> res(16);
        uint32_t pos = 0;
        for (int i = 0; i < 8; ++i) {
            uint8_t byte = (uint8_t)((value >> (i * 8)) & 0xFF);
            std::vector<uint8_t> enc = EncodeByte(byte);
            res[pos++] = enc[0];
            res[pos++] = enc[1];
        }
        return res;
    }
    bool DecodeUint64(const std::vector<uint8_t>& encoded_data, uint64_t& res) {
        if (encoded_data.size() < 16) {
            res = 0;
            return false;
        }
        uint64_t value = 0;
        for (int i = 0; i < 8; ++i) {
            uint8_t decoded_byte = 0;
            if (!DecodeByte({encoded_data[i * 2], encoded_data[i * 2 + 1]}, decoded_byte)) {
                res = 0;
                return false;
            }
            value |= (uint64_t)decoded_byte << (i * 8);
        }
        res = value;
        return true;
    }
};
