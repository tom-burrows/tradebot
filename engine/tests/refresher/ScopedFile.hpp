#pragma once

class ScopedFile
{
  public:
    explicit ScopedFile(const char *file);
    ScopedFile(const ScopedFile &) = delete;
    ScopedFile &operator=(const ScopedFile &) = delete;
    ~ScopedFile();
    int get() const;

  private:
    int fd;
};
