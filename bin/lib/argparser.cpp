#include "argparser.h"
#include <cstring>
#include <iostream>

namespace nargparse {

    void UpdateSize(ArgumentParser &parser) {
        if (parser.arr == nullptr) {
            parser.size_arr = 1;
            parser.arr = new Argument[parser.size_arr];
            parser.arr[0].repeated = nullptr;
            parser.arr[0].repeated_size = 0;
            parser.arr[0].repeated_count = 0;
            parser.count = 0;
        }
        if (parser.count >= parser.size_arr) {
            int new_size = parser.size_arr * 2;
            Argument* new_arr = new Argument[new_size];
            for (int i = 0; i < new_size; i++) {
                new_arr[i].repeated = nullptr;
                new_arr[i].repeated_size = 0;
                new_arr[i].repeated_count = 0;
            }
            for (int i = 0; i < parser.count; i++) {
                new_arr[i] = parser.arr[i];
            }
            delete[] parser.arr;
            parser.arr = new_arr;
            parser.size_arr = new_size;
        }
    }

    ArgumentParser CreateParser(const char* name, size_t size){
        ArgumentParser parser;
        parser.name = name;
        parser.arr = nullptr;
        parser.count = 0;
        parser.size_arr = 0;
        parser.max_len = size;
        return parser;
    }

    void PrintHelp(ArgumentParser &parser) {
        std::cout << parser.name << "\n";
        for (int i = 0; i < parser.count; ++i) {
            Argument &arg = parser.arr[i];
            if (arg.short_name) {
                std::cout << "Short name: " << arg.short_name << std::endl;
            }
            if (arg.long_name) {
                std::cout << "Long name: " << arg.long_name << std::endl;
            }
            if (arg.name) {
                std::cout << "Name: " << arg.name << std::endl;
            }
            if (arg.comment) {
                std::cout << "Comment: " << arg.comment << std::endl;
            }
            if (arg.is_flag) {
                std::cout << "Flag: " << *(bool *)arg.value << std::endl;
            }
            if (arg.repeated_count) {
                std::cout << "Count of values: " << arg.repeated_count << std::endl;
                std::cout << "Values: " << std::endl;
                for (int j = 0; j < arg.repeated_count; j++) {
                    if (arg.type == kIntType){
                        std::cout << *(int *)arg.repeated[j] << " ";
                    }
                    else if (arg.type == kFloatType) {
                        std::cout << *(float *)arg.repeated[j] << " ";
                    }
                    else {
                        const char* str = (const char*)arg.repeated[j];
                        std::cout << str << " ";
                    }
                }
            }
            std::cout << std::endl << std::endl;
        }
    }

    void AddHelp(ArgumentParser &parser) {
        static bool help_flag = false;
        AddFlag(parser, "-h", "--help", &help_flag, "Help");
    }

    void FreeParser(ArgumentParser &parser) {
        if (parser.arr){
            for (int i = 0; i < parser.count; i++) {
                Argument& arg = parser.arr[i];
                if (arg.repeated) {
                    for (int j = 0; j < arg.repeated_count; j++) {
                        if (arg.type == kIntType) {
                            delete (int*)arg.repeated[j];
                        }
                        else if (arg.type == kFloatType) {
                            delete (float*)arg.repeated[j];
                        }
                        else {
                            delete[] (char*)arg.repeated[j];
                        }
                    }
                }
                delete[] arg.repeated;
                arg.repeated = nullptr;
            }
        }
        delete[] parser.arr;
        parser.arr = nullptr;
        parser.count = 0;
        parser.size_arr = 0;
        parser.name = nullptr;
    }

    Argument *FindArg(ArgumentParser &parser, const char* name) {
        for (int i = 0; i < parser.count; i++) {
            Argument& arg = parser.arr[i];
            if (arg.long_name && strcmp(arg.long_name, name) == 0 ||
                arg.short_name && strcmp(arg.short_name, name) == 0 ||
                arg.name && strcmp(arg.name, name) == 0) {
                return &arg;
            }
        }
        return nullptr;
    }

    bool CharToInt(const char* str, int* out) {
        if (!str || !*str) {
            return false;
        }
        const char* p = str;
        int sign = 1;
        int result = 0;
        if (*p == '-') {
            sign = -1;
            ++p;
        }
        else if (*p == '+') {
            ++p;
        }
        if (!*p){
            return false;
        }
        while (*p) {
            if (*p < '0' || *p > '9'){
                return false;
            }
            result = result * 10 + (*p - '0');
            ++p;
        }
        *out = result * sign;
        return true;
    }

    bool CharToFloat(const char* str, float* out) {
        if (!str || !*str) {
            return false;
        }
        float result = 0.0f;
        int sign = 1;
        const char* p = str;
        if (*p == '-') {
            sign = -1;
            ++p;
        }
        else if (*p == '+') {
            ++p;
        }
        while (*p >= '0' && *p <= '9') {
            result = result * 10.0f + (*p - '0');
            ++p;
        }
        if (*p == '.') {
            ++p;
            float frac = 0.0f;
            float divider = 10.0f;
            while (*p >= '0' && *p <= '9') {
                frac += (*p - '0') / divider;
                divider *= 10.0f;
                ++p;
            }
            result += frac;
        }
        if (*p != '\0'){
            return false;
        }
        *out = result * sign;
        return true;
    }

    bool AddRepeatedValue(Argument &arg, const char* value) {
        int arr_len = arg.repeated_size;
        int arr_count = arg.repeated_count;
        if (arr_len <= arr_count) {
            arr_len *= 2;
            if (arr_len == 0) {
                arr_len = 1;
            }
            void** arr_new = new void*[arr_len];
            for (int i = 0; i < arr_count; i++) {
                arr_new[i] = arg.repeated[i];
            }
            for (int i = arg.repeated_count; i < arr_len; i++) {
                arr_new[i] = nullptr;
            }
            delete[] arg.repeated;
            arg.repeated = arr_new;
            arg.repeated_size = arr_len;
        }
        if (arg.type == kIntType) {
            if (!arg.repeated[arr_count]) {
                arg.repeated[arr_count] = new int;
            }
            int *copy = (int*)arg.repeated[arr_count];
            if (!CharToInt(value, copy)) {
                delete (int*)arg.repeated[arr_count];
                arg.repeated[arr_count] = nullptr;
                return false;
            }
            if (arg.condition.int_condition && !arg.condition.int_condition(*copy)) {
                delete (int*)arg.repeated[arr_count];
                arg.repeated[arr_count] = nullptr;
                return false;
            }
            if (arg.repeated_count == 0) {
                *(int*)arg.value = *copy;
            }
        }
        else if (arg.type == kFloatType) {
            if (!arg.repeated[arr_count]) {
                arg.repeated[arr_count] = new float;
            }
            float *copy = (float *)arg.repeated[arr_count];
            if (!CharToFloat(value, copy)) {
                delete (float*)arg.repeated[arr_count];
                arg.repeated[arr_count] = nullptr;
                return false;
            }
            if (arg.condition.float_condition && !arg.condition.float_condition(*copy)) {
                delete (float*)arg.repeated[arr_count];
                arg.repeated[arr_count] = nullptr;
                return false;
            }
            if (arg.repeated_count == 0) {
                *(float*)arg.value = *copy;
            }
        } else {
            if (arg.condition.string_condition && !arg.condition.string_condition((char*)value)) {
                return false;
            }
            if (strlen(value) >= kMaxArgLen) {
                return false;
            }
            if (!arg.repeated[arr_count]) {
                arg.repeated[arr_count] = new char[kMaxArgLen];
            }
            char *copy = (char *)arg.repeated[arr_count];
            strncpy(copy, value, kMaxArgLen);
            if (arg.repeated_count == 0) {
                strncpy((char*)arg.value, copy, kMaxArgLen);
            }
        }
        arg.repeated_count++;
        return true;
    }

    bool MatchValue(ArgumentParser& parser, const char* cur, const char* value) {
        if (cur == nullptr) {
            if (!value) {
                return false;
            }
            for (int i = 0; i < parser.count; i++) {
                if (!parser.arr[i].long_name && !parser.arr[i].short_name) {
                    if (!(parser.arr[i].nargs == kNargsRequired && parser.arr[i].repeated_count > 0)) {
                        return AddRepeatedValue(parser.arr[i], value);
                    }
                }
            }
            return false;
        }
        if (FindArg(parser, cur) == nullptr) {
            return false;
        }
        Argument &arg = *FindArg(parser, cur);
        if (arg.is_flag) {
            *(bool*)arg.value = true;
            return true;
        }
        return AddRepeatedValue(arg, value);
    }

    bool Parse(ArgumentParser& parser, int argc, const char** argv) {
        for (int i = 1; i < argc; ++i) {
            const char* current = argv[i];
            const char* sign = strchr(argv[i], '=');
            if (sign){
                size_t len_name = sign - current;
                char* name_to_copy = new char[len_name + 1];
                strncpy(name_to_copy, current, len_name);
                name_to_copy[len_name] = '\0';
                const char* cur = name_to_copy;
                const char* value = sign + 1;
                bool result = MatchValue(parser, cur, value);
                delete[] name_to_copy;
                if (!result) {
                    return false;
                }
            } else {
                const char *cur = current;
                Argument *arg = FindArg(parser, cur);
                if (arg != nullptr) {
                    const char *value = (arg && !arg->is_flag) ? argv[++i] : nullptr;
                    if (!MatchValue(parser, cur, value)){
                        return false;
                    }
                } else {
                    const char *value = argv[i];
                    if (!MatchValue(parser, nullptr, value)){
                        return false;
                    }
                }
            }
        }
        for (int i = 0; i < parser.count; i++) {
            Argument &arr = parser.arr[i];
            if (arr.repeated_count == 0) {
                if (arr.nargs == kNargsOneOrMore || arr.nargs == kNargsRequired) {
                    return false;
                }
            }
            if (arr.repeated_count > 1 && arr.nargs == kNargsRequired) {
                return false;
            }
        }
        return true;
    }

    int GetRepeatedCount(ArgumentParser &parser, const char *name) {
        for (int i = 0; i < parser.count; i++){
            if ((parser.arr[i]).name && strcmp((parser.arr[i]).name, name) == 0) {
                return (parser.arr[i]).repeated_count;
            }
        }
        return 0;
    }

    bool GetRepeated(ArgumentParser &parser, const char* name, int index, void *value) {
        for (int i = 0; i < parser.count; i++) {
            Argument &arg = parser.arr[i];
            if (arg.name != nullptr && strcmp(arg.name, name) == 0) {
                if (index >= arg.repeated_count  || !arg.repeated) {
                    return false;
                }
                if (arg.type == kIntType) {
                    *(int*)value = *(int*)arg.repeated[index];
                }
                else if (arg.type == kFloatType) {
                    *(float*)value = *(float*)arg.repeated[index];
                }
                else if (arg.type == kCharType) {
                    *(const char**)value = (const char*)arg.repeated[index];
                }
                return true;
            }
        }
        return false;
    }

    void AddFlag(ArgumentParser &parser, const char *short_name, const char *long_name, bool *value, const char* comment,
                 bool default_value) {
        UpdateSize(parser);
        if (value) {
            *value = default_value;
        }
        Argument& arg = parser.arr[parser.count];
        arg.name = nullptr;
        arg.short_name = short_name;
        arg.long_name = long_name;
        arg.value = value;
        arg.comment = comment;
        arg.is_flag = true;
        arg.nargs = kNargsOptional;
        arg.index = parser.count;
        arg.max_len = 0;
        parser.count++;
    }

    void AddArgument(ArgumentParser &parser, int* value, const char* name,
                     Nargs nargs,
                     bool (*condition)(const int&),
                     const char* comment) {
        UpdateSize(parser);
        Argument& arg = parser.arr[parser.count];

        arg.repeated = nullptr;
        arg.repeated_size = 0;
        arg.repeated_count = 0;

        arg.short_name = nullptr;
        arg.long_name = nullptr;
        arg.value = value;
        arg.name = name;
        arg.comment = comment;
        arg.is_flag = false;
        arg.nargs = nargs;
        arg.index = parser.count;
        arg.max_len = 0;
        arg.type = kIntType;
        arg.condition.int_condition = condition;
        parser.count++;
    }

    void AddArgument(ArgumentParser &parser, float* value, const char* name,
                     Nargs nargs,
                     bool (*condition)(const float&),
                     const char* comment) {
        UpdateSize(parser);
        Argument& arg = parser.arr[parser.count];

        arg.repeated = nullptr;
        arg.repeated_size = 0;
        arg.repeated_count = 0;

        arg.short_name = nullptr;
        arg.long_name = nullptr;
        arg.value = value;
        arg.name = name;
        arg.comment = nullptr;
        arg.is_flag = false;
        arg.nargs = nargs;
        arg.index = parser.count;
        arg.max_len = 0;
        arg.type = kFloatType;
        arg.condition.float_condition = condition;
        parser.count++;
    }

    void AddArgument(ArgumentParser &parser, char (*value)[kMaxArgLen], const char* name,
                     Nargs nargs,
                     bool (*condition)(const char* const&),
                     const char* comment) {
        UpdateSize(parser);
        Argument& arg = parser.arr[parser.count];

        arg.repeated = nullptr;
        arg.repeated_size = 0;
        arg.repeated_count = 0;

        arg.short_name = nullptr;
        arg.long_name = nullptr;
        arg.value = value;
        arg.name = name;
        arg.comment = comment;
        arg.is_flag = false;
        arg.nargs = nargs;
        arg.index = parser.count;
        arg.max_len = 0;
        arg.type = kCharType;
        arg.condition.string_condition = condition;
        parser.count++;
    }

    void AddArgument(ArgumentParser &parser, const char* short_name, const char* long_name,
                     int* value, const char* name,
                     Nargs nargs,
                     bool (*condition)(const int&),
                     const char* comment) {
        UpdateSize(parser);
        Argument& arg = parser.arr[parser.count];

        arg.repeated = nullptr;
        arg.repeated_size = 0;
        arg.repeated_count = 0;

        arg.short_name = short_name;
        arg.long_name = long_name;
        arg.value = value;
        arg.name = name;
        arg.comment = comment;
        arg.is_flag = false;
        arg.nargs = nargs;
        arg.index = parser.count;
        arg.max_len = 0;
        arg.type = kIntType;
        arg.condition.int_condition = condition;
        parser.count++;
    }

    void AddArgument(ArgumentParser &parser, const char* short_name, const char* long_name,
                     float* value, const char* name,
                     Nargs nargs,
                     bool (*condition)(const float&),
                     const char* comment) {
        UpdateSize(parser);
        Argument& arg = parser.arr[parser.count];

        arg.repeated = nullptr;
        arg.repeated_size = 0;
        arg.repeated_count = 0;

        arg.short_name = short_name;
        arg.long_name = long_name;
        arg.value = value;
        arg.name = name;
        arg.comment = nullptr;
        arg.is_flag = false;
        arg.nargs = nargs;
        arg.index = parser.count;
        arg.max_len = 0;
        arg.type = kFloatType;
        arg.condition.float_condition = condition;
        parser.count++;
    }

    void AddArgument(ArgumentParser &parser, const char* short_name, const char* long_name,
                     char (*value)[kMaxArgLen], const char* name,
                     Nargs nargs,
                     bool (*condition)(const char* const&),
                     const char* comment) {
        UpdateSize(parser);
        Argument& arg = parser.arr[parser.count];

        arg.repeated = nullptr;
        arg.repeated_size = 0;
        arg.repeated_count = 0;

        arg.short_name = short_name;
        arg.long_name = long_name;
        arg.value = value;
        arg.name = name;
        arg.comment = comment;
        arg.is_flag = false;
        arg.nargs = nargs;
        arg.index = parser.count;
        arg.max_len = 0;
        arg.type = kCharType;
        arg.condition.string_condition = condition;
        parser.count++;
    }
}  // namespace nargparse