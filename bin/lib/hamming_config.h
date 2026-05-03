#pragma once
#include <cstdint>

class HammingConfig {
private:
    uint32_t data_bits_;
    uint32_t total_bits_;
    uint8_t m_;
    
    HammingConfig(uint32_t data_bits, uint32_t total_bits, uint8_t m)
        : data_bits_(data_bits), total_bits_(total_bits), m_(m) {}

public:
    static HammingConfig Create(uint8_t m) {
        uint32_t n = 1 << m;
        uint32_t k = n - m - 1;
        return HammingConfig(k, n, m);
    }
    
    uint32_t DataBits() const { return data_bits_; }
    uint32_t TotalBits() const { return total_bits_; }
    uint8_t M() const { return m_; }
};