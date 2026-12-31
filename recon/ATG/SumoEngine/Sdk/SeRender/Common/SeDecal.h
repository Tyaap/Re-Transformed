#pragma once
#include "SeDecalGeometry.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeDecal_Attributes.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeDecalManager : public SeManagerBase, public SeDecalData
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA96B8
	static SeDecalManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3B0
	void OnDeleteObjects();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62)
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu*);  // 0x005386F0
	SeDecalManager();  // 0x0053A9F0
	void RenderTaskOnCreateObjects(SlRenderContext& context, void*);  // 0x0053AB20
	int OnCreateObjects();  // 0x0053B850

	SeDecalPrimData m_mesh; // +0xD8
};

#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SeDefinitionMaterialNode;
class SeInstanceNode;

class SeDefinitionDecalNode : public SeDefinitionTransformNode, public SeDecalData
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EA64D8
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu* menu);  // 0x005389E0
	int OnPostLoadResolve();  // 0x00538ED0
	SeDefinitionDecalNode();  // 0x00539820
	void OnDeleteRenderThreadObjects(SlRenderContext&, void*);  // 0x00539950
	~SeDefinitionDecalNode();  // 0x00539C00
	int OnScheduledForDeletion();  // 0x00539E10
	SePtr<SeInstanceNode> Instance(const char* name, SeInstanceNode* parent, unsigned int flags);  // 0x0053B040
	void OnCreateRenderThreadObjects(SlRenderContext& context, void*);  // 0x0053BCA0
	int OnCreateObjects();  // 0x0053BFD0

	SePtr<SeDefinitionMaterialNode> m_materialNode; // +0xD8
	SlStringT<char> m_materialName; // +0xE0
	unsigned int m_uvSets; // +0x100
	SeDecalWordArray m_words; // +0x104
	char m_unknown11C[0x8];
	int m_mode; // +0x124
	SlStringT<char> m_surfaceType; // +0x128
	SlStringT<char> m_surfaceFlags; // +0x148
};

#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSceneDecal.h"
#include "SlRender/Common/SlPrimitive.h"

class SeDefinitionNode;
class SeManagerBase;

class SeInstanceDecalNode : public SeInstanceTransformNode, public SeDecalData
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SlResPtr<SeDecalGeometry> SetDecalGeometryPtr(SlResPtr<SeDecalGeometry> geometry);  // 0x00539030
	void OnDeleteDecalPrimTask(SlRenderContext&, void*);  // 0x0053B530
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EB0FD8
	static SlMutex ms_ClassMutex;  // 0x00BC40A0
	int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
	void OnRegisterAttributes(SeAttribute* attributes, SeMenu* menu);  // 0x00538400
	void OnUpdatedWorldMatrix();  // 0x00538EE0
	int OnCommitCurrentStateToInitialState();  // 0x00538F40
	void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x00539150
	void OnDelete();  // 0x00539960
	SeInstanceDecalNode();  // 0x00539E50
	SlSceneRef<SlSceneObject> GetSlSceneObject();  // 0x00539F10
	~SeInstanceDecalNode();  // 0x00539F40
	void OnAddedToGraph();  // 0x0053A030
	void OnCreateDecalPrimTask(SlRenderContext& context, void*);  // 0x0053B160
	void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x0053B5E0
	int OnScheduledForDeletion();  // 0x0053B870
	void SetDefinitionPtr(SeDefinitionNode* definition);  // 0x0053B920
	void OnRemovedFromGraph();  // 0x0053BA50

	unsigned int m_sortValue; // +0x168
	unsigned int m_uvIndex; // +0x16C
	unsigned int m_projectionDirty; // +0x170
	unsigned int m_bindToParent; // +0x174
	unsigned int m_hasCollision; // +0x178
	unsigned int m_numTriangles; // +0x17C
	SlResPtr<SlPrimitive> m_primitive; // +0x180
	SlSceneRef<SlSceneDecal> m_pSceneEntity; // +0x184
	SlResPtr<SeDecalGeometry> m_geometry; // +0x188
};

#include "SeEntity.h"

class SeInstanceEntityDecalsNode : public SeInstanceEntityNode
{
public:
	SE_RTTI* GetSE_RTTI() const;
	SeManagerBase* GetManager() const;
	int GetManagerListVisible();
	unsigned int GetMetaFileSerialise() const;
	void SetMetaFileSerialise(unsigned int serialise);
	SE_RTTI* GetSE_RTTIPtr() const;
	static SE_RTTI m_SE_RTTI;  // 0x00EBBFC8
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2)
	int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
	SeInstanceEntityDecalsNode();  // 0x00539A00
	int OnCreateObjects();  // 0x0053BB20
};
