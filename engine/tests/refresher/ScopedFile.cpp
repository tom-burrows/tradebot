#include "ScopedFile.hpp"

#include <cstdio>
#include <fcntl.h>
#include <stdexcept>
#include <unistd.h>

#include <iostream>
ScopedFile::ScopedFile(const char *file)
{
    // constructor
    std::puts("constructed");

    fd = ::open(file, O_RDONLY);

    if (fd == -1)
    {
        throw std::invalid_argument("Invalid file name");
    }
}

ScopedFile::~ScopedFile()
{
    // destructor
    std::puts("destroyed");
    ::close(fd);
}

int ScopedFile::get() const
{
    return fd;
}
