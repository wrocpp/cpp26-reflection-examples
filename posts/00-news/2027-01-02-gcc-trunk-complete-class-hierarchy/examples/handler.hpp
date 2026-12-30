// verify: gcc-only
// The base class the program and the library share. Included once by each .cpp file.
// Build and results: CMakeLists.txt and ../README.md.

inline constexpr int normal_priority = 1;

struct Handler {
    virtual int priority() const { return normal_priority; }
    virtual ~Handler() = default;
};

const Handler& from_library();
