#pragma once
#include "SlCore/Common/SlColour.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/HUDObjectID.h"

namespace HUD {
// Guessed: the names (behaviour). The show / hide transition of a HUD object in m_transition (names kept from the old file-local consts).
enum HUDObjectTransition
{
    HUDObjectTransition_Hidden = 0,
    HUDObjectTransition_Showing = 1,  // the show animation plays
    HUDObjectTransition_Shown = 2,
    HUDObjectTransition_Hiding = 3,  // the hide animation plays
};

class HUDObject
{
public:
    virtual ~HUDObject() {} // 0x007182D0
    virtual void Reset(); // 0x00711A30
    virtual void Update(float); // 0x00711E00
    virtual void StartTransition(unsigned int); // 0x00711AB0
    virtual void Hide(unsigned int); // 0x00711BD0
    virtual void Show(unsigned int); // 0x00711C10
    virtual void Enable(); // 0x00720CD0
    virtual void Disable(); // 0x00711A10
    virtual void SetOverride8(float, float); // 0x00711EA0
    virtual void OnTransitionOnStart() {} // 0x0075B850
    virtual void OnTransitionOnEnd() {} // 0x0075B850
    virtual void OnTransitionOffStart() {} // 0x0075B850
    virtual void OnTransitionOffEnd() {} // 0x0075B850

    int IsTransitionActive() const;  // 0x00711990
    HUDObject(const char*, unsigned int, HUD::ObjectID, GenHashTable_HUDHashes, GenHashTable_HUDHashes, GenHashTable_HUDHashes, GenHashTable_HUDHashes);  // 0x007119B0 [callgraph3]
    int IsActive() const;  // 0x00711B90
    void SetObjectOverride2(HUD::ObjectID, float, float);  // 0x00711C60
    void SetObjectOverride8(HUD::ObjectID, float, float);  // 0x00711D00
    SlColour<0, 1, 2, 3> GetViewportColour();  // 0x00711DA0
    void SetOverride2(float, float);  // 0x00711E70
    void OffsetObjectPosition(float, float);  // 0x00712780

    int m_showPending; // +0x4
    const char * m_pName; // +0x8
    int m_viewColumn; // +0xC
    HUD::HUDObjectTransition m_transition; // +0x10
    int m_on; // +0x14
    HUD::ObjectID m_eObjectID; // +0x18
    GenHashTable_HUDHashes m_showAnimHashA; // +0x1C
    GenHashTable_HUDHashes m_showAnimHashB; // +0x20
    GenHashTable_HUDHashes m_hideAnimHashA; // +0x24
    GenHashTable_HUDHashes m_hideAnimHashB; // +0x28
};
}

// shared by the HUD objects (Guessed: names)
const unsigned int kKeyframe_Reset = 0xCE343228;
const unsigned int kColour_White = 0xFFFFFFFF;
const unsigned int kLockTo = 0x671E7C7F;
const float kUnitsToScene = 0.001f;
