class secure_string {
private:
    char* data_;
    size_t size_;
    size_t capacity_;

public:
    secure_string() : data_(nullptr), size_(0), capacity_(0) {}

    explicit secure_string(const std::string& str) {
        size_ = str.size();
        capacity_ = size_ + 1;
        data_ = new char[capacity_];
        std::memcpy(data_, str.c_str(), size_);
        data_[size_] = '\0';
    }

    explicit secure_string(const char* str) {
        size_ = std::strlen(str);
        capacity_ = size_ + 1;
        data_ = new char[capacity_];
        std::memcpy(data_, str, size_);
        data_[size_] = '\0';
    }

    explicit secure_string(const char* str, size_t len) {
        size_ = len;
        capacity_ = size_ + 1;
        data_ = new char[capacity_];
        std::memcpy(data_, str, size_);
        data_[size_] = '\0';
    }

    ~secure_string() {
        if (data_) {
            safefunctions::secure_zero_memory(data_, capacity_);
            delete[] data_;
        }
    }

    // Move constructor
    secure_string(secure_string&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    // Move assignment
    secure_string& operator=(secure_string&& other) noexcept {
        if (this != &other) {
            if (data_) {
                safefunctions::secure_zero_memory(data_, capacity_);
                delete[] data_;
            }
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    // Delete copy constructor and assignment to prevent accidental copies
    secure_string(const secure_string&) = delete;
    secure_string& operator=(const secure_string&) = delete;

    void reserve(size_t new_capacity) {
        if (new_capacity > capacity_) {
            char* new_data = new char[new_capacity];
            if (data_) {
                std::memcpy(new_data, data_, size_);
                safefunctions::secure_zero_memory(data_, capacity_);
                delete[] data_;
            }
            data_ = new_data;
            capacity_ = new_capacity;
            if (size_ < capacity_) {
                data_[size_] = '\0';
            }
        }
    }

    void resize(size_t new_size) {
        if (new_size + 1 > capacity_) {
            reserve(new_size + 1);
        }
        if (new_size > size_) {
            std::memset(data_ + size_, 0, new_size - size_);
        }
        size_ = new_size;
        data_[size_] = '\0';
    }

    void clear() {
        if (data_) {
            safefunctions::secure_zero_memory(data_, capacity_);
            size_ = 0;
            data_[0] = '\0';
        }
    }

    void append(const char* str, size_t len) {
        size_t new_size = size_ + len;
        if (new_size + 1 > capacity_) {
            reserve(new_size + 1);
        }
        std::memcpy(data_ + size_, str, len);
        size_ = new_size;
        data_[size_] = '\0';
    }

    void push_back(char c) {
        if (size_ + 1 >= capacity_) {
            reserve(capacity_ == 0 ? 16 : capacity_ * 2);
        }
        data_[size_++] = c;
        data_[size_] = '\0';
    }

    char& operator[](size_t index) { return data_[index]; }
    const char& operator[](size_t index) const { return data_[index]; }

    const char* c_str() const { return data_ ? data_ : ""; }
    char* data() { return data_; }
    const char* data() const { return data_; }
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    char* begin() { return data_; }
    char* end() { return data_ + size_; }
    const char* begin() const { return data_; }
    const char* end() const { return data_ + size_; }
};

// Secure base64 implementation
class secure_base64 {
public:
    static void encode_inplace(secure_string* data) {
        if (!data || data->empty()) return;

        static constexpr char base64_chars[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        size_t input_len = data->size();
        size_t output_len = ((input_len + 2) / 3) * 4;

        // Create temporary buffer for input data
        char* input_data = new char[input_len];
        std::memcpy(input_data, data->data(), input_len);

        // Clear and resize output
        data->clear();
        data->reserve(output_len + 1);

        unsigned char char_array_3[3] = { 0 }, char_array_4[4] = { 0 };
        int i = 0;

        for (size_t pos = 0; pos < input_len; ++pos) {
            char_array_3[i++] = static_cast<unsigned char>(input_data[pos]);
            if (i == 3) {
                encode_block(char_array_3, char_array_4);
                for (int j = 0; j < 4; j++)
                    data->push_back(base64_chars[char_array_4[j]]);
                i = 0;
            }
        }

        if (i) {
            std::fill(char_array_3 + i, char_array_3 + 3, 0);
            encode_block(char_array_3, char_array_4);
            for (int j = 0; j < i + 1; j++)
                data->push_back(base64_chars[char_array_4[j]]);
            while (i++ < 3)
                data->push_back('=');
        }

        // Secure cleanup
        safefunctions::secure_zero_memory(input_data, input_len);
        delete[] input_data;
        safefunctions::secure_zero_memory(char_array_3, sizeof(char_array_3));
        safefunctions::secure_zero_memory(char_array_4, sizeof(char_array_4));
    }

    static void decode_inplace(secure_string* data) {
        if (!data || data->empty()) return;

        static constexpr unsigned char base64_index[256] = {
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 62, 0, 0, 0, 63, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 0, 0, 0, 0, 0, 0,
            0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 0, 0, 0, 0, 0,
            0, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51
        };

        size_t input_len = data->size();
        char* input_data = new char[input_len];
        std::memcpy(input_data, data->data(), input_len);

        data->clear();
        data->reserve((input_len * 3) / 4 + 1);

        unsigned char char_array_4[4], char_array_3[3];
        int i = 0;

        for (size_t pos = 0; pos < input_len; ++pos) {
            char c = input_data[pos];
            if (c == '=' || (!isalnum(c) && c != '+' && c != '/')) break;
            char_array_4[i++] = base64_index[static_cast<unsigned char>(c)];
            if (i == 4) {
                decode_block(char_array_4, char_array_3);
                data->append(reinterpret_cast<char*>(char_array_3), 3);
                i = 0;
            }
        }

        if (i) {
            std::fill(char_array_4 + i, char_array_4 + 4, 0);
            decode_block(char_array_4, char_array_3);
            data->append(reinterpret_cast<char*>(char_array_3), static_cast<size_t>(i - 1));
        }

        safefunctions::secure_zero_memory(input_data, input_len);
        delete[] input_data;
        safefunctions::secure_zero_memory(char_array_3, sizeof(char_array_3));
        safefunctions::secure_zero_memory(char_array_4, sizeof(char_array_4));
    }

private:
    static void encode_block(const unsigned char input[3], unsigned char output[4]) {
        output[0] = (input[0] & 0xfc) >> 2;
        output[1] = ((input[0] & 0x03) << 4) + ((input[1] & 0xf0) >> 4);
        output[2] = ((input[1] & 0x0f) << 2) + ((input[2] & 0xc0) >> 6);
        output[3] = input[2] & 0x3f;
    }

    static void decode_block(const unsigned char input[4], unsigned char output[3]) {
        output[0] = (input[0] << 2) + ((input[1] & 0x30) >> 4);
        output[1] = ((input[1] & 0x0f) << 4) + ((input[2] & 0x3c) >> 2);
        output[2] = ((input[2] & 0x03) << 6) + input[3];
    }
};

// Secure stringcrypt implementation
class secure_stringcrypt {
public:
    static void encrypt_inplace(secure_string* data) {
        if (!data || data->empty()) return;

        secure_base64::encode_inplace(data);
        cipher_inplace(data, true);
        std::reverse(data->begin(), data->end());
        cipher_inplace(data, true);
    }

    static void decrypt_inplace(secure_string* data) {
        if (!data || data->empty()) return;

        cipher_inplace(data, false);
        std::reverse(data->begin(), data->end());
        cipher_inplace(data, false);
        secure_base64::decode_inplace(data);
    }

    static void cipher_inplace(secure_string* data, bool reverse) {
        if (!data || data->empty()) return;
        int64_t now = safefunctions::_time();
        int64_t adjusted = now + 10800;
        int64_t block = adjusted / 21600;
        uint64_t hash = (uint64_t)block;
        hash = ((hash >> 16) ^ hash) * 0x45d9f3b;
        hash = ((hash >> 16) ^ hash) * 0x45d9f3b;
        hash = (hash >> 16) ^ hash;

        int key[20];
        for (int i = 0; i < 20; i++) {
            key[i] = static_cast<int>(((hash >> (i + 1)) & 0xFF));
        }

        int index = 0;
        const int dir = reverse ? -1 : 1;
        for (size_t pos = 0; pos < data->size(); ++pos) {
            char& c = (*data)[pos];
            char offset;
            int mod_base;
            int shift;

            if (c >= 'A' && c <= 'Z') {
                offset = 'A';
                mod_base = 26;
                shift = reverse ? 23 : 3;
            }
            else if (c >= 'a' && c <= 'z') {
                offset = 'a';
                mod_base = 26;
                shift = reverse ? 23 : 3;
            }
            else if (c >= '0' && c <= '9') {
                offset = '0';
                mod_base = 10;
                shift = reverse ? 7 : 3;
            }
            else {
                continue;
            }

            int position_key = (static_cast<int>(pos) * 17 + 23) % 256;
            int mixed_key = (static_cast<int>(key[index]) + position_key) % 256;
            int keychar = dir * (mixed_key - static_cast<int>(offset));

            int temp = static_cast<int>(c) + keychar - static_cast<int>(offset) + shift;
            c = static_cast<char>(mod(temp, mod_base) + static_cast<int>(offset));

            index = (index + 1) % 20;
        }
        safefunctions::secure_zero_memory(key, sizeof(key));
    }
private:
    static int mod(int a, int b) {
        return (a % b + b) % b;
    }
};

class secure_string_builder {
private:
    secure_string buffer_;

public:
    secure_string_builder() = default;

    void reserve(size_t capacity) {
        buffer_.reserve(capacity);
    }

    secure_string_builder& append(const char* str) {
        if (str) {
            buffer_.append(str, std::strlen(str));
        }
        return *this;
    }

    secure_string_builder& append(const std::string& str) {
        buffer_.append(str.c_str(), str.size());
        return *this;
    }

    secure_string_builder& append_and_clear(std::string* str) {
        if (str && !str->empty()) {
            buffer_.append(str->c_str(), str->size());
            safefunctions::secure_zero_memory(str->data(), str->size());
            str->clear();
            str->shrink_to_fit();
            delete str;
        }
        return *this;
    }

    secure_string&& build() {
        return std::move(buffer_);
    }
};