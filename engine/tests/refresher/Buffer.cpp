
#include "Buffer.hpp"

Buffer::Buffer(std::size_t size)
{
    data_ = new std::byte[size]();
    size_ = size;
}

// Move constructor - assigns values to be different between the two values.
Buffer::Buffer(Buffer &&other) noexcept : data_{other.data()}
{
    size_ = other.size();
    other.size_ = 0;

    other.data_ = nullptr;
}

bool Buffer::operator==(Buffer& other) {
    return (this == &other);
}

// Move assignment operators, 
Buffer &Buffer::operator=(Buffer &&other) noexcept
{
    if  (*this == other) return *this;

    delete[] data_;
    data_ = other.data();
    size_ = other.size();

    other.size_ = 0;
    other.data_ = nullptr;

    return *this;
}

Buffer::~Buffer()
{
    delete[] data_;
}

std::size_t Buffer::size() const
{
    return size_;
}

std::byte *Buffer::data()
{
    return data_;
}