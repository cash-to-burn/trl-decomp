#pragma once

#ifndef CDC_ARRAY_H
#define CDC_ARRAY_H

#include <cstdint>
#include <cstdlib>
#include <new>

namespace cdc {

// Lightweight pair matching PDB cdc::Pair<T1, T2>
template <typename T1, typename T2>
struct Pair {
    T1 first;
    T2 second;

    Pair() = default;
    Pair(const T1& a, const T2& b) : first(a), second(b) {}
};

// Lightweight dynamic array matching PDB cdc::ArrayImpl / cdc::Array<T> (size: 0x0c)
template <typename T>
struct Array {
    typedef T value_type;
    uint32_t size;     // +0x00
    uint32_t capacity; // +0x04
    T* data;           // +0x08

    Array() : size(0), capacity(0), data(nullptr) {}

    ~Array()
    {
        DestroyRange(data, data + size);
        if (capacity != 0) {
            std::free(data);
        }
    }

    T& operator[](uint32_t idx) { return data[idx]; }
    const T& operator[](uint32_t idx) const { return data[idx]; }

    // 0x00415e90 (ArrayImpl::reserve)
    void reserve(uint32_t newCap)
    {
        if (newCap <= capacity) {
            return;
        }
        T* newData = static_cast<T*>(std::malloc(newCap * sizeof(T)));
        for (uint32_t i = 0; i < size; ++i) {
            new (static_cast<void*>(newData + i)) T(data[i]);
        }
        DestroyRange(data, data + size);
        if (capacity != 0) {
            std::free(data);
        }
        capacity = newCap;
        data = newData;
    }

    void push_back(const T& val)
    {
        if (size == capacity) {
            const uint32_t newCap = (capacity > 0) ? (capacity * 2) : 1;
            reserve(newCap);
        }
        if (data != nullptr) {
            new (static_cast<void*>(data + size)) T(val);
        }
        ++size;
    }

    T* begin() { return data; }
    T* end() { return data + size; }
    const T* begin() const { return data; }
    const T* end() const { return data + size; }

    void clear()
    {
        DestroyRange(data, data + size);
        size = 0;
    }

    void resize(uint32_t newSize, const T& fill = T())
    {
        if (newSize > size) {
            if (newSize > capacity) {
                reserve(newSize);
            }
            for (uint32_t i = size; i < newSize; ++i) {
                new (static_cast<void*>(data + i)) T(fill);
            }
        } else if (newSize < size) {
            DestroyRange(data + newSize, data + size);
        }
        size = newSize;
    }

    T* erase(T* first, T* last)
    {
        const uint32_t count = static_cast<uint32_t>(last - first);
        if (count == 0) {
            return first;
        }
        T* oldEnd = data + size;
        T* dst = first;
        for (T* src = last; src != oldEnd; ++src, ++dst) {
            *dst = *src;
        }
        DestroyRange(dst, oldEnd);
        size -= count;
        return first;
    }

    // 0x00433ea0 (PDB: 0x004351e0 / ?insert@?$ArrayImpl@...@@QAEPAU...@@PAU...@@PBU...@@1@Z)
    T* insert(T* pos, const T* first, const T* last)
    {
        const uint32_t count = static_cast<uint32_t>(last - first);
        if (count == 0) {
            return pos;
        }
        const uint32_t index = (data != nullptr) ? static_cast<uint32_t>(pos - data) : 0u;
        const uint32_t newSize = size + count;
        if (newSize > capacity) {
            uint32_t newCap = (capacity > 0) ? (capacity * 2) : 1;
            if (newCap < newSize) {
                newCap = newSize;
            }
            T* newData = static_cast<T*>(std::malloc(newCap * sizeof(T)));
            for (uint32_t i = 0; i < index; ++i) {
                new (static_cast<void*>(newData + i)) T(data[i]);
            }
            for (uint32_t i = 0; i < count; ++i) {
                new (static_cast<void*>(newData + index + i)) T(first[i]);
            }
            for (uint32_t i = index; i < size; ++i) {
                new (static_cast<void*>(newData + i + count)) T(data[i]);
            }
            DestroyRange(data, data + size);
            if (capacity != 0) {
                std::free(data);
            }
            data = newData;
            capacity = newCap;
            size = newSize;
            return data + index;
        }
        for (uint32_t i = size; i > index; --i) {
            const uint32_t dstIdx = i + count - 1;
            if (dstIdx >= size) {
                new (static_cast<void*>(data + dstIdx)) T(data[i - 1]);
            } else {
                data[dstIdx] = data[i - 1];
            }
        }
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t dstIdx = index + i;
            if (dstIdx >= size) {
                new (static_cast<void*>(data + dstIdx)) T(first[i]);
            } else {
                data[dstIdx] = first[i];
            }
        }
        size = newSize;
        return data + index;
    }

private:
    static void DestroyRange(T* first, T* last)
    {
        for (T* p = first; p != last; ++p) {
            p->~T();
        }
    }
};

static_assert(sizeof(Array<void*>) == 0x0c, "cdc::Array size mismatch");

// Cursor matching PDB cdc::ConstCursor<Container> (size: 0x0c)
template <typename Container>
struct ConstCursor {
    typedef typename Container::value_type value_type;
    /* 0x00 */ const Container* m_container;
    /* 0x04 */ const value_type* m_cur;
    /* 0x08 */ const value_type* m_end;

    ConstCursor() : m_container(nullptr), m_cur(nullptr), m_end(nullptr) {}
    explicit ConstCursor(const Container& c)
        : m_container(&c), m_cur(c.begin()), m_end(c.end())
    {
    }

    bool AtEnd() const { return m_cur == m_end; }
    ConstCursor& operator++() { ++m_cur; return *this; }
    const value_type& operator*() const { return *m_cur; }
};

// Cursor matching PDB cdc::Cursor<Container> (size: 0x0c)
template <typename Container>
struct Cursor {
    typedef typename Container::value_type value_type;
    /* 0x00 */ Container* m_container;
    /* 0x04 */ value_type* m_cur;
    /* 0x08 */ value_type* m_end;

    Cursor() : m_container(nullptr), m_cur(nullptr), m_end(nullptr) {}
    explicit Cursor(Container& c)
        : m_container(&c), m_cur(c.begin()), m_end(c.end())
    {
    }

    bool AtEnd() const { return m_cur == m_end; }
    Cursor& operator++() { ++m_cur; return *this; }
    value_type& operator*() const { return *m_cur; }

    // 0x005e5100 (PDB: 0x005e7e90)
    void Erase()
    {
        m_cur = m_container->erase(m_cur, m_cur + 1);
        m_end = m_container->end();
    }
};

static_assert(sizeof(ConstCursor<Array<void*>>) == 0x0c, "cdc::ConstCursor size mismatch");
static_assert(sizeof(Cursor<Array<void*>>) == 0x0c, "cdc::Cursor size mismatch");

// Sorted associative map backed by cdc::Array<cdc::Pair<K, V>> (size: 0x0c)
template <typename K, typename V>
struct ArrayMap {
    typedef Pair<K, V> value_type;
    Array<value_type> m_cont;

    value_type* begin() { return m_cont.begin(); }
    value_type* end() { return m_cont.end(); }
    const value_type* begin() const { return m_cont.begin(); }
    const value_type* end() const { return m_cont.end(); }
    void clear() { m_cont.clear(); }

    uint32_t lower_bound_index(const K& key) const
    {
        uint32_t lo = 0;
        uint32_t hi = m_cont.size;
        while (lo < hi) {
            const uint32_t mid = lo + ((hi - lo) >> 1);
            if (m_cont.data[mid].first < key) {
                lo = mid + 1;
            } else if (key < m_cont.data[mid].first) {
                hi = mid;
            } else {
                return mid;
            }
        }
        return lo;
    }

    value_type* find(const K& key)
    {
        const uint32_t idx = lower_bound_index(key);
        if (idx < m_cont.size && m_cont.data[idx].first == key) {
            return m_cont.data + idx;
        }
        return m_cont.end();
    }

    V& operator[](const K& key)
    {
        const uint32_t idx = lower_bound_index(key);
        if (idx < m_cont.size && m_cont.data[idx].first == key) {
            return m_cont.data[idx].second;
        }
        value_type entry;
        entry.first = key;
        value_type* inserted = m_cont.insert(m_cont.data + idx, &entry, &entry + 1);
        return inserted->second;
    }
};

static_assert(sizeof(ArrayMap<int, int>) == 0x0c, "cdc::ArrayMap size mismatch");

// Fixed-capacity inline array matching PDB cdc::FixedArray<T, N>
// Layout: T m_data[N] followed by uint32_t m_size.
template <typename T, uint32_t N>
struct FixedArray {
    T m_data[N];
    uint32_t m_size;

    FixedArray() : m_size(0) {}

    uint32_t size() const { return m_size; }
    T* begin() { return m_data; }
    T* end() { return m_data + m_size; }
    const T* begin() const { return m_data; }
    const T* end() const { return m_data + m_size; }
    T& operator[](uint32_t idx) { return m_data[idx]; }
    const T& operator[](uint32_t idx) const { return m_data[idx]; }

    void push_back(const T& val)
    {
        m_data[m_size++] = val;
    }

    void pop_back()
    {
        --m_size;
        m_data[m_size] = T();
    }

    void clear()
    {
        for (uint32_t i = 0; i < m_size; ++i) {
            m_data[i] = T();
        }
        m_size = 0;
    }

    // 0x005d6220 (PDB: 0x005d8d40 / ?erase@?$FixedArray@F$0BA@@cdc@@QAEPAFPAF0@Z)
    T* erase(T* first, T* last)
    {
        const uint32_t count = static_cast<uint32_t>(last - first);
        const uint32_t newSize = m_size - count;
        T* oldEnd = m_data + m_size;
        T* dst = first;
        for (T* src = last; src != oldEnd; ++src, ++dst) {
            *dst = *src;
        }
        for (T* p = m_data + newSize; p != oldEnd; ++p) {
            *p = T();
        }
        m_size = newSize;
        return first;
    }
};

static_assert(sizeof(FixedArray<int16_t, 16>) == 0x24, "cdc::FixedArray<int16_t, 16> size mismatch");
static_assert(sizeof(FixedArray<int16_t, 64>) == 0x84, "cdc::FixedArray<int16_t, 64> size mismatch");

} // namespace cdc

#endif // CDC_ARRAY_H
