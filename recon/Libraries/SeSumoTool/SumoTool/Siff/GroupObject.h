#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/PLAYBACKTYPE.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

class CSceneEntry;
class SmoVector2;

class CGroupObject : public CObjectEntry
{
public:
    virtual ~CGroupObject(); // 0x0049B6C0
    virtual void CreateObject() override; // 0x0049B840
    virtual void CreateObjectUnsorted() override; // 0x0049B900
    virtual void KillObject() override; // 0x0049B9C0
    virtual void PlayAnim(float, float, float, PLAYBACKTYPE, int, bool) override; // 0x0049BA70
    virtual void StopAnim() override; // 0x0049BB30
    virtual void Update(float) override; // 0x0049BBE0
    virtual bool Render() override; // 0x005D77E0
    virtual void ActivateObject() override; // 0x0049C220
    virtual void DeactivateObject() override; // 0x0049C270
    virtual void AddToRenderQueue(bool) override; // 0x0049BD20
    virtual void AddToRenderQueueUnsorted(bool) override; // 0x0049BD80
    virtual void RemoveFromRenderQueue(bool) override; // 0x0049BDE0
    virtual void ShowObject() override; // 0x0049BEE0
    virtual void ShowObject(bool) override; // 0x0049BE80
    virtual void HideObject() override; // 0x0049BF50
    virtual void HideObject(bool) override; // 0x0049BEF0
    virtual void GetObjectPosition(SmoVector2&) override; // 0x0068CB30
    virtual const void * GetData() const { return m_pDefinition; } // 0x0049CD40
    virtual int GetLayer() const override; // 0x0049B480
    virtual void SetLayer(int) override; // 0x0049CD50
    virtual int GetObjectSize() override; // 0x0049BE30
    virtual void ResetObject(bool) override; // 0x0049BF60
    virtual void FixupPointers() override; // 0x0049B7B0
    virtual void SetScene(const CSceneEntry*) override; // 0x0049BB90
    virtual float GetZPosition() override; // 0x0049B490
    virtual void UpdateRenderProperties() override; // 0x0049C010
    virtual void SetPaused(bool) override; // 0x0049BCB0

    CGroupObject(const Siff::Object::TableEntry*);  // 0x0049B4A0
    // ~CGroupObject();  // 0x0049B6F0

    Siff::Object::GroupObject * m_pDefinition; // +0x138
    CObjectEntry ** m_pChildren; // +0x13C
    SiffColour m_colour; // +0x140
    float m_z; // +0x144
    float m_unknown148; // +0x148
    float m_unknown14C; // +0x14C
    float m_unknown150; // +0x150
    float m_unknown154; // +0x154
    float m_unknown158; // +0x158
    char m_unknown15C[0x8];
    unsigned int m_unknown164; // +0x164
    unsigned int m_unknown168; // +0x168
};
