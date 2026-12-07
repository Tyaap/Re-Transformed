#pragma once
#include "SlScenePostObject.h"
#include "SlSceneRtti.h"
#include "SlSceneTask.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"

class SlRenderContext;
class SlSceneManager;

class SlScenePostTask : public SlSceneTask
{
public:
    virtual ~SlScenePostTask(); // 0x004DC560
    virtual int Id() const override; // 0x004DC3C0
    virtual int Is(unsigned int) override; // 0x004DC3F0
    virtual void Process(SlRenderContext&, SlSceneManager*); // 0x00928FB0

    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline

    SlScenePostTask();  // 0x004DC4E0

    unsigned int m_numObjects; // +0x108
    SlSceneRef<SlScenePostObject> * m_pObjects; // +0x10C
};

SlSceneRef<SlScenePostTask> SlScenePostTask_Create();  // 0x004DC460
