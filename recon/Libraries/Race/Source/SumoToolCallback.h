#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/CallbackObject.h"

class CCallbackObject;

namespace MiniMap {
class SumoToolCallback : public CSumoToolCallbackClass
{
public:
    virtual bool RenderObject(unsigned int, const CCallbackObject*, const PosData*) override; // 0x0072F9F0

    SumoToolCallback() : m_active(0) {}

    void RemoveCallback();  // 0x0072FC50 [file-fp]

    int m_active; // +0x18
};
}
