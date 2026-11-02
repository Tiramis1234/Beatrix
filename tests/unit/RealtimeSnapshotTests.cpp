#include <beatrix/engine/RealtimeSnapshot.h>

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <utility>

namespace
{
// A value that owns heap memory, like a Project, and counts its allocations and frees.
class Tracked
{
public:
    static inline int allocations = 0;
    static inline int frees = 0;

    Tracked() = default;

    explicit Tracked(int value) : data(allocate(value))
    {
    }

    Tracked(const Tracked& other) : data(other.data ? allocate(*other.data) : nullptr)
    {
    }

    Tracked(Tracked&&) noexcept = default;

    Tracked& operator=(const Tracked& other)
    {
        if (this != &other)
        {
            release();
            data = other.data ? allocate(*other.data) : nullptr;
        }
        return *this;
    }

    Tracked& operator=(Tracked&& other) noexcept
    {
        release();
        data = std::move(other.data);
        return *this;
    }

    ~Tracked()
    {
        release();
    }

    [[nodiscard]] int value() const
    {
        return data ? *data : 0;
    }

private:
    static std::unique_ptr<int> allocate(int value)
    {
        ++allocations;
        return std::make_unique<int>(value);
    }

    void release()
    {
        if (data)
        {
            ++frees;
            data.reset();
        }
    }

    std::unique_ptr<int> data;
};
} // namespace

TEST_CASE("reader_sees_the_initial_value_before_any_publish")
{
    beatrix::RealtimeSnapshot<int> snapshot;
    CHECK(snapshot.read() == 0);
}

TEST_CASE("reader_gets_the_latest_published_value")
{
    beatrix::RealtimeSnapshot<int> snapshot;

    snapshot.publish(1);
    CHECK(snapshot.read() == 1);

    // Values the reader never saw are skipped.
    snapshot.publish(2);
    snapshot.publish(3);
    snapshot.publish(4);
    CHECK(snapshot.read() == 4);
}

TEST_CASE("reader_keeps_its_value_until_a_new_publish")
{
    beatrix::RealtimeSnapshot<int> snapshot;
    snapshot.publish(1);
    const int& current = snapshot.read();

    // The writer never touches the slot the reader holds.
    snapshot.publish(2);
    snapshot.publish(3);
    CHECK(current == 1);

    CHECK(snapshot.read() == 3);
    CHECK(snapshot.read() == 3);
}

TEST_CASE("reading_does_not_allocate")
{
    beatrix::RealtimeSnapshot<Tracked> snapshot;
    snapshot.publish(Tracked{1});
    snapshot.publish(Tracked{2});
    const int allocations = Tracked::allocations;
    const int frees = Tracked::frees;

    CHECK(snapshot.read().value() == 2); // takes the new value
    CHECK(snapshot.read().value() == 2); // keeps it

    CHECK(Tracked::allocations == allocations);
    CHECK(Tracked::frees == frees);
}

TEST_CASE("the_value_the_reader_left_is_freed_by_the_next_publish")
{
    const int liveBefore = Tracked::allocations - Tracked::frees;
    beatrix::RealtimeSnapshot<Tracked> snapshot;
    snapshot.publish(Tracked{1});
    CHECK(snapshot.read().value() == 1);
    snapshot.publish(Tracked{2});
    CHECK(snapshot.read().value() == 2); // the reader leaves 1 behind

    snapshot.publish(Tracked{3});

    // Only the reader's 2 and the unread 3 are left; 1 was freed here, on the writer thread.
    CHECK(Tracked::allocations - Tracked::frees - liveBefore == 2);
}
