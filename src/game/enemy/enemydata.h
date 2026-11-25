#pragma once

#include <cstddef>
#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemyprocess.h"
#include "game/enemy/enemynav.h"
#include "game/instance.h"

struct IndexedFace;
struct TerrainGroup;
struct StreamUnit;
struct EnemyBehavior;
struct EnemyState;
struct EnemyData;
struct EnemyMessage;
struct EnemyQuery;

// PDB TI: EnemyTime / size: 0x08 (8 bytes)
struct EnemyTime {
    uint32_t m_time[2]; // 0x00

    EnemyTime()
    {
        m_time[0] = 0;
        m_time[1] = 0;
    }

    // 0x004ab770 (PDB: 0x004ad310 / ?AddTime@EnemyTime@@QAEXI@Z)
    void AddTime(unsigned int ticks);
    // 0x004ab780 (PDB: 0x004ad320 / ?UpdateTime@EnemyTime@@QAEXM@Z)
    void UpdateTime(float delta);
    // 0x004ab7e0 (PDB: 0x004ad380 / ?MultAfter@EnemyTime@@QAE_NABV1@I@Z)
    bool MultAfter(const EnemyTime& base, unsigned int interval) const;
    // 0x004aeb90 (PDB: 0x004b0730 / ?ParamBetween@EnemyTime@@QBEMABV1@0@Z)
    float ParamBetween(const EnemyTime& start, const EnemyTime& end) const;
    // 0x00492730 (PDB: 0x00494240)
    EnemyTime operator+(unsigned int ticks) const;

    bool operator==(const EnemyTime& rhs) const
    {
        return m_time[0] == rhs.m_time[0] && m_time[1] == rhs.m_time[1];
    }
    bool operator!=(const EnemyTime& rhs) const { return !(*this == rhs); }
    bool operator>=(const EnemyTime& rhs) const
    {
        return m_time[1] > rhs.m_time[1] || (m_time[1] == rhs.m_time[1] && m_time[0] >= rhs.m_time[0]);
    }
    bool operator<=(const EnemyTime& rhs) const
    {
        return m_time[1] < rhs.m_time[1] || (m_time[1] == rhs.m_time[1] && m_time[0] <= rhs.m_time[0]);
    }
};
static_assert(sizeof(EnemyTime) == 0x08, "EnemyTime size mismatch");

// Retail global timers: 0x00f16130, 0x00f16138
extern EnemyTime g_enemyCurrentTime;    // 0x00f16130
extern EnemyTime g_enemyRealTime;       // 0x00f16138

// PDB TI: AlignData / size: 0x30 (48 bytes)
struct alignas(16) AlignData {
    cdc::Vector3 m_offset;      // 0x00
    Instance* m_otherInstance;  // 0x10
    int m_otherJoint;           // 0x14
    int m_joint;                // 0x18
    float m_angleOffset;        // 0x1c
    float m_angleSnap;          // 0x20
    int m_duration;             // 0x24
    uint8_t m_pad28[8];         // 0x28

    // 0x004926c0 (PDB: 0x004941d0)
    AlignData();
};
static_assert(sizeof(AlignData) == 0x30, "AlignData size mismatch");

// PDB TI: EnemySense / size: 0xb0 (176 bytes)
class alignas(16) EnemySense : public EnemyProcess {
public:
    uint8_t m_pad14[0x0c];                      // 0x14
    cdc::Vector3 m_position;                    // 0x20
    cdc::Vector3 m_sensePosition;               // 0x30
    cdc::Vector3 m_lastDetectedPosition;        // 0x40
    cdc::Vector3 m_lastDetectedSensePosition;   // 0x50
    cdc::Vector3 m_blockerOffset;               // 0x60
    int m_streamUnit;                           // 0x70
    EnemyFlags<int, 19> m_flags;                // 0x74
    EnemyTime m_lastDetected;                   // 0x78
    EnemyTime m_lastNotDetected;                // 0x80
    EnemyTime m_lastNotSeen;                    // 0x88
    EnemyTime m_lastCallForHelp;                // 0x90
    Instance* m_instance;                       // 0x98
    Instance* m_target;                         // 0x9c
    int m_targetID;                             // 0xa0
    BaseInstance* m_blocker;                    // 0xa4
    int m_blockerID;                            // 0xa8
    uint32_t m_padAC;                           // 0xac

    void Update() override;
    ~EnemySense() override;

    // enemysenses.obj methods
    bool Smell(float dist);
    void UpdatePosition(const cdc::Vector3& pos, const cdc::Vector3& sensePos);
    void SetPositionInfo(const cdc::Vector3& sensePos, bool detected);
    bool See(BaseInstance** outBlocker, cdc::Vector3* outHitPos,
             bool* outCurious, bool* outSeen,
             const cdc::Vector3& eyePos, const cdc::Vector3& targetPos,
             const cdc::Euler& relAngles, float dist);
    bool Hear(const cdc::Euler& relAngles, float dist);
    void SetKnownInfo();
    void SetUncertainInfo(const cdc::Vector3& pos, const cdc::Vector3& sensePos, bool isEnemy);
    bool IsNearAlly(float radius) const;
    bool CheckIfSeenByAlly() const;
};
static_assert(sizeof(EnemySense) == 0xb0, "EnemySense size mismatch");

// PDB TI: EnemySenseHandle / size: 0x08 (8 bytes)
struct EnemySenseHandle {
    EnemySense* m_sense;    // 0x00
    int m_instanceID;       // 0x04

    // 0x004aa190 (PDB: 0x004abd30)
    EnemySense* GetSense() const;
    // 0x004bf760 (PDB: 0x004c12d0)
    bool Verify() const;
};
static_assert(sizeof(EnemySenseHandle) == 0x08, "EnemySenseHandle size mismatch");

// PDB TI: EnemyWeapon / size: 0x30 (48 bytes)
class EnemyWeapon : public EnemyProcess {
public:
    Instance* m_instance;       // 0x14
    int m_weaponObjectID;       // 0x18
    int m_weaponJoint;          // 0x1c
    float m_dropImpulse;        // 0x20
    Instance* m_weaponInstance; // 0x24
    int m_weaponInstanceID;     // 0x28
    bool m_hide;                // 0x2c
    uint8_t m_pad2d[3];         // 0x2d

    explicit EnemyWeapon(Instance* inst = nullptr);
    void Update() override;
    ~EnemyWeapon() override = default;

    void Init(int objectID, int joint, float dropImpulse);  // 0x004abd30
    void HideWeapon();                                      // 0x004abe10
    void UnhideWeapon();                                    // 0x004abe30
    void Drop(bool immediate);                              // 0x004ad980
};
static_assert(sizeof(EnemyWeapon) == 0x30, "EnemyWeapon size mismatch");

// PDB TI: EnemyHealthPack / size: 0x2c (44 bytes)
class EnemyHealthPack : public EnemyProcess {
public:
    Instance* m_instance;           // 0x14
    int m_healthPackObjectID;       // 0x18
    int m_healthPackJoint;          // 0x1c
    float m_dropImpulse;            // 0x20
    Instance* m_healthPackInstance; // 0x24
    int m_healthPackInstanceID;     // 0x28

    explicit EnemyHealthPack(Instance* inst = nullptr);
    void Update() override;
    ~EnemyHealthPack() override = default;

    void Init(bool force);          // 0x004adb00
    void Drop(bool immediate);      // 0x004adc00
};
static_assert(sizeof(EnemyHealthPack) == 0x2c, "EnemyHealthPack size mismatch");

// PDB TI: EnemyFirstThings / size: 0x18 (24 bytes)
class EnemyFirstThings : public EnemyProcess {
public:
    Instance* m_instance;   // 0x14

    explicit EnemyFirstThings(Instance* inst = nullptr);
    void Update() override;
    ~EnemyFirstThings() override = default;
};
static_assert(sizeof(EnemyFirstThings) == 0x18, "EnemyFirstThings size mismatch");

// PDB TI: EnemyProxyAdjust / size: 0x18 (24 bytes)
class EnemyProxyAdjust : public EnemyProcess {
public:
    Instance* m_instance;   // 0x14

    explicit EnemyProxyAdjust(Instance* inst = nullptr);
    void Update() override;
    ~EnemyProxyAdjust() override = default;
};
static_assert(sizeof(EnemyProxyAdjust) == 0x18, "EnemyProxyAdjust size mismatch");

// PDB TI: EnemyObjectDataControl / size: 0x08 (8 bytes)
struct EnemyObjectDataControl {
    void* m_objectData; // 0x00 (dtp::EnemyObjectData*)
    int m_age;          // 0x04

    EnemyObjectDataControl() : m_objectData(nullptr), m_age(0) {}

    void SetInitialObjectData(Instance* inst);              // 0x004aeb30
    void SetAge(Instance* inst, int age, bool force);       // 0x004ad170
    static void* GetEnemyObjectWeaponData(void* objData);   // 0x004aa8f0
    static void* GetEnemyObjectMoveData(void* objData);     // 0x004ab090
    static void* GetEnemyObjectForceMonsterData(void* objData); // 0x004ab540
    static const void* GetEnemyObjectCharacterProxyData(const void* objData); // 0x0048e290 (PDB: 0x0048fda0)

    static const void* GetInheritedField(const void* objData, size_t offset) {
        const uint8_t* cur = static_cast<const uint8_t*>(objData);
        while (cur) {
            const void* field = *reinterpret_cast<const void* const*>(cur + offset);
            if (field) {
                return field;
            }
            cur = *reinterpret_cast<const uint8_t* const*>(cur + 0x14);
        }
        return nullptr;
    }

    static const void* GetEnemyObjectBikerAttackData(const void* objData) {
        return GetInheritedField(objData, 0x148);
    }
    static const void* GetEnemyObjectMoveInterruptedData(const void* objData) {
        return GetInheritedField(objData, 0xcc);
    }
    static const void* GetEnemyObjectMeleeAttackData(const void* objData);
    static const void* GetEnemyObjectSweepAttackData(const void* objData);
    static const void* GetEnemyObjectDeepAttackData(const void* objData);
    static const void* GetEnemyObjectSidestepData(const void* objData);
    static const void* GetEnemyObjectSensesData(const void* objData) {
        return GetInheritedField(objData, 0x28);
    }
    static const void* GetEnemyObjectCombatSensesData(const void* objData) {
        return GetInheritedField(objData, 0x2c);
    }
    static const void* GetEnemyObjectAllegiances(const void* objData) {
        return GetInheritedField(objData, 0x20);
    }
    static const void* GetEnemyObjectJointData(const void* objData) {
        return GetInheritedField(objData, 0x24);
    }
    static const void* GetEnemyObjectHealthData(const void* objData) {
        return GetInheritedField(objData, 0x38);
    }
    static const void* GetEnemyObjectFallData(const void* objData) {
        return GetInheritedField(objData, 0x5c);
    }
    static const void* GetEnemyObjectHitData(const void* objData) {
        return GetInheritedField(objData, 0x60);
    }
    static const void* GetEnemyObjectGrappledData(const void* objData) {
        return GetInheritedField(objData, 0x64);
    }
    static const void* GetEnemyObjectDeathData(const void* objData) {
        return GetInheritedField(objData, 0x68);
    }
    static const void* GetEnemyObjectDirectionalDeathData(const void* objData) {
        return GetInheritedField(objData, 0x6c);
    }
    static const void* GetEnemyObjectGrenadeThrowBackAttackData(const void* objData) {
        return GetInheritedField(objData, 0x84);
    }
    static const void* GetEnemyObjectPanicData(const void* objData) {
        return GetInheritedField(objData, 0xa8);
    }
    static const void* GetEnemyObjectDroppedGrenadePanicData(const void* objData) {
        return GetInheritedField(objData, 0xac);
    }
    static const void* GetEnemyObjectBlockData(const void* objData) {
        return GetInheritedField(objData, 0xd4);
    }
    static const void* GetEnemyObjectDamageReductionData(const void* objData) {
        return GetInheritedField(objData, 0xf0);
    }
    static const void* GetEnemyObjectPushData(const void* objData) {
        return GetInheritedField(objData, 0xf4);
    }
    static const void* GetEnemyObjectSSHurtData(const void* objData) {
        return GetInheritedField(objData, 0x110);
    }
    static const void* GetEnemyObjectForceMonsterReduxData(const void* objData) {
        return GetInheritedField(objData, 0x160);
    }
};
static_assert(sizeof(EnemyObjectDataControl) == 0x08, "EnemyObjectDataControl size mismatch");

// PDB TI: EnemySensesControl / size: 0x870 (2160 bytes)
class alignas(16) EnemySensesControl : public EnemyProcess {
public:
    uint8_t m_pad14[0x0c];          // 0x14
    EnemySense m_enemySenseList[12];// 0x20 (12 * 0xb0 = 0x840)
    bool m_canTrackWithoutSight;    // 0x860
    bool m_widenWFLC;               // 0x861
    uint16_t m_pad862;              // 0x862
    void* m_currentSensesData;      // 0x864
    uint8_t m_pad868[8];            // 0x868

    explicit EnemySensesControl(Instance* inst = nullptr);
    void Update() override;
    ~EnemySensesControl() override;

    void Init(Instance* inst);                                              // 0x004bf570
    EnemySense* FindSense(Instance* target);                                // 0x004bf5a0 (GetSenseModify)
    EnemySense* GetSenseModify(Instance* target);                           // 0x004bf5a0
    EnemySense* AddToSenses(Instance* target);                              // 0x004bf840
    bool HasAlly() const;                                                   // 0x004bf9a0
    static cdc::Vector3 GetSensePosition(Instance* inst);                   // 0x004bfa20
    bool BlockedByNonEnemy(const EnemySense* sense) const;                  // 0x004bfab0
    bool IsNearAlly(const EnemySense* sense, float radius) const;           // 0x004bfc30
    void RemoveAll();                                                       // 0x004c03a0
    void RemoveAllEnemies();                                                // 0x004c0400
    const EnemySense* GetNearestEnemyCommon(int maxAge, bool includeCurious); // 0x004c0460
    void AddInstance(Instance* target, const cdc::Vector3& pos,
                     const cdc::Vector3& sensePos, bool isEnemy);           // 0x004c0610
    void ResetAsUncertain(const EnemySense* sense, const cdc::Vector3& pos,
                          bool isEnemy);                                    // 0x004c0680
    void UpdateSensesPosition();                                            // 0x004c06f0
    bool SeenByAlly(const EnemySense* sense) const;                         // 0x004c0a80
    void AddTarget(Instance* target, const cdc::Vector3& pos);              // 0x00495d80
};
static_assert(sizeof(EnemySensesControl) == 0x870, "EnemySensesControl size mismatch");

// PDB TI: EnemySensesPositionUpdate / size: 0x18 (24 bytes)
class EnemySensesPositionUpdate : public EnemyProcess {
public:
    Instance* m_instance;   // 0x14

    explicit EnemySensesPositionUpdate(Instance* inst = nullptr);
    void Update() override;
    ~EnemySensesPositionUpdate() override = default;
};
static_assert(sizeof(EnemySensesPositionUpdate) == 0x18, "EnemySensesPositionUpdate size mismatch");

struct BoneSet;
struct AnimController;
struct G2AnimSegValue;
struct RagdollParams;
struct Model;

// PDB TI: 0x7962 / size: 0x68 (104 bytes)
struct RagdollBoneParams {
    const char* m_debugName;      // 0x00
    signed char m_bone;           // 0x04
    uint8_t m_pad05[3];           // 0x05
    int m_jointType;              // 0x08
    int m_massPercent;            // 0x0c
    signed char m_endPosBone1;    // 0x10
    signed char m_endPosBone2;    // 0x11
    uint8_t m_pad12[2];           // 0x12
    float m_endPosOffset1X;       // 0x14
    float m_endPosOffset1Y;       // 0x18
    float m_endPosOffset1Z;       // 0x1c
    float m_endPosOffset2X;       // 0x20
    float m_endPosOffset2Y;       // 0x24
    float m_endPosOffset2Z;       // 0x28
    RagdollBoneParams* m_parent;  // 0x2c
    float m_mu;                   // 0x30
    float m_radius;               // 0x34
    float m_jointAxis1X;          // 0x38
    float m_jointAxis1Y;          // 0x3c
    float m_jointAxis1Z;          // 0x40
    float m_jointAxis2X;          // 0x44
    float m_jointAxis2Y;          // 0x48
    float m_jointAxis2Z;          // 0x4c
    float m_jointLow1;            // 0x50
    float m_jointHigh1;           // 0x54
    float m_jointLow2;            // 0x58
    float m_jointHigh2;           // 0x5c
    float m_jointFriction;        // 0x60
    float m_coneAngle;            // 0x64
};
static_assert(sizeof(RagdollBoneParams) == 0x68, "RagdollBoneParams size mismatch");

// PDB TI: 0x7617 / size: 0x38 (56 bytes)
struct RagdollParamsObjectDataMain {
    unsigned int m_version;               // 0x00
    int m_autoSleep;                      // 0x04
    float m_angularThreshold;             // 0x08
    float m_linearThreshold;              // 0x0c
    float m_restitution;                  // 0x10
    float m_angularDamping;               // 0x14
    float m_linearDamping;                // 0x18
    int m_iterations;                     // 0x1c
    float m_inertiaScale;                 // 0x20
    float m_radiusScale;                  // 0x24
    float m_totalMass;                    // 0x28
    int m_ragdollBoneParamsCount;         // 0x2c
    RagdollBoneParams* m_ragdollBoneParams; // 0x30
    const signed char* m_boneTable;       // 0x34
};
static_assert(sizeof(RagdollParamsObjectDataMain) == 0x38, "RagdollParamsObjectDataMain size mismatch");

// PDB TI: EnemyAnimControl / size: 0x90 (144 bytes)
struct alignas(16) EnemyAnimControl {
    void* m_anim[2];                // 0x00
    void* m_newanim[2];             // 0x08
    EnemyTime m_lastAnimUpdateTime; // 0x10
    EnemyFlags<int, 16> m_flags;    // 0x18
    uint32_t m_pad1c;               // 0x1c
    cdc::Vector3 m_aimPos;          // 0x20
    cdc::Vector3 m_aimPos2;         // 0x30
    cdc::Vector3 m_rotPos;          // 0x40
    cdc::Quat m_lastDiffQuat;       // 0x50
    cdc::Quat m_lastInterpQuat;     // 0x60
    float m_aimInterp;              // 0x70
    float m_aimAngleOffset;         // 0x74
    float m_aimAngleOffset2;        // 0x78
    float m_updateTime;             // 0x7c
    float m_aimArmBlendFactor;      // 0x80
    float m_lookAtBlendFactor;      // 0x84
    float m_aimArmBlendDelta;       // 0x88
    float m_lookAtBlendDelta;       // 0x8c

    static Instance* s_ragdollOwners[3];    // 0x010fdd30
    static int s_ragdollOwnerCount;         // 0x010fdd2c

    explicit EnemyAnimControl(Instance* inst = nullptr);                                        // 0x00490460 (PDB: 0x00491f70)
    void CleanupEnemyAnimControl(Instance* inst);                                               // 0x0048e540 (PDB: 0x00490050)
    void DetachEnemyControllers(Instance* inst);                                                // 0x0048e570 (PDB: 0x00490080)
    bool AttachEnemyControllers(Instance* inst);                                                // 0x004905e0 (PDB: 0x004920f0)
    void Update(Instance* inst);                                                                // 0x0048ef30 (PDB: 0x00490a40)
    void ResetLastAnimUpdateTime();                                                             // 0x0048e910 (PDB: 0x00490420)
    void ActivateArmAdjustment(unsigned int durationMs);                                        // 0x0048f4b0 (PDB: 0x00490fc0)
    void DeactivateArmAdjustment();                                                             // 0x0048f4f0 (PDB: 0x00491000)
    void ActivateLookAt(unsigned int durationMs);                                               // 0x0048f500 (PDB: 0x00491010)
    void DeactivateLookAt();                                                                    // 0x0048f540 (PDB: 0x00491050)
    void GetAimAdjustedForwardVector(cdc::Vector3* outVec, Instance* inst);                     // 0x0048f550 (PDB: 0x00491060)
    void GetArmAdjustedForwardVector(cdc::Vector3& outVec, Instance* inst);                     // 0x0048f600 (PDB: 0x00491110)
    bool ActivateRagdoll(Instance* inst);                                                       // 0x004909a0 (PDB: 0x004924b0)
    void DeactivateRagdoll(Instance* inst, bool removeFromList);                                // 0x004908d0 (PDB: 0x004923e0)
    static void ApplyExplosionToRagdoll(Instance* inst, const cdc::Vector3& pos, float radius, float magnitude); // 0x0048e820 (PDB: 0x00490330)
    static void ApplyImpulseToRagdoll(Instance* inst, const cdc::Vector3& pos, const cdc::Vector3& impulse);     // 0x0048e700 (PDB: 0x00490210)

private:
    const BoneSet* GetUpperBodyBoneSet(Instance* inst) const;                                   // 0x0048e610 (PDB: 0x00490120)
    cdc::Vector3 GetBindPosePos(Model* model, int segIdx) const;                                // 0x0048f220 (PDB: 0x00490d30)
    static void SetRagdollParams(Instance* inst, RagdollParams* params, const RagdollParamsObjectDataMain& data); // 0x0048e670 (PDB: 0x00490180)
    static const RagdollBoneParams* GetRagdollBoneParams(const RagdollParamsObjectDataMain& data, int bone);      // 0x0048e6d0 (PDB: 0x004901e0)
    static unsigned int TiltCallback(AnimController* ac, G2AnimSegValue* segVal, cdc::Matrix* parentMat, cdc::Matrix* segMat, void* data);            // 0x0048ea60 (PDB: 0x00490570)
    static unsigned int ApplyAimAnim(AnimController* ac, G2AnimSegValue* segVal, cdc::Matrix* parentMat, cdc::Matrix* segMat, const cdc::Vector3& aimPos, void* data); // 0x0048f650 (PDB: 0x00491160)
    static unsigned int AimAnimBikerCallback(AnimController* ac, G2AnimSegValue* segVal, cdc::Matrix* parentMat, cdc::Matrix* segMat, void* data);    // 0x0048f950 (PDB: 0x00491460)
    static unsigned int AimAnimJeepDriverCallback(AnimController* ac, G2AnimSegValue* segVal, cdc::Matrix* parentMat, cdc::Matrix* segMat, void* data); // 0x0048faa0 (PDB: 0x004915b0)
    static unsigned int LookAtCallback(AnimController* ac, G2AnimSegValue* segVal, cdc::Matrix* parentMat, cdc::Matrix* segMat, void* data);          // 0x0048fbf0 (PDB: 0x00491700)
    static unsigned int TorsoAimCallback(AnimController* ac, G2AnimSegValue* segVal, cdc::Matrix* parentMat, cdc::Matrix* segMat, void* data);        // 0x0048ff40 (PDB: 0x00491a50)
};
static_assert(sizeof(EnemyAnimControl) == 0x90, "EnemyAnimControl size mismatch");

// PDB TI: EnemyGrounding / size: 0x160 (352 bytes)
class alignas(16) EnemyGrounding : public EnemyProcess {
public:
    struct alignas(16) MoveToPositionData {
        cdc::Vector3 m_position;        // 0x00
        cdc::Vector3 m_shadowPosition;  // 0x10
        cdc::Euler m_rotation;          // 0x20
        cdc::Matrix m_relativeMatrix;   // 0x30
        IndexedFace* m_face;            // 0x70
        TerrainGroup* m_terrainGroup;   // 0x74
        int m_attachedID;               // 0x78
        int m_attachedSegment;          // 0x7c
        BaseInstance* m_platform;       // 0x80
        uint8_t m_pad84[12];            // 0x84
    };

    struct GroundCheckData {
        bool m_hit;                     // 0x00
        bool m_steep;                   // 0x01
        bool m_platformHit;             // 0x02
        uint8_t m_pad03;                // 0x03
        float m_groundZ;                // 0x04
        IndexedFace* m_face;            // 0x08
        TerrainGroup* m_terrainGroup;   // 0x0c
        BaseInstance* m_platform;       // 0x10
        cdc::Vector3 m_normal;          // 0x14 (unaligned in 0x20 layout; or 0x10..0x1f)
    };

    uint8_t m_pad14[0x0c];                              // 0x014
    MoveToPositionData m_lastMTPD;                      // 0x020
    cdc::Vector3 m_attachedMove;                        // 0x0b0
    cdc::Vector3 m_lastValidPosition;                   // 0x0c0
    cdc::Vector3 m_lastValidShadowPosition;             // 0x0d0
    cdc::Vector3 m_lastValidOffsetPosition;             // 0x0e0
    cdc::Vector3 m_lastValidOffsetShadowPosition;       // 0x0f0
    cdc::Vector3 m_slideNormal;                         // 0x100
    cdc::Vector3 m_offset;                              // 0x110
    Instance* m_instance;                               // 0x120
    EnemyFlags<int, 7> m_flags;                         // 0x124
    float m_lastZ;                                      // 0x128
    IndexedFace* m_lastValidFace;                       // 0x12c
    TerrainGroup* m_lastValidTerrainGroup;              // 0x130
    InstanceHandle m_lastValidPlatform;                 // 0x134
    IndexedFace* m_lastValidOffsetFace;                 // 0x13c
    TerrainGroup* m_lastValidOffsetTerrainGroup;        // 0x140
    InstanceHandle m_lastValidOffsetPlatform;           // 0x144
    InstanceHandle m_offInst;                           // 0x14c
    InstanceHandle m_currentPlatform;                   // 0x154
    uint32_t m_pad15c;                                  // 0x15c

    explicit EnemyGrounding(Instance* inst = nullptr);                          // 0x004bb7e0 (PDB: 0x004bd350)
    void Update() override;                                                     // 0x004bc2f0 (PDB: 0x004bde60 / DoProcess)
    ~EnemyGrounding() override = default;

    // 0x00492780 (PDB: 0x00494270)
    Instance* GetInstanceOffsetInstance();

    void Init();                                                                // 0x004bbd20 (PDB: 0x004bd890)
    void InitNoGroundCheck();                                                   // 0x004bb950 (PDB: 0x004bd4c0)
    void SetInstanceOffset(BaseInstance* parent, const cdc::Vector3& offset);   // 0x004ba7d0 (PDB: 0x004bc340)
    void SetInstanceOffset(BaseInstance* parent, const cdc::Vector3& offset, const cdc::Euler& rot); // 0x004bba80 (PDB: 0x004bd5f0)
    void RelocateCoords(const cdc::Vector3& offset);                            // 0x004baf80 (PDB: 0x004bcaf0)

private:
    void SetLastValidPosition();                                                // 0x004b8d40 (PDB: 0x004ba8b0)
    void SetLastValidOffsetPosition();                                          // 0x004b7c70 (PDB: 0x004b97e0)
    void SetSlideNormal(const cdc::Vector3& normal);                            // 0x004b7ce0 (PDB: 0x004b9850)
    void MoveToPosition(MoveToPositionData& data);                              // 0x004ba810 (PDB: 0x004bc380)
    GroundCheckData GroundCheck(float startZ, bool checkPlatforms, bool allowSteep); // 0x004ba950 (PDB: 0x004bc4c0)
    void MoveToLastValidPosition();                                             // 0x004bb370 (PDB: 0x004bcee0)
    void MoveToLastValidOffsetPosition();                                       // 0x004bb440 (PDB: 0x004bcfb0)
    void MoveToTestPosition(const cdc::Vector3& pos);                           // 0x004bb510 (PDB: 0x004bd080)
    void MoveToLastPosition();                                                  // 0x004bbb30 (PDB: 0x004bd6a0)
    void DoMoveToGround();                                                      // 0x004bbd80 (PDB: 0x004bd8f0)
};
static_assert(sizeof(EnemyGrounding::MoveToPositionData) == 0x90, "MoveToPositionData size mismatch");
static_assert(sizeof(EnemyGrounding) == 0x160, "EnemyGrounding size mismatch");

struct EnemyBehaviorTag;
class EnemyBehaviorTree;
struct EnemyStateSwitchData;

// PDB TI: EnemyBehaviorControl / size: 0x34 (52 bytes)
class EnemyBehaviorControl : public EnemyProcess {
public:
    EnemyFlags<int, 8> m_flags;                     // 0x14
    Instance* m_instance;                           // 0x18
    void* m_treeData;                               // 0x1c
    EnemyBehavior* m_root;                          // 0x20
    EnemyBehavior* m_currentBehavior;               // 0x24
    EnemyBehavior* m_currentStateSystemBehavior;    // 0x28
    EnemyBehavior* m_switchBehavior;                // 0x2c
    EnemyBehavior* m_switchRequestBehavior;         // 0x30

    explicit EnemyBehaviorControl(Instance* inst = nullptr);
    void Update() override;                                                     // 0x00495a40 (PDB: 0x00497580 / DoProcess)
    ~EnemyBehaviorControl() override;                                           // 0x004927a0 (PDB: 0x00494290)

    void UseTree(EnemyBehaviorTree& tree);                                      // 0x00495910 (PDB: 0x00497450)
    void SetBehaviorTree(void* treeDef);                                        // wrapper for UseTree
    void ClearTree();                                                           // 0x004947f0 (PDB: 0x00496330)
    void Shutdown();                                                            // alias for ClearTree
    void RestoreSwitchRequestBehaviorData(bool restore);                        // 0x004b3ff0 (PDB: 0x004b5b60)
    void RelocateCoords(const cdc::Vector3& offset);                            // 0x00495350 (PDB: 0x00496e90)
    bool OnCurrentBehaviorPath(const EnemyBehavior* behavior) const;            // 0x004948b0 (PDB: 0x004963f0)
    EnemyBehavior* GetBehavior(const EnemyBehaviorTag& tag);                    // 0x004948e0 (PDB: 0x00496420)
    bool HandleMessage(const EnemyBehaviorTag& tag, Instance* inst, EnemyMessage msg); // 0x00494940 (PDB: 0x00496480)
    bool HandleMessageOnCurrentPath(Instance* inst, EnemyMessage msg);          // 0x00494970 (PDB: 0x004964b0)
    void HandleMessage(Instance* inst, EnemyMessage msg);                       // 0x004952e0 (PDB: 0x00496e20)
    void Entry(Instance* inst, EnemyBehavior* behavior);                        // 0x00495410 (PDB: 0x00496f50)
    void Exit(Instance* inst, EnemyBehavior* from, EnemyBehavior* to);          // 0x00495390 (PDB: 0x00496ed0)
    void BehaviorComplete(Instance* inst, bool success);                        // 0x00495a70 (PDB: 0x004975b0)
    void BehaviorInterrupt(Instance* inst);                                     // 0x00495b00 (PDB: 0x00497640)
    void HandleBehaviorSwitch(Instance* inst);                                  // 0x00495b70 (PDB: 0x004976b0)
    void SetSwitchBehaviorData(Instance* inst);                                 // 0x00495bd0 (PDB: 0x00497710)

    void Create(int behaviorType);                                              // 0x00494720 (PDB: 0x00496260)
    void StartChild();                                                          // 0x00494850 (PDB: 0x00496390)
    void EndChild();                                                            // 0x00494860 (PDB: 0x004963a0)

private:
    void ClearTree(EnemyBehavior* node);                                        // 0x004947b0 (PDB: 0x004962f0)
    void InitBehaviors(EnemyBehavior* node);                                    // 0x00494870 (PDB: 0x004963b0)
};
static_assert(sizeof(EnemyBehaviorControl) == 0x34, "EnemyBehaviorControl size mismatch");

// PDB TI: EnemyStateData / size: 0x108 (264 bytes)
struct EnemyStateData {
    uint32_t m_buffer[64];  // 0x000
    int m_type;             // 0x100
    int m_size;             // 0x104
};
static_assert(sizeof(EnemyStateData) == 0x108, "EnemyStateData size mismatch");

// PDB TI: EnemyStateUpdateProcess / size: 0x18 (24 bytes)
class EnemyStateUpdateProcess : public EnemyProcess {
public:
    Instance* m_instance;   // 0x14

    void Update() override;
    ~EnemyStateUpdateProcess() override = default;
};
static_assert(sizeof(EnemyStateUpdateProcess) == 0x18, "EnemyStateUpdateProcess size mismatch");

// PDB TI: EnemyStateExecuteProcess / size: 0x20 (32 bytes)
class EnemyStateExecuteProcess : public EnemyProcess {
public:
    Instance* m_instance;           // 0x14
    EnemyTime m_lastExecuteTime;    // 0x18

    void Update() override;
    ~EnemyStateExecuteProcess() override = default;
};
static_assert(sizeof(EnemyStateExecuteProcess) == 0x20, "EnemyStateExecuteProcess size mismatch");

// PDB TI: EnemyStateControl / size: 0x48c (1164 bytes)
struct EnemyStateControl {
    EnemyFlags<int, 1> m_flags[2];              // 0x000
    EnemyState* m_currentState[2];              // 0x008
    EnemyStateData m_stateData[2];              // 0x010 (528 bytes)
    EnemyTime m_switchTime[2];                  // 0x220
    EnemyFlags<int, 2> m_switchDataFlags;       // 0x230
    EnemyState* m_nextState[2];                 // 0x234
    int m_nextStatePriority[2];                 // 0x23c
    EnemyStateData m_switchData[2];             // 0x244 (528 bytes)
    EnemyStateUpdateProcess m_stateUpdateProcess;   // 0x454 (24 bytes)
    EnemyStateExecuteProcess m_stateExecuteProcess; // 0x46c (32 bytes)

    explicit EnemyStateControl(Instance* inst = nullptr);                       // 0x004c3d60 (PDB: 0x004c58b0)

    bool SwitchState(Instance* inst, int slot, EnemyState& state, const EnemyStateSwitchData* data); // 0x004c1e70 (PDB: 0x004c39c0)
    bool SwitchState(Instance* inst, EnemyState& state, const EnemyStateSwitchData* data);           // 0x004c1fc0 (PDB: 0x004c3b10)
    bool SwitchToNoState(Instance* inst, int slot);                             // 0x004c1d70 (PDB: 0x004c38c0)
    void SwitchState(Instance* inst, EnemyState* state, const void* data);      // pointer convenience overload
    void SwitchStatePriority(Instance* inst, int slot, EnemyState* state, int prio);
    bool HandleMessage(Instance* inst, const EnemyMessage& msg);                // 0x004c2010 (PDB: 0x004c3b60)
    bool HandleQuery(unsigned int* outResult, Instance* inst, EnemyQuery& query); // 0x004c1610 (PDB: 0x004c3150)
    void RelocateCoords(const cdc::Vector3& offset);                            // 0x004c21e0 (PDB: 0x004c3d30)
    void ResetLastExecuteTime();                                                // 0x004c1680 (PDB: 0x004c31c0)
    void ResetSwitchTime();                                                     // alias for ResetLastExecuteTime
    float GetUpdateTime() const;                                                // 0x004c1650 (PDB: 0x004c31a0)

    void DestroySwitchData(EnemyState* state, int slot);                        // 0x004c1d10 (PDB: 0x004c3860)
    void SetState(int slot, EnemyState* state);                                 // 0x004c2100 (PDB: 0x004c3c50)
    EnemyStateSwitchData GetNextSwitchData(int slot, EnemyState* state);        // 0x004c2180 (PDB: 0x004c3cd0)
};
static_assert(sizeof(EnemyStateControl) == 0x48c, "EnemyStateControl size mismatch");

// PDB TI: EnemyMessageControl / size: 0x08 (8 bytes)
typedef bool (*EnemyMsgHandlerFn)(Instance*, const EnemyMessage&);
typedef unsigned int (*EnemyQueryHandlerFn)(Instance*, EnemyQuery&);

struct EnemyMessageControl {
    EnemyMsgHandlerFn m_handlerFunc;    // 0x00
    EnemyQueryHandlerFn m_queryFunc;    // 0x04

    EnemyMessageControl() : m_handlerFunc(nullptr), m_queryFunc(nullptr) {}

    void UseDefaultHandler();   // 0x004b7580 (PDB: 0x004b90f0)
    void UseDefaultQuery();     // 0x004b7590 (PDB: 0x004b9100)
};
static_assert(sizeof(EnemyMessageControl) == 0x08, "EnemyMessageControl size mismatch");

// PDB TI: BaseNav / size: 0x08 (8 bytes)
class BaseNav {
public:
    unsigned int m_currentRouteID;  // 0x04

    virtual ~BaseNav() = default;
    virtual EnemyNavHandle FindPath(EnemyRoute* outRoute, const cdc::Vector3& start, int startUnit,
                                    const cdc::Vector3& end, int endUnit, unsigned int flags) = 0;
    virtual bool PathDone(EnemyNavHandle handle) const = 0;
    virtual bool NoPath(EnemyNavHandle handle) const = 0;
    virtual void Release(EnemyNavHandle handle) { (void)handle; }
    virtual void RelocateCoords(const cdc::Vector3& offset) { (void)offset; }
};
static_assert(sizeof(BaseNav) == 0x08, "BaseNav size mismatch");

// PDB TI: CdcEnemyNav / size: 0x10 (16 bytes)
class CdcEnemyNav : public BaseNav {
public:
    Instance* m_instance;   // 0x08
    bool m_pathDone;        // 0x0c
    bool m_pathFound;       // 0x0d
    uint16_t m_pad0e;       // 0x0e

    explicit CdcEnemyNav(Instance* inst = nullptr);

    EnemyNavHandle FindPath(EnemyRoute* outRoute, const cdc::Vector3& start, int startUnit,
                            const cdc::Vector3& end, int endUnit, unsigned int flags) override;
    bool PathDone(EnemyNavHandle handle) const override;
    bool NoPath(EnemyNavHandle handle) const override;
    void Release(EnemyNavHandle handle) override;
    void RelocateCoords(const cdc::Vector3& offset) override;

private:
    bool LastPointOnPathNearDest(cdc::Path* path, const cdc::Vector3& dest, float maxDist);
    void FillEnemyRouteFromPath(EnemyRoute* outRoute, cdc::Path* path);
};
static_assert(sizeof(CdcEnemyNav) == 0x10, "CdcEnemyNav size mismatch");

// PDB TI: EnemyRouting / size: 0x350 (848 bytes)
class alignas(16) EnemyRouting : public EnemyProcess {
public:
    struct alignas(16) PastPositions {
        cdc::Vector3 m_lastPosition;    // 0x00
        int m_lastUnit;                 // 0x10
        int m_lastIslandID;             // 0x14
        uint8_t m_pad18[8];             // 0x18
    };

    struct alignas(16) PolyLinePath {
        cdc::Vector3 m_path[16];        // 0x000
        cdc::Vector3 m_dest;            // 0x100
        int8_t m_type[16];              // 0x110
        float m_length2[16];            // 0x120
        float m_oolength2[16];          // 0x160
        float m_destlength2;            // 0x1a0
        int m_index;                    // 0x1a4
        int m_pathlength;               // 0x1a8
        uint32_t m_pad1ac;              // 0x1ac
    };

    uint8_t m_pad14[0x0c];              // 0x014
    cdc::Vector3 m_dest;                // 0x020
    cdc::Vector3 m_ldirOld;             // 0x030
    bool m_isBlocked;                   // 0x040
    uint8_t m_pad41[15];                // 0x041
    PastPositions m_past;               // 0x050
    Instance* m_instance;               // 0x070
    EnemyFlags<int, 2> m_flags;         // 0x074
    unsigned int m_routeID;             // 0x078
    int m_destUnit;                     // 0x07c
    int m_destStopDist;                 // 0x080
    uint8_t m_pad84[12];                // 0x084
    PolyLinePath m_plPath;              // 0x090
    float m_oldAngle;                   // 0x240
    float m_timeSinceNoFrontProbe;      // 0x244
    uint8_t m_pad248[8];                // 0x248
    cdc::Vector3 m_ldirHistory[15];     // 0x250 (240 bytes)
    int m_travelDir;                    // 0x340
    uint8_t m_pad344[12];               // 0x344

    // 0x00493880 (PDB: 0x004953c0)
    explicit EnemyRouting(Instance* inst);
    void Update() override;
    ~EnemyRouting() override = default;

    // PDB TI: EnemyRouting::EnemyObstructions / size: 0x290
    struct alignas(16) EnemyObstructions {
        cdc::Vector3 m_pos[16];     // 0x000
        float m_deflectRad[16];     // 0x100
        float m_objRad[16];         // 0x140
        float m_factor[16];         // 0x180
        float m_factorSqrt[16];     // 0x1c0
        float m_div[16];            // 0x200
        Instance* m_instance[16];   // 0x240
        int m_count;                // 0x280
        uint8_t m_pad284[12];       // 0x284
    };

    void ClearPath();                                                                   // 0x004bc4e0
    void ClearPastPositions();                                                          // 0x004bc4e0
    void UpdatePastPosition(Instance* inst);                                            // 0x004bc4f0
    bool GetLastPastPosition(cdc::Vector3* outPos, int* outUnit) const;                 // 0x004bc600
    void TravelTaskCompleted();                                                         // 0x004bcbd0
    static bool RouteIsNearPos(const EnemyRoute* route, const cdc::Vector3& pos, float radius); // 0x004bcc20
    static float RouteLength2(const EnemyRoute* route);                                 // 0x004bcef0
    float Dist2ToPathEnd() const;                                                       // 0x004bd070
    bool EndOfRoute() const;                                                            // 0x004bd130
    void RelocateCoords(const cdc::Vector3& offset);                                    // 0x004bd7d0
    void SetRoute(const EnemyRoute* route, int stopDist);                               // 0x004bd860
    void GetTravelTask(EnemyTravelTask* outTask, float turnRate, float maxTurnRate,
                       float dt, const Instance* ignoreInst);                           // 0x004bec20

private:
    bool AddNewRoute(const EnemyRoute& route);                                          // 0x004bc550
    void AddObstruction(EnemyObstructions& obs, int& count, const cdc::Vector3& pos,
                        float deflectRad, float objRad, float factorSqrt, float div);   // 0x004bc640
    void ConvertToPolyLinePath();                                                       // 0x004bc720
    void IncrementPolyLinePath(int maxIters);                                           // 0x004bc830
    bool IsPositionBlocked(const EnemyObstructions& obs, const cdc::Vector3& pos) const;// 0x004bca10
    void CheckForSolidCollisionInFrontOfUs(float dt);                                   // 0x004bcaa0
    void GetLocalObstructions(EnemyObstructions* outObs, Instance* inst, const Instance* ignoreInst); // 0x004bd930
    cdc::Vector3 GetTerrainObstacleDeflection(const cdc::Vector3& pos, const cdc::Vector3& dir);      // 0x004bdbe0
    cdc::Vector3 GetCircularObstacleDeflection(const EnemyObstructions& obs, int idx,
                                               const cdc::Vector3& pos, const cdc::Vector3& dir,
                                               const cdc::Vector3& fwd, const cdc::Vector3& dest);    // 0x004bdf30
    cdc::Vector3 GetBoxObstacleDeflection(const EnemyObstructions& obs, int idx,
                                          const cdc::Vector3& pos, const cdc::Vector3& dir,
                                          const cdc::Vector3& dest);                                  // 0x004be170
    bool GetLedgeGrabMove(EnemyTravelTask* outTask);                                    // 0x004be500
    bool GetDeflectedDirection(cdc::Vector3* outDir, const cdc::Vector3& pos,
                               const cdc::Vector3& dir, const cdc::Vector3& fwd,
                               const EnemyObstructions& obs, const cdc::Vector3& dest); // 0x004be650
    bool GetTravelDirection(float* outAngle, float turnRate, float maxTurnRate,
                            float dt, const Instance* ignoreInst);                      // 0x004be810
};
static_assert(sizeof(EnemyRouting::EnemyObstructions) == 0x290, "EnemyObstructions size mismatch");
static_assert(sizeof(EnemyRouting::PastPositions) == 0x20, "PastPositions size mismatch");
static_assert(sizeof(EnemyRouting::PolyLinePath) == 0x1b0, "PolyLinePath size mismatch");
static_assert(sizeof(EnemyRouting) == 0x350, "EnemyRouting size mismatch");

// PDB TI: EnemyHealth / size: 0x08 (8 bytes)
struct EnemyHealth {
    float m_hitPoints;          // 0x00
    float m_damageSinceMove;    // 0x04

    EnemyHealth() : m_hitPoints(1.0f), m_damageSinceMove(0.0f) {}
};
static_assert(sizeof(EnemyHealth) == 0x08, "EnemyHealth size mismatch");

// PDB TI: EnemyAttackWave / size: 0x10 (16 bytes)
struct EnemyAttackWave {
    EnemyTime m_spawnTime;  // 0x00
    unsigned int m_waveID;  // 0x08
    int m_spawnType;        // 0x0c

    EnemyAttackWave() : m_waveID(0xffffffffu), m_spawnType(-1) {}

    void RemoveFromAttackWave(Instance* inst);  // 0x004ab850 (PDB: 0x004ad3f0)
    int NumPatrolPos(Instance* inst);           // 0x004ab9b0
    bool InMovePosLimits(Instance* inst, const cdc::Vector3& pos, const cdc::Vector3& targetPos) const;
};
static_assert(sizeof(EnemyAttackWave) == 0x10, "EnemyAttackWave size mismatch");

// PDB TI: EnemyCombat / size: 0x660 (1632 bytes)
struct alignas(16) EnemyCombat {
    struct BadMovePos {
        union {
            Instance* m_inst;
            int m_idx;
        };
        int m_unit;
    };

    cdc::Vector3 m_movePosLimitPos[6];              // 0x000
    int m_movePosLimitRadius[6];                    // 0x060
    int m_movePosLimitPursueRadius[6];              // 0x078
    int m_numMovePosLimits;                         // 0x090
    uint8_t m_pad094[12];                           // 0x094
    cdc::Vector3 m_planeMovePosLimitPos[1];         // 0x0a0
    cdc::Vector3 m_planeMovePosLimitNormal[1];      // 0x0b0
    int m_numPlaneMovePosLimits;                    // 0x0c0
    uint8_t m_pad0c4[12];                           // 0x0c4
    cdc::Vector3 m_runAndGunPos[6];                 // 0x0d0
    int m_runAndGunUnit[6];                         // 0x130
    int16_t m_runAndGunFailAction[6];               // 0x148
    int16_t m_runAndGunPriority[6];                 // 0x154
    int16_t m_runAndGunWaitTime[6];                 // 0x160
    int m_numRunAndGunPos;                          // 0x16c
    int m_runAndGunIdx;                             // 0x170
    EnemyFlags<int, 16> m_badMovePosIsInst;         // 0x174
    BadMovePos m_badMovePos[16];                    // 0x178
    int m_numBadMovePos;                            // 0x1f8
    EnemyTime m_lastBadMovePosListNotFullTime;      // 0x1fc
    uint8_t m_pad204[12];                           // 0x204
    cdc::Vector3 m_lastMovePos[8];                  // 0x210
    int m_currMovePos;                              // 0x290
    EnemyTime m_globalBlockAttackTime;              // 0x294
    EnemyTime m_lastAttackTime;                     // 0x29c
    EnemyTime m_nextAttackTime;                     // 0x2a4
    EnemyTime m_nextAttackInVVTime;                 // 0x2ac
    EnemyTime m_lastAltAttackTime;                  // 0x2b4
    EnemyTime m_nextAltAttackTime;                  // 0x2bc
    EnemyTime m_lastAttackSwitchTime;               // 0x2c4
    EnemyTime m_nextAttackSwitchTime;               // 0x2cc
    EnemyTime m_nextHitTime;                        // 0x2d4
    EnemyTime m_lastHitTime;                        // 0x2dc
    EnemyTime m_lastBigHitTime;                     // 0x2e4
    EnemyTime m_lastConsecutiveHitTime[12];         // 0x2ec
    uint32_t m_pad34c;                              // 0x34c
    cdc::Vector3 m_lastHitPosition;                 // 0x350
    EnemyTime m_lastPanicTime;                      // 0x360
    EnemyTime m_endPanicTime;                       // 0x368
    void* m_panicSender;                            // 0x370
    void* m_obPanicData;                            // 0x374
    EnemyTime m_nextCombatMoveTime;                 // 0x378
    cdc::Vector3 m_currCombatMovePos;               // 0x380
    int m_currCombatMoveCoverPointUnit;             // 0x390
    int m_currCombatMoveCoverPointIdx;              // 0x394
    Instance* m_currCombatMoveInstance;             // 0x398
    int m_currCombatMoveInstanceID;                 // 0x39c
    cdc::Vector3 m_lastCombatMovePos;               // 0x3a0
    int m_lastCombatMoveCoverPointUnit;             // 0x3b0
    int m_lastCombatMoveCoverPointIdx;              // 0x3b4
    Instance* m_lastCombatMoveInstance;             // 0x3b8
    int m_lastCombatMoveInstanceID;                 // 0x3bc
    int m_lastCombatMoveType;                       // 0x3c0
    uint8_t m_pad3c4[12];                           // 0x3c4
    cdc::Vector3 m_stepPos;                         // 0x3d0
    cdc::Vector3 m_stepDir;                         // 0x3e0
    float m_stepLeftDist;                           // 0x3f0
    float m_stepRightDist;                          // 0x3f4
    int m_stepPosIdx;                               // 0x3f8
    int m_stepPosUnit;                              // 0x3fc
    EnemyTime m_attackLastCheck[16];                // 0x400
    EnemyTime m_attackInVVLastCheck[16];            // 0x480
    EnemyFlags<int, 16> m_attackAllowed;            // 0x500
    EnemyFlags<int, 16> m_attackInVVAllowed;        // 0x504
    int m_lastAttackType;                           // 0x508
    EnemyTime m_frenzyRushCheckTime;                // 0x50c
    EnemyTime m_lastFlankTypeTime;                  // 0x514
    int m_flankType;                                // 0x51c
    bool m_needToPanicRun;                          // 0x520
    uint8_t m_pad521[15];                           // 0x521
    cdc::Vector3 m_startPos;                        // 0x530
    cdc::Vector3 m_movePos;                         // 0x540
    int m_startUnit;                                // 0x550
    int m_moveUnit;                                 // 0x554
    void* m_obMoveData;                             // 0x558
    InstanceHandle m_threat;                        // 0x55c
    InstanceHandle m_grenade;                       // 0x564
    InstanceHandle m_thrownGrenade;                 // 0x56c
    Instance* m_droppedGrenade;                     // 0x574
    bool m_droppedGrenadePanic;                     // 0x578
    bool m_shouldFlee;                              // 0x579
    bool m_shouldMoveToCover;                       // 0x57a
    bool m_shouldFlank;                             // 0x57b
    bool m_flankIfLost;                             // 0x57c
    bool m_requireFlankSuccessfulCompletion;        // 0x57d
    uint16_t m_pad57e;                              // 0x57e
    void* m_obFlankData;                            // 0x580
    bool m_shouldCrouch;                            // 0x584
    uint8_t m_pad585[3];                            // 0x585
    void* m_obCrouchData;                           // 0x588
    bool m_shouldMelee;                             // 0x58c
    bool m_meleeNeedsSight;                         // 0x58d
    uint16_t m_pad58e;                              // 0x58e
    unsigned int m_shouldMeleeExpirationTime;       // 0x590
    int m_meleeType;                                // 0x594
    void* m_obMeleeData;                            // 0x598
    bool m_shouldClose;                             // 0x59c
    uint8_t m_pad59d[3];                            // 0x59d
    EnemyTime m_endCloseTime;                       // 0x5a0
    bool m_isProne;                                 // 0x5a8
    bool m_needsToThrowBackGrenade;                 // 0x5a9
    uint16_t m_pad5aa;                              // 0x5aa
    EnemyTime m_throwBackGrenadeExpireTime;         // 0x5ac
    EnemyTime m_throwBackGrenadeDetonateTime;       // 0x5b4
    EnemyTime m_waitForMeleeExpireTime;             // 0x5bc
    Instance* m_meleeAttacker;                      // 0x5c4
    uint8_t m_pad5c8[8];                            // 0x5c8
    AlignData m_meleeAlign;                         // 0x5d0
    EnemyTime m_waitForGrappledCounterExpireTime;   // 0x600
    bool m_grappleCounterIsBlock;                   // 0x608
    uint8_t m_pad609[3];                            // 0x609
    EnemyTime m_waitForMeleeCounterExpireTime;      // 0x60c
    Instance* m_meleeCounterAttackTarget;           // 0x614
    void* m_obCounterAttackData;                    // 0x618
    EnemySense* m_slapstickTarget;                  // 0x61c
    bool m_needsToBePulled;                         // 0x620
    uint8_t m_pad621[3];                            // 0x621
    void* m_puller;                                 // 0x624
    bool m_needsToRush;                             // 0x628
    uint8_t m_pad629[7];                            // 0x629
    cdc::Vector3 m_moveAwayPos;                     // 0x630
    void* m_obMoveAwayData;                         // 0x640
    int16_t m_moveAwayUnit;                         // 0x644
    bool m_needsToMoveAway;                         // 0x646
    bool m_shouldHeal;                              // 0x647
    void* m_obMoveAttackData[3];                    // 0x648
    uint8_t m_pad654[12];                           // 0x654

    // 0x004939d0 (PDB: 0x00495510)
    explicit EnemyCombat(Instance* inst);
    // 0x004927f0 (PDB: 0x004942e0)
    void ClearCombatStepData();
    // 0x00492860 (PDB: 0x00494350)
    void ClearAttackAllowed();
    // 0x004aba00 (in enemydata.cpp)
    void ClearLastMovePos();
    bool InMovePosLimits(const cdc::Vector3& pos, const cdc::Vector3& targetPos) const;
    void SetLastHitTime(const EnemyTime& now, bool isBigHit);                               // 0x004abc90
    void AddMovePosLimit(int markerID, int unitID, int radius, int pursueRadius);           // 0x004ad630
    void AddPlaneMovePosLimit(Instance* inst, int markerID, int unitID);                    // 0x004abac0
    void SetGlobalBlockAttackTime(const EnemyTime& now, int duration);                      // 0x004acce0
    void GetPanicRunData(cdc::Vector3& startPos, int& startUnit, cdc::Vector3& movePos,
                         int& moveUnit, void*& obMoveData, InstanceHandle& threat,
                         InstanceHandle& grenade) const;                                    // 0x00496340
    void SetPanicTime(const EnemyTime& now, int duration);                                  // 0x004b30c0 (PDB: 0x004b4c30)
    void SetThrownGrenade(Instance* grenade);                                               // 0x004b3120 (PDB: 0x004b4c90)
    void SetWaitForMeleeHitData(const EnemyTime& now, float duration, Instance* attacker,
                                const AlignData& align);                                    // 0x004b3140 (PDB: 0x004b4cb0)
    void SetWaitForGrappledCounterData(const EnemyTime& now, float duration, bool isBlock); // 0x004b3190 (PDB: 0x004b4d00)
    void SetPanicRunData(const cdc::Vector3& startPos, int startUnit,
                         const cdc::Vector3& movePos, int moveUnit, void* obMoveData,
                         const InstanceHandle& threat, const InstanceHandle& grenade);      // 0x004b31d0 (PDB: 0x004b4d40)
    void RelocateCoords(const cdc::Vector3& offset);                                        // 0x004b4030 (PDB: 0x004b5ba0)
};
static_assert(sizeof(EnemyCombat) == 0x660, "EnemyCombat size mismatch");

struct VMarkerData;

// PDB TI: EnemyPositionTracker / size: 0x1c (28 bytes)
class EnemyPositionTracker : public EnemyProcess {
public:
    // PDB TI: 0x7ea5 / size: 0x30 (48 bytes)
    struct alignas(16) EnemyPositionTrackerMovePointData {
        cdc::Vector3 m_pos;         // 0x00
        int m_unitID;               // 0x10
        VMarkerData* m_coverData;   // 0x14
        int m_idx;                  // 0x18
        Instance* m_stationaryGun;  // 0x1c
        int m_numOcc;               // 0x20
        int m_islandID;             // 0x24
        uint8_t m_pad28[8];         // 0x28
    };

    Instance* m_instance;   // 0x14
    bool m_created;         // 0x18
    uint8_t m_pad19[3];     // 0x19

    explicit EnemyPositionTracker(Instance* inst = nullptr);                    // 0x004b8ae0 (PDB: 0x004ba650)
    void Update() override;                                                     // 0x004ba220 (PDB: 0x004bbd90 / DoProcess)
    ~EnemyPositionTracker() override = default;

    bool Create(Instance* inst);                                                // 0x004bb6c0 (PDB: 0x004bd230)
    void Destroy(Instance* inst);                                               // 0x004ba2a0 (PDB: 0x004bbe10)
    void ResetInstanceIter(float radius);                                       // 0x004ba2d0 (PDB: 0x004bbe40)
    Instance* GetNextInstance();                                                // 0x004ba2f0 (PDB: 0x004bbe60)
    bool MovePointOccuped(int idx, Instance* excludeInst, int maxOcc, float radius); // 0x004b8b40 (PDB: 0x004ba6b0)
    void SetMovePointOccupier(const cdc::Vector3& pos);                         // 0x004bb7b0 (PDB: 0x004bd320)
    bool GetNextMovePoint(EnemyPositionTrackerMovePointData* outData, Instance** outOcc, int type, float maxDist); // 0x004ba330 (PDB: 0x004bbea0)
    bool IsUnderwater();                                                        // 0x004ba540 (PDB: 0x004bc0b0)
    void SetDiedInPMarker();                                                    // 0x004ba690 (PDB: 0x004bc200)

private:
    void ResetMarkupIter();                                                     // 0x004ba310 (PDB: 0x004bbe80)
};
static_assert(sizeof(EnemyPositionTracker::EnemyPositionTrackerMovePointData) == 0x30,
              "EnemyPositionTrackerMovePointData size mismatch");
static_assert(sizeof(EnemyPositionTracker) == 0x1c, "EnemyPositionTracker size mismatch");

// PDB TI: EnemyPatrolPath / size: 0x150 (336 bytes)
struct alignas(16) EnemyPatrolPath {
    Instance* m_instance;               // 0x000
    int m_type;                         // 0x004
    int m_idx;                          // 0x008
    int16_t m_delta;                    // 0x00c
    uint16_t m_pad0e;                   // 0x00e
    cdc::Vector3 m_patrolPos[8];        // 0x010
    cdc::Vector3 m_patrolLookPos[8];    // 0x090
    EnemyFlags<int, 8> m_patrolShouldLook; // 0x110
    int16_t m_waittime[8];              // 0x114
    int16_t m_anim[8];                  // 0x124
    int16_t m_mode[8];                  // 0x134
    int m_numPatrolPos;                 // 0x144
    uint8_t m_pad148[8];                // 0x148

    explicit EnemyPatrolPath(Instance* inst = nullptr)
        : m_instance(inst), m_type(0), m_idx(-1), m_delta(1), m_numPatrolPos(0)
    {
        m_patrolShouldLook.ClearAll();
    }

    void RelocateCoords(const cdc::Vector3& offset);    // 0x004ae540
    void SetPatrolPos(int idx);                         // 0x004ac960
    bool AddPatrol(void* patrolData);                   // 0x004b08c0
};
static_assert(sizeof(EnemyPatrolPath) == 0x150, "EnemyPatrolPath size mismatch");

// PDB TI: EnemyFireTeam / size: 0x20 (32 bytes)
class EnemyFireTeam : public EnemyProcess {
public:
    int m_fireTeamID;       // 0x14
    Instance* m_instance;   // 0x18
    int16_t m_leaderID;     // 0x1c
    uint16_t m_pad1e;       // 0x1e

    explicit EnemyFireTeam(Instance* inst = nullptr);
    void Update() override;
    ~EnemyFireTeam() override = default;

    void RemoveFromTeam();  // 0x004abf40
    bool InMovePosLimits(const cdc::Vector3& pos) const;
};
static_assert(sizeof(EnemyFireTeam) == 0x20, "EnemyFireTeam size mismatch");

// PDB TI: EnemyTacticTracker / size: 0x470 (1136 bytes)
class alignas(16) EnemyTacticTracker : public EnemyProcess {
public:
    Instance* m_instance;                   // 0x014
    EnemySenseHandle m_target;              // 0x018
    uint32_t m_tacticBits;                  // 0x020 (14 bitfields)
    unsigned int m_lastCWTime;              // 0x024
    unsigned int m_lastCCWTime;             // 0x028
    unsigned int m_lastApproachTime;        // 0x02c
    unsigned int m_lastRetreatTime;         // 0x030
    unsigned int m_lastSeenTime;            // 0x034
    uint8_t m_pad038[8];                    // 0x038
    cdc::Vector3 m_lastSeenTargetPos;       // 0x040
    cdc::Vector3 m_avgTargetVel;            // 0x050
    cdc::Vector3 m_posHistory[30];          // 0x060 (480 bytes)
    int m_posHistoryIndex;                  // 0x240
    uint8_t m_pad244[12];                   // 0x244
    cdc::Vector3 m_targetPosHistory[30];    // 0x250 (480 bytes)
    int m_targetPosHistoryIndex;            // 0x430
    unsigned int m_reversalHistory[10];     // 0x434 (40 bytes)
    int m_reversalHistoryIndex;             // 0x45c
    float m_localAimLag;                    // 0x460
    float m_enterLOSLag;                    // 0x464
    float m_enterLOSDecayRate;              // 0x468
    uint32_t m_pad46c;                      // 0x46c

    explicit EnemyTacticTracker(Instance* inst);    // 0x004adfe0
    void Update() override;
    ~EnemyTacticTracker() override = default;
};
static_assert(sizeof(EnemyTacticTracker) == 0x470, "EnemyTacticTracker size mismatch");

// PDB TI: EnemyRagdollImpulses / size: 0x260 (608 bytes)
struct alignas(16) EnemyRagdollImpulses {
    EnemyTime m_lastArrivalTime;            // 0x000
    int m_impulseCount;                     // 0x008
    uint32_t m_pad00c;                      // 0x00c
    cdc::Vector3 m_impulsePos[9];           // 0x010 (144 bytes)
    cdc::Vector3 m_impulse[9];              // 0x0a0 (144 bytes)
    cdc::Vector3 m_linearVelocity;          // 0x130
    int m_explosionCount;                   // 0x140
    uint8_t m_pad144[12];                   // 0x144
    cdc::Vector3 m_explosionPos[9];         // 0x150 (144 bytes)
    float m_explosionRadius[9];             // 0x1e0 (36 bytes)
    float m_explosionMagnitude[9];          // 0x204 (36 bytes)
    uint8_t m_pad228[8];                    // 0x228
    cdc::Vector3 m_magnetPos[2];            // 0x230 (32 bytes)
    int m_radius[2];                        // 0x250 (8 bytes)
    float m_strength[2];                    // 0x258 (8 bytes)

    EnemyRagdollImpulses() : m_impulseCount(0), m_explosionCount(0)
    {
        m_radius[0] = 0;
        m_radius[1] = 0;
        m_strength[0] = 0.0f;
        m_strength[1] = 0.0f;
    }

    void RelocateCoords(const cdc::Vector3& offset);                                // 0x004b4100 (PDB: 0x004b5c70)
    void AddImpulse(const cdc::Vector3& pos, const cdc::Vector3& impulse);          // 0x004ac220
    void AddExplosion(const cdc::Vector3& pos, float radius, float magnitude);      // 0x004ac2e0
};
static_assert(sizeof(EnemyRagdollImpulses) == 0x260, "EnemyRagdollImpulses size mismatch");

// PDB TI: EnemyBarksData / size: 0x14 (20 bytes)
struct EnemyBarksData {
    void* m_barksMain;      // 0x00
    void* m_barks;          // 0x04
    int m_barksObjectID;    // 0x08
    int m_barksIndex;       // 0x0c
    int m_dummyToneID;      // 0x10

    EnemyBarksData()
        : m_barksMain(nullptr), m_barks(nullptr), m_barksObjectID(0), m_barksIndex(-1), m_dummyToneID(0) {}

    void Remove();  // 0x004ac670
};
static_assert(sizeof(EnemyBarksData) == 0x14, "EnemyBarksData size mismatch");

// PDB TI: EnemyMoveNavRoute / size: 0x140 (320 bytes)
struct alignas(16) EnemyMoveNavRoute {
    uint8_t m_routeData[0x134]; // 0x000
    int m_count;                // 0x134
    uint8_t m_pad138[8];        // 0x138

    EnemyMoveNavRoute() : m_count(0) {}

    void RelocateCoords(const cdc::Vector3& offset);    // 0x004bd5d0
};
static_assert(sizeof(EnemyMoveNavRoute) == 0x140, "EnemyMoveNavRoute size mismatch");

// PDB TI: EnemyCheckedProjectileList / size: 0x24 (36 bytes)
struct EnemyCheckedProjectileList {
    int m_currCheckedProjectile;        // 0x00
    InstanceHandle m_checkedProjectile[4]; // 0x04

    EnemyCheckedProjectileList();                   // 0x004acaf0
    void AddCheckedProjectile(Instance* inst);      // 0x004acb10
    bool IsCheckedProjectile(Instance* inst) const; // 0x004acb50
};
static_assert(sizeof(EnemyCheckedProjectileList) == 0x24, "EnemyCheckedProjectileList size mismatch");

// PDB TI: EnemyLean / size: 0x04 (4 bytes)
struct EnemyLean {
    float m_ratio;  // 0x00

    EnemyLean() : m_ratio(0.5f) {}
};
static_assert(sizeof(EnemyLean) == 0x04, "EnemyLean size mismatch");

// ============================================================================
// Boss / Extra Data Types (shared across enemydata.cpp, enemymessage.cpp, etc.)
// ============================================================================
struct alignas(16) ForceMonsterTeslaCoilItem {
    bool m_isValid;             // 0x00
    uint8_t m_pad01[15];        // 0x01
    cdc::Vector3 m_pos0;        // 0x10
    cdc::Vector3 m_pos1;        // 0x20
};
static_assert(sizeof(ForceMonsterTeslaCoilItem) == 0x30, "ForceMonsterTeslaCoilItem size");

struct alignas(16) ForceMonsterTeleportItem {
    bool m_isValid;             // 0x00
    uint8_t m_pad01[15];        // 0x01
    cdc::Vector3 m_pos;         // 0x10
    float m_fwdAngle;           // 0x20
    uint8_t m_pad24[12];        // 0x24
};
static_assert(sizeof(ForceMonsterTeleportItem) == 0x30, "ForceMonsterTeleportItem size");

struct alignas(16) ForceMonsterData {
    ForceMonsterTeslaCoilItem m_teslaCoilData[4];   // 0x000
    ForceMonsterTeleportItem m_teleportData[4];     // 0x0c0
    float m_healthBarFraction;                      // 0x180
    int16_t m_pushEventTriggerID;                   // 0x184
    int16_t m_pullEventTriggerID;                   // 0x186
    int16_t m_wallEventTriggerID;                   // 0x188
    int16_t m_coilEventTriggerID;                   // 0x18a
    int16_t m_coilReturnEventTriggerID;             // 0x18c
    uint16_t m_pad18e;                              // 0x18e

    // 0x004ace80 (PDB: 0x004ae9f0)
    void RelocateCoords(const cdc::Vector3& offset)
    {
        for (int i = 0; i < 4; ++i) {
            if (m_teslaCoilData[i].m_isValid) {
                m_teslaCoilData[i].m_pos0 = m_teslaCoilData[i].m_pos0 + offset;
                m_teslaCoilData[i].m_pos1 = m_teslaCoilData[i].m_pos1 + offset;
            }
            if (m_teleportData[i].m_isValid) {
                m_teleportData[i].m_pos = m_teleportData[i].m_pos + offset;
            }
        }
    }
};
static_assert(sizeof(ForceMonsterData) == 0x190, "ForceMonsterData size");

struct ForceMonsterReduxData {
    int m_numHits;                      // 0x00
    int m_realHits;                     // 0x04
    EnemyTime m_startHealthBar;         // 0x08
    EnemyTime m_startAmandaFadeTime;    // 0x10
    int m_amandaFadeTime;               // 0x18
    float m_amandaStartFadeValue;       // 0x1c
    bool m_interacted;                  // 0x20
    bool m_amandaFadeOut;               // 0x21
    uint16_t m_pad22;                   // 0x22
};
static_assert(sizeof(ForceMonsterReduxData) == 0x24, "ForceMonsterReduxData size");

struct alignas(16) SeaSerpentData {
    cdc::Vector3 m_targetPos;           // 0x00
    cdc::Euler m_targetRot;             // 0x10
    int m_unitID;                       // 0x20
    int m_investigateArea;              // 0x24
    int m_tryInvestigateArea;           // 0x28
    int m_blockAttackTime;              // 0x2c
    void* m_solver;                     // 0x30
    void* m_htSolver;                   // 0x34
    float m_lastDamage;                 // 0x38
    float m_lastForce;                  // 0x3c
    int m_lastAngle;                    // 0x40
    int m_lastStrikeTime;               // 0x44
    void* m_lastRange;                  // 0x48
    void* m_obStickySpitData;           // 0x4c
    void* m_obSweepStrikeData;          // 0x50
    void* m_obTargetedStrikeData;       // 0x54
    void* m_lastAttackWarnAnim;         // 0x58
    void* m_lastAttackAnim;             // 0x5c
    void* m_lastSubmergeAnim;           // 0x60
    void* m_lastSurfaceAnim;            // 0x64
    void* m_IKAnimComponent;            // 0x68
    cdc::Matrix* m_IKMatrixList;        // 0x6c
    cdc::Quat* m_IKSrcQuatList;         // 0x70
    cdc::Quat* m_IKTSQuatList;          // 0x74
    cdc::Quat* m_IKDstQuatList;         // 0x78
    EnemyTime m_IKStartRampTime;        // 0x7c
    EnemyTime m_IKEndRampTime;          // 0x84
    float m_IKRampLastFactor;           // 0x8c
    BaseInstance* m_lastShotByPlayer;   // 0x90
    EnemyTime m_lastSurfaceTime;        // 0x94
    bool m_tsOut;                       // 0x9c
    bool m_headTrack;                   // 0x9d
    bool m_atLeft;                      // 0x9e
    bool m_facingForward;               // 0x9f
    bool m_grabAndThrow;                // 0xa0
    bool m_grabAndThrowKilledPlayer;    // 0xa1
    bool m_blockGrabAndThrow;           // 0xa2
    bool m_broken[4];                   // 0xa3
    uint8_t m_padA7[9];                 // 0xa7

    // 0x004ae200 (PDB: 0x004afd70)
    void RelocateCoords(const cdc::Vector3& offset)
    {
        m_targetPos = m_targetPos + offset;
    }
};
static_assert(sizeof(SeaSerpentData) == 0xb0, "SeaSerpentData size");

struct TrainingDummyData {
    int16_t m_marioEventTriggerID;          // 0x00
    int16_t m_jumpKickEventTriggerID;       // 0x02
    int16_t m_jackieChanEventTriggerID;     // 0x04
    int16_t m_groinKickEventTriggerID;      // 0x06
    int16_t m_grappleEventTriggerID;        // 0x08
    int16_t m_slideTackleEventTriggerID;    // 0x0a
};
static_assert(sizeof(TrainingDummyData) == 0x0c, "TrainingDummyData size");

// PDB TI: EnemyExtraData / size: 0x08 (8 bytes)
struct EnemyExtraData {
    int m_extraDataType;    // 0x00 (-1 = none, 0 = ForceMonster, 1 = SeaSerpent, 2 = ForceMonsterRedux, 3 = TrainingDummy)
    void* m_extraData;      // 0x04

    EnemyExtraData() : m_extraDataType(-1), m_extraData(nullptr) {}

    // 0x004928a0 (PDB: 0x00494390)
    void Destroy();

    void* CreateForceMonsterData();         // 0x004ab660
    void* CreateForceMonsterReduxData();    // 0x004ab6e0
    void* CreateSeaSerpentData();           // 0x004ad3f0
    void* CreateTrainingDummyData();        // 0x004ab740
    void* GetForceMonsterData();            // 0x004ab6c0
    void* GetSeaSerpentData();              // 0x004ab6d0
    void* GetForceMonsterReduxData();       // 0x004ab730
    void* GetTrainingDummyData();           // 0x004ab760
};
static_assert(sizeof(EnemyExtraData) == 0x08, "EnemyExtraData size mismatch");

// PDB TI: 0x7ce1 / size: 0x2420 (9248 bytes)
struct alignas(16) EnemyData {
    EnemyFlags<int, 28> m_flags;                        // 0x0000
    EnemyFlags<int, 32> m_deactivatedDisabledGeom;      // 0x0004
    EnemyWeapon m_weapon;                               // 0x0008
    EnemyWeapon m_altWeapon;                            // 0x0038
    EnemyWeapon m_altDropWeapon;                        // 0x0068
    EnemyHealthPack m_healthPack;                       // 0x0098
    EnemyFirstThings m_firstThings;                     // 0x00c4
    EnemyProxyAdjust m_proxyAdjust;                     // 0x00dc
    EnemyObjectDataControl m_objectDataControl;         // 0x00f4
    uint32_t m_pad0fc;                                  // 0x00fc
    EnemySensesControl m_sensesControl;                 // 0x0100
    EnemySensesPositionUpdate m_sensesPositionUpdate;   // 0x0970
    uint8_t m_pad988[8];                                // 0x0988
    EnemyAnimControl m_animControl;                     // 0x0990
    EnemyGrounding m_grounding;                         // 0x0a20
    EnemyBehaviorControl m_behaviorControl;             // 0x0b80
    EnemyStateControl m_stateControl;                   // 0x0bb4
    EnemyMessageControl m_messageControl;               // 0x1040
    CdcEnemyNav m_cdcNavigation;                        // 0x1048
    BaseNav* m_pNavigation;                             // 0x1058
    uint32_t m_pad105c;                                 // 0x105c
    EnemyRouting m_routing;                             // 0x1060
    EnemyHealth m_health;                               // 0x13b0
    EnemyAttackWave m_attackWave;                       // 0x13b8
    uint8_t m_pad13c8[8];                               // 0x13c8
    EnemyCombat m_combat;                               // 0x13d0
    EnemyPositionTracker m_posTracker;                  // 0x1a30
    uint32_t m_pad1a4c;                                 // 0x1a4c
    EnemyPatrolPath m_patrolPath;                       // 0x1a50
    EnemyFireTeam m_fireTeam;                           // 0x1ba0
    EnemyTacticTracker m_tacticTracker;                 // 0x1bc0
    EnemyRagdollImpulses m_ragdollImpulses;             // 0x2030
    EnemyBarksData m_barksData;                         // 0x2290
    uint8_t m_pad22a4[12];                              // 0x22a4
    EnemyMoveNavRoute m_moveData;                       // 0x22b0
    EnemyCheckedProjectileList m_checkedProj;           // 0x23f0
    EnemyLean m_leanData;                               // 0x2414
    EnemyExtraData m_extraData;                         // 0x2418

    // 0x00493d20 (PDB: 0x00495860)
    explicit EnemyData(Instance* inst);
    // 0x00492d90 (PDB: 0x004948d0)
    ~EnemyData();

    // 0x004b4160 (PDB: 0x004b5d00)
    void RelocateCoords(const cdc::Vector3& offset);
};
static_assert(sizeof(EnemyData) == 0x2420, "EnemyData size mismatch");

// Global drop object / fire team / barks / proxy API (Original: game/enemy/enemydata.cpp)
bool ENEMY_CheckEnemyObjectData(Instance* inst);                    // 0x004ac830 (PDB: 0x004ae3d0)
void ENEMY_InitBarksObjectTracker();                                // 0x004ac860 (PDB: 0x004ae400)
void ENEMY_InitDropObjectTracker();                                 // 0x004ac8a0 (PDB: 0x004ae440)
void ENEMY_ReplaceOldestInDropObjectTracker(Instance* inst);        // 0x004ac8b0 (PDB: 0x004ae450)
void ENEMY_RemoveFromDropObjectTracker(Instance* inst);             // 0x004ac8d0 (PDB: 0x004ae470)
void ENEMY_ResetGlobalTime();                                       // 0x004ad120 (PDB: 0x004aecc0)
void ENEMY_InitFireTeams();                                         // 0x004ae1f0 (PDB: 0x004afd90)
void ENEMY_InitCharacterProxy(Instance* inst);                      // 0x004ae560 (PDB: 0x004b0100)
void ENEMY_RemoveCharacterProxy(Instance* inst);                    // 0x004ae7d0 (PDB: 0x004b0370)
void ENEMY_KillCharacterProxy(Instance* inst);                      // 0x004ae820 (PDB: 0x004b03c0)
void ENEMY_TurnOnProxyCollision(Instance* inst);                    // 0x004ae840 (PDB: 0x004b03e0)
void ENEMY_TurnOffProxyCollision(Instance* inst);                   // 0x004ae870 (PDB: 0x004b0410)
void ENEMY_TurnOffAnimatedGeomCollision(Instance* inst);            // 0x004ae8a0 (PDB: 0x004b0440)
void ENEMY_TurnOnAnimatedGeomCollision(Instance* inst);             // 0x004b0950 (PDB: 0x004b24f0)
void ENEMY_ProcessIntroData(Instance* inst);                        // 0x004b05b0 (PDB: 0x004b2150)
