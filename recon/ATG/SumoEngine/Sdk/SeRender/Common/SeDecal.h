#pragma once
#include "SeRender/Common/SeDecalGeometry.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeRender/Common/SeDecal_Attributes.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

// Base class given by hand (docs/Overrides.csv).
class SeDecalManager : public SeManagerBase, public SeDecalData
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA96B8
    static SeDecalManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3B0
    void OnDeleteObjects();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x005386F0
    SeDecalManager();  // 0x0053A9F0
    // GetSE_RTTI() const;  // 0x0053AA30
    // GetManager() const;  // 0x0053AA40
    // GetManagerListVisible();  // 0x0053AA60
    // GetMetaFileSerialise() const;  // 0x0053AA70
    // SetMetaFileSerialise(unsigned int);  // 0x0053AA80
    // ~SeDecalManager();  // 0x0053AA90
    void RenderTaskOnCreateObjects(SlRenderContext&, void*);  // 0x0053AB20
    int OnCreateObjects();  // 0x0053B850

    SeDecalPrimData m_mesh; // +0xD8
};

#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SeDefinitionMaterialNode;
class SeInstanceNode;

// Base class given by hand (docs/Overrides.csv).
class SeDefinitionDecalNode : public SeDefinitionTransformNode, public SeDecalData
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EA64D8
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x005389E0
    int OnPostLoadResolve();  // 0x00538ED0
    SeDefinitionDecalNode();  // 0x00539820
    // GetSE_RTTI() const;  // 0x005398F0
    // GetManager() const;  // 0x00539900
    // GetManagerListVisible();  // 0x00539920
    // GetMetaFileSerialise() const;  // 0x00539930
    // SetMetaFileSerialise(unsigned int);  // 0x00539940
    void ReleaseNodeTask(SlRenderContext&, void*);  // 0x00539950
    ~SeDefinitionDecalNode();  // 0x00539C00
    // ~SeDefinitionDecalNode();  // 0x00539D00
    int OnScheduledForDeletion();  // 0x00539E10
    SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int);  // 0x0053B040
    void OnCreateRenderThreadObjects(SlRenderContext&, void*);  // 0x0053BCA0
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

#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneDecal.h"
#include "SlRender/Common/SlPrimitive.h"

class SeDefinitionNode;
class SeManagerBase;

// Base class given by hand (docs/Overrides.csv).
class SeInstanceDecalNode : public SeInstanceTransformNode, public SeDecalData
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SlResPtr<SeDecalGeometry> SetDecalGeometryPtr(SlResPtr<SeDecalGeometry>);
    void ClearPrimitiveTask(SlRenderContext &, void *);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EB0FD8
    static SlMutex ms_ClassMutex;  // 0x00BC40A0
    int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00538400
    void OnUpdatedWorldMatrix();  // 0x00538EE0
    int OnCommitCurrentStateToInitialState();  // 0x00538F40
    // SetDecalGeometryPtr(SlResPtr<SeDecalGeometry>);  // 0x00539030
    void AddToSceneTask(SlRenderContext&, void*);  // 0x00539150
    void OnDelete();  // 0x00539960
    SeInstanceDecalNode();  // 0x00539E50
    // GetSE_RTTI() const;  // 0x00539EB0
    // GetManager() const;  // 0x00539EC0
    // GetManagerListVisible();  // 0x00539EE0
    // GetMetaFileSerialise() const;  // 0x00539EF0
    // SetMetaFileSerialise(unsigned int);  // 0x00539F00
    SlSceneRef<SlSceneObject > GetSlSceneObject();  // 0x00539F10
    ~SeInstanceDecalNode();  // 0x00539F40
    void OnAddedToGraph();  // 0x0053A030
    // ~SeInstanceDecalNode();  // 0x0053B120
    void CreatePrimitiveTask(SlRenderContext&, void*);  // 0x0053B160
    // ClearPrimitiveTask(SlRenderContext&, void*);  // 0x0053B530
    void RemoveFromSceneTask(SlRenderContext&, void*);  // 0x0053B5E0
    int OnScheduledForDeletion();  // 0x0053B870
    void SetDefinitionPtr(SeDefinitionNode*);  // 0x0053B920
    void OnRemovedFromGraph();  // 0x0053BA50

    unsigned int m_sortValue; // +0x168
    unsigned int m_uvIndex; // +0x16C
    unsigned int m_projectionDirty; // +0x170
    unsigned int m_bindToParent; // +0x174
    unsigned int m_hasCollision; // +0x178
    unsigned int m_numTriangles; // +0x17C
    SlResPtr<SlPrimitive> m_primitive; // +0x180
    SlSceneRef<SlSceneDecal > m_pSceneEntity; // +0x184
    SlResPtr<SeDecalGeometry> m_geometry; // +0x188
};

#include "SeRender/Common/SeEntity.h"

// Base class given by hand (docs/Overrides.csv).
class SeInstanceEntityDecalsNode : public SeInstanceEntityNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EBBFC8
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0079C370 folded into SeBaseClass::OnSeCallback on PC (vtable slot 2)
    int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
    SeInstanceEntityDecalsNode();  // 0x00539A00
    // GetSE_RTTI() const;  // 0x00539A20
    // GetManager() const;  // 0x00539A30
    // GetManagerListVisible();  // 0x00539A50
    // GetMetaFileSerialise() const;  // 0x00539A60
    // SetMetaFileSerialise(unsigned int);  // 0x00539A70
    int OnCreateObjects();  // 0x0053BB20
};
