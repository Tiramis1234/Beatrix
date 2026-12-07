#pragma once

namespace beatrix::test
{
// Counts the allocations made through the global operator new on this thread while the guard lives. Only the
// beatrix_realtime_tests executable replaces operator new, so the counting works there and nowhere else. Allocations
// on other threads are not counted. Guards may nest; each counts from its own start.
class RealtimeGuard
{
public:
    RealtimeGuard(); // starts counting on this thread
    RealtimeGuard(const RealtimeGuard&) = delete;
    RealtimeGuard& operator=(const RealtimeGuard&) = delete;
    RealtimeGuard(RealtimeGuard&&) = delete;
    RealtimeGuard& operator=(RealtimeGuard&&) = delete;
    ~RealtimeGuard();
    [[nodiscard]] int allocations() const;

private:
    int start;
};
} // namespace beatrix::test
