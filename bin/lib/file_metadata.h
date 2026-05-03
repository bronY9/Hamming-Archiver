#pragma once
#include "metadata.h"
#include <vector>
#include <cstdint>
#include <fstream>
#include <string>
#include <iostream>

struct FileMetadata {
    std::string name;
    uint64_t size;
    bool Serialize(MetadataCodec& codec, std::vector<uint8_t>& out) const {
        out.clear();
        uint8_t name_len = (uint8_t)name.size();
        std::vector<uint8_t> encoded_name_len = codec.EncodeByte(name_len);
        out.insert(out.end(), encoded_name_len.begin(), encoded_name_len.end());
        for (unsigned char c : name) {
            std::vector<uint8_t> encoded_char = codec.EncodeByte((uint8_t)c);
            out.insert(out.end(), encoded_char.begin(), encoded_char.end());
        }
        std::vector<uint8_t> encoded_size = codec.EncodeUint64(size);
        out.insert(out.end(), encoded_size.begin(), encoded_size.end());
        return true;
    }

    static bool Deserialize(std::ifstream& archive, MetadataCodec& codec, FileMetadata& out) {
        FileMetadata meta{};
        std::vector<uint8_t> encoded_name_len(2);
        archive.read((char*)encoded_name_len.data(), 2);
        if (archive.gcount() != 2) {
            std::cerr << "cannot read encoded size\n";
            return false;
        }
        uint8_t name_len = 0;
        if (!codec.DecodeByte(encoded_name_len, name_len)) {
            std::cerr << "error in decoding name length\n";
            return false;
        }
        std::string name;
        name.reserve(name_len);
        for (uint8_t i = 0; i < name_len; ++i) {
            std::vector<uint8_t> encoded_char(2);
            archive.read((char*)encoded_char.data(), 2);
            if (archive.gcount() != 2) {
                std::cerr << "cannot read encoded size\n";
                return false;
            }
            uint8_t decoded_char = 0;
            if (!codec.DecodeByte(encoded_char, decoded_char)) {
                std::cerr << "error in decoding file name\n";
                return false;
            }
            name.push_back((char)decoded_char);
        }
        meta.name = name;
        std::vector<uint8_t> encoded_size(16);
        archive.read((char*)encoded_size.data(), 16);
        if (archive.gcount() != 16) {
            std::cerr << "cannot read encoded size\n";
            return false;
        }
        uint64_t decoded_size = 0;
        if (!codec.DecodeUint64(encoded_size, decoded_size)) {
            std::cerr << "error in decoding size\n";
            return false;
        }
        meta.size = decoded_size;
        out = meta;
        return true;
    }
};
