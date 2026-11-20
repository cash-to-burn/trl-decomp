#ifndef GAME_INVERSEKINEMATICS_H
#define GAME_INVERSEKINEMATICS_H

#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

// Size: 0x30 bytes (TI: 0x78af)
class alignas(16) IKSolver {
public:
    // Size: 0x40 bytes
    struct alignas(16) IKJoint {
        /* 0x00 */ cdc::Quat worldQuat;
        /* 0x10 */ cdc::Vector3 worldTrans;
        /* 0x20 */ cdc::Quat worldCorrectionQuat;
        /* 0x30 */ cdc::Vector3 debugTrans;
    };

    // 0x00459280 (PDB: 0x0045a900 / ??0IKSolver@@QAE@H@Z)
    explicit IKSolver(int boneCount);

    // 0x00459210 (PDB: 0x0045a890 / ??1IKSolver@@QAE@XZ)
    ~IKSolver();

    // 0x00459230 (PDB: 0x0045a8b0 / ?SetTargetTrans@IKSolver@@QAEXABVVector3@cdc@@@Z)
    void SetTargetTrans(const cdc::Vector3& targetTrans);

    // 0x00459250 (PDB: 0x0045a8d0 / ?GetCorrectionQuat@IKSolver@@QAE?AVQuat@cdc@@H@Z)
    cdc::Quat GetCorrectionQuat(int jointIndex);

    // 0x004592c0 (PDB: 0x0045a940 / ?SetJoint@IKSolver@@QAEXHABVQuat@cdc@@ABVVector3@3@@Z)
    void SetJoint(int jointIndex, const cdc::Quat& worldQuat, const cdc::Vector3& worldTrans);

    // 0x00459310 (PDB: 0x0045a990 / ?Solve@IKSolver@@QAEXXZ)
    void Solve();

private:
    /* 0x00 */ int m_boneCount;
    /* 0x04 */ IKJoint* m_joints;
    /* 0x08 */ uint32_t m_pad08[2];
    /* 0x10 */ cdc::Vector3 m_targetTrans;
    /* 0x20 */ int m_maxIterations;
    /* 0x24 */ uint32_t m_pad24[3];
};

static_assert(sizeof(IKSolver::IKJoint) == 0x40, "IKSolver::IKJoint size mismatch");
static_assert(offsetof(IKSolver::IKJoint, worldCorrectionQuat) == 0x20, "IKJoint::worldCorrectionQuat offset mismatch");
static_assert(sizeof(IKSolver) == 0x30, "IKSolver size mismatch");

#endif // GAME_INVERSEKINEMATICS_H
