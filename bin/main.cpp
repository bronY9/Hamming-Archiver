#include <iostream>
#include <vector>
#include <string>
#include <cstring>

#include "lib/archieve_writer.h"
#include "lib/class_parser.h"

int main(int argc, const char** argv) {
    const int kMaxArgLen = 128;

    Parser p("hamarc");

    bool create_flag = false;
    bool append_flag = false;
    bool extract_flag = false;
    bool list_flag = false;
    bool delete_flag = false;
    bool concatenate_flag = false;

    char archive_file[kMaxArgLen] = {0};
    int m_value = 3;

    p.AddArgument("-c", "--create", &create_flag);
    p.AddArgument("-a", "--append", &append_flag);
    p.AddArgument("-x", "--extract", &extract_flag);
    p.AddArgument("-l", "--list", &list_flag);
    p.AddArgument("-d", "--delete", &delete_flag);
    p.AddArgument("-A", "--concatenate", &concatenate_flag);

    p.AddArgument(nullptr, "--m", &m_value);
    p.AddArgument("-f", "--file", archive_file);

    p.Parse(argc, argv);

    int operation_count =
        (int)create_flag + (int)append_flag + (int)extract_flag +
        (int)list_flag + (int)delete_flag + (int)concatenate_flag;

    if (operation_count == 0) {
        std::cerr << "error no operations";
        return 1;
    }
    if (operation_count > 1) {
        std::cerr << "error too much operations\n";
        return 1;
    }

    std::vector<std::string> files;
    Argument& pos = p.FindUnnamed();
    for (int i = 0; i < pos.count; ++i) {
        const char* filename = (const char*)pos.unnamed_values[i];
        if (filename && filename[0] != '\0') {
            files.emplace_back(filename);
        }
    }

    if (m_value < 3 || m_value > 16) {
        std::cerr << "paramentr should be between 3 and 16";
        return 1;
    }

    ArchiveWriter writer(m_value);
    bool success = false;

    if (create_flag) {
        if (archive_file[0] == '\0') {
            std::cerr << "name of archieve is neccesary\n";
            return 1;
        }
        if (files.empty()) {
            std::cerr << "files are neccesary\n";
            return 1;
        }
        success = writer.CreateArchive(archive_file, files);
    }
    else if (list_flag) {
        if (archive_file[0] == '\0') {
            std::cerr << "name of archieve is neccesary\n";
            return 1;
        }
        success = writer.ListFiles(archive_file);
    }
    else if (extract_flag) {
        if (archive_file[0] == '\0') {
            std::cerr << "name of archieve is neccesary\n";
            return 1;
        }
        success = writer.ExtractArchive(archive_file, files);
    }
    else if (append_flag) {
        if (archive_file[0] == '\0') {
            std::cerr << "name of archieve is neccesary\n";
            return 1;
        }
        if (files.size() != 1) {
            std::cerr << "file should be one\n";
            return 1;
        }
        success = writer.AppendFile(archive_file, files[0]);
    }
    else if (delete_flag) {
        if (archive_file[0] == '\0') {
            std::cerr << "name of archieve is neccesary\n";
            return 1;
        }
        if (files.size() != 1) {
            std::cerr << "file must be single\n";
            return 1;
        }
        success = writer.DeleteFile(archive_file, files[0]);
    }
    else if (concatenate_flag) {
        if (files.size() != 2) {
            std::cerr << "archieves should be two\n";
            return 1;
        }
        if (archive_file[0] == '\0') {
            std::cerr << "output archieve name is neccesary\n";
            return 1;
        }
        success = writer.ConcatenateArchives(files[0], files[1], archive_file);
    }

    if (!success) {
        std::cerr << "some errors\n";
        return 1;
    }

    return 0;
}
