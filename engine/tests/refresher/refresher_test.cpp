#include <cerrno>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>

#include "ScopedFile.hpp"

namespace
{

enum class ExitPath
{
    Throws,
    Early,
    Normal
};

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

TEST(RAIITest, RAIINormalExit)
{
    int tableValue = -1;
    foo("/dev/null", tableValue, ExitPath::Normal);

    ASSERT_NE(tableValue, -1);

    int tableLookup = ::fcntl(tableValue, F_GETFD);
    int err = errno;

    EXPECT_EQ(tableLookup, -1);
    EXPECT_EQ(err, EBADF);
}

TEST(RAIITest, RAIIEarlyExit)
{
    int tableValue = -1;
    foo("/dev/null", tableValue, ExitPath::Early);

    ASSERT_NE(tableValue, -1);

    int tableLookup = ::fcntl(tableValue, F_GETFD);
    int err = errno;

    EXPECT_EQ(tableLookup, -1);
    EXPECT_EQ(err, EBADF);
}

TEST(RAIITest, RAIIThrows)
{
    int tableValue = -1;
    ASSERT_THROW(foo("/dev/null", tableValue, ExitPath::Throws), std::runtime_error);

    ASSERT_NE(tableValue, -1);

    int tableLookup = ::fcntl(tableValue, F_GETFD);
    int err = errno;

    EXPECT_EQ(tableLookup, -1);
    EXPECT_EQ(err, EBADF);
}

struct Price
{
    double bid;
    double ask;
};

void
priceModifier(Price p)
{
    p.ask = (p.ask * 2);
    p.bid = (p.bid * 2);
}

void priceRefModifier(Price &p)
{
    p.ask = (p.ask * 2);
    p.bid = (p.bid * 2);
}

double priceSpread(const Price &p)
{
    /*
    p.ask = 200.00;
    /Users/tomburrows/Documents/code/src/trade-bot/engine/tests/refresher/refresher_test.cpp:92:11: error: cannot assign to variable 'p' with const-qualified type 'const Price &'
   92 |     p.ask = 200.00;
      |     ~~~~~ ^
    /Users/tomburrows/Documents/code/src/trade-bot/engine/tests/refresher/refresher_test.cpp:90:33: note: variable 'p' declared const here
   90 | double priceSpread(const Price &p)
   */

    return p.ask - p.bid;
}

TEST(ValueReferenceSemantics, IndependentCopiesUnchanged)
{
    // Set the bid at 10
    Price a(10.00, 20.00);

    // copy it to b
    Price b = a;

    // change b
    b.bid = 20.00;

    // Assert that they're the same
    EXPECT_DOUBLE_EQ(10.00, a.bid);
    EXPECT_DOUBLE_EQ(20.00, b.bid);
}

TEST(ValueReferenceSemantics, ReferenceAliasesOriginal)
{
    // Set the bid at 10
    Price a(10.00, 20.00);

    Price &b = a;

    b.bid = 20.00;

    EXPECT_DOUBLE_EQ(20.00, a.bid);
}

TEST(ValueReferenceSemantics, CalleeSeeChange)
{
    Price p(10.00, 20.00);

    priceModifier(p);

    EXPECT_DOUBLE_EQ(p.bid, 10.00);
    EXPECT_DOUBLE_EQ(p.ask, 20.00);

    priceRefModifier(p);

    EXPECT_DOUBLE_EQ(p.bid, 20.00);
    EXPECT_DOUBLE_EQ(p.ask, 40.00);

    EXPECT_DOUBLE_EQ(priceSpread(p), 20.00);
}

TEST(ValueReferenceSemantics, ContiguousLayout)
{
    std::vector<Price> v;

    v.push_back(Price(10.00, 25.00));
    v.push_back(Price(5.00, 15.00));
    v.push_back(Price(20.00, 100.00));
    v.push_back(Price(15.00, 35.00));
    ASSERT_EQ(v.size(), 4);

    static_assert(sizeof(Price) == 16);
    // For something to be trivially copyable it must meet 2 requirements
    // Copy and Move Constructors, and the copy and move assignment operators must be trivial
    // Destructor must be trivial and not deleted.
    static_assert(std::is_trivially_copyable_v<Price>);

    // Measuring distances

    const std::byte *b1 = reinterpret_cast<const std::byte *>(&v[1]);
    const std::byte *b2 = reinterpret_cast<const std::byte *>(&v[0]);
    const std::byte *b3 = reinterpret_cast<const std::byte *>(&v[2]);

    std::cout << "B1 - B2: " << b1 - b2 << std::endl;
    std::cout << "B1: " << b1 << " B2: " << b2 << std::endl;
    std::cout << "B3 - B1: " << b3 - b1 << std::endl;

    // sizeof(Price) is 16, addint an additional double field makes it 24
    ASSERT_EQ(b1 - b2, sizeof(Price));
    ASSERT_EQ(b3 - b1, sizeof(Price));
}
} // namespace
