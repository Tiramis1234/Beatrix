#include "RealtimeGuard.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <new>

// This file replaces every form of the global operator new and delete for the whole beatrix_realtime_tests executable.
// The replacements call malloc and free, as the standard library does, and count each allocation made while a
// RealtimeGuard lives on the calling thread. The counters are trivial thread_locals, so reading them allocates nothing.
// The parameter names differ from those in the standard library headers, which differ between platforms.
// NOLINTBEGIN(cppcoreguidelines-no-malloc,cppcoreguidelines-avoid-non-const-global-variables,readability-inconsistent-declaration-parameter-name)
namespace
{
thread_local int activeGuards = 0;
thread_local int allocationCount = 0;

void countAllocation() noexcept
{
    if (activeGuards > 0)
    {
        ++allocationCount;
    }
}

void* allocate(std::size_t size)
{
    countAllocation();
    void* memory = std::malloc(std::max<std::size_t>(size, 1));
    if (memory == nullptr)
    {
        throw std::bad_alloc();
    }
    return memory;
}

void* allocateAligned(std::size_t size, std::align_val_t alignment)
{
    countAllocation();
    const auto bytes = std::max<std::size_t>(size, 1);
    const auto align = std::max(static_cast<std::size_t>(alignment), sizeof(void*));
#if defined(_MSC_VER)
    void* memory = _aligned_malloc(bytes, align);
#else
    void* memory = nullptr;
    if (posix_memalign(&memory, align, bytes) != 0)
    {
        memory = nullptr;
    }
#endif
    if (memory == nullptr)
    {
        throw std::bad_alloc();
    }
    return memory;
}

void freeAligned(void* memory) noexcept
{
#if defined(_MSC_VER)
    _aligned_free(memory);
#else
    std::free(memory);
#endif
}
} // namespace

void* operator new(std::size_t size)
{
    return allocate(size);
}

void* operator new[](std::size_t size)
{
    return allocate(size);
}

void* operator new(std::size_t size, const std::nothrow_t& /*tag*/) noexcept
{
    try
    {
        return allocate(size);
    }
    catch (const std::bad_alloc&)
    {
        return nullptr;
    }
}

void* operator new[](std::size_t size, const std::nothrow_t& tag) noexcept
{
    return operator new(size, tag);
}

void* operator new(std::size_t size, std::align_val_t alignment)
{
    return allocateAligned(size, alignment);
}

void* operator new[](std::size_t size, std::align_val_t alignment)
{
    return allocateAligned(size, alignment);
}

void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t& /*tag*/) noexcept
{
    try
    {
        return allocateAligned(size, alignment);
    }
    catch (const std::bad_alloc&)
    {
        return nullptr;
    }
}

void* operator new[](std::size_t size, std::align_val_t alignment, const std::nothrow_t& tag) noexcept
{
    return operator new(size, alignment, tag);
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t /*size*/) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory, std::size_t /*size*/) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, const std::nothrow_t& /*tag*/) noexcept
{
    std::free(memory);
}

void operator delete[](void* memory, const std::nothrow_t& /*tag*/) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::align_val_t /*alignment*/) noexcept
{
    freeAligned(memory);
}

void operator delete[](void* memory, std::align_val_t /*alignment*/) noexcept
{
    freeAligned(memory);
}

void operator delete(void* memory, std::size_t /*size*/, std::align_val_t /*alignment*/) noexcept
{
    freeAligned(memory);
}

void operator delete[](void* memory, std::size_t /*size*/, std::align_val_t /*alignment*/) noexcept
{
    freeAligned(memory);
}

void operator delete(void* memory, std::align_val_t /*alignment*/, const std::nothrow_t& /*tag*/) noexcept
{
    freeAligned(memory);
}

void operator delete[](void* memory, std::align_val_t /*alignment*/, const std::nothrow_t& /*tag*/) noexcept
{
    freeAligned(memory);
}
// NOLINTEND(cppcoreguidelines-no-malloc,cppcoreguidelines-avoid-non-const-global-variables,readability-inconsistent-declaration-parameter-name)

namespace beatrix::test
{
RealtimeGuard::RealtimeGuard() : start(allocationCount)
{
    ++activeGuards;
}

RealtimeGuard::~RealtimeGuard()
{
    --activeGuards;
}

int RealtimeGuard::allocations() const
{
    return allocationCount - start;
}
} // namespace beatrix::test
