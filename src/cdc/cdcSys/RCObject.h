#pragma once

#ifndef CDC_RCOBJECT_H
#define CDC_RCOBJECT_H

#include "cdc/cdcSys/Allocator.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

// Size: 0x02 bytes (TI: 0x11c5)
struct HandleOwner {
    /* 0x00 */ uint16_t m_handle;

    HandleOwner() : m_handle(0) {}
};
static_assert(sizeof(HandleOwner) == 0x02, "cdc::HandleOwner size mismatch");

// Size: 0x08 bytes (TI: 0x1268 / HandleData<T>)
template <typename T>
struct HandleData {
    /* 0x00 */ T* ptr;
    /* 0x04 */ int refCount;
};
static_assert(sizeof(HandleData<void>) == 0x08, "cdc::HandleData size mismatch");

// Size: 0x04 bytes (TI: 0x5147 / Handle<T>)
template <typename T>
struct Handle {
    /* 0x00 */ HandleData<T>* data;
};
static_assert(sizeof(Handle<void>) == 0x04, "cdc::Handle size mismatch");

// Size: 0x08 bytes (TI: 0x12ba)
class RCObject {
public:
    void* operator new(size_t size)
    {
        return Alloc::Default()->Alloc(static_cast<unsigned int>(size), kMemTagDefault);
    }

    void operator delete(void* ptr)
    {
        if (ptr != nullptr) {
            Alloc::Default()->Free(ptr);
        }
    }

    RCObject() : m_refCount(0), m_handle() {}

    // 0x005dbaf0 (PDB: 0x005de600 / ??1RCObject@cdc@@MAE@XZ)
    virtual ~RCObject()
    {
        if (m_handle.m_handle != 0) {
            // Retail clears HandleTable entry at g_handleTable[m_handle.m_handle] when handles exist.
            m_handle.m_handle = 0;
        }
    }

    // 0x00ec8000 (PDB: 0x00eca940 / ?Remove@RCObject@cdc@@MAEXXZ)
    virtual void Remove()
    {
        delete this;
    }

    void AddReference()
    {
        ++m_refCount;
    }

    // 0x005e3180 (PDB)
    void RemReference()
    {
        --m_refCount;
        if (m_refCount == 0) {
            Remove();
        }
    }

    uint16_t GetRefCount() const { return m_refCount; }
    HandleOwner GetHandleData() const { return m_handle; }

    /* 0x04 */ uint16_t m_refCount;
    /* 0x06 */ HandleOwner m_handle;
};

static_assert(sizeof(RCObject) == 0x08, "cdc::RCObject size mismatch");

// Size: 0x04 bytes (TI: 0x1a4e / RCPtr<T>)
template <typename T>
class RCPtr {
public:
    RCPtr() : m_object(nullptr) {}

    RCPtr(T* ptr) : m_object(ptr)
    {
        if (m_object != nullptr) {
            m_object->AddReference();
        }
    }

    RCPtr(const RCPtr<T>& other) : m_object(other.m_object)
    {
        if (m_object != nullptr) {
            m_object->AddReference();
        }
    }

    ~RCPtr()
    {
        if (m_object != nullptr) {
            T* old = m_object;
            m_object = nullptr;
            old->RemReference();
        }
    }

    RCPtr<T>& operator=(const RCPtr<T>& other)
    {
        return operator=(other.m_object);
    }

    RCPtr<T>& operator=(T* ptr)
    {
        if (ptr != nullptr) {
            ptr->AddReference();
        }
        T* old = m_object;
        m_object = ptr;
        if (old != nullptr) {
            old->RemReference();
        }
        return *this;
    }

    T* Get() const { return m_object; }
    operator T*() const { return m_object; }
    T* operator->() const { return m_object; }
    T& operator*() const { return *m_object; }

    void Swap(RCPtr<T>& other)
    {
        T* tmp = m_object;
        m_object = other.m_object;
        other.m_object = tmp;
    }

private:
    /* 0x00 */ T* m_object;
};

static_assert(sizeof(RCPtr<RCObject>) == 0x04, "cdc::RCPtr size mismatch");

} // namespace cdc

#endif // CDC_RCOBJECT_H
