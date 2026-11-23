#pragma once

#ifndef CDC_CINE_ENTITY_H
#define CDC_CINE_ENTITY_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>

namespace cdc {

struct AnimInst;
struct AnimMotion;

// Size: 0x04 bytes (TI: 0x5324)
struct CineActor {
    /* 0x00 */ int m_id;

    CineActor() : m_id(-1) {}
    explicit CineActor(int id) : m_id(id) {}
};
static_assert(sizeof(CineActor) == 0x04, "cdc::CineActor size mismatch");

// Size: 0x04 bytes (TI: 0x5434)
class CineEntity {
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

    virtual ~CineEntity() = default;
    virtual const char* GetName() const = 0;

    // 0x005d9840 (PDB: 0x0049a3a0)
    virtual bool Init(const CineActor& actor)
    {
        (void)actor;
        return true;
    }

    // 0x004702f0 (PDB)
    virtual void SyncMatrixWith() {}

    // 0x0044ef80 (PDB: 0x004502a0)
    virtual Matrix GetMatrix() const
    {
        Matrix m;
        m.Identity();
        return m;
    }

    // 0x0044efa0 (PDB: 0x004502c0)
    virtual Vector3 GetPosAtLastCellUpdate() const
    {
        return Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    // 0x0042ef20 (PDB: 0x00412a80)
    virtual AnimInst* GetAnimInst() const { return nullptr; }

    // 0x00613780 (PDB: 0x00450390)
    virtual void UpdateAnimState(float* remainingTime, AnimMotion* motion, void* userData)
    {
        (void)remainingTime;
        (void)motion;
        (void)userData;
    }

    // 0x00613790 (PDB: 0x00450370)
    virtual void UpdateSimAttributes(float simTime) { (void)simTime; }

    // 0x00613790 (PDB: 0x00450370)
    virtual void SetPosition(const Vector3& pos) { (void)pos; }

    // 0x0044efb0 (PDB: 0x004502d0)
    virtual Vector3 GetPosition() const
    {
        return Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    // 0x00613790 (PDB: 0x00450370)
    virtual void SetRotation(const Euler& rot) { (void)rot; }

    // 0x0044efb0 (PDB: 0x004502d0)
    virtual Euler GetRotation() const
    {
        Euler e;
        e.SetZero();
        return e;
    }

    // 0x00613790 (PDB: 0x00450370)
    virtual void SetScale(const Vector3& scale) { (void)scale; }

    // 0x0044f000 (PDB: 0x00450320)
    virtual Vector3 GetScale() const
    {
        return Vector3::Make(1.0f, 1.0f, 1.0f, 1.0f);
    }

    // 0x00613790 (PDB: 0x00450370)
    virtual void Hide(bool hide) { (void)hide; }

    // 0x0042ef30 (PDB: 0x00450380)
    virtual bool IsHidden() const { return false; }
};
static_assert(sizeof(CineEntity) == 0x04, "cdc::CineEntity size mismatch");

// Size: 0x30 bytes (TI: 0x4fed)
class alignas(16) EditCineEntity : public CineEntity {
public:
    // 0x005e26b0 (PDB: 0x005e53e0)
    EditCineEntity();
    // 0x005e2780 (PDB: 0x005e54c0)
    ~EditCineEntity() override = default;

    // 0x00459230 (PDB: 0x0045a8b0)
    void SetPosition(const Vector3& pos) override;
    // 0x005e2710 (PDB: 0x005e5440)
    Vector3 GetPosition() const override;
    // 0x005e2740 (PDB: 0x005e5470)
    void SetRotation(const Euler& rot) override;
    // SecuROM-wrapped in retail; PDB: 0x005e5490
    Euler GetRotation() const override;

    /* 0x10 */ Vector3 m_position;
    /* 0x20 */ Euler m_rotation;
};
static_assert(sizeof(EditCineEntity) == 0x30, "cdc::EditCineEntity size mismatch");

template <typename T>
struct CineEntityCreator {
    static const char* s_name;

    static CineEntity* Create()
    {
        return new T();
    }
};

// Size: 0x40 bytes (TI: 0x5346)
class alignas(16) CineCamera : public EditCineEntity, public CineEntityCreator<CineCamera> {
public:
    static constexpr float kDefaultFOV = 1.3089969158172607f; // 0x00f18494 (~75 deg in rad)

    // 0x005e2760 (PDB: 0x005e54e0)
    CineCamera();
    // 0x005e2780 (PDB: 0x005e54c0)
    ~CineCamera() override = default;

    // 0x005e27a0 (PDB: 0x005e5500)
    const char* GetName() const override;

    void SetFOV(float fov) { m_fov = fov; }
    float GetFOV() const { return m_fov; }

    /* 0x30 */ float m_fov;
};
static_assert(sizeof(CineCamera) == 0x40, "cdc::CineCamera size mismatch");

// Size: 0x08 bytes (TI: 0x5652)
struct CineEntityEntry {
    /* 0x00 */ const char* m_pEntityName;
    /* 0x04 */ CineEntity* (*m_pCreateFunction)();
};
static_assert(sizeof(CineEntityEntry) == 0x08, "cdc::CineEntityEntry size mismatch");

// Size: 0x0c bytes (TI: 0x50b5)
class CineEntityFactory {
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

    CineEntityFactory() = default;
    ~CineEntityFactory() = default;

    // 0x005e27b0 (PDB: 0x005e5510)
    static CineEntityFactory* Create();
    // 0x005e2860 (PDB: 0x005e55c0)
    static void Destroy();

    // 0x005e2800 (PDB: 0x005e5560)
    CineEntity* CreateCineEntityByName(const char* name);
    void AddEntry(const char* name, CineEntity* (*createFn)());

    /* 0x00 */ Array<CineEntityEntry> m_entries;

    static CineEntityFactory* s_pInstance; // 0x0115f9e0
};
static_assert(sizeof(CineEntityFactory) == 0x0c, "cdc::CineEntityFactory size mismatch");

template <typename T>
inline void RegisterCineEntity()
{
    CineEntityFactory::s_pInstance->AddEntry(T::s_name, &T::Create);
}

} // namespace cdc

#endif // CDC_CINE_ENTITY_H
