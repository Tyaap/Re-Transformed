#pragma once
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeGraphNodeRenderMask.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeCore/Common/SeManagedNode.h"

class SE_RTTI;
class SeManagerBase;
class SeMessageBase;
class SlSceneObject;

class SeGraphNode : public SeManagedNode
{
public:
    virtual ~SeGraphNode(); // 0x005672C0
    virtual void OnDelete() override; // 0x00566C20
    virtual int OnCommitCurrentStateToInitialState(); // 0x00566DD0
    virtual void OnMessage(SeMessageBase *message); // 0x00566C50
    virtual int OnPostLoadResolve(); // 0x00566B20
    virtual int OnCreatedObjectFromFile() override; // 0x00566A00
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005670E0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005670E0
    virtual SeManagerBase *GetManager() const; // 0x005670F0
    virtual int GetManagerListVisible(); // 0x00567110
    virtual unsigned int GetMetaFileSerialise() const; // 0x00567120
    virtual void SetMetaFileSerialise(unsigned int); // 0x00567130
    // the parent pointer is replaced (any parent still to be resolved by name is dropped first); in
    // edit mode the initial-state copy follows it
    virtual void SetParent(const SePtr<SeGraphNode > &parent) // 0x00401A60
    {
        ResetUnResolvedParent();
        m_pParent = parent;
        if (SeNodeBase::ms_SystemIsInEditMode != 0)
        {
            m_pInitialParent = m_pParent;
        }
    }
    virtual void AddChildHead(const SePtr<SeGraphNode >&); // 0x00567300
    virtual void AddChildTail(const SePtr<SeGraphNode >&); // 0x005677B0
    virtual void InsertAfter(const SePtr<SeGraphNode >&); // 0x005674D0
    virtual void RemoveFromGraph(unsigned int); // 0x00567A50
    virtual void OnRemovedFromGraphInternal() { OnRemovedFromGraph(); } // 0x00401A90
    virtual void OnAddedToGraphInternal() { OnAddedToGraph(); } // 0x00401AA0
    virtual void OnRemovedFromGraph(); // 0x0082AA10
    virtual void OnAddedToGraph(); // 0x0082AA10
    virtual void TraverseUpdateWorldTransforms(bool); // 0x00566D20
    virtual void OnActivateUpdate() {} // 0x0075B850
    virtual void OnDeactivateUpdate() {} // 0x0075B850
    virtual void OnActivateRender(); // 0x00566EC0
    virtual void OnDeactivateRender(); // 0x00566F70
    virtual SlSceneRef<SlSceneObject > GetSlSceneObject(); // 0x00566E00

    int OnReset();
    void TraverseDepthFirst(SeGraphNode *, void (SeGraphNode::*)());  // 0x00566D90
    int Traverse(SeGraphNodeRenderMaskVisitor &visitor, bool siblings);  // 0x00567020
    bool VisitDecendantsThatDeriveFrom(const SE_RTTI &type, SeGraphNodeFindVisitor &visitor, SeGraphNode *node);
    static SlMutex m_ClassMutex;
    static SePtr<SeGraphNode > ms_EmptyParent;
    void SignalDirty() { if (this != 0 && (m_nodeFlags & SeNodeBaseFlag_InGraph) != 0) { const unsigned int bit = m_cacheIndex; SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.m_pData[bit >> 5] |= 1u << (bit & 0x1F); } }  // 0x00567080 (inline: the original inlines it in other objects, VehicleModel 0x007B3DC0..; the copy is the member pointer's)
    void SignalAddedToGraph();
    void SignalRemovedFromGraph();
    const SePtr<SeGraphNode > &GetParent() const { return m_nodeBits.m_parentUnresolved ? ms_EmptyParent : m_pParent; }
    static SE_RTTI m_SE_RTTI;  // 0x00EAC3D8

    SeGraphNode * FindNodeContaining(const char*);  // 0x00451850
    SePtr<SeGraphNode > FindNodeByName(const char*);  // 0x004518A0
    SeGraphNode * FindAncestorThatDerivesFrom(const SE_RTTI&);  // 0x00451DF0
    SeGraphNode* FindNodeWithTag(const char*);  // 0x00451FA0
    SePtr<SeGraphNode > GetFirstChild();  // 0x00451FF0
    SePtr<SeGraphNode > FindChildWithTag(const char*);  // 0x00452010
    SeGraphNode* FindNodeThatDerivesFrom(const SE_RTTI&);  // 0x004524F0
    SePtr<SeGraphNode > FindFirstDecendantInternalThatDeriveFrom(const SE_RTTI&);  // 0x00452540
    // VisitDecendantsThatDeriveFrom(const SE_RTTI&, SeGraphNodeFindVisitor&, SeGraphNode*);  // 0x00542790
    SePtr<SeGraphNode > GetPrevSibling() const;  // 0x0054FC00
    void ResetUnResolvedParent();  // 0x005668C0 [callgraph3]
    void ResolveParent(SePtr<SeGraphNode >);  // 0x00566940
    // SignalAddedToGraph();
    // SignalRemovedFromGraph();
    // TraverseDepthFirst;
    // Traverse(SeGraphNodeRenderMaskVisitor&, bool);
    // SignalDirty();
    SeGraphNode();  // 0x005670B0
    // ~SeGraphNode();  // 0x00567140
    void ModifyRenderMask(unsigned int, unsigned int, unsigned int);  // 0x00567220 [callgraph2]
    SePtr<SeGraphNode > GetLastChild();  // 0x00567280
    SeGraphNode * FindFirstDecendantInternalByType(unsigned int);  // 0x00758D70

    SePtr<SeGraphNode > m_pParent; // +0x40
    SePtr<SeGraphNode > m_pFirstChild; // +0x48
    SePtr<SeGraphNode > m_pPrevSibling; // +0x50
    SePtr<SeGraphNode > m_pNextSibling; // +0x58
    SePtr<SeGraphNode > m_pInitialParent; // +0x60
};
