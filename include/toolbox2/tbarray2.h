// TBArray<T> (header-only template; layout per docs/agents/toolbox1.md).
#ifndef TBARRAY2_H
#define TBARRAY2_H

#include <string.h>
#include <stdlib.h>

bool TBAssert(bool failed, const char* fmt, ...);   // 0x0043b3a0 (retail: returns `failed`)

template <class T>
class TBArray {
public:
    TBArray(int blockSize)
    {
        memset(this, 0, sizeof(*this));
        m_blockSize = blockSize;
        m_flags = 4;
    }

    ~TBArray()
    {
        if (!(m_flags & 2))
            Reset();
        else if (m_flags & 1) {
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

    bool Resize(int n)
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Resize - Array is read only")
            && !TBAssert(m_data && !(m_flags & 1), "TBArray::Resize - Don't own array, cannot realloc")
            && !TBAssert(m_blockSize == 0, "TBArray::Resize - Block size is 0")) {
            bool ok = false;
            if (n > 0) {
                int blocks = n / m_blockSize;
                if (n % m_blockSize)
                    blocks++;
                int size = m_blockSize * blocks * sizeof(T);
                T* p;
                if (m_data)
                    p = (T*)realloc(m_data, size);
                else
                    p = (T*)malloc(size);
                if (p) {
                    int extra = size - m_alloc * sizeof(T);
                    if ((m_flags & 4) && extra > 0)
                        memset(&p[m_alloc], 0, extra);
                    m_data = p;
                    m_alloc = blocks * m_blockSize;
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
            m_alloc = 0;
            m_count = 0;
            m_flags = 0;
        }
    }

#ifdef TBARRAY_OUTLINE_INCDEC
    // Units that call these out of line (tbilistbox.cpp) see only the declarations.
    void Increment();
    void Decrement();

#else
    void Increment()
    {
        if (TBAssert((m_flags >> 1) & 1, "TBArray::Increment - Array is read only"))
            return;
        if (++m_count > m_alloc)
            Resize(m_count);
        if (m_flags & 4)
            memset(&m_data[m_count - 1], 0, sizeof(T));
        if (m_destroy)
            m_destroy(&m_data[m_count - 1], true);
    }

    void Decrement()
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Decrement - Array is read only") && m_count > 0) {
            if (m_destroy)
                m_destroy(&m_data[m_count - 1], false);
            if (m_flags & 4)
                memset(&m_data[m_count - 1], 0, sizeof(T));
            m_count--;
        }
    }
#endif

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

    void SetSize(int n)
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::SetSize - Array is read only")) {
            if (n > m_alloc)
                Resize(n);
            while (m_count < n)
                Increment();
            while (m_count > n)
                Decrement();
        }
    }

    void Insert(int i, const T& e)
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Insert - Array is read only")
            && !TBAssert(i < 0 || i > m_count, "TBArray::Insert - Index out of range")) {
            if (++m_count > m_alloc)
                Resize(m_count);
            memmove(&m_data[i + 1], &m_data[i], (m_count - (i + 1)) * sizeof(T));
            m_data[i] = e;
        }
    }

    void Remove(int i)
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Remove - Array is read only")
            && !TBAssert(i < 0 || i >= m_count, "TBArray::Insert - Index out of range")) {
            if (m_destroy)
                m_destroy(&m_data[i], false);
            memmove(&m_data[i], &m_data[i + 1], (m_count - (i + 1)) * sizeof(T));
            if (m_flags & 4)
                memset(&m_data[m_count - 1], 0, sizeof(T));
            m_count--;
        }
    }

    void Sort()
    {
        if (!TBAssert((m_flags >> 1) & 1, "TBArray::Sort - Array is read only")
            && !TBAssert(m_compare == 0, "TBArray::Sort - No compare function available")
            && m_count > 1)
            qsort(m_data, m_count, sizeof(T), m_compare);
    }

    unsigned int m_flags;   // +0x00 1 owns buffer, 2 read only, 4 zero-fill
    int m_count;            // +0x04
    int m_alloc;            // +0x08 allocated elements
    int m_blockSize;        // +0x0c grow granularity (elements)
    T* m_data;              // +0x10
    void (__fastcall* m_destroy)(T* elem, bool create); // +0x14 (true from Increment)
    int (__cdecl* m_compare)(const void*, const void*); // +0x18 (Sort)
};

// List-box column (TBIListBox +0xa0).
struct TBListColumn {
    int width;
    unsigned int flags;    // 2: hidden
};

// TBIStringListBox item (+0x104).
struct TBListString {
    unsigned int flags;    // +0x00
    char* text;            // +0x04
    int data;              // +0x08
    int height;            // +0x0c
};

#endif
