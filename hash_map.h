#define MOD(a, b) ((((int)(a) % (int)(b)) + (int)(b)) % (int)(b))

template <typename T>
struct HashFn {};

template <>
struct HashFn<int> {
    size_t operator()(int n) const {
        return static_cast<size_t>(n);
    }
};

template <>
struct HashFn<size_t> {
    size_t operator()(const int n) const {
        return n;
    }
};


template <typename T>
struct HashFn<T*> {
    size_t operator()(const T* ptr) const {
        return reinterpret_cast<size_t>(ptr);
    }
};

template <>
struct HashFn<u128> {
    size_t operator()(const u128 n) const {
        uint64_t b[] = {
            static_cast<uint64_t>(n),
            static_cast<uint64_t>(n >> 64)
        };
        size_t res = 0;
        res ^= b[0] + 0x9e3779b97f4a7c15ULL + (res << 6) + (res >> 2);
        res ^= b[1] + 0x9e3779b97f4a7c15ULL + (res << 6) + (res >> 2);
        return res;
    }
};

template <>
struct HashFn<v_states> {
    size_t operator()(const v_states& n) const {
        const size_t p = 521;
        const size_t m = 1e9 + 9;
        size_t hash_value = 0;
        size_t p_pow = 1;
        for (size_t i = 0; i < sizeof(n.data); ++i) {
            hash_value = (hash_value + (n.data[i] + 1) * p_pow) % m;
            p_pow = (p_pow * p) % m;
        }
        return hash_value;
    }
};

template <>
struct HashFn<StringV> {
    size_t operator()(const StringV& n) const {
        const size_t p = 521;
        const size_t m = 1e9 + 9;
        size_t hash_value = 0;
        size_t p_pow = 1;
        for (size_t i = 0; i < n.length; ++i) {
            hash_value = (hash_value + (n[i] + 1) * p_pow) % m;
            p_pow = (p_pow * p) % m;
        }
        return hash_value;
    }
};

class DefaultGetIdx {
public:
    size_t operator()(size_t hash, size_t attempt, size_t table_size) const {
        return (hash + (attempt + 1)*attempt / 2) % table_size;
    }
};

enum HMItemState : uint8_t {
    EMPTY, USE, DELETED
};

template <
    typename Key,
    typename Value,
    typename Hash = HashFn<Key>,
    typename Equal = std::equal_to<Key>,
    typename GetIdx = DefaultGetIdx
>
class HashMap {
public:

    struct item_type {
        const Key key;
        Value value;

        item_type() : key(), value() {};
        item_type(const Key& k, const Value& v)
            : key(k), value(v)
        {};
    };

private:
    size_t capacity = 13;
    size_t size = 0;
    item_type *items = NULL;
    HMItemState *is_used = NULL;

    Hash hash;
    Equal equal;
    GetIdx get_idx;

    bool is_prime(size_t n) {
        if (n < 2) return false;
        if (n == 2) return true;
        for (size_t i = 3; i*i <= n; ++i)
            if (n % i == 0) return false;
        return true;
    }

    size_t next_biggest_prime(size_t n) {
        size_t i = n + 1;
        while (!is_prime(i)) ++i;
        return i;
    }

    HashMap(size_t capacity)
        : capacity(capacity), size(0)
    {
        items = reinterpret_cast<item_type*>(new uint8_t[capacity * sizeof(item_type)]);
        is_used = new HMItemState[capacity](EMPTY);
    }

    void resize_up() {
        size_t new_capacity = next_biggest_prime(capacity * 2);
        HashMap<Key, Value> upd (new_capacity);

        for (size_t i = 0; i < capacity; ++i) {
            if (is_used[i] == USE)
                upd.add(items[i].key, items[i].value);
        }

        this->swap(upd);
    }

    size_t get_key_idx(const Key& key) {
        size_t base = hash(key);
        for (size_t attempt = 0; attempt < capacity; ++attempt) {
            size_t idx = get_idx(base, attempt, capacity);
            if (is_used[idx] == EMPTY)
                return capacity;
            if (is_used[idx] == USE && equal(key, items[idx].key))
                return idx;
        }
        return capacity;
    }

public:

    HashMap()
        : HashMap(13)
    {}

    HashMap(const HashMap& other)
        : capacity(other.capacity), size(other.size)
    {
        is_used = new HMItemState[capacity];
        memcpy(is_used, other.is_used, capacity);

        items = reinterpret_cast<item_type*>(new uint8_t[capacity * sizeof(item_type)]);
        for (size_t i = 0; i < other.capacity; ++i) {
            if (other.is_used[i] == USE) {
                new (&items[i]) item_type(other.items[i].key, other.items[i].value);
            }
        }
    };

    HashMap& operator=(const HashMap& other) {
        HashMap cpy = other;
        this->swap(cpy);
        return *this;
    };

    ~HashMap() {
        for (size_t i = 0; i < capacity; ++i) {
            if (is_used[i] == USE)
                items[i].~item_type();
        }
        delete[] reinterpret_cast<uint8_t*>(items);
        delete[] is_used;
    };

    void swap(HashMap& other) {
        std::swap(this->capacity, other.capacity);
        std::swap(this->size, other.size);
        std::swap(this->items, other.items);
        std::swap(this->is_used, other.is_used);
        std::swap(this->hash, other.hash);
        std::swap(this->equal, other.equal);
        std::swap(this->get_idx, other.get_idx);
    }

    bool has_key(const Key& key) const {
        size_t base = hash(key);
        for (size_t attempt = 0; attempt < capacity; ++attempt) {
            size_t idx = get_idx(base, attempt, capacity);
            if (is_used[idx] == EMPTY)
                return false;
            if (is_used[idx] == USE && equal(key, items[idx].key))
                return true;
        }
        return false;
    }

    Value& operator[](const Key& key) const {
        size_t base = hash(key);
        for (size_t attempt = 0; attempt < capacity; ++attempt) {
            size_t idx = get_idx(base, attempt, capacity);
            if (is_used[idx] == EMPTY) {
                puts("ERROR: element is not present in hash map, use `has_key` before accessing with `operator[]`");
                exit(1);
            }
            if (is_used[idx] == USE && equal(key, items[idx].key))
                return items[idx].value;
        }

        puts("ERROR: element is not present in hash map, use `has_key` before accessing with `operator[]`");
        exit(1);
    }

    void add(const Key& key, const Value& value) {
        // size / capacity > 7 / 10 <=> 10 * size > 7 * capacity
        if (size * 10 > capacity * 7) {
            this->resize_up();
        }

        size_t base = hash(key);
        for (size_t attempt = 0; attempt < capacity; ++attempt) {
            size_t idx = get_idx(base, attempt, capacity);
            if (is_used[idx] != USE) {
                new (&items[idx]) item_type(key, value);
                is_used[idx] = USE;
                size += 1;
                return;
            }
        }

        assert(false && "somehow failed to find an empty spot");
    }

    void erase(const Key& key) {
        if (size == 0) return;

        size_t idx = get_key_idx(key);
        if (idx == capacity) return;

        items[idx].~item_type();
        is_used[idx] = DELETED;
        size -= 1;
    };

    bool is_empty() const {
        return size == 0;
    };

    size_t get_size() const {
        return size;
    };

    void clear() {
        HashMap mpty (capacity);
        this->swap(mpty);
    };
};
