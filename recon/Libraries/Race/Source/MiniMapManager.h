#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlTexture.h"
#include "SumoToolCallback.h"
#include "InstanceNode.h"
#include "SeRender/Common/SeMaterial.h"
#include "Libraries/Race/Source/RacingGame/MiniMapCamera.h"
#include "MiniMapMarker.h"
#include "MiniMapWindowParams.h"

class SeDefinitionTextureNode;

namespace MiniMap {
class MiniMapManager
{
public:
    SePtr<SeInstanceNode> GetInstanceNode() const;  // 0x00861D30 inline (Libraries/Race/Source/MiniMapManager.inl)
    SePtr<SeDefinitionMaterialNode > GetMaterial() const;
    ~MiniMapManager();
    MiniMapManager();
    static MiniMapWindowParams m_windowParams;
    SePtr<SeWindowNode > GetWindow() const;  // 0x0067AE40
    SlResPtr<SlTexture > GetMapTexture() const;  // 0x0067B540
    void Update(float);  // 0x0072F560
    void SetRacerDisplay(unsigned int, unsigned int, unsigned int);  // 0x0072F580
    bool GetRacerDisplay(unsigned int, unsigned int);  // 0x0072F5B0
    void Stop();  // 0x0072F5E0
    int IsRunning() const;  // 0x0072F600
    // GetMaterial();  // 0x0072F700
    // MiniMapManager();  // 0x0072F730
    // ~MiniMapManager();  // 0x0072F920
    void SetSumoToolCallback(unsigned int);  // 0x0072FCB0
    void Create();  // 0x0072FCE0
    void Destroy();  // 0x00730100
    // GetInstanceNode() const;  // 0x00861D30

    SePtr<SeWindowNode > m_window; // +0x0
    SePtr<SeInstanceSceneNode > m_scene; // +0x8
    SePtr<MiniMap::InstanceNode > m_instanceNode; // +0x10
    int m_running; // +0x18
    SePtr<SeDefinitionTextureNode > m_textureNode; // +0x1C
    MiniMap::SumoToolCallback m_callback; // +0x24
    SePtr<SeNodeBase > m_overlayNode; // +0x40
    SePtr<SeDefinitionMaterialNode > m_material; // +0x48
    MiniMap::MiniMapCamera m_camera; // +0x50
    unsigned int m_racerDisplay[5]; // +0x180
    MiniMapMarker m_markers[8]; // +0x1A0
    char m_unknown3A0[0x4];
    int m_isFinale; // +0x3A4
};
}
