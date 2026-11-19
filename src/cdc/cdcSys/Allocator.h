#pragma once

#ifndef CDC_ALLOCATOR_H
#define CDC_ALLOCATOR_H

#include <cstddef>
#include <cstdint>

namespace cdc {

enum MemTag {
    kMemTagDefault = 0,
};

// Size: 0x10 bytes (TI: 0x1139)
class Allocator {
public:
    struct Overhead;

    virtual ~Allocator() {}
    virtual int GetType() const = 0;
    virtual unsigned int GetAlignment() const = 0;
    virtual unsigned int MaxAllocSize() const = 0;
    virtual unsigned int GetPoolSize() const = 0;
    virtual void GetOverhead(Overhead& out) const = 0;
    virtual bool InAddressSpace(const void* ptr) const = 0;
    virtual bool IsAllocation(const void* ptr) const = 0;
    virtual bool IsAllocated(const void* ptr) const;
    virtual unsigned int PtrSize(const void* ptr) const = 0;
    virtual bool CheckMemoryCorruption(void* ptr);
    virtual bool CheckMemoryCorruption();
    virtual bool CheckMemoryLeaks();
    virtual void* Alloc(unsigned int size, MemTag tag) = 0;
    virtual void Free(void* ptr) = 0;
    virtual bool IsEmpty() const = 0;
    virtual void* GetContext(void* ptr) const = 0;
    virtual void* GetPtr(void* ctx) const = 0;

    /* 0x04 */ const char* m_name;
    /* 0x08 */ Allocator* m_next;
    /* 0x0c */ Allocator* m_prev;
};

// Size: 0x28 bytes (TI: 0x62a3)
class FixedAllocator : public Allocator {
public:
    struct Block;
    struct FreeNode;

    ~FixedAllocator() override;                                              // 0x005d9d70 (PDB: 0x005dc8b0)
    int GetType() const override;                                            // 0x005e3050 (PDB: 0x005e5b90)
    unsigned int GetAlignment() const override;                              // 0x00ec9640 (PDB: 0x00ecbe40)
    unsigned int MaxAllocSize() const override;                              // 0x0041fa80 (PDB: 0x004209b0)
    unsigned int GetPoolSize() const override;                               // 0x005d9e40 (PDB: 0x005dc980)
    void GetOverhead(Overhead& out) const override;                          // 0x005d9f70 (PDB: 0x005dcab0)
    bool InAddressSpace(const void* ptr) const override;                     // 0x005d9ec0 (PDB: 0x005dca00)
    bool IsAllocation(const void* ptr) const override;                       // 0x005d9f00 (PDB: 0x005dca40)
    unsigned int PtrSize(const void* ptr) const override;                    // 0x005d9eb0 (PDB: 0x005dc9f0)
    void* Alloc(unsigned int size, MemTag tag) override;                     // 0x005da010 (PDB: 0x005dcb50)
    void Free(void* ptr) override;                                           // 0x005da050 (PDB: 0x005dcb90)
    bool IsEmpty() const override;                                           // 0x005da070 (PDB: 0x005dcbb0)
    void* GetContext(void* ptr) const override;
    void* GetPtr(void* ctx) const override;

    /* 0x10 */ unsigned int m_headerSize;
    /* 0x14 */ unsigned int m_align;
    /* 0x18 */ unsigned int m_allocSize;
    /* 0x1c */ unsigned int m_growCount;
    /* 0x20 */ Block* m_blocks;
    /* 0x24 */ FreeNode* m_free;
};

class Alloc {
public:
    static bool s_initialized;        // 0x01159cf4
    static Allocator* s_defAllocator; // 0x01159cfc (PDB: 0x0115fcf4)

    static void Init();               // 0x005d9a00 (PDB: 0x005dc540)

    static inline Allocator* Default()
    {
        if (!s_initialized) {
            Init();
        }
        return s_defAllocator;
    }
};

template <unsigned int NodeSize>
struct ListAlloc {
    static Allocator* s_alloc; // e.g. ListAlloc<16>::s_alloc at 0x00f48944 (PDB: 0x00f4ac94)
};

// Circular sentinel doubly-linked list matching PDB cdc::List<T> (size: 0x04)
template <typename T>
class List {
public:
    struct Node {
        Node* m_next; // +0x00
        Node* m_prev; // +0x04
        T     m_data; // +0x08
    };

    /* 0x00 */ Node* m_head;

    List() : m_head(nullptr) {}

    ~List()
    {
        Destruct();
    }

    // 0x0046a5c0 (PDB: 0x0046bf70 / ?Destruct@?$List@UStateNode@StateMachine@@@cdc@@QAEXXZ)
    void Destruct()
    {
        if (!m_head) {
            return;
        }
        Node* cur = m_head->m_next;
        while (cur != m_head) {
            Node* next = cur->m_next;
            ListAlloc<sizeof(Node)>::s_alloc->Free(cur);
            cur = next;
        }
        ListAlloc<sizeof(Node)>::s_alloc->Free(m_head);
        m_head = nullptr;
    }

    // 0x005f3320 (PDB: 0x005f6150 / ?push_back@?$List@UStateNode@StateMachine@@@cdc@@QAEXABUStateNode@StateMachine@@@Z)
    void push_back(const T& value)
    {
        Node* node = static_cast<Node*>(ListAlloc<sizeof(Node)>::s_alloc->Alloc(sizeof(Node), kMemTagDefault));
        if (node) {
            node->m_data = value;
        }
        if (!m_head) {
            m_head = static_cast<Node*>(ListAlloc<sizeof(Node)>::s_alloc->Alloc(sizeof(Node), kMemTagDefault));
            node->m_prev = m_head;
            m_head->m_next = node;
            node->m_next = m_head;
            m_head->m_prev = node;
        } else {
            node->m_prev = m_head->m_prev;
            m_head->m_prev->m_next = node;
            node->m_next = m_head;
            m_head->m_prev = node;
        }
    }

    T& front()
    {
        return m_head->m_next->m_data;
    }

    void pop_front()
    {
        Node* frontNode = m_head->m_next;
        if (frontNode->m_next == m_head) {
            ListAlloc<sizeof(Node)>::s_alloc->Free(m_head);
            m_head = nullptr;
        } else {
            m_head->m_next = frontNode->m_next;
            frontNode->m_next->m_prev = m_head;
        }
        ListAlloc<sizeof(Node)>::s_alloc->Free(frontNode);
    }
};

static_assert(sizeof(Allocator) == 0x10, "cdc::Allocator size mismatch");
static_assert(sizeof(FixedAllocator) == 0x28, "cdc::FixedAllocator size mismatch");

} // namespace cdc

#endif // CDC_ALLOCATOR_H
