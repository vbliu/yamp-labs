// this *must* always be at least three
#define V_STATES_MAX 8   // 1 << 8

struct v_states {
    uint8_t data[1 << (V_STATES_MAX - 3)] = {0};

    void check_input(size_t idx) {
        if (idx >= (1 << V_STATES_MAX)) {
            puts("ERROR: not enough space for all states to fit, please increase V_STATES_MAX");
            exit(1);
        }
    }

    void toggle_on(size_t idx) {
        check_input(idx);
        data[idx / 8] |= (1 << (idx % 8));
    }
    void toggle_off(size_t idx) {
        check_input(idx);
        data[idx / 8] &= ~(1 << (idx % 8));
    }
    void toggle(size_t idx) {
        check_input(idx);
        data[idx / 8] ^= (1 << (idx % 8));
    }

    bool is_on(size_t idx) {
        check_input(idx);
        return (data[idx / 8] & (1 << (idx % 8))) != 0;
    }

    bool is_empty() {
        for (size_t i = 0; i < sizeof(data); ++i)
            if (data[i] != 0) return false;
        return true;
    }

    void or_eqs(const v_states& other) {
        for (size_t i = 0; i < sizeof(data); ++i)
            data[i] |= other.data[i];
    }

    v_states intersection(const v_states& other) {
        v_states res;
        for (size_t i = 0; i < sizeof(data); ++i)
            res.data[i] = data[i] & other.data[i];
        return res;
    }

    void print() {
        printf("{");
        for (size_t i = 0; i < (1 << V_STATES_MAX); ++i) {
            if (is_on(i)) printf(" %zu", i);
        }
        printf(" }");
    }

    void println() {
        print();
        puts("");
    }

    bool operator==(const v_states& other) const {
        for (size_t i = 0; i < sizeof(data); ++i)
            if (data[i] != other.data[i]) return false;
        return true;
    }

};
