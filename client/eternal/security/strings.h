//// Custom secure string class that clears memory on destruction
class TEMPSTR {
private:
    char* data;
    size_t len;
    size_t capacity;

    void secure_clear() {
        if (data && capacity > 0) {
            volatile unsigned char* vp = reinterpret_cast<volatile unsigned char*>(data);
            volatile unsigned char* end = vp + capacity;
            for (volatile unsigned char* p = vp; p != end; ++p) *p = 0x55;
            std::memset(data, 0x00, capacity);
        }
    }

public:
    // Constructor from std::string
    TEMPSTR(const std::string& s) : len(s.length()), capacity(s.length() + 1) {
        data = new char[capacity];
        std::memcpy(data, s.c_str(), len);
        data[len] = '\0';
    }

    // Constructor from C string
    TEMPSTR(const char* s) : len(std::strlen(s)), capacity(len + 1) {
        data = new char[capacity];
        std::memcpy(data, s, len);
        data[len] = '\0';
    }

    // Copy constructor
    TEMPSTR(const TEMPSTR& other) : len(other.len), capacity(other.capacity) {
        data = new char[capacity];
        std::memcpy(data, other.data, capacity);
    }

    // Move constructor
    TEMPSTR(TEMPSTR&& other) noexcept
        : data(other.data), len(other.len), capacity(other.capacity) {
        other.data = nullptr;
        other.len = 0;
        other.capacity = 0;
    }

    // Assignment operator
    TEMPSTR& operator=(const TEMPSTR& other) {
        if (this != &other) {
            secure_clear();
            delete[] data;

            len = other.len;
            capacity = other.capacity;
            data = new char[capacity];
            std::memcpy(data, other.data, capacity);
        }
        return *this;
    }

    // Move assignment operator
    TEMPSTR& operator=(TEMPSTR&& other) noexcept {
        if (this != &other) {
            secure_clear();
            delete[] data;

            data = other.data;
            len = other.len;
            capacity = other.capacity;

            other.data = nullptr;
            other.len = 0;
            other.capacity = 0;
        }
        return *this;
    }

    // Destructor with secure cleanup
    ~TEMPSTR() {
        secure_clear();
        delete[] data;
    }

    // Access methods
    const char* c_str() const { return data ? data : ""; }
    size_t length() const { return len; }
    size_t size() const { return len; }
    bool empty() const { return len == 0; }

    // Manual cleanup
    void clear() {
        secure_clear();
        len = 0;
        if (data) {
            data[0] = '\0';
        }
    }
};

// Compile-time XOR encryption utilities
template<size_t N>
struct XorKey {
    constexpr XorKey() : key{} {
        // Generate a pseudo-random key at compile time
        constexpr auto seed = __TIME__[7] + __TIME__[6] * 10 + __TIME__[4] * 100 + __TIME__[3] * 1000;
        for (size_t i = 0; i < N; ++i) {
            key[i] = static_cast<char>((seed * (i + 1) * 0x45d9f3b) >> 16);
        }
    }
    char key[N];
};

template<size_t N>
struct XorString {
    constexpr XorString(const char(&str)[N]) : encrypted{}, xor_key{} {
        for (size_t i = 0; i < N; ++i) {
            encrypted[i] = str[i] ^ xor_key.key[i % N];
        }
    }

    char encrypted[N];
    XorKey<N> xor_key;
};

// Macro for easy XOR string creation
#define XOR_STR(s) XorString<sizeof(s)>(s)

class XOR {
private:
    char* data;
    size_t length;
    size_t capacity;
    bool is_decrypted;

    // Secure memory allocation
    char* secure_alloc(size_t size) {
        char* ptr = new char[size];
        std::memset(ptr, 0, size);
        return ptr;
    }

    // Secure memory deallocation with overwriting and debug output
    void secure_free(char* ptr, size_t size) {
        if (ptr) {
            // Array of patterns to overwrite memory with
            unsigned char patterns[] = { 0xFF, 0x00, 0xAA, 0x55, 0x00 };
            int num_patterns = sizeof(patterns) / sizeof(patterns[0]);

            // Overwrite memory multiple times for security using for loop
            for (int pass = 0; pass < num_patterns; ++pass) {
                std::memset(ptr, patterns[pass], size);
            }

            delete[] ptr;
        }
    }

public:
    // Constructor for XOR encrypted strings
    template<size_t N>
    XOR(const XorString<N>& xor_str)
        : data(nullptr), length(N - 1), capacity(N), is_decrypted(false) {

        data = secure_alloc(capacity);

        // Store encrypted data
        for (size_t i = 0; i < N; ++i) {
            data[i] = xor_str.encrypted[i];
        }
    }

    // Constructor for regular strings (encrypts them)
    XOR(const char* str)
        : data(nullptr), length(std::strlen(str)), capacity(length + 1), is_decrypted(false) {
        data = secure_alloc(capacity);

        // Simple encryption for demo (replace with proper implementation)
        srand(static_cast<unsigned int>(time(nullptr)));

        for (size_t i = 0; i < length; ++i) {
            data[i] = str[i] ^ static_cast<char>(rand() & 0xFF);
        }
        data[length] = '\0';
    }

    // Copy constructor
    XOR(const XOR& other)
        : data(nullptr), length(other.length), capacity(other.capacity), is_decrypted(false) {
        data = secure_alloc(capacity);
        std::memcpy(data, other.data, capacity);
    }

    // Move constructor
    XOR(XOR&& other) noexcept
        : data(other.data), length(other.length), capacity(other.capacity), is_decrypted(other.is_decrypted) {
        other.data = nullptr;
        other.length = 0;
        other.capacity = 0;
        other.is_decrypted = false;
    }

    // Assignment operators
    XOR& operator=(const XOR& other) {
        if (this != &other) {
            clean();
            length = other.length;
            capacity = other.capacity;
            is_decrypted = false;
            data = secure_alloc(capacity);
            std::memcpy(data, other.data, capacity);
        }
        return *this;
    }

    XOR& operator=(XOR&& other) noexcept {
        if (this != &other) {
            clean();
            data = other.data;
            length = other.length;
            capacity = other.capacity;
            is_decrypted = other.is_decrypted;
            other.data = nullptr;
            other.length = 0;
            other.capacity = 0;
            other.is_decrypted = false;
        }
        return *this;
    }

    // Destructor
    ~XOR() {
        destroy();
    }

    // Decrypt and return the string (secure temporary access)
    template<size_t N>
    TEMPSTR decrypt_xor(const XorString<N>& original_xor) const {

        // Create a temporary std::string for building the result
        std::string temp_result;
        temp_result.reserve(length);

        for (size_t i = 0; i < length; ++i) {
            char encrypted_byte = data[i];
            char key_byte = original_xor.xor_key.key[i % N];
            char decrypted_byte = encrypted_byte ^ key_byte;

            temp_result += decrypted_byte;
        }

        // Create TEMPSTR from the temporary result (this will copy the data)
        TEMPSTR secure_result(temp_result);

        // Manually clear the temporary std::string
        std::fill(temp_result.begin(), temp_result.end(), '\0');

        return secure_result;
    }

    // Get decrypted string for temporary use (now returns TEMPSTR)
    TEMPSTR get() const {
        if (!data) return TEMPSTR("");

        // For runtime encrypted strings, we need to store the key
        // This is a simplified version - in practice, you'd want to store the key securely
        std::string temp_result(data, length);
        TEMPSTR secure_result(temp_result);

        // Clear the temporary string
        std::fill(temp_result.begin(), temp_result.end(), '\0');

        return secure_result;
    }

    // Get C-string for temporary use (decrypts into a temporary buffer)
    template<size_t N>
    const char* c_str_temp(const XorString<N>& original_xor) const {
        static thread_local char temp_buffer[1024]; // Thread-local temporary buffer

        if (length >= sizeof(temp_buffer)) {
            return nullptr; // String too long for temp buffer
        }

        for (size_t i = 0; i < length; ++i) {
            temp_buffer[i] = data[i] ^ original_xor.xor_key.key[i % N];
        }
        temp_buffer[length] = '\0';

        return temp_buffer;
    }

    // Clean the string from memory (overwrite with zeros)
    void clean() {
        if (data) {
            secure_free(data, capacity);
            data = nullptr;
            length = 0;
            capacity = 0;
            is_decrypted = false;
        }
    }

    // Destroy the string (alias for clean for consistency)
    void destroy() {
        clean();
    }

    // Get length
    size_t size() const {
        return length;
    }

    // Check if string is empty
    bool empty() const {
        return length == 0 || data == nullptr;
    }

    // Comparison operators (works with encrypted data)
    bool operator==(const XOR& other) const {
        if (length != other.length) return false;
        if (!data || !other.data) return data == other.data;
        return std::memcmp(data, other.data, length) == 0;
    }

    bool operator!=(const XOR& other) const {
        return !(*this == other);
    }
};