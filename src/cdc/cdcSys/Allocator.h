#pragma once

#ifndef CDC_ALLOCATOR_H
#define CDC_ALLOCATOR_H

#include <cstddef>
#include <cstdint>
#include <new>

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

template <unsigned int NodeSize>
Allocator* ListAlloc<NodeSize>::s_alloc = nullptr;

// Circular sentinel doubly-linked list matching PDB cdc::List<T> (size: 0x04)
template <typename T>
class List {
public:
    struct Node {
        Node* m_next; // +0x00
        Node* m_prev; // +0x04
        T     m_data; // +0x08 (or +0x10 for 16-byte aligned T such as PolySeg)
    };

    class iterator {
    public:
        Node* m_node;

        iterator() : m_node(nullptr) {}
        explicit iterator(Node* node) : m_node(node) {}

        T& operator*() const { return m_node->m_data; }
        T* operator->() const { return &m_node->m_data; }

        iterator& operator++()
        {
            m_node = m_node->m_next;
            return *this;
        }
        iterator operator++(int)
        {
            iterator tmp(*this);
            m_node = m_node->m_next;
            return tmp;
        }
        iterator& operator--()
        {
            m_node = m_node->m_prev;
            return *this;
        }
        iterator operator--(int)
        {
            iterator tmp(*this);
            m_node = m_node->m_prev;
            return tmp;
        }

        bool operator==(const iterator& other) const { return m_node == other.m_node; }
        bool operator!=(const iterator& other) const { return m_node != other.m_node; }
    };

    class const_iterator {
    public:
        const Node* m_node;

        const_iterator() : m_node(nullptr) {}
        explicit const_iterator(const Node* node) : m_node(node) {}
        const_iterator(const iterator& it) : m_node(it.m_node) {}

        const T& operator*() const { return m_node->m_data; }
        const T* operator->() const { return &m_node->m_data; }

        const_iterator& operator++()
        {
            m_node = m_node->m_next;
            return *this;
        }
        const_iterator operator++(int)
        {
            const_iterator tmp(*this);
            m_node = m_node->m_next;
            return tmp;
        }
        const_iterator& operator--()
        {
            m_node = m_node->m_prev;
            return *this;
        }
        const_iterator operator--(int)
        {
            const_iterator tmp(*this);
            m_node = m_node->m_prev;
            return tmp;
        }

        bool operator==(const const_iterator& other) const { return m_node == other.m_node; }
        bool operator!=(const const_iterator& other) const { return m_node != other.m_node; }
    };

    /* 0x00 */ Node* m_head;

    List() : m_head(nullptr) {}

    List(const List& other) : m_head(nullptr)
    {
        for (const_iterator it = other.begin(); it != other.end(); ++it) {
            push_back(*it);
        }
    }

    List& operator=(const List& other)
    {
        if (this != &other) {
            Destruct();
            for (const_iterator it = other.begin(); it != other.end(); ++it) {
                push_back(*it);
            }
        }
        return *this;
    }

    ~List()
    {
        Destruct();
    }

    static Node* AllocRawNode()
    {
        if (ListAlloc<sizeof(Node)>::s_alloc != nullptr) {
            return static_cast<Node*>(ListAlloc<sizeof(Node)>::s_alloc->Alloc(sizeof(Node), kMemTagDefault));
        }
        return static_cast<Node*>(::operator new(sizeof(Node)));
    }

    static void FreeRawNode(Node* node)
    {
        if (ListAlloc<sizeof(Node)>::s_alloc != nullptr) {
            ListAlloc<sizeof(Node)>::s_alloc->Free(node);
        } else {
            ::operator delete(node);
        }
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
            cur->m_data.~T();
            FreeRawNode(cur);
            cur = next;
        }
        FreeRawNode(m_head);
        m_head = nullptr;
    }

    void clear() { Destruct(); }

    bool empty() const { return m_head == nullptr || m_head->m_next == m_head; }

    size_t size() const
    {
        if (!m_head) {
            return 0;
        }
        size_t count = 0;
        for (const Node* cur = m_head->m_next; cur != m_head; cur = cur->m_next) {
            ++count;
        }
        return count;
    }

    iterator begin() { return iterator(m_head ? m_head->m_next : nullptr); }
    iterator end() { return iterator(m_head); }
    const_iterator begin() const { return const_iterator(m_head ? m_head->m_next : nullptr); }
    const_iterator end() const { return const_iterator(m_head); }

    // 0x005f3320 (PDB: 0x005f6150 / ?push_back@?$List@UStateNode@StateMachine@@@cdc@@QAEXABUStateNode@StateMachine@@@Z)
    void push_back(const T& value)
    {
        Node* node = AllocRawNode();
        if (node) {
            new (static_cast<void*>(&node->m_data)) T(value);
        }
        if (!m_head) {
            m_head = AllocRawNode();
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

    iterator insert(iterator pos, const T& value)
    {
        Node* node = AllocRawNode();
        if (node) {
            new (static_cast<void*>(&node->m_data)) T(value);
        }
        if (!m_head) {
            m_head = AllocRawNode();
            node->m_prev = m_head;
            m_head->m_next = node;
            node->m_next = m_head;
            m_head->m_prev = node;
            return iterator(node);
        }
        Node* target = pos.m_node ? pos.m_node : m_head;
        node->m_prev = target->m_prev;
        node->m_next = target;
        target->m_prev->m_next = node;
        target->m_prev = node;
        return iterator(node);
    }

    iterator erase(iterator pos)
    {
        Node* cur = pos.m_node;
        if (!cur || !m_head) {
            return iterator(nullptr);
        }
        Node* next = nullptr;
        if (cur->m_next == cur->m_prev) {
            FreeRawNode(m_head);
            m_head = nullptr;
            next = nullptr;
        } else {
            cur->m_prev->m_next = cur->m_next;
            cur->m_next->m_prev = cur->m_prev;
            next = cur->m_next;
        }
        cur->m_data.~T();
        FreeRawNode(cur);
        return iterator(next);
    }

    // 0x005f5fc0 (PDB: 0x005f8e20 / ?splice@?$List@UPolySeg@cdc@@@cdc@@QAEXViterator@12@AAV12@00@Z)
    void splice(iterator pos, List& other, iterator first, iterator last)
    {
        if (this == &other || first == last) {
            return;
        }
        Node* target = pos.m_node;
        if (!m_head) {
            m_head = AllocRawNode();
            m_head->m_prev = m_head;
            m_head->m_next = m_head;
            target = m_head;
        }
        Node* firstNode = first.m_node;
        Node* lastPrev = last.m_node->m_prev;

        firstNode->m_prev->m_next = lastPrev->m_next;
        lastPrev->m_next->m_prev = firstNode->m_prev;

        target->m_prev->m_next = firstNode;
        firstNode->m_prev = target->m_prev;
        lastPrev->m_next = target;
        target->m_prev = lastPrev;

        if (other.m_head && other.m_head->m_next == other.m_head) {
            FreeRawNode(other.m_head);
            other.m_head = nullptr;
        }
    }

    T& front() { return m_head->m_next->m_data; }
    const T& front() const { return m_head->m_next->m_data; }
    T& back() { return m_head->m_prev->m_data; }
    const T& back() const { return m_head->m_prev->m_data; }

    void pop_front()
    {
        Node* frontNode = m_head->m_next;
        if (frontNode->m_next == m_head) {
            FreeRawNode(m_head);
            m_head = nullptr;
        } else {
            m_head->m_next = frontNode->m_next;
            frontNode->m_next->m_prev = m_head;
        }
        frontNode->m_data.~T();
        FreeRawNode(frontNode);
    }

    void pop_back()
    {
        Node* backNode = m_head->m_prev;
        if (backNode->m_prev == m_head) {
            FreeRawNode(m_head);
            m_head = nullptr;
        } else {
            m_head->m_prev = backNode->m_prev;
            backNode->m_prev->m_next = m_head;
        }
        backNode->m_data.~T();
        FreeRawNode(backNode);
    }
};

static_assert(sizeof(Allocator) == 0x10, "cdc::Allocator size mismatch");
static_assert(sizeof(FixedAllocator) == 0x28, "cdc::FixedAllocator size mismatch");

} // namespace cdc

#endif // CDC_ALLOCATOR_H
