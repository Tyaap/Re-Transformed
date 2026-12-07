#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/SumoToolPosData.h"

class CCallbackObject;

class CSumoToolCallbackClass
{
public:
    virtual ~CSumoToolCallbackClass() {} // 0x0069C640
    virtual bool RenderObject(unsigned int, const CCallbackObject *, const PosData *) { return false; }  // 0x006A7730 (folded false body) // 0x006A7730
    virtual void PreRenderObject(unsigned int, int, int) {} // 0x004EFBF0

    struct hook1 { static unsigned int& GetKey(CSumoToolCallbackClass* node) { return node->m_key; } static int& GetDepth(CSumoToolCallbackClass* node) { return node->m_height; } static CSumoToolCallbackClass*& GetLeft(CSumoToolCallbackClass* node) { return node->m_pLeft; } static CSumoToolCallbackClass*& GetRight(CSumoToolCallbackClass* node) { return node->m_pRight; } static CSumoToolCallbackClass*& GetParent(CSumoToolCallbackClass* node) { return node->m_pParent; } };  // the tree links
    CSumoToolCallbackClass() : m_key(0), m_height(0), m_pLeft(0), m_pRight(0), m_pParent(0) {}

    unsigned int m_key; // +0x4
    int m_height; // +0x8
    CSumoToolCallbackClass * m_pLeft; // +0xC
    CSumoToolCallbackClass * m_pRight; // +0x10
    CSumoToolCallbackClass * m_pParent; // +0x14
};

#include "Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/PLAYBACKTYPE.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}

class CCallbackObject : public CObjectEntry
{
public:
    virtual bool PlayAnimByHash(unsigned int, unsigned int, unsigned int, PLAYBACKTYPE, int, bool) override; // 0x0049A680
    virtual bool MoveToKeyFrame(unsigned int, PLAYBACKTYPE, bool) override; // 0x0049A550
    virtual bool SetObjectKeyframeByHash(unsigned int, unsigned int, float, bool) override; // 0x0049A1B0
    virtual bool Render() override; // 0x0049C7C0
    virtual bool GetKeyframeDataAtKeyframe(Siff::KeyFrame::KeyFrameData&, unsigned int) override; // 0x0049CB30
    virtual const void * GetData() const { return m_pRecord; } // 0x0049A180
    virtual int GetLayer() const override; // 0x0049A190
    virtual void SetLayer(int) override; // 0x0049A1A0
    virtual int GetObjectSize() override; // 0x0049CB20
    virtual void FixupPointers() override; // 0x0049C760
    virtual bool GetCornerVerts(float*) const override; // 0x00496290
    virtual bool IsPointInsideObject(float, float) const override; // 0x00496410
    virtual void UpdateRenderProperties() override; // 0x0049CC10
    virtual void GetKeyframeProperties() override; // 0x0049A7E0

    CCallbackObject(const Siff::Object::TableEntry*);  // 0x0049C5D0 [vtable-ref]

    Siff::KeyFrame::GouraudKeyFrameData m_gouraudState; // +0x138
    Siff::Object::CallbackObject * m_pRecord; // +0x170
    PosData m_corners[4]; // +0x174
    CSumoToolCallbackClass * m_pCallback; // +0x204
};
