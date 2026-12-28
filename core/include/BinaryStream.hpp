#pragma once

#include <cstddef>
#include <iostream>
#include <istream>
#include <ostream>
#include <span>
#include <vector>

class BinaryStream
{
    public:
        BinaryStream() = default;
        explicit BinaryStream(std::istream &stream);
        explicit BinaryStream(std::vector<char> data): data_(std::move(data)) {};

        ptrdiff_t remainingBytes() const;

        template<typename T> T read() const
        {
            return *reinterpret_cast<const T *>(readRaw_(sizeof(T)).data());
        }

        template<typename T> void skip() const
        {
            skip(sizeof(T));
        }

        void skip(size_t num) const;

        template<typename T> size_t write(const T &val, const size_t position = static_cast<size_t>(-1))
        {
            return writeRaw_(std::span<const char>{reinterpret_cast<const char *>(&val), sizeof(T)}, position);
        }

        void flush(std::ostream &stream = std::cout) const;

    private:
        std::vector<char> readRaw_(size_t num) const;
        size_t writeRaw_(const std::span<const char> &data, size_t position);

        mutable size_t pos_{}; // This is mutable that way you can read a const BinaryStream
        std::vector<char> data_;
};
