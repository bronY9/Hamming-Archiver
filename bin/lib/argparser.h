#pragma once
#include <cstring>

namespace nargparse {

    static const size_t kMaxArgLen = 128;

    enum Nargs {
        kNargsOptional,
        kNargsRequired,
        kNargsZeroOrMore,
        kNargsOneOrMore
    };

    enum Type {
        kIntType,
        kFloatType,
        kCharType
    };

    struct Argument {
        const char* short_name;
        const char* long_name;
        const char* name;
        const char* comment;

        bool is_flag;
        void* value;
        int index;

        Nargs nargs;
        Type type;
        size_t max_len;

        union {
            bool (*int_condition)(const int&);
            bool (*float_condition)(const float&);
            bool (*string_condition)(const char* const&);
        } condition;

        void** repeated;
        int repeated_count;
        int repeated_size;

        const char* help = nullptr;
    };

    struct ArgumentParser {
        const char* name;
        Argument *arr;
        int count;
        int size_arr;

        size_t max_len;
    };

    ArgumentParser CreateParser(const char *name, size_t max_len = 128);

    void AddFlag(ArgumentParser &parser,
                 const char* short_name,
                 const char* long_name,
                 bool* value,
                 const char* comment,
                 bool default_value = false);

    void FreeParser(ArgumentParser &parser);

    void PrintHelp(ArgumentParser &parser);
    void AddHelp(ArgumentParser &parser);

    bool AddRepeatedValue(Argument &arg, const char* value);
    int GetRepeatedCount(ArgumentParser &parser, const char* name);

    bool MatchValue(ArgumentParser &parser, const char* cur, const char* value = nullptr);
    bool Parse(ArgumentParser &parser, int argc, const char** argv);
    bool GetRepeated(ArgumentParser &parser, const char* name, int index, void *value);

    void AddArgument(ArgumentParser &parser, int* value, const char* name,
                     Nargs nargs = kNargsRequired,
                     bool (*condition)(const int&) = nullptr,
                     const char* comment = nullptr);

    void AddArgument(ArgumentParser &parser, float* value, const char* name,
                     Nargs nargs = kNargsRequired,
                     bool (*condition)(const float&) = nullptr,
                     const char* comment = nullptr);

    void AddArgument(ArgumentParser &parser, char (*value)[kMaxArgLen], const char* name,
                     Nargs nargs = kNargsRequired,
                     bool (*condition)(const char* const&) = nullptr,
                     const char* comment = nullptr);

    void AddArgument(ArgumentParser &parser, const char* short_name, const char* long_name,
                     int* value, const char* name,
                     Nargs nargs = kNargsRequired,
                     bool (*condition)(const int&) = nullptr,
                     const char* comment = nullptr);

    void AddArgument(ArgumentParser &parser, const char* short_name, const char* long_name,
                     float* value, const char* name,
                     Nargs nargs = kNargsRequired,
                     bool (*condition)(const float&) = nullptr,
                     const char* comment = nullptr);

    void AddArgument(ArgumentParser &parser, const char* short_name, const char* long_name,
                     char (*value)[kMaxArgLen], const char* name,
                     Nargs nargs = kNargsRequired,
                     bool (*condition)(const char* const&) = nullptr,
                     const char* comment = nullptr);
} // namespace nargparse