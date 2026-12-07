// Both only print a debug line. SlDebugPrintfNoLevel is the name the function map gives it.
#include "SlMemory/Common/SlMemory.h"
#include "GameState_Idle.h"
#include "SlCore/Common/SlDebug.h"

void GameState_Idle::OnEnter()
{
	SlDebugPrintfNoLevel("called GameState_Idle::OnEnter()\n");
}

void GameState_Idle::OnExit()
{
	SlDebugPrintfNoLevel("called GameState_Idle::OnExit()\n");
}