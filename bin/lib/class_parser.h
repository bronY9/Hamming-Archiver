#include <iostream>
#include <cstring>
#include <cctype>
#include <cstdlib>

class Argument{
public:
    const char* short_name = nullptr;
    const char* long_name = nullptr;

    char** unnamed_values = nullptr;

    bool* flag = nullptr;
    int* hamming_size = nullptr;
    char* name = nullptr;

    int size = 0;
    int count = 0;

    Argument(const char* _short_name, const char* _long_name, bool *_flag):
        short_name(_short_name),
        long_name(_long_name),
        flag(_flag)
    {};
    ~Argument(){
        for (int i = 0; i < count; i++) {
            delete[] unnamed_values[i];
        }
        delete[] unnamed_values;
    }
    Argument(const Argument& other) {
        short_name = other.short_name;
        long_name = other.long_name;
        flag = other.flag;
        size = other.size;
        count = other.count;
        name = other.name;
        hamming_size = other.hamming_size;

        unnamed_values = (size > 0) ? new char*[size] : nullptr;
        for (int i = 0; i < count; i++) {
            if (!other.unnamed_values[i]) {
                unnamed_values[i] = nullptr;
            } else {
                const char* s = (const char*)other.unnamed_values[i];
                int n = (int)strlen(s);
                char* copy = new char[n + 1];
                strncpy(copy, s, n + 1);
                unnamed_values[i] = copy;
            }
        }
        for (int i = count; i < size; i++) unnamed_values[i] = nullptr;
    }

    Argument& operator=(const Argument& other) {
        if (this == &other) return *this;

        for (int i = 0; i < count; i++) {
            delete[] (char*)unnamed_values[i];
        }

        delete[] unnamed_values;

        short_name = other.short_name;
        long_name = other.long_name;
        flag = other.flag;
        size = other.size;
        count = other.count;
        name = other.name;
        hamming_size = other.hamming_size;

        unnamed_values = (size > 0) ? new char*[size] : nullptr;
        for (int i = 0; i < count; i++) {
            if (!other.unnamed_values[i]) {
                unnamed_values[i] = nullptr;
            }
            else {
                const char* s = (const char*)other.unnamed_values[i];
                int n = (int)strlen(s);
                char* copy = new char[n + 1];
                strncpy(copy, s, n + 1);
                unnamed_values[i] = copy;
            }
        }
        for (int i = count; i < size; i++) unnamed_values[i] = nullptr;

        return *this;
    }


    void Update() {
        if (size != count) {
            return;
        }
        size = size > 0 ? size * 2 : 1;
        char** new_unnamed_values = new char*[size];
        for (int i = 0; i < count; i++) {
            new_unnamed_values[i] = unnamed_values[i];
        }
        for (int i = count; i < size; i++) {
            new_unnamed_values[i] = nullptr;
        }
        delete[] unnamed_values;
        unnamed_values = new_unnamed_values;
    }
};

class Parser {
public:
    int size = 0;
    int count = 0;
    Argument** Arguments = nullptr;

    Parser(const char* _name):
         name_(_name)
    {};

    ~Parser() {
        for (int i = 0; i < count; i++) {
            delete Arguments[i];
        }
        delete[] Arguments;
    }
    Parser(const Parser &other) {
        name_ = other.name_;
        size = other.size;
        count = other.count;

        Arguments = (size > 0) ? new Argument*[size] : nullptr;
        for (int i = 0; i < count; i++) {
            Arguments[i] = new Argument(*other.Arguments[i]);
        }
    }

    Parser& operator=(const Parser &other) {
        if (this == &other) {
            return *this;
        }
        for (int i = 0; i < count; i++) {
            delete Arguments[i];
        }
        delete[] Arguments;

        name_ = other.name_;
        size = other.size;
        count = other.count;

        Arguments = (size > 0) ? new Argument*[size] : nullptr;
        for (int i = 0; i < count; i++) {
            Arguments[i] = new Argument(*other.Arguments[i]);
        }
        for (int i = count; i < size; i++) {
            Arguments[i] = nullptr;
        }
        return *this;
    }

    void AddArgument(const char* short_name, const char* long_name, bool* flag) {
        Update();
        Arguments[count++] = new Argument(short_name, long_name, nullptr);
        Arguments[count - 1]->flag = flag;
    }

    void AddArgument(const char* short_name, const char* long_name, int* val) {
        Update();
        Arguments[count++] = new Argument(short_name, long_name, nullptr);
        Arguments[count - 1]->hamming_size = val;
    }

    void AddArgument(const char* short_name, const char* long_name, char* val) {
        Update();
        Arguments[count++] = new Argument(short_name, long_name, nullptr);
        Arguments[count - 1]->name = val;
    }

    void Parse(int argc, const char** argv) {
        for (int i = 1; i < argc; i++) {
            const char* cur = argv[i];
            const char* eq = strchr(cur, '=');
            if (eq) {
                Signed(cur, eq);
            } else {
                if (CheckFlag(argv[i])) {
                    continue;
                }
                if (i < argc - 1) {
                    const char* name = argv[i];
                    const char* value = argv[i + 1];
                    if (MatchValue(name, value)) {
                        i++;
                        continue;
                    }
                }
                
                Argument& ar = FindUnnamed();
                AddValue(ar, argv[i]);
            }
        }
    }

    Argument& FindUnnamed() {
        for (int i = 0; i < count; i++) {
            Argument& ar = *Arguments[i];
            if (!ar.long_name && !ar.short_name) {
                return ar;
            }
        }
        Update();
        Arguments[count] = new Argument(nullptr, nullptr, nullptr);
        return *Arguments[count++];
    }

private:
    const char* name_ = nullptr;

    void Update() {
        if (size != count) {
            return;
        }
        size = (size > 0) ? size * 2 : 1;
        Argument** new_args = new Argument*[size];
        for (int i = 0; i < count; i++) {
            new_args[i] = Arguments[i];
        }
        for (int i = count; i < size; i++) {
            new_args[i] = nullptr;
        }
        delete[] Arguments;
        Arguments = new_args;
    }

    void Signed(const char* str, const char* eq) {
        int pos = eq - str;
        char* name = new char[pos + 1];
        strncpy(name, str, pos);
        name[pos] = '\0';
        MatchValue(name, eq + 1);
        delete[] name;
    }

    bool AddValue(Argument &arg, const char* value) {
        if (arg.hamming_size) {
            *arg.hamming_size = atoi(value);
            return true;
        }
        if (arg.name) {
            std::strncpy((char*)arg.name, value, 127);
            ((char*)arg.name)[127] = '\0';
            return true;
        }
        arg.Update();
        int n = (int)strlen(value);
        char* copy = new char[n + 1];
        memcpy(copy, value, n + 1);
        arg.unnamed_values[arg.count++] = copy;
        return true;
    }

    bool MatchValue(const char* name, const char* value) {
        for (int i = 0; i < count; i++) {
            Argument& ar = *this->Arguments[i];
            if (ar.long_name && strcmp(ar.long_name, name) == 0 || 
                ar.short_name && strcmp(ar.short_name, name) == 0) {
                return AddValue(ar, value);
            }
        }
        return false;
    }

    bool CheckFlag(const char* name) {
        for (int i = 0; i < count; i++) {
            Argument& ar = *this->Arguments[i];
            if ((ar.long_name && strcmp(ar.long_name, name) == 0 ||
                ar.short_name && strcmp(ar.short_name, name) == 0) && ar.flag) {
                *ar.flag = true;
                return true;
            }
        }
        return false;
    }

};