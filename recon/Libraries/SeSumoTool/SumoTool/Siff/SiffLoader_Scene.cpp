// Registers a scene library chunk with the scene manager when the load set (4th argument) exists,
// and unregisters it again. SceneManager::RegisterSceneLibrary takes (data, load set) on PC.
#include "SceneLoader.h"
#include "SceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffRenderList.h"

void SceneLoader::Link(char* data, unsigned int size, bool flag, void* loadSet, const char* name) const
{
	if (loadSet != 0)
	{
		g_SceneManager.RegisterSceneLibrary(data, static_cast<SiffLoadSet*>(loadSet));
	}
}

void SceneLoader::Unlink(char* data, unsigned int size, void* loadSet) const
{
	g_SceneManager.UnregisterSceneLibrary(data);
}