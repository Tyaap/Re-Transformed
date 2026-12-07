#pragma once
// Hand-written. The default window's accessor: a counted reference to SeWindowManager::ms_pDefaultWindow
// (0x00BC40E8). A header function: out of line on PC at the image start (0x00401C70), inline in the original build.
#include "SeRender/Common/SeWindow.h"

#include "SeCore/Common/SePtr.h"

inline SePtr<SeWindowNode> SeWindowManager::GetDefaultWindow()
{
	return ms_pDefaultWindow;
}
