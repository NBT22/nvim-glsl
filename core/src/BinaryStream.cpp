#include <cstddef>
#include <cstdint>
#include <ios>
#include <istream>
#include <sys/types.h>
#include <utility>
#include "BinaryStream.hpp"

BinaryStream::BinaryStream(std::istream &stream)
{
    size_t size{};
    stream.read(reinterpret_cast<char *>(&size), sizeof(size));
    data_.resize(size);
    stream.read(data_.data(), static_cast<std::streamsize>(size));
}

ptrdiff_t BinaryStream::remainingBytes() const
{
    return static_cast<ptrdiff_t>(data_.size()) - static_cast<ptrdiff_t>(pos_);
}

template<> std::string BinaryStream::read<std::string>() const
{
    const uint64_t size = read<uint64_t>();
    return std::string{readRaw_(size).data(), size};
}

template<> std::vector<std::string> BinaryStream::read<std::vector<std::string>>() const
{
    const uint64_t size = read<uint64_t>();
    std::vector<std::string> vec(size);
    for (std::string &str: vec)
    {
        str = read<std::string>();
    }
    return vec;
}

void BinaryStream::skip(size_t num) const
{
    pos_ += num;
}

template<> size_t BinaryStream::write<bool>(const bool &val, const size_t position)
{
    const char byte = val ? 1 : 0;
    return writeRaw_(std::span<const char>{&byte, 1}, position);
}

template<> size_t BinaryStream::write<std::string>(const std::string &val, const size_t position)
{
    const bool end = position == static_cast<size_t>(-1);
    return write<uint64_t>(val.length(), position) +
           writeRaw_(std::span<const char>{val.data(), val.length()}, end ? position : position + sizeof(uint64_t));
}

template<> size_t BinaryStream::write<std::vector<std::string>>(const std::vector<std::string> &val, size_t position)
{
    const bool end = position == static_cast<size_t>(-1);
    size_t offset = write<uint64_t>(val.size(), position);
    for (const std::string &str: val)
    {
        offset += write<std::string>(str, end ? position : position + offset);
    }
    return offset;
}

void BinaryStream::flush(std::ostream &stream) const
{
    const uint64_t size = data_.size();
    stream.write(reinterpret_cast<const char *>(&size), sizeof(size));
    stream.write(data_.data(), static_cast<std::streamsize>(data_.size()));
    stream.flush();
}

std::vector<char> BinaryStream::readRaw_(size_t num) const
{
    if (data_.size() <= pos_ + num)
    {
        // TODO: error
    }
    std::vector<char> data{data_.begin() + static_cast<ptrdiff_t>(pos_),
                           data_.begin() + static_cast<ptrdiff_t>(pos_ + num)};
    pos_ += num;
    return data;
}

size_t BinaryStream::writeRaw_(const std::span<const char> &data, const size_t position)
{
    const bool end = position == static_cast<size_t>(-1);
    if (!end && position >= data_.size())
    {
        // TODO: Error
    }
    data_.insert(end ? data_.end() : (data_.begin() + static_cast<ptrdiff_t>(position)), data.begin(), data.end());
    return data.size();
}
