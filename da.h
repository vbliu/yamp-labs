template <typename T>
struct da {
    T* data = NULL;
    size_t size = 0;
    size_t capacity = 0;

    // ~da() {
    //     destroy();
    // };

    void destroy() {
        for (size_t i = 0; i < size; ++i)
            data[i].~T();
        free(data);
        size = 0;
        capacity = 0;
    };

    void append(T value) {
        if (size == capacity) {
            if (capacity == 0) capacity  = 8;
            else               capacity *= 2;
            data = (T*) realloc(data, capacity * sizeof(T));
        }
        data[size++] = value;
    }

    void remove(size_t idx) {
        data[idx].~T();
        data[idx] = data[--size];
    }

    T& operator[](size_t idx) {
        return data[idx];
    }

    T& operator[](size_t idx) const {
        return data[idx];
    }
};
