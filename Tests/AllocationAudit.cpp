#include <cstddef>
#include <cstdlib>
#include <new>
thread_local bool auditAudioAllocations=false;
thread_local std::size_t audioAllocations=0;
extern "C" {
void* __real_malloc(std::size_t);
void* __real_calloc(std::size_t,std::size_t);
void* __real_realloc(void*,std::size_t);
void* __wrap_malloc(std::size_t n) { if(auditAudioAllocations)++audioAllocations;return __real_malloc(n); }
void* __wrap_calloc(std::size_t n,std::size_t size) { if(auditAudioAllocations)++audioAllocations;return __real_calloc(n,size); }
void* __wrap_realloc(void* p,std::size_t n) { if(auditAudioAllocations)++audioAllocations;return __real_realloc(p,n); }
}
void* operator new(std::size_t n) { if(auditAudioAllocations)++audioAllocations;if(auto* p=__real_malloc(n?n:1))return p;throw std::bad_alloc(); }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p,std::size_t) noexcept { std::free(p); }
void operator delete[](void* p,std::size_t) noexcept { std::free(p); }
