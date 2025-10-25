#pragma once
#include <iostream>
#include <sstream>
#include <string>

class SerialMock {
public:
    SerialMock() = default;

    template <typename T>
    void print(const T& value) {
        std::ostringstream oss;
        oss << value;
        const std::string str = oss.str();
        buffer_ += str;
        std::cout << str;
    }

    template <typename T>
    void println(const T& value) {
        print(value);
        print("\n");
    }

    void clear() {
        buffer_.clear();
    }

    const std::string& buffer() const {
        return buffer_;
    }

private:
    std::string buffer_;
};

inline SerialMock& serialInstance() {
    static SerialMock instance;
    return instance;
}

#define Serial serialInstance()
