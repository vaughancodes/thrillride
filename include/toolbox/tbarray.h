// TBArray<T>: growable array (header-only template; most members are inlined at use sites).
// Same layout/names as toolbox2's view in include/toolbox2/tbarray2.h.
#ifndef TOOLBOX_TBARRAY_H
#define TOOLBOX_TBARRAY_H

#include <stdlib.h>
#include <string.h>
#include "toolbox/tbextern.h"

template <class T>
class TBArray {
public:
    TBArray() {}
    TBArray(int blockSize) { Init(blockSize); }   // TBIEditButton::m_text (Init stays a call)

    // Not a real constructor (it returns nothing): containers call it from their own ctors.
    // Defined in src/toolbox/tbarray.cpp only (explicitly instantiated there), so other TUs
    // call it out of line (TBIEditButton ctor).
    void Init(int blockSize);

    // Free storage when owned (or Reset when writable).
    ~TBArray()
    {
        if (!(m_flags & 2)) {
            Reset();
        } else if (m_flags & 1) {
            if (m_data)
                free(m_data);
            m_data = 0;
        }
    }

    T& operator[](int i)
    {
        TBAssert(i < 0 || i >= m_count, "TBArray::operator[] - Index is invalid");
        return m_data[i];
    }

    int GetCount() { return m_count; }

    // Pointer to the first element, 0 when empty.
    T* GetData() { return m_count ? &(*this)[0] : 0; }

    bool Resize(int n)
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Resize - Array is read only")
            && !TBAssert(m_data && !(m_flags & 1), "TBArray::Resize - Don't own array, cannot realloc")
            && !TBAssert(m_blockSize == 0, "TBArray::Resize - Block size is 0")) {
            bool ok = false;
            if (n > 0) {
                int blocks = (int)(n * sizeof(T)) / m_blockSize;
                if ((int)(n * sizeof(T)) % m_blockSize)
                    blocks++;
                int size = m_blockSize * blocks;
                T* p;
                if (m_data)
                    p = (T*)realloc(m_data, size);
                else
                    p = (T*)malloc(size);
                if (p) {
                    int grow = size - m_allocBytes;
                    if ((m_flags & 4) && grow > 0)
                        memset((char*)p + m_allocBytes, 0, grow);
                    m_data = p;
                    m_allocBytes = m_blockSize * blocks;
                    m_flags |= 1;
                    ok = true;
                }
            }
            if (!ok)
                Reset();
            return ok;
        }
        return false;
    }

    void Reset()
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Reset - Array is read only")) {
            Clear();
            if ((m_flags & 1) && m_data)
                free(m_data);
            m_data = 0;
            m_allocBytes = 0;
            m_count = 0;
            m_flags = 0;
        }
    }

    __forceinline void Increment()
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Increment - Array is read only")) {
            if (++m_count > m_allocBytes)
                Resize(m_count);
            if (m_flags & 4)
                memset(&m_data[m_count - 1], 0, sizeof(T));
            if (m_destroy)
                m_destroy(&m_data[m_count - 1], true);
        }
    }

    void SetSize(int n)
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::SetSize - Array is read only")) {
            if (n > m_allocBytes)
                Resize(n);
            while (m_count < n)
                Increment();
            while (m_count > n)
                Decrement();
        }
    }

    void Decrement()
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Decrement - Array is read only")) {
            if (m_count > 0) {
                if (m_destroy)
                    m_destroy(&m_data[m_count - 1], false);
                if (m_flags & 4)
                    memset(&m_data[m_count - 1], 0, sizeof(T));
                m_count--;
            }
        }
    }

    void Remove(int i)
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Remove - Array is read only")
            && !TBAssert(i < 0 || i >= m_count, "TBArray::Remove - Index out of range")) {
            if (m_destroy)
                m_destroy(&m_data[i], false);
            memmove(&m_data[i], &m_data[i + 1], (m_count - i - 1) * sizeof(T));
            if (m_flags & 4)
                memset(&m_data[m_count - 1], 0, sizeof(T));
            m_count--;
        }
    }

    void Clear()
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Clear - Array is read only")) {
            while (m_destroy && m_count)
                Decrement();
            if (m_count && (m_flags & 4))
                memset(m_data, 0, m_count * sizeof(T));
            m_count = 0;
        }
    }

    unsigned int m_flags;   // +0x00 1 owns buffer, 2 read only, 4 zero-fill
    int m_count;            // +0x04
    int m_allocBytes;       // +0x08
    int m_blockSize;        // +0x0c grow granularity in bytes
    T* m_data;              // +0x10
    void (__fastcall* m_destroy)(T* elem, bool); // +0x14
    int m_pad18;            // +0x18 (unused)
};


#endif
