#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeInstanceTransformNode;
class SeMenu;

class SeDefinitionTransformNode : public SeDefinitionNode
{
public:
	virtual ~SeDefinitionTransformNode(); // 0x0056AC60
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056A090
	virtual int OnScheduledForDeletion(); // 0x00659910
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0056AAB0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0056AAB0
	virtual SeManagerBase* GetManager() const; // 0x0056AAC0
	virtual int GetManagerListVisible(); // 0x0056AAE0
	virtual unsigned int GetMetaFileSerialise() const; // 0x0056AAF0
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x0056AB00
	virtual void InstanceDataAndHeirarchy(SeInstanceNode* instance, SeInstanceNode* parent, unsigned int flags); // 0x0056AEE0

	static SE_RTTI m_SE_RTTI;  // 0x00EAC638

	SeDefinitionTransformNode();  // 0x0056AC00
	void InstanceData(SeInstanceTransformNode* instance);  // 0x0056B130

	SlSimdMath::SlMatrix4 m_matrix; // +0x80
	unsigned int m_inheritTransforms; // +0xC0
	unsigned int m_transformFlags; // +0xC4
};

#include "SlCore/Common/SeWeakPtr.h"
#include "SeInstanceNode.h"

class SeManagerBase;

class SeInstanceTransformNode : public SeInstanceNode
{
public:
	// m_flags: the animator channels driving the node (the definition's m_transformFlags has the same). Guessed: the names.
	enum
	{
		kAnim_JointAnimated = 1,  // the matrix is a joint's
		kAnim_JointMask = 0x7FE,  // the joint, signed
		kAnim_VisibleAnimated = 0x800,  // a channel shows / hides the node
		kAnim_VisibleChannelMask = 0x3FF000,  // the channel
		kAnim_VisibleChannelShift = 0xC
	};

	virtual ~SeInstanceTransformNode(); // 0x0056AD70
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0056A380
	virtual int OnScheduledForDeletion(); // 0x0056AA10
	virtual int OnCommitCurrentTransformToInitialState(); // 0x0056AEA0
	virtual int OnReset(); // 0x0056B8E0
	virtual int OnPostLoadResolve(); // 0x0056B830
	virtual int OnCreatedObjectFromFile() override; // 0x00569FC0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0056AB10
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0056AB10
	virtual SeManagerBase* GetManager() const; // 0x0056AB20
	virtual int GetManagerListVisible(); // 0x0056AB40
	virtual unsigned int GetMetaFileSerialise() const; // 0x0056AB50
	virtual void SetMetaFileSerialise(unsigned int serialise); // 0x0056AB60
	virtual void OnRemovedFromGraphInternal(); // 0x0056ADB0
	virtual void OnAddedToGraphInternal() override; // 0x0056ADD0
	virtual void OnUpdateWorldTransform(); // 0x0056B290
	virtual void OnUpdatedWorldMatrix() {} // 0x0075B850
	virtual int SetAnimatorPtr(SeGraphNode* animator) { m_pAnimator = animator; return 0; } // 0x00401AC0

	static SE_RTTI m_SE_RTTI;  // 0x00EBDEA8

	SeInstanceTransformNode();  // 0x0056ACA0

	// The local matrix has been written: the world matrix is worked out again, and in the editor it is the initial one
	// too (names guessed)
	void LocalMatrixChanged()
	{
		m_bLocalChanged = 1;
		SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_initialMatrix, m_local);
		}
	}

	void SetLocalMatrix(const SlSimdMath::SlMatrix4& matrix)
	{
		SlSimdMath::CopyMatrix(m_local, matrix);
		m_bLocalChanged = 1;
		SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_initialMatrix, m_local);
		}
	}

	SlSimdMath::SlMatrix4 m_initialMatrix; // +0x80
	SlSimdMath::SlMatrix4 m_local; // +0xC0
	SlSimdMath::SlMatrix4 m_world; // +0x100
	SlSimdMath::SlMatrix4* m_pPreviousWorld; // +0x140
	unsigned int m_unknown144; // +0x144
	unsigned int m_unknown148; // +0x148
	unsigned int m_unknown14C; // +0x14C
	// m_transformFlags: the bits of m_bInheritTransforms and m_bLocalChanged. Guessed: the names.
	enum
	{
		kTransform_Inherit = 1,
		kTransform_LocalChanged = 4
	};

	union
	{
		unsigned int m_transformFlags;
		struct
		{
			unsigned int m_bInheritTransforms : 1;
			unsigned int m_bParentInGraph : 1;
			unsigned int m_bLocalChanged : 1;
		};
	}; // +0x150
	unsigned int m_flags; // +0x154
	SeWeakPtr<SeGraphNode> m_pAnimator; // +0x158
};

#include "SeTransformManager_Platform.h"
#include "SeCore/Common/SeManagerBase.h"

class SeTransformManager : public SeManagerBase
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x0056AA50
	SeManagerBase* GetManager() const;  // 0x0056AA60
	int GetManagerListVisible();  // 0x0056AA80
	unsigned int GetMetaFileSerialise() const;  // 0x0056AA90
	void SetMetaFileSerialise(unsigned int serialise);  // 0x0056AAA0
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EBB8A8
	static SeTransformManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A370
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00569FB0
	SeTransformManager();  // 0x0056A990
	~SeTransformManager();  // 0x0056AB70

	SeTransformManager_Platform m_platform; // +0xD0
};
