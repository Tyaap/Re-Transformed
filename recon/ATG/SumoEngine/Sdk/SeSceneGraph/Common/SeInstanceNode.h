#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeFileNodeName.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SeGraphNode.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionNode;
class SeManagerBase;
class SeMenu;
class SeMessageBase;

class SeInstanceNode : public SeGraphNode
{
public:
	enum
	{
		kGraphFlag_InGraph = 1,
		kGraphFlag_InScene = 2  // its entity or task is with the scene manager
	};

	// m_sgFlags: the time frame and the definition link; m_graphFlags. Guessed: the names.
	enum
	{
		kSgFlag_TimeFrameMask = 0xF,
		kSgFlag_HasDefinition = 0x10,
		kSgFlag_DefinitionFromFile = 0x20
	};

	// the time frame (m_sgFlags & 0xF, the "TimeFrame" attribute).
	enum
	{
		kTimeFrame_Local = 0,
		kTimeFrame_Global = 1,
		kTimeFrame_Parent = 2,
		kTimeFrame_ParentPlusLocal = 3,
		kTimeFrame_GlobalPlusLocal = 4,
		kTimeFrame_GlobalPlusParentPlusLocal = 5
	};

	virtual ~SeInstanceNode(); // 0x00568CA0
	virtual void OnRegisterAttributes(SeAttribute* attributes, SeMenu*); // 0x00569610
	virtual void OnSyncDataFromDefinition(); // 0x00569350
	virtual int OnScheduledForDeletion(); // 0x00569050
	virtual void OnDelete(); // 0x00569270
	virtual int OnCreate(); // 0x0052CCC0 (folded)
	virtual int OnReset() { m_time = 0.0f; return SeGraphNode::OnReset(); } // 0x00401AB0
	virtual void OnMessage(SeMessageBase* message); // 0x00568D10
	virtual void SetDefinitionPtr(SeDefinitionNode*) override; // 0x00569280
	virtual int OnPostLoadResolve(); // 0x00569500
	virtual int OnCreatedObjectFromFile(); // 0x005693A0
	virtual SE_RTTI* GetSE_RTTI() const; // 0x0049D480
	virtual SE_RTTI* GetSE_RTTIPtr() const override; // 0x0049D480
	virtual SeManagerBase* GetManager() const override; // 0x0049D490
	virtual int GetManagerListVisible() override; // 0x0049D4B0
	virtual unsigned int GetMetaFileSerialise() const override; // 0x0049D4C0
	virtual void SetMetaFileSerialise(unsigned int) override; // 0x0049D4D0
	virtual void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int); // 0x004EFBF0

	int DerivesFrom(const SE_RTTI& rtti) const;  // 0x004F0420 (folded node body, vtable slot 55)
	int DerivesFrom(const unsigned int& classId) const;  // 0x00537130 (folded node body, vtable slot 54)
	static SE_RTTI m_SE_RTTI;  // 0x00EAD218
	SeDefinitionNode* GetDefinitionPtr() const { return m_nodeBits.m_definitionUnresolved ? 0 : m_pDefinition.Get(); }
	template <class T> T GetDefinitionPtr() const { return m_nodeBits.m_definitionUnresolved ? 0 : static_cast<T>(m_pDefinition.Get()); }
	static SeWeakPtr<SeDefinitionNode> ms_EmptyFilePtr;  // 0x00BC42A8 (what a flag 0x2000000 instance reads: GetDefinition returns either reference)
	const SeWeakPtr<SeDefinitionNode>& GetDefinition() const
	{
		return m_nodeBits.m_definitionUnresolved ? ms_EmptyFilePtr : m_pDefinition;
	}

	SeInstanceNode();  // 0x00568C60
	float GetLocalTimeStep() const;  // 0x00568CE0
	float GetTime();  // 0x00568DE0
	float GetTimeStep();  // 0x00568F90
	SlSimdMath::SlMatrix4* GetWorldMatrix() const;  // 0x00569190
	void ResetUnResolvedDefinition();  // 0x005691F0

	SeWeakPtr<SeDefinitionNode> m_pDefinition; // +0x68
	float m_speed; // +0x70
	float m_time; // +0x74
	unsigned int m_sgFlags; // +0x78
	unsigned int m_graphFlags; // +0x7C
	static const char* m_pTimeCatNames[6];  // 0x00B0AED0

	// Not in the original: bits of m_graphFlags changed in one step. In a light or a decal the main thread owns bit 1
	// (asked into the scene) and the render thread bit 2 (in the scene); each rewrote the whole word and could undo the
	// other's change, which left the node in the scene for good.
	void SetGraphFlags(unsigned int bits);
	void ClearGraphFlags(unsigned int bits);
};
