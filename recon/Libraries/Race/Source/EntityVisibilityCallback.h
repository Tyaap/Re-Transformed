#pragma once
#include "SlCore/Common/SlColourf.h"

class SeInstanceEntityNode;

class EntityVisibilityCallback
{
public:
    virtual ~EntityVisibilityCallback() {} // 0x00663240
    virtual void UpdateVisibility(SeInstanceEntityNode*, SlColourf<0, 1, 2, 3>&) = 0;
};
