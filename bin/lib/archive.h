#include <vector>
#include <cstdint>
#include "hamming.h"

struct ArchiveHeader {
    uint8_t hamming_m;
    uint8_t file_count;

    std::vector<uint8_t> Serialize() const {
        return {hamming_m, file_count};
    }
    static ArchiveHeader Deserialize(const std::vector<uint8_t>& data) {
        ArchiveHeader header;
        header.hamming_m = data[0];
        header.file_count = data[1];
        return header;
    }
    Hamming CreateCodec() const {
        return Hamming(hamming_m);
    }
};