// Registers a scene library chunk with the scene manager when the load set (4th argument) exists, and unregisters it
// again. SceneManager::RegisterSceneLibrary takes (data, load set).
#include "SceneLoader.h"
#include "SceneManager.h"
#include "SiffRenderList.h"

void SceneLoader::Link(char* data, unsigned int size, bool flag, void* loadSet, const char* name) const
{
	if (loadSet != 0)
	{
		g_scene_manager.RegisterSceneLibrary(data, static_cast<SiffLoadSet*>(loadSet));
	}
}

void SceneLoader::Unlink(char* data, unsigned int size, void* loadSet) const
{
	g_scene_manager.UnregisterSceneLibrary(data);
}
