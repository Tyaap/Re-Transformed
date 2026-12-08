#pragma once
#include "SeWindow.h"
#include "SeCore/Common/SePtr.h"

inline SePtr<SeWindowNode> SeWindowManager::GetDefaultWindow()
{
	return ms_pDefaultWindow;
}
