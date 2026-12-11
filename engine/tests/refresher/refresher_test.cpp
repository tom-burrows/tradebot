#include <cerrno>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <stdexcept>

#include "ScopedFile.hpp"

namespace
{

enum class ExitPath {Throws, Early, Normal};

void foo(const char *fileName, int &tableValue, ExitPath exitPath)
{
    ScopedFile sf(fileName);
    tableValue = sf.get();

    if (exitPath == ExitPath::Early)
    {
        return;
    }

    if (exitPath == ExitPath::Throws)
    {
        throw std::runtime_error("boom");
    }
}

TEST(RefresherTest, RAIINormalExit)
{
    int tableValue = -1;
    foo("/dev/null", tableValue, ExitPath::Normal);

    ASSERT_NE(tableValue, -1);

    int tableLookup = ::fcntl(tableValue, F_GETFD);
    int err = errno;

    EXPECT_EQ(tableLookup, -1);
    EXPECT_EQ(err, EBADF);
}

TEST(RefresherTest, RAIIEarlyExit)
{
    int tableValue = -1;
    foo("/dev/null", tableValue, ExitPath::Early);

    ASSERT_NE(tableValue, -1);

    int tableLookup = ::fcntl(tableValue, F_GETFD);
    int err = errno;

    EXPECT_EQ(tableLookup, -1);
    EXPECT_EQ(err, EBADF);
}

TEST(RefresherTest, RAIIThrows)
{
    int tableValue = -1;
    ASSERT_THROW(foo("/dev/null", tableValue, ExitPath::Throws), std::runtime_error);

    ASSERT_NE(tableValue, -1);

    int tableLookup = ::fcntl(tableValue, F_GETFD);
    int err = errno;

    EXPECT_EQ(tableLookup, -1);
    EXPECT_EQ(err, EBADF);
}

} // namespace
