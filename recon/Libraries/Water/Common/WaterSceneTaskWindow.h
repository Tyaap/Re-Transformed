#pragma once
// A water scene task's place in the lists of windows the water draws in. The lists run through this part of the task,
// not through the task's start. Guessed: the names.
#include "SlSceneManager/Common/SlSceneRef.h"

class SeWindowNode;
class WaterSceneTask;

struct WaterSceneTaskWindow
{
	WaterSceneTaskWindow* m_pNext; // +0x00
	SeWindowNode* m_pWindow; // +0x04
	SlSceneRef<WaterSceneTask> m_task; // +0x08 keeps the task alive while it is listed
	int m_removed; // +0x0C the window asked for it to go
};
