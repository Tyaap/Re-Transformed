#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSkeleton/Common/SlSkeleton.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionAnimatorNode : public SeDefinitionTransformNode
{
public:
	virtual ~SeDefinitionAnimatorNode(); // 0x004F3A40
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x004F1530
	virtual int OnScheduledForDeletion() override; // 0x004F39B0
	virtual int OnCreatedObjectFromFile() override; // 0x004F15D0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x004F3950
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x004F3950
	virtual SeManagerBase* GetManager() const; // 0x004F3960
	virtual int GetManagerListVisible(); // 0x004F3980
	virtual unsigned int GetMetaFileSerialise() const; // 0x004F3990
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x004F39A0
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x004F30B0

	static SE_RTTI m_SE_RTTI;  // 0x00EA04A8

	SeDefinitionAnimatorNode();  // 0x004F3930

	SlResPtr<SlSkeleton> m_pSkeleton; // +0xD0
};

#include "SlAnimation/Common/SlAnimCompletion.h"
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "SeAnimatorStreams.h"
#include "SlCore/Common/SeWeakPtr.h"

class SeManagerBase;

class SeInstanceAnimatorNode : public SeInstanceTransformNode
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x004F2A20
	SeManagerBase* GetManager() const;  // 0x004F2A30
	int GetManagerListVisible();  // 0x004F2A50
	unsigned int GetMetaFileSerialise() const;  // 0x004F2A60
	void SetMetaFileSerialise(unsigned int serialise);  // 0x004F2A70
	void OnUpdate();  // 0x004F3520
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA4130
	const SlSimdMath::SlMatrix4* GetJointMatrix(unsigned int joint);  // 0x004F0230
	void SetJointMatrix(unsigned int joint, const SlSimdMath::SlMatrix4& matrix);  // 0x004F02A0
	void SetJointAnimated(unsigned int joint, int animated);  // 0x004F0320
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x004F1550
	int OnCreatedObjectFromFile();  // 0x004F1560
	~SeInstanceAnimatorNode();  // 0x004F2980
	void CreateEvaluationFrames();  // 0x004F2A80
	int SetAnimatorPtr(SeGraphNode* animator);  // 0x004F2D10
	SeInstanceAnimatorNode();  // 0x004F2D30
	int GetParentIndex(unsigned int joint);  // 0x004F2DC0
	int GetJointIndexFromName(const char* name);  // 0x004F2E10
	void OnChildRemoveFromGraph(const SePtr<SeNodeBase>& child);  // 0x004F2E40
	int OnPostLoadResolve();  // 0x004F3190
	int OnCreate();  // 0x004F31E0
	void OnDelete();  // 0x004F32B0
	int OnScheduledForDeletion();  // 0x0044C030
	void AddNodeToUpdate(const SePtr<SeInstanceNode>& stream, float time, float weight, bool blend);  // 0x004F3360
	float GetChannelValue(unsigned int channel);  // 0x0051E1A0

	SeWeakPtr<SeAnimatorStreamArray> m_pStreams; // +0x160
	SeWeakPtr<SlSimdMath::SlMatrix4> m_pMatrices; // +0x168
	SlSkeletonPose* m_pAnim; // +0x170
	SlAnimCompletion m_animCompletion; // +0x174
	unsigned short m_jointCount; // +0x178
	unsigned short m_channelCount; // +0x17A
	unsigned short m_cell; // +0x17C
	// m_updateFlags. Guessed: the names.
	enum
	{
		kUpdate_SkipHidden = 1,      // no update while the cell is out of sight
		kUpdate_StreamStopped = 2    // a stream has just stopped: one more update
	};

	unsigned short m_updateFlags; // +0x17E
};

class SeSkeleton : public SlSkeleton
{
public:
	int FindBone(const char* name);  // 0x004F2CC0
};
