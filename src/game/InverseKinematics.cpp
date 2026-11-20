#include "game/InverseKinematics.h"

// 0x00459280 (PDB: 0x0045a900 / ??0IKSolver@@QAE@H@Z)
IKSolver::IKSolver(int boneCount)
{
    m_boneCount = boneCount;
    m_joints = new IKJoint[boneCount];
    m_targetTrans = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_maxIterations = 50;
}

// 0x00459210 (PDB: 0x0045a890 / ??1IKSolver@@QAE@XZ)
IKSolver::~IKSolver()
{
    delete[] m_joints;
    m_joints = nullptr;
}

// 0x00459230 (PDB: 0x0045a8b0 / ?SetTargetTrans@IKSolver@@QAEXABVVector3@cdc@@@Z)
void IKSolver::SetTargetTrans(const cdc::Vector3& targetTrans)
{
    m_targetTrans = targetTrans;
}

// 0x00459250 (PDB: 0x0045a8d0 / ?GetCorrectionQuat@IKSolver@@QAE?AVQuat@cdc@@H@Z)
cdc::Quat IKSolver::GetCorrectionQuat(int jointIndex)
{
    return m_joints[jointIndex].worldCorrectionQuat;
}

// 0x004592c0 (PDB: 0x0045a940 / ?SetJoint@IKSolver@@QAEXHABVQuat@cdc@@ABVVector3@3@@Z)
void IKSolver::SetJoint(int jointIndex, const cdc::Quat& worldQuat, const cdc::Vector3& worldTrans)
{
    m_joints[jointIndex].worldQuat = worldQuat;
    m_joints[jointIndex].worldTrans = worldTrans;
}

// 0x00459310 (PDB: 0x0045a990 / ?Solve@IKSolver@@QAEXXZ)
void IKSolver::Solve()
{
    cdc::Vector3* origPos = new cdc::Vector3[m_boneCount];
    cdc::Vector3* pos = new cdc::Vector3[m_boneCount];
    float* boneLen = new float[m_boneCount];

    pos[0] = m_joints[0].worldTrans;
    for (int i = 1; i < m_boneCount; ++i) {
        origPos[i] = m_joints[i].worldTrans;
        pos[i] = m_joints[i].worldTrans;
        boneLen[i - 1] = (pos[i] - pos[i - 1]).Len3();
    }

    for (int iter = 0; iter < m_maxIterations; ++iter) {
        pos[m_boneCount - 1] = m_targetTrans;
        for (int i = m_boneCount - 2; i >= 1; --i) {
            const cdc::Vector3 delta = pos[i + 1] - pos[i];
            const float diff = boneLen[i] - delta.Len3();
            if (i == 1) {
                pos[2] += delta.UnitVec3() * diff;
            } else if (i == m_boneCount - 2) {
                pos[i] = pos[i] - delta.UnitVec3() * diff;
            } else {
                const float half = diff * 0.5f;
                pos[i] = pos[i] - delta.UnitVec3() * half;
                pos[i + 1] += delta.UnitVec3() * half;
            }
        }
    }

    cdc::Quat solvedParent = m_joints[0].worldQuat;
    cdc::Quat origParent = m_joints[0].worldQuat;
    for (int i = 2; i < m_boneCount; ++i) {
        const cdc::Quat invOrigParent = ~origParent;
        const cdc::Quat invSolvedParent = ~solvedParent;

        const cdc::Vector3 origLocal = invOrigParent.Rotate(m_joints[i].worldTrans - m_joints[i - 1].worldTrans);
        const cdc::Vector3 solvedLocal = invSolvedParent.Rotate(pos[i] - pos[i - 1]);

        cdc::Quat corr;
        corr.Build(origLocal, solvedLocal);
        m_joints[i - 1].worldCorrectionQuat = corr;

        const cdc::Quat relOrig = invOrigParent * m_joints[i - 1].worldQuat;
        solvedParent = (solvedParent * corr) * relOrig;
        origParent = m_joints[i - 1].worldQuat;
    }

    for (int i = 0; i < m_boneCount; ++i) {
        m_joints[i].debugTrans = pos[i];
    }

    delete[] origPos;
    delete[] pos;
    delete[] boneLen;
}
