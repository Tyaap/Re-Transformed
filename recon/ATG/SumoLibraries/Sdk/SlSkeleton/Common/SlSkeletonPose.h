#pragma once

class SlSkeleton;
class SlSkeletonJointTransform;
namespace SlSimdMath { class SlMatrix4; }

class SlSkeletonPose
{
public:
    void EvaluateMatrices() const;  // 0x0064F170
    void EvaluateMatrices(const SlSkeletonJointTransform*);  // 0x0064F580
    void EvaluateUserData(float*);  // 0x0064FBA0
    SlSkeletonPose();  // 0x0064FC30
    void Clean();  // 0x0064FC60
    ~SlSkeletonPose();  // 0x0064FD10
    void Init(const SlSkeleton*);  // 0x0064FD20

    const SlSkeleton * m_pSkeleton; // +0x0
    unsigned int m_jointCount; // +0x4
    unsigned int m_floatCount; // +0x8
    unsigned int m_current; // +0xC
    SlSimdMath::SlMatrix4 * m_pLocals; // +0x10
    SlSimdMath::SlMatrix4 * m_pOverrides; // +0x14
    SlSimdMath::SlMatrix4 * m_pWorlds[2]; // +0x18
    float * m_pLocalFloats; // +0x20
    float * m_pWorldFloats[2]; // +0x24
    unsigned char * m_pJointFlags; // +0x2C
    int m_dirtyCount; // +0x30
};

// the joint flags (m_pJointFlags) and the root's parent index
const unsigned char kJoint_Override = 1;
const unsigned char kJoint_Ignore = 2;
const unsigned char kJoint_Dirty = 4;
const unsigned short kNoParent = 0xFFFF;
