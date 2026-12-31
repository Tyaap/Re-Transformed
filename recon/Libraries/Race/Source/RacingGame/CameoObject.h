#pragma once
#include "SlCore/Common/SlColourf.h"
#include "Libraries/Race/Source/EntityVisibilityCallback.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeTArray.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "SlCore/Common/SeWeakPtr.h"

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

void AlignToDir(const SlSimdMath::SlVector4& direction, const SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& fallback, SlSimdMath::SlMatrix4& out);  // 0x00663280

class CameoBehaviourBase;
class SeInstanceEntityNode;

class CameoFader : public EntityVisibilityCallback
{
public:
	virtual void UpdateVisibility(SeInstanceEntityNode*, SlColourf<0, 1, 2, 3>&) override; // 0x006637A0

	CameoBehaviourBase* m_pBehaviour; // +0x4
};

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class CameoObjectDefinitionNode : public SeDefinitionTransformNode
{
public:
	virtual ~CameoObjectDefinitionNode(); // 0x00663520
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
	virtual int OnReset() override; // 0x0052CCC0
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x006634E0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x006634E0
	virtual SeManagerBase* GetManager() const override; // 0x006637C0
	virtual int GetManagerListVisible() override; // 0x006634F0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x00663500
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00663510
	virtual SePtr<SeInstanceNode> Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00664F00

	static SE_RTTI m_SE_RTTI;  // 0x00EA6BF8

	CameoObjectDefinitionNode();  // 0x006634C0
};

class SeAudio_Wwise_Event_InstanceNode;
class SeDefinitionNode;
class SeInstanceAnimationStreamNode;
class SeInstanceSplineNode;
class SeManagerBase;
class StateMachine;
class WeaponPodDefinitionNode;

class CameoObjectInstanceNode : public SeInstanceTransformNode
{
public:
	// m_cameoFlags. Guessed: the names.
	enum
	{
		kCameoFlag_ExplodeAtEnd = 1,
		kCameoFlag_WaitForSpline = 2,  // the respawn waits for the rest of the spline
		kCameoFlag_WaitForTrigger = 4,  // it stays waiting at the start
		kCameoFlag_LeaderSpeed = 8,  // the speed follows the leader
		kCameoFlag_MoveInAction = 0x10,  // it stands still while idle
		kCameoFlag_StopSpline = 0x20,
		kCameoFlag_Cooldown = 0x80
	};

	// behaviour types (m_initialBehaviour, GoToBehaviour); enumerator names from behaviourList, type name guessed
	enum EBehaviour
	{
		Behaviour_StaticFidgetFacePlayer, Behaviour_AnimatedHazard, Behaviour_AnimatedDropper,
		Behaviour_AnimatedDropperFollowTrack, Behaviour_StaticFidget, Behaviour_AttackerFollowTrack,
		Behaviour_AttackStatic, Behaviour_Flagman
	};
	virtual ~CameoObjectInstanceNode(); // 0x00664FE0
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x006650A0
	virtual int OnCreate() override; // 0x00663930
	virtual int OnScheduledForDeletion() override; // 0x00663AE0
	virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x00665080
	virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x00663900
	virtual void OnUpdate() override; // 0x00665020
	virtual int OnReset() override; // 0x00663870
	virtual int OnPostLoadResolve() override; // 0x006646A0
	virtual int OnCreatedObjectFromFile() override; // 0x0065AC90
	virtual SE_RTTI* GetSE_RTTI() const override; // 0x006641D0
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x006641D0
	virtual SeManagerBase* GetManager() const override; // 0x00664210
	virtual int GetManagerListVisible() override; // 0x006641E0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x006641F0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x00664200

	float SetSplinePosition(float distance, unsigned int align, const Se_TDataArray<float>* frameData);  // 0x00663C30
	static SE_RTTI m_SE_RTTI;  // 0x00E9C6E0

	void AlignCameoToSpline(const SlSimdMath::SlVector4& direction, const SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& fallback,
		SlSimdMath::SlMatrix4& out);  // 0x00663560
	void GoToBehaviour(unsigned int type);  // 0x006637E0
	void CleanDropItems();  // 0x00663820
	CameoBehaviourBase* GetBehaviour();  // 0x006638E0
	SePtr<SeNodeBase> GetItemToDrop(unsigned int index);  // 0x00663BE0
	SeInstanceAnimationStreamNode* PlayAnimation(SeInstanceAnimationStreamNode* stream, unsigned int loops, float blendTime);  // 0x00663E40
	SeInstanceAnimationStreamNode* PlayAnimation(unsigned int index, unsigned int loops, float blendTime);  // 0x00663F20
	CameoObjectInstanceNode();  // 0x00664020
	int FindPtrsFromUids();  // 0x00664500
	void CreateDropItems();  // 0x00664700
	void InitAudio();  // 0x006648C0
	void Init();  // 0x00664990

	SlSimdMath::SlVector4 m_splineState[2]; // +0x160
	unsigned int m_initialBehaviour; // +0x180
	SePtr<SeNodeBase> m_animator; // +0x184
	float m_activateRadius; // +0x18C
	float m_deActivateRadius; // +0x190
	SeWeakPtr<StateMachine> m_pStateMachine; // +0x194
	SePtr<SeInstanceSplineNode> m_spline; // +0x19C
	unsigned int m_splineUid; // +0x1A4
	int m_gameState; // +0x1A8
	Se_TPointerArray<SeInstanceAnimationStreamNode> m_animations; // +0x1AC
	float m_spawnTime; // +0x1C4
	float m_splineSpeed; // +0x1C8
	SePtr<SeAudio_Wwise_Event_InstanceNode> m_audio; // +0x1CC
	float m_splineStartPos; // +0x1D4
	unsigned int m_cameoFlags; // +0x1D8
	float m_minSplineSpeed; // +0x1DC
	SePtr<SeDefinitionNode> m_dropMesh; // +0x1E0
	unsigned int m_dropMeshUid; // +0x1E8
	float m_unknown1EC; // +0x1EC
	Se_TPointerArray<SeInstanceNode> m_dropItems; // +0x1F0
	SePtr<WeaponPodDefinitionNode> m_dropDefinition; // +0x208
	unsigned int m_initialCameoFlags; // +0x210
	float m_debugSplinePos; // +0x214
	CameoFader* m_pFader; // +0x218
	unsigned int m_unknown21C; // +0x21C
};
