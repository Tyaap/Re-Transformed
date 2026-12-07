#pragma once
#include "SeCore/Common/SePtr.h"
#include "MsgID.h"
#include "MessageReceiver.h"
#include "Libraries/Race/Source/HUDMsgID.h"

class Message;
class SeInstanceViewportOverlayNode;
class SlRenderContext;
namespace HUD { class HUDInstance; }
namespace HUD { class HUDOverlayScene; }
namespace HUD { class MsgParam; }

namespace HUD {
class HUDManager : public MessageReceiver
{
public:
    virtual ~HUDManager(); // 0x006F6C40
    virtual void OnMsg(Message*) override; // 0x006F6820

    SePtr<SeInstanceViewportOverlayNode > GetOverlayNode() const;

    // GetOverlayNode() const;  // 0x006F5F50
    void Reset();  // 0x006F67A0
    void Update(float);  // 0x006F6880
    void ShowHud();  // 0x006F68D0
    void HideHud();  // 0x006F6960
    void HandleMessage(HUD::MsgID, unsigned int, const HUD::MsgParam*, unsigned int);  // 0x006F69F0 [callgraph3]
    void ShowHudElements(unsigned int);  // 0x006F6A40
    void HideHudElements(unsigned int);  // 0x006F6A70
    void OnDestroyCleanup(SlRenderContext&, void*);  // 0x006F6AA0
    HUDManager();  // 0x006F6C00
    void Destroy();  // 0x006F6CD0
    void CreateViewportOverlayInstance();  // 0x006F6D80
    void Create(unsigned int, unsigned int, unsigned int);  // 0x006F6FC0
    void Setup(unsigned int, unsigned int, unsigned int, unsigned int);  // 0x006F71E0

    int m_running; // +0x14
    int m_visible; // +0x18
    unsigned int m_numInstances; // +0x1C
    HUD::HUDInstance * m_instances[5]; // +0x20
    SePtr<SeInstanceViewportOverlayNode > m_overlayNode; // +0x34
    HUD::HUDOverlayScene * m_overlayScene; // +0x3C
};
}
