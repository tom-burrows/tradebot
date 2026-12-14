#pragma once

#include <cstddef>

class Buffer
{
  public:
    explicit Buffer(std::size_t size);
    ~Buffer();

    Buffer(const Buffer &) = delete;
   Buffer &operator=(const Buffer &) = delete;

    Buffer(Buffer &&other) noexcept;
    Buffer &operator=(Buffer &&other) noexcept;
    bool operator==(Buffer& other);

    std::size_t size() const;
    std::byte *data();

  private:
    std::byte *data_ = nullptr;
    std::size_t size_ = 0;
};
