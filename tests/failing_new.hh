// An allocation that fails when a test wants it to, as when memory runs out. To
// be included in one source file of a program: it replaces its operator new.

#ifndef TOPMOD_TESTS_FAILING_NEW_HH
#define TOPMOD_TESTS_FAILING_NEW_HH

#include <atomic>
#include <cstdlib>
#include <new>

namespace failing {

std::atomic<long long> count(0);   // the allocations so far
std::atomic<long long> failAt(0);  // the one that fails, once, or 0

// The n-th allocation from here on fails, and only that one
inline void after(long long n) { failAt = n ? count + n : 0; }
// Whether it has failed. After this, none fails any more.
inline bool happened() { return failAt.exchange(0) < 0; }

inline void* allocate(std::size_t size) {
  long long number = ++count;
  if ( number == failAt.load() ) { failAt = -1; throw std::bad_alloc(); }
  if ( void *p = std::malloc(size ? size : 1) ) return p;
  throw std::bad_alloc();
}

} // namespace failing

void* operator new(std::size_t size) { return failing::allocate(size); }
void* operator new[](std::size_t size) { return failing::allocate(size); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete[](void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t) noexcept { std::free(p); }
void operator delete[](void *p, std::size_t) noexcept { std::free(p); }

#endif
