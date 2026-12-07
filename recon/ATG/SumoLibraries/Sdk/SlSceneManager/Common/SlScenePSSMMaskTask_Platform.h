#pragma once
#include "SlScenePSSMMaskTask.h"

class SlRenderContext;

// Base class given by hand (docs/Overrides.csv).
class SlScenePSSMMaskTask_Platform : public SlScenePSSMMaskTask
{
public:
    void Init(SlRenderContext&);  // 0x00647910
};
