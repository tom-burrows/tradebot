#include <cerrno>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <type_traits>

#include "Buffer.hpp"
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

void priceModifier(Price p)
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

TEST(MoveSemantics, BaseCase)
{
    Buffer buf(16);

    std::byte *b = buf.data();

    for (std::size_t i = 0; i < buf.size(); ++i)
    {
        EXPECT_EQ(buf.data()[i], std::byte{0}) << "at index: " << i;
    }

    b[0] = std::byte{0x24};

    EXPECT_EQ(b[0], std::byte{0x24});

    ASSERT_EQ(buf.size(), 16);
    ASSERT_NE(buf.data(), nullptr);
}

TEST(MoveSemantics, MoveCase)
{
    Buffer a(16);
    std::byte *data = a.data();
    data[0] = std::byte{0x24};
    EXPECT_EQ(data[0], std::byte{0x24});

    Buffer b = std::move(a);

    ASSERT_EQ(b.size(), 16);
    ASSERT_EQ(a.data(), nullptr);
    ASSERT_EQ(a.size(), 0);
    std::byte *data2 = b.data();
    ASSERT_EQ(data[0], data2[0]);
}

TEST(MoveSemantics, MoveAssignmentCase)
{
    Buffer a(16);
    std::byte *data = a.data();
    data[0] = std::byte{0x24};

    EXPECT_EQ(data[0], std::byte{0x24});

    Buffer b(24);
    std::byte *data2 = b.data();
    data2[0] = std::byte{0x50};

    a = std::move(b);

    ASSERT_EQ(b.data(), nullptr);
    ASSERT_EQ(b.size(), 0);
    ASSERT_EQ(a.data()[0], std::byte{0x50});
    ASSERT_EQ(a.size(), 24);
}

TEST(MoveSemantics, MoveToSelfKeepsData)
{
    Buffer a(16);
    std::byte *data = a.data();
    data[0] = std::byte{0x20};

    Buffer &alias = a;

    a = std::move(alias);

    ASSERT_EQ(a.size(), 16);
    ASSERT_EQ(a.data()[0], std::byte{0x20});
}

struct Order
{
    ~Order()
    {
        std::cout << "Order Ran" << std::endl;
        destroyed++;
    }

    int id;
    static inline int destroyed = 0;
};

std::unique_ptr<Order> passThrough(std::unique_ptr<Order> o)
{
    // takes ownership, modifies value, returns value
    o->id = 200;
    return o;
}

void inspect(const Order &order)
{
    std::cout << "Inspecting order with id: " << order.id << std::endl;
}

TEST(SmartPointers, UniquePtr)
{
    // Would make sense to put these asserts near top of file, but for chronological-ness, I'm keeping them here.
    // Ensuring it's not copy constructable
    static_assert(!std::is_copy_constructible_v<std::unique_ptr<Order>>);
    // ensuring that a unique ptr doesn't add any size, because it's 0 overhead.
    static_assert(sizeof(std::unique_ptr<Order>) == sizeof(Order *));

    Order::destroyed = 0;

    {
        std::unique_ptr<Order> o = std::make_unique<Order>();
        Order *ord = o.get();

        std::unique_ptr<Order> o2 = passThrough(std::move(o));
        Order *ord2 = o2.get();

        ASSERT_EQ(ord, ord2);
        ASSERT_NE(o2, nullptr);
        ASSERT_EQ(o, nullptr);
        ASSERT_EQ(o2->id, 200);

        inspect(*o2);
        ASSERT_EQ(Order::destroyed, 0);
    }

    ASSERT_EQ(Order::destroyed, 1);
}

// Smart Pointers Exercise 2
struct Banana;
struct Apple
{
    std::shared_ptr<Banana> b;
    static inline int destroyed = 0;

    ~Apple()
    {
        destroyed++;
    }
};

struct Banana
{
    std::weak_ptr<Apple> a;
    static inline int destroyed = 0;

    ~Banana()
    {
        destroyed++;
    }
};

TEST(SmartPointers, SharedPointer)
{
    Apple::destroyed = 0;
    Banana::destroyed = 0;

    {
        // By making banana a weak pointer, it should mean that there is no longer a worry about leaking
        std::shared_ptr<Apple> apple = std::make_shared<Apple>();
        std::shared_ptr<Banana> banana = std::make_shared<Banana>();

        // the below causes a memory leak, the pointers are never destroyed because the are always in use by the other
        // This is bad code, and is only being committed because i need to test asan-ubsan in the workflow, as my mac can't
        // use LeakSanitizer

        // by using a weak_ptr we can fix this issue, removing the concern of a leak.
        apple->b = banana;
        banana->a = apple;
        
    }
    
    EXPECT_EQ(Apple::destroyed, 1);
    EXPECT_EQ(Banana::destroyed, 1);
}

} // namespace
