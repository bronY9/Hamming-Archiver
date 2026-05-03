#pragma once
#include "hamming_config.h"
#include <vector>
#include <cstdint>

class Hamming {
private:
    HammingConfig config_;
    std::vector<uint32_t> control_positions_;
    std::vector<uint32_t> data_positions_;
    void CalculatePositions() {
        const uint32_t total_bits = config_.TotalBits();
        const uint32_t data_bits = config_.DataBits();
        const uint32_t m = config_.M();

        control_positions_.resize(m);
        data_positions_.resize(data_bits);
        uint32_t control_write = 0;
        uint32_t data_write = 0;

        for (uint32_t pos = 1; pos < total_bits; ++pos) {
            if ((pos & (pos - 1)) == 0) {
                control_positions_[control_write++] = pos;
            } else {
                data_positions_[data_write++] = pos;
            }
        }
    }

    uint32_t CalculateError(const std::vector<uint8_t>& encoded) const {
        uint32_t error = 0;
        for (uint32_t control_pos : control_positions_) {
            uint8_t parity = 0;
            for (uint32_t bit_pos : data_positions_) {
                if ((bit_pos & control_pos) != 0) {
                    parity ^= (encoded[bit_pos] & 1);
                }
            }
            if (parity != (encoded[control_pos] & 1)) {
                error |= control_pos;
            }
        }
        return error;
    }

public:
    Hamming(uint8_t m)
        : config_(HammingConfig::Create(m)) {
        CalculatePositions();
    }

    const HammingConfig& Config() const {
        return config_;
    }
    std::vector<uint8_t> Encode(const std::vector<uint8_t>& data) {
        const uint32_t total_bits = config_.TotalBits();
        const uint32_t data_bits = config_.DataBits();
        std::vector<uint8_t> encoded(total_bits, 0);
        for (uint32_t i = 0; i < data_bits; ++i) {
            uint32_t pos = data_positions_[i];
            encoded[pos] = data[i] & 1;
        }
        for (uint32_t control_pos : control_positions_) {
            uint8_t parity = 0;
            for (uint32_t bit_pos : data_positions_) {
                if ((bit_pos & control_pos) != 0) {
                    parity ^= (encoded[bit_pos] & 1);
                }
            }
            encoded[control_pos] = parity;
        }
        uint8_t total_parity = 0;
        for (uint32_t i = 1; i < total_bits; ++i) {
            total_parity ^= (encoded[i] & 1);
        }
        encoded[0] = total_parity;
        return encoded;
    }
    std::vector<uint8_t> Decode(const std::vector<uint8_t>& encoded, bool& correct) {
        correct = true;
        const uint32_t total_bits = config_.TotalBits();
        const uint32_t data_bits = config_.DataBits();
        std::vector<uint8_t> working = encoded;
        uint8_t total_parity = 0;
        for (uint32_t i = 1; i < total_bits; ++i) {
            total_parity ^= (working[i] & 1);
        }
        bool extended_error = (total_parity != (working[0] & 1));
        uint32_t error_position = CalculateError(working);
        if (error_position != 0) {
            working[error_position] ^= 1;
            if (!extended_error) {
                correct = false;
            }
        } else if (extended_error) {
            working[0] ^= 1;
        }
        std::vector<uint8_t> decoded(data_bits, 0);
        for (uint32_t i = 0; i < data_bits; ++i) {
            uint32_t pos = data_positions_[i];
            decoded[i] = (uint8_t)(working[pos] & 1);
        }
        return decoded;
    }
};
