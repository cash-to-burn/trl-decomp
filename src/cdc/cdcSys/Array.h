#pragma once

#ifndef CDC_ARRAY_H
#define CDC_ARRAY_H

#include <cstdint>
#include <cstdlib>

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
    uint32_t size;     // +0x00
    uint32_t capacity; // +0x04
    T* data;           // +0x08

    Array() : size(0), capacity(0), data(nullptr) {}

    ~Array()
    {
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
            newData[i] = data[i];
        }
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
            data[size] = val;
        }
        ++size;
    }
};

static_assert(sizeof(Array<void*>) == 0x0c, "cdc::Array size mismatch");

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
