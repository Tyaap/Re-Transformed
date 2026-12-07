// Installs the game's save and load callbacks in the memory card
// manager (its show and hide message callbacks) and clears their user data.
//
// The two callbacks have no names or signatures in the
// map (SaveLoadBridge_SaveCallback / LoadCallback are guesses by their order).
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SaveLoadBridge.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"

void SaveLoadBridge_SaveCallback(unsigned int id, void* user, void* error);     // 0x0072A210
void SaveLoadBridge_LoadCallback(unsigned int id, void* user);     // 0x0072A270

// the answer to a memory card dialog goes back to the memory card manager
void SaveLoadBridge_OnDialogClosed(void*, int result)
{
	SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->SetDialogResult(result);
}

// The save callback: the memory card manager asks for its dialog; one with an error shows the
// error pop-up ("WIIUERROR", the error as its data), any other the pop-up of its id. Every pad,
// no cancel.
void SaveLoadBridge_SaveCallback(unsigned int id, void*, void* error)
{
	if (error != 0)
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("WIIUERROR"), &SaveLoadBridge_OnDialogClosed, error, -1, 0, 0, -1, 0);
		return;
	}
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(id, &SaveLoadBridge_OnDialogClosed, 0, -1, 0, 0, -1, 0);
}

// The load callback: the memory card manager reports the load finished by closing its pop-up
// (the id it passes).
void SaveLoadBridge_LoadCallback(unsigned int id, void*)
{
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostCloseRequest(id);
}

void SaveLoadBridge::Initialise()
{
	SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_pShowMessage = &SaveLoadBridge_SaveCallback;
	SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_pMessageUser = 0;

	SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_pHideMessage = &SaveLoadBridge_LoadCallback;
	SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_pMessageUser = 0;
}
