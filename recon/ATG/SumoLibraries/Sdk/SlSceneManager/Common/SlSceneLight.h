#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlLight.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneEntity.h"

// Base class given by hand (docs/Overrides.csv).
class SlSceneLight : public SlSceneEntity
{
public:
    int Id() const;
    virtual ~SlSceneLight();
    void SetLight(const SlResPtr<SlLight> *reference);
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    // SetLight(const SlResPtr<SlLight>*);  // 0x00549AC0
    SlSceneLight();  // 0x00636BA0
    // Id() const;  // 0x00636BC0
    int Is(unsigned int);  // 0x00636BF0
    // ~SlSceneLight();  // 0x00636C60
    // ~SlSceneLight();  // 0x00636D20

    SlResPtr<SlLight> m_light; // +0xD0
    unsigned int m_castShadows; // +0xD4
};
