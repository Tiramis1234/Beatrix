#include <beatrix/engine/RealtimeSnapshot.h>

#include <catch2/catch_test_macros.hpp>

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
