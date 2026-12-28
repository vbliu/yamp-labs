struct StringV {
    const char*  string;
    size_t       length;

    char operator[](size_t idx) const {
        if (idx >= length) return '\0';
        else               return string[idx];
    }

    bool operator==(const StringV& other) const {
        if (length != other.length) return false;
        for (int i = 0; i < length; ++i)
            if (string[i] != other.string[i]) return false;
        return true;
    }
};

StringV read_file(const char* filename) {
    FILE* f = fopen(filename, "r");
    fseek(f, 0, SEEK_END);
    size_t len = ftell(f);
    rewind(f);
    char* buf = (char*) malloc(len + 1);
    fread(buf, 1, len, f);
    buf[len] = 0;
    return (StringV) { buf, len };
}
