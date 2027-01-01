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
std::atomic<long long> inUse(0);   // those that aren't freed yet

// The n-th allocation from here on fails, and only that one
inline void after(long long n) { failAt = n ? count + n : 0; }
// Whether it has failed. After this, none fails any more.
inline bool happened() { return failAt.exchange(0) < 0; }

// The containers of a Debug build with MSVC allocate one of these also in functions that are
// noexcept, where a failure ends the program. Those don't fail, and aren't counted.
inline bool canFail(std::size_t size) {
#if defined(_ITERATOR_DEBUG_LEVEL) && _ITERATOR_DEBUG_LEVEL > 0
  return size != sizeof(std::_Container_proxy);
#else
  (void)size;
  return true;
#endif
}

inline void* allocate(std::size_t size) {
  long long number = canFail(size) ? ++count : 0;
  if ( number != 0 && number == failAt.load() ) { failAt = -1; throw std::bad_alloc(); }
  if ( void *p = std::malloc(size ? size : 1) ) { ++inUse; return p; }
  throw std::bad_alloc();
}

inline void* allocateOrNull(std::size_t size) noexcept {
  try { return allocate(size); } catch ( const std::bad_alloc& ) { return nullptr; }
}

inline void release(void *p) noexcept {
  if ( p ) --inUse;
  std::free(p);
}

} // namespace failing

void* operator new(std::size_t size) { return failing::allocate(size); }
void* operator new[](std::size_t size) { return failing::allocate(size); }
// std::stable_sort uses these. AddressSanitizer has its own ones, which don't go with the
// operator delete below.
void* operator new(std::size_t size, const std::nothrow_t&) noexcept { return failing::allocateOrNull(size); }
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept { return failing::allocateOrNull(size); }
void operator delete(void *p) noexcept { failing::release(p); }
void operator delete[](void *p) noexcept { failing::release(p); }
void operator delete(void *p, std::size_t) noexcept { failing::release(p); }
void operator delete[](void *p, std::size_t) noexcept { failing::release(p); }
void operator delete(void *p, const std::nothrow_t&) noexcept { failing::release(p); }
void operator delete[](void *p, const std::nothrow_t&) noexcept { failing::release(p); }

#endif
