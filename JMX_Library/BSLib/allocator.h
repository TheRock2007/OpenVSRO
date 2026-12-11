#pragma once

// std::allocator of the game client build (SRO_CLIENT). Included only by BSLib/ClientStl/xmemory,
// which takes the place of the library's <xmemory> on the client include path and renames the
// library's own allocator out of the way.
//
// sro_client's plain std containers allocate through a pooled, locked node allocator: CQue's
// deque, CSynchObject::m_strName, CMassiveMsg's message vector, CIDPool's deque, the narrow
// std::string members of the client records, CGlobalEffectManager's hash_map ... all free through
// 0x40F7B0 (Deallocate of the locked pool, spin lock 0x115E9B4) and allocate through 0x406700.
// The same shared source compiled for the servers uses the library's std::allocator (operator
// new / delete), so the client build's std::allocator itself is the pooled one: the class keeps
// its name (no allocator type of another name appears in any client RTTI name) and the shape of
// the library's allocator; allocate is the library's _Allocate with the pool in place of operator
// new (instances 0x40FFC0 for char, 0x445580 for 4-byte elements), deallocate passes the byte
// size to the pool (0x445FC0). The unlocked twin is std::allocator_nonthread
// (BSLib/allocator_nonthread.h).

#include <new>
#include <malloc.h>

#include "BSLib/PoolAlloc.h"

#ifdef SRO_CLIENT
#define BSLIB_POOLED_ALLOCATOR_DEFINED 1

_STD_BEGIN

template<class _Ty>
class allocator
#if _MSC_VER < 1900
    : public _Allocator_base<_Ty>
#endif
{
public:
#if _MSC_VER >= 1900
    typedef _Ty value_type;
#else
    typedef _Allocator_base<_Ty> _Mybase;
    typedef typename _Mybase::value_type value_type;
#endif
    typedef value_type* pointer;
    typedef value_type& reference;
    typedef const value_type* const_pointer;
    typedef const value_type& const_reference;

    typedef size_t size_type;
    typedef ptrdiff_t difference_type;

    template<class _Other>
    struct rebind
    {
        typedef allocator<_Other> other;
    };

    pointer address(reference _Val) const
    {
        return &_Val;
    }

    const_pointer address(const_reference _Val) const
    {
        return &_Val;
    }

    allocator() throw()
    {
    }

    allocator(const allocator<_Ty>&) throw()
    {
    }

    template<class _Other>
    allocator(const allocator<_Other>&) throw()
    {
    }

    template<class _Other>
    allocator<_Ty>& operator=(const allocator<_Other>&)
    {
        return *this;
    }

    // 0x445FC0 (4-byte elements)
    void deallocate(pointer _Ptr, size_type _Count)
    {
        if (!_Ptr) return;
        if (__alignof(_Ty) > (sizeof(void*) == 8 ? 16 : 8))
            _aligned_free(_Ptr);
        else
            CPoolAlloc<true>::Deallocate(_Ptr, _Count * sizeof(_Ty));
    }

    // 0x40FFC0 (char), 0x445580 (4-byte elements)
    pointer allocate(size_type _Count)
    {
        if (_Count <= 0)
        {
            _Count = 0;
        }
        else if (((size_t)(-1) / _Count) < sizeof(_Ty))
        {
            throw bad_alloc();
        }
        void* result = __alignof(_Ty) > (sizeof(void*) == 8 ? 16 : 8)
            ? _aligned_malloc(_Count * sizeof(_Ty), __alignof(_Ty))
            : CPoolAlloc<true>::Allocate(_Count * sizeof(_Ty));
        if (!result) throw std::bad_alloc();
        return static_cast<pointer>(result);
    }

    pointer allocate(size_type _Count, const void*)
    {
        return allocate(_Count);
    }

    void construct(pointer _Ptr, const _Ty& _Val)
    {
        ::new (static_cast<void*>(_Ptr)) _Ty(_Val);
    }

    void destroy(pointer _Ptr)
    {
        _Ptr->~_Ty();
    }

    size_t max_size() const throw()
    {
        size_t _Count = (size_t)(-1) / sizeof(_Ty);
        return 0 < _Count ? _Count : 1;
    }
};

template<class _Ty, class _Other>
inline bool operator==(const allocator<_Ty>&, const allocator<_Other>&) throw()
{
    return true;
}

template<class _Ty, class _Other>
inline bool operator!=(const allocator<_Ty>&, const allocator<_Other>&) throw()
{
    return false;
}

template<>
class allocator<void>
{
public:
    typedef void _Ty;
    typedef _Ty* pointer;
    typedef const _Ty* const_pointer;
    typedef _Ty value_type;

    template<class _Other>
    struct rebind
    {
        typedef allocator<_Other> other;
    };

    allocator() throw()
    {
    }

    allocator(const allocator<_Ty>&) throw()
    {
    }

    template<class _Other>
    allocator(const allocator<_Other>&) throw()
    {
    }

    template<class _Other>
    allocator<_Ty>& operator=(const allocator<_Other>&)
    {
        return *this;
    }
};

#if _MSC_VER >= 1900
// Retain the pooled allocator when the modern STL rebinds container element types.
template<class T>
struct _Is_default_allocator<allocator<T>, void> : false_type {};
template<class T>
struct allocator_traits<allocator<T>> : _Normal_allocator_traits<allocator<T>> {};
#endif

_STD_END

#endif // SRO_CLIENT
