#pragma once
#include "file_metadata.h"
#include "hamming.h"
#include "archive.h"
#include "metadata.h"

#include <vector>
#include <cstdint>
#include <fstream>
#include <string>
#include <iostream>
#include <algorithm>

class ArchiveWriter {
private:
    uint8_t hamming_m_;
    Hamming data_codec_;
    MetadataCodec metadata_codec_;

    const uint64_t kBufferSize = 128 * 1024;

    uint64_t GetSize(const std::string& name) {
        std::ifstream file(name, std::ios::binary);
        if (!file) {
            return 0;
        }
        file.seekg(0, std::ios::end);
        uint64_t size = (uint64_t)file.tellg();
        return size;
    }

    std::string MakeHaf(const std::string& archive_path) {
        size_t len = archive_path.length();
        if (len < 4 || archive_path.substr(len - 4) != ".haf") {
            return archive_path + ".haf";
        }
        return archive_path;
    }

    uint64_t CalculateEncodedSize(uint64_t size) {
        uint32_t data_bits = data_codec_.Config().DataBits();
        uint32_t total_bits = data_codec_.Config().TotalBits();
        uint64_t total_bits_needed = size * 8;
        uint64_t blocks = (total_bits_needed + data_bits - 1) / data_bits;
        uint64_t encoded_bits = blocks * total_bits;
        return (encoded_bits + 7) / 8;
    }

    std::string GetName(const std::string& path) {        
        size_t last_slash = path.find_last_of("/\\");
        if (last_slash != std::string::npos) {
            return path.substr(last_slash + 1);
        }
        return path;
    }

    void BitsToBytes(const std::vector<uint8_t>& bits, std::vector<uint8_t>& out) {
        std::fill(out.begin(), out.end(), 0);
        const uint64_t n = (uint64_t)bits.size();
        for (uint64_t i = 0; i < n; ++i) {
            if (bits[i]) {
                out[i / 8] |= (uint8_t)(1 << (i % 8));
            }
        }
    }

    bool EncodeFileData(const std::string& filename, std::ostream& archive, uint64_t size) {
        std::ifstream file(filename, std::ios::binary);
        if (!file) {
            std::cerr << "cannot open file " << filename << "\n";
            return false;
        }
        uint32_t data_bits = data_codec_.Config().DataBits();
        uint32_t total_bits = data_codec_.Config().TotalBits();
        uint32_t total_bytes = (total_bits + 7) / 8;

        std::vector<uint8_t> buffer(kBufferSize);
        std::vector<uint8_t> block(data_bits);
        uint32_t bit_index = 0;
        std::vector<uint8_t> encoded_bits;
        encoded_bits.reserve(total_bits);
        std::vector<uint8_t> encoded_bytes(total_bytes);
        uint64_t total_encoded_bytes = 0;
        while (true) {
            file.read((char*)buffer.data(), kBufferSize);
            uint64_t bytes_read = file.gcount();
            if (bytes_read == 0) {
                break;
            }
            for (uint64_t i = 0; i < bytes_read; ++i) {
                uint8_t byte = buffer[(size_t)i];
                for (int bit = 0; bit < 8; ++bit) {
                    bool bit_value = (byte >> bit) & 1;
                    block[bit_index++] = bit_value;

                    if (bit_index == data_bits) {
                        encoded_bits = data_codec_.Encode(block);
                        BitsToBytes(encoded_bits, encoded_bytes);
                        archive.write((char*)encoded_bytes.data(), (uint64_t)encoded_bytes.size());
                        total_encoded_bytes += (uint64_t)encoded_bytes.size();
                        bit_index = 0;
                    }
                }
            }
        }
        if (bit_index > 0) {
            for (uint32_t i = bit_index; i < data_bits; ++i) {
                block[i] = false;
            }
            encoded_bits = data_codec_.Encode(block);
            BitsToBytes(encoded_bits, encoded_bytes);
            archive.write((char*)encoded_bytes.data(), (uint64_t)encoded_bytes.size());
            total_encoded_bytes += (uint64_t)encoded_bytes.size();
        }

        uint64_t expected_size = CalculateEncodedSize(size);
        if (total_encoded_bytes != expected_size) {
            std::cerr << "wrong count of bytes\n";
            return false;
        }
        return true;
    }

    bool DecodeFileData(std::istream& archive, uint64_t encoded_size, std::ostream& output,
             uint64_t size) {
        uint32_t total_bits = data_codec_.Config().TotalBits();
        uint32_t total_bytes = (uint32_t)((total_bits + 7) / 8);
        uint32_t data_bits = data_codec_.Config().DataBits();
        if (total_bytes == 0) {
            std::cerr << "wrong count of bytes\n";
            return false;
        }
        uint64_t blocks = encoded_size / total_bytes;
        std::vector<uint8_t> block_bytes(total_bytes);
        std::vector<uint8_t> encoded_bits(total_bits);
        std::vector<uint8_t> decoded_bits;
        decoded_bits.reserve(data_bits);
        std::vector<uint8_t> out_buf(kBufferSize);
        uint64_t bytes_written = 0;
        uint64_t out_pos = 0;
        uint8_t current_byte = 0;
        uint8_t bit_pos = 0;

        for (uint64_t b = 0; b < blocks; ++b) {
            archive.read((char*)block_bytes.data(), total_bytes);
            for (uint32_t bit = 0; bit < total_bits; ++bit) {
                encoded_bits[bit] = (block_bytes[bit / 8] >> (bit % 8)) & 1;
            }
            bool correctable = true;
            decoded_bits = data_codec_.Decode(encoded_bits, correctable);
            if (!correctable) {
                std::cerr << "error in data block\n";
                return false;
            }
            for (uint32_t i = 0; i < decoded_bits.size() && bytes_written < size; ++i) {
                if (decoded_bits[i]) {
                    current_byte |= 1 << bit_pos;
                }
                bit_pos++;
                if (bit_pos == 8) {
                    out_buf[out_pos++] = current_byte;
                    bytes_written++;
                    current_byte = 0;
                    bit_pos = 0;
                    if (out_pos == out_buf.size() || bytes_written == size) {
                        output.write((char*)out_buf.data(), out_pos);
                        out_pos = 0;
                    }
                }
            }
        }
        return bytes_written == size;
    }


    void WriteArchiveHeader(std::ostream& archive, uint8_t file_count) {
        ArchiveHeader header;
        header.hamming_m  = hamming_m_;
        header.file_count = file_count;
        std::vector<uint8_t> orig = header.Serialize();
        std::vector<uint8_t> enc_m  = metadata_codec_.EncodeByte(orig[0]);
        std::vector<uint8_t> enc_fc = metadata_codec_.EncodeByte(orig[1]);
        archive.write((const char*)enc_m.data(),  enc_m.size());
        archive.write((const char*)enc_fc.data(), enc_fc.size());
    }

    bool ReadArchiveHeader(std::istream& archive, uint8_t& m, uint8_t& file_count) {
        m = 0;
        file_count = 0;
        uint8_t buffer[4];
        archive.read((char*)buffer, 4);
        std::vector<uint8_t> enc_m  = {buffer[0], buffer[1]};
        std::vector<uint8_t> enc_fc = {buffer[2], buffer[3]};
        uint8_t decoded_m  = 0;
        uint8_t decoded_fc = 0;
        if (!metadata_codec_.DecodeByte(enc_m, decoded_m)) {
            std::cerr << "error decoding m\n";
            return false;
        }
        if (!metadata_codec_.DecodeByte(enc_fc, decoded_fc)) {
            std::cerr << "error decoding file_count\n";
            return false;
        }
        m = decoded_m;
        file_count = decoded_fc;
        return true;
    }

    void CopyFileData(std::istream& source, std::ostream& dest, uint64_t size) {
        std::vector<uint8_t> buffer(kBufferSize);
        uint64_t remaining = size;
        while (remaining > 0) {
            uint64_t to_read = std::min(kBufferSize, remaining);
            source.read((char*)buffer.data(), to_read);
            std::streamsize bytes_read = source.gcount();
            if (bytes_read == 0) {
                break;
            }
            dest.write((const char*)buffer.data(), bytes_read);
            remaining -= (uint64_t)bytes_read;
        }
    }

public:
    ArchiveWriter(uint8_t hamming_m = 3)
        : hamming_m_(hamming_m),
          data_codec_(hamming_m_) {
        if (hamming_m_ < 3 || hamming_m_ > 16) {
            std::cerr << "incorrect hamming format\n";
            hamming_m_ = 3;
            data_codec_ = Hamming(hamming_m_);
        }
    }

    bool CreateArchive(const std::string& archive_path, const std::vector<std::string>& files) {
        if (files.empty()) {
            std::cerr << "zero files\n";
            return false;
        }
        struct Entry {
            std::string path;
            FileMetadata meta;
        };
        std::vector<Entry> entries;
        for (size_t i = 0; i < files.size(); ++i) {
            const std::string& filename = files[i];
            FileMetadata meta;
            meta.name = GetName(filename);
            meta.size = GetSize(filename);
            entries.push_back(Entry{filename, meta});
        }
        if (entries.empty()) {
            std::cerr << "no files in archive\n";
            return false;
        }
        if (entries.size() > 255) {
            std::cerr << "too many files\n";
            return false;
        }
        std::string full_archive_path = MakeHaf(archive_path);
        std::ofstream archive(full_archive_path, std::ios::binary);
        if (!archive) {
            std::cerr << "cannot create archive " << full_archive_path << "\n";
            return false;
        }
        uint8_t file_count = (uint8_t)entries.size();
        WriteArchiveHeader(archive, file_count);
        for (uint8_t i = 0; i < file_count; ++i) {
            const Entry& entry = entries[i];
            const std::string& filename = entry.path;
            const FileMetadata& meta = entry.meta;
            std::vector<uint8_t> encoded_metadata;
            if (!meta.Serialize(metadata_codec_, encoded_metadata)) {
                std::cerr << "problems with metadata\n";
                return false;
            }
            archive.write((const char*)encoded_metadata.data(), encoded_metadata.size());
            if (!EncodeFileData(filename, archive, meta.size)) {
                std::cerr << "cannot encode " << filename << "\n";
                return false;
            }
        }
        return true;
    }

    bool ListFiles(const std::string& archive_path) {
        std::string full_archive_path = MakeHaf(archive_path);
        std::ifstream archive(full_archive_path, std::ios::binary);
        if (!archive) {
            std::cerr << "cannot open archive " << full_archive_path << "\n";
            return false;
        }
        uint8_t m = 0;
        uint8_t file_count = 0;
        if (!ReadArchiveHeader(archive, m, file_count)) {
            std::cerr << "cannot read archive header\n";
            return false;
        }
        hamming_m_ = m;
        data_codec_ = Hamming(hamming_m_);
        std::cout << full_archive_path << "\n";
        std::cout << "Hamming m: " << m << "\n";
        std::cout << "Files: " << file_count << "\n";
        for (uint8_t i = 0; i < file_count; ++i) {
            FileMetadata meta;
            if (!FileMetadata::Deserialize(archive, metadata_codec_, meta)) {
                std::cerr << "error in reading file " << i << "\n";
                return false;
            }
            uint64_t encoded_size = CalculateEncodedSize(meta.size);
            std::cout << meta.name << "\n";
            archive.seekg(encoded_size, std::ios::cur);
        }
        return true;
    }

    bool ExtractArchive(const std::string& archive_path, const std::vector<std::string>& files_to_extract = {}) {
        std::string full_archive_path = MakeHaf(archive_path);
        std::ifstream archive(full_archive_path, std::ios::binary);
        if (!archive) {
            std::cerr << "cannot open archive " << full_archive_path << "\n";
            return false;
        }
        uint8_t m = 0;
        uint8_t file_count = 0;
        if (!ReadArchiveHeader(archive, m, file_count)) {
            std::cerr << "extract_archive: cannot read header\n";
            return false;
        }
        hamming_m_ = m;
        data_codec_ = Hamming(hamming_m_);

        bool extract_all = files_to_extract.empty();
        int  extracted_cnt = 0;

        for (uint8_t i = 0; i < file_count; ++i) {
            FileMetadata meta;
            if (!FileMetadata::Deserialize(archive, metadata_codec_, meta)) {
                std::cerr << "error in reading file " << (int)i << "\n";
                return false;
            }
            uint64_t encoded_size = CalculateEncodedSize(meta.size);
            bool should_extract = extract_all;
            if (!extract_all) {
                should_extract = (std::find(files_to_extract.begin(), files_to_extract.end(),meta.name) != files_to_extract.end());
            }
            if (!should_extract) {
                archive.seekg(encoded_size, std::ios::cur);
                continue;
            }
            std::ofstream output_file(meta.name, std::ios::binary);
            if (!output_file) {
                std::cerr << "cannot create output file " << meta.name << "\n";
                return false;
            }
            uint64_t data_start_pos = archive.tellg();
            bool success = DecodeFileData(archive, encoded_size, output_file, meta.size);

            if (!success) {
                std::cerr << "errors decoding " << meta.name << "\n";
            } else {
                extracted_cnt++;
            }
            archive.seekg(data_start_pos + encoded_size);
        }
        if (extracted_cnt == 0) {
            std::cout << "no files extracted\n";
        }

        return extracted_cnt > 0;
    }

    bool ConcatenateArchives(const std::string& archive1_path, const std::string& archive2_path, const std::string& output_path) {
        std::string full_output_path = MakeHaf(output_path);
        std::ifstream archive1(MakeHaf(archive1_path), std::ios::binary);
        if (!archive1) {
            std::cerr << "cannot open first archive " << archive1_path << "\n";
            return false;
        }
        uint8_t m1 = 0, count1 = 0;
        if (!ReadArchiveHeader(archive1, m1, count1)) {
            std::cerr << "cannot read header of first archive\n";
            return false;
        }
        std::ifstream archive2(MakeHaf(archive2_path), std::ios::binary);
        if (!archive2) {
            std::cerr << "cannot open second archive " << archive2_path << "\n";
            return false;
        }
        uint8_t m2 = 0, count2 = 0;
        if (!ReadArchiveHeader(archive2, m2, count2)) {
            std::cerr << "cannot read header of second archive\n";
            return false;
        }
        if (m1 != m2) {
            std::cerr << "different Hamming values\n";
            return false;
        }
        if ((uint16_t)count1 + (uint16_t)count2 > 255) {
            std::cerr << "too many files\n";
            return false;
        }
        hamming_m_ = m1;
        data_codec_ = Hamming(hamming_m_);
        std::ofstream output_archive(full_output_path, std::ios::binary);
        if (!output_archive) {
            std::cerr << "Cannot create output archive\n";
            return false;
        }
        uint8_t total_count = count1 + count2;
        WriteArchiveHeader(output_archive, total_count);
        for (uint8_t i = 0; i < count1; i++) {
            FileMetadata meta;
            if (!FileMetadata::Deserialize(archive1, metadata_codec_, meta)) {
                std::cerr << "error reading metadata from first archive\n";
                return false;
            }
            uint64_t encoded_size = CalculateEncodedSize(meta.size);
            std::vector<uint8_t> encoded_metadata;
            if (!meta.Serialize(metadata_codec_, encoded_metadata)) {
                std::cerr << "cannot serialize metadata of first archive\n";
                return false;
            }
            output_archive.write((const char*)encoded_metadata.data(), encoded_metadata.size());
            CopyFileData(archive1, output_archive, encoded_size);
        }
        for (uint8_t i = 0; i < count2; i++) {
            FileMetadata meta;
            if (!FileMetadata::Deserialize(archive2, metadata_codec_, meta)) {
                std::cerr << "cannot serialize metadata of second archive\n";
                return false;
            }
            uint64_t encoded_size = CalculateEncodedSize(meta.size);
            std::vector<uint8_t> encoded_metadata;
            if (!meta.Serialize(metadata_codec_, encoded_metadata)) {
                std::cerr << "cannot serialize metadata of second archive\n";
                return false;
            }
            output_archive.write((const char*)encoded_metadata.data(), encoded_metadata.size());
            CopyFileData(archive2, output_archive, encoded_size);
        }

        return true;
    }

    bool AppendFile(const std::string& archive_path, const std::string& file_to_add) {
        std::string full_archive_path = MakeHaf(archive_path);
        std::ifstream check_archive(full_archive_path, std::ios::binary);
        if (!check_archive) {
            std::cerr << "wrong archive " << full_archive_path << "\n";
            return false;
        }
        check_archive.close();
        std::fstream archive(full_archive_path, std::ios::binary | std::ios::in | std::ios::out);
        if (!archive) {
            std::cerr << "cannot open archive " << full_archive_path << "\n";
            return false;
        }

        uint8_t m = 0, current_file_count = 0;
        if (!ReadArchiveHeader(archive, m, current_file_count)) {
            std::cerr << "cannot read header\n";
            return false;
        }
        if (current_file_count == 255) {
            std::cerr << "too many files\n";
            return false;
        }
        hamming_m_ = m;
        data_codec_ = Hamming(hamming_m_);
        archive.seekp(0, std::ios::end);
        FileMetadata meta;
        meta.name = GetName(file_to_add);
        meta.size = GetSize(file_to_add);
        std::vector<uint8_t> encoded_metadata;
        if (!meta.Serialize(metadata_codec_, encoded_metadata)) {
            std::cerr << "cannot serialize metadata\n";
            return false;
        }
        archive.write((const char*)encoded_metadata.data(), encoded_metadata.size());

        if (!EncodeFileData(file_to_add, archive, meta.size)) {
            std::cerr << "problems with encoding " << file_to_add << "\n";
            return false;
        }

        uint8_t new_file_count = (uint8_t)(current_file_count + 1);
        archive.seekp(0);
        WriteArchiveHeader(archive, new_file_count);
        archive.close();

        return true;
    }

    bool DeleteFile(const std::string& archive_path, const std::string& file_to_delete) {
        if (file_to_delete.empty()) {
            std::cerr << "empty filename\n";
            return false;
        }
        std::string full_archive_path = MakeHaf(archive_path);
        std::string temp_path = full_archive_path + ".temporary";

        std::ifstream source_archive(full_archive_path, std::ios::binary);
        if (!source_archive) {
            std::cerr << "cannot open archive " << full_archive_path << "\n";
            return false;
        }

        uint8_t m = 0, file_count = 0;
        if (!ReadArchiveHeader(source_archive, m, file_count)) {
            std::cerr << "cannot read header\n";
            return false;
        }
        hamming_m_ = m;
        data_codec_ = Hamming(hamming_m_);
        std::ofstream temp_archive(temp_path, std::ios::binary);
        if (!temp_archive) {
            std::cerr << "cannot create temporary archive\n";
            return false;
        }
        WriteArchiveHeader(temp_archive, 0);
        uint8_t remaining_count = 0;
        bool file_found = false;
        for (uint8_t i = 0; i < file_count; ++i) {
            FileMetadata meta;
            if (!FileMetadata::Deserialize(source_archive, metadata_codec_, meta)) {
                std::cerr << "error with read metadata\n";
                source_archive.close();
                temp_archive.close();
                std::remove(temp_path.c_str());
                return false;
            }
            uint64_t encoded_size = CalculateEncodedSize(meta.size);
            if (meta.name == file_to_delete) {
                file_found = true;
                source_archive.seekg(encoded_size, std::ios::cur);
                continue;
            }
            remaining_count++;
            std::vector<uint8_t> encoded_metadata;
            if (!meta.Serialize(metadata_codec_, encoded_metadata)) {
                std::cerr << "cannot serialize metadata\n";
                source_archive.close();
                temp_archive.close();
                std::remove(temp_path.c_str());
                return false;
            }
            temp_archive.write((const char*)encoded_metadata.data(), encoded_metadata.size());
            CopyFileData(source_archive, temp_archive, encoded_size);
        }
        source_archive.close();
        if (!file_found) {
            std::cerr << file_to_delete << " not in archive\n";
            temp_archive.close();
            std::remove(temp_path.c_str());
            return false;
        }
        temp_archive.seekp(0);
        WriteArchiveHeader(temp_archive, remaining_count);
        temp_archive.close();
        if (std::remove(full_archive_path.c_str()) != 0) {
            std::cerr << "cannot remove original archive\n";
            std::remove(temp_path.c_str());
            return false;
        }
        if (std::rename(temp_path.c_str(), full_archive_path.c_str()) != 0) {
            std::cerr << "cannot rename temporary archive\n";
            return false;
        }
        return true;
    }
};
