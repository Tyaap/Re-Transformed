#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "CStringGenerator.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "ObjectManager.h"
#include "SceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/QUEUE_ID.h"

// a created scene only counts one more user; otherwise it is created in the given viewport
bool SceneManager::CreateScene(unsigned int hash, bool active, unsigned int viewport)
{
	CSceneEntry* const scene = m_scenes.Find(hash);
	if (scene == 0)
	{
		return false;
	}
	if (scene->m_created)
	{
		++scene->m_users;
		return true;
	}
	m_currentListId = viewport;
	scene->CreateScene();
	scene->SetSceneActive(active);
	m_currentListId = 0;
	return true;
}

void SceneManager::KillScene(unsigned int hash)
{
	CSceneEntry* const scene = m_scenes.Find(hash);
	if (scene != 0)
	{
		scene->KillScene();
	}
}

void SceneManager::SetSceneActive(unsigned int hash, bool active)
{
	CSceneEntry* const scene = m_scenes.Find(hash);
	if (scene != 0)
	{
		scene->SetSceneActive(active);
	}
}

bool SceneManager::MoveObjectToKeyFrame(unsigned int hash, unsigned int frame, PLAYBACKTYPE type, bool immediate)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return false;
	}
	return object->MoveToKeyFrame(frame, type, immediate);
}

void SceneManager::SetToKeyframe(unsigned int hash, unsigned int frame, bool immediate)
{
	PlayObjectAnimByHash(hash, frame, frame, frame, PLAYBACK_LINEAR, 0, immediate);
}

bool SceneManager::PlayObjectAnimByHash(unsigned int hash, unsigned int from, unsigned int to, PLAYBACKTYPE type, bool immediate)
{
	return PlayObjectAnimByHash(hash, from, to, to, type, 0, immediate);
}

// an unlocked object plays from one keyframe to another (-1 loops for ever, otherwise one more
// pass than asked)
bool SceneManager::PlayObjectAnimByHash(unsigned int hash, unsigned int from, unsigned int to, unsigned int next, PLAYBACKTYPE type, int loops, bool immediate)
{
	if (loops != -1)
	{
		++loops;
	}
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0 || static_cast<unsigned char>(object->m_locked) != 0)
	{
		return false;
	}
	return object->PlayAnimByHash(from, to, next, type, loops, immediate);
}

bool SceneManager::SetObjectKeyframeByHash(unsigned int hash, unsigned int from, unsigned int to, float time, bool immediate)
{
	return g_object_manager.SetObjectKeyframeByHash(hash, from, to, time, immediate);
}

void SceneManager::StopObjectAnim(unsigned int hash)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object != 0)
	{
		object->StopAnim();
	}
}

bool SceneManager::IsObjectAnimFinished(unsigned int hash)
{
	return g_object_manager.IsObjectAnimFinished(hash);
}

bool SceneManager::IsObjectActive(unsigned int hash)
{
	return g_object_manager.IsObjectActive(hash);
}

bool SceneManager::ShowObject(unsigned int hash, bool children)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return 0;
	}
	object->ShowObject(children);
	return 1;
}

bool SceneManager::HideObject(unsigned int hash, bool children)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return 0;
	}
	object->HideObject(children);
	return 1;
}

bool SceneManager::SetObjectLockState(unsigned int hash, bool locked)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return 0;
	}
	object->m_locked = locked;
	return 1;
}

bool SceneManager::IsObjectVisible(unsigned int hash)
{
	const CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return false;
	}
	return object->m_shown;
}

// the object's keyframe state (CObjectEntry::GetKeyFrameState, inlined)
CurrentKeyFrameState* SceneManager::GetObjectState(unsigned int hash)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return 0;
	}
	return object->GetKeyFrameState();
}

CObjectEntry* SceneManager::GetSumoObject(unsigned int hash)
{
	return g_object_manager.GetSmObject(hash);
}

bool SceneManager::GetNormalisedDeltaValuesFromPosition(float& x, float& y, unsigned int hash, unsigned int from, unsigned int to)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(hash);
	if (object == 0)
	{
		return false;
	}
	return object->GetNormalisedDeltaValuesFromPosition(x, y, from, to);
}

bool SceneManager::ChangeTextObjectString(unsigned int hash, unsigned int text)
{
	CTextObject* const object = g_object_manager.GetTextObject(hash);
	if (object == 0)
	{
		return false;
	}
	return object->ChangeString(text);
}

// the text object takes the generator (counting one more user of it); a generator the object
// owned is let go of (deleted) first
bool SceneManager::ChangeTextObjectString(unsigned int hash, CStringGenerator* generator)
{
	CTextObject* const object = g_object_manager.GetTextObject(hash);
	if (object == 0)
	{
		return false;
	}
	object->SetStringGenerator(generator);
	return true;
}

// the text object's string from the given scene's texts
bool SceneManager::ChangeTextObjectString(unsigned int hash, unsigned int text, unsigned int sceneHash)
{
	CTextObject* const object = g_object_manager.GetTextObject(hash);
	const CSceneEntry* const scene = m_scenes.Find(sceneHash);
	if (scene == 0 || object == 0)
	{
		return false;
	}
	return object->ChangeString(text, scene->m_pData);
}

// the texture object's texture from the given scene's textures
bool SceneManager::SetNewTexture(unsigned int hash, unsigned int texture, unsigned int sceneHash)
{
	CTextureObject* const object = g_object_manager.GetTextureObject(hash);
	const CSceneEntry* const scene = m_scenes.Find(sceneHash);
	if (scene == 0 || object == 0)
	{
		return false;
	}
	return object->SetNewTexture(texture, scene->m_pData);
}

bool SceneManager::SetNewTexture(unsigned int hash, unsigned int texture)
{
	CTextureObject* const object = g_object_manager.GetTextureObject(hash);
	if (object == 0)
	{
		return false;
	}
	return object->SetNewTexture(texture);
}

bool SceneManager::SetOverrideType(unsigned int hash, OverrideType type)
{
	return g_object_manager.SetOverrideType(hash, type);
}

unsigned int SceneManager::GetOverrideType(unsigned int hash)
{
	return static_cast<unsigned int>(g_object_manager.GetOverrideType(hash));
}

// a string of the scene's text (CSceneEntry::GetTextString, inlined)
char* SceneManager::GetTextString(unsigned int scene, unsigned int hash)
{
	const CSceneEntry* const entry = m_scenes.Find(scene);
	if (entry == 0)
	{
		return 0;
	}
	return const_cast<char*>(entry->m_pData->m_texts.GetString(hash));
}

bool SceneManager::IsSceneCreated(unsigned int hash)
{
	const CSceneEntry* const scene = m_scenes.Find(hash);
	if (scene == 0)
	{
		return 0;
	}
	return scene->m_created;
}

int SceneManager::GetStringPixelWidth(unsigned int hash)
{
	CTextObject* const object = g_object_manager.GetTextObject(hash);
	if (object == 0)
	{
		return 0;
	}
	return object->GetStringPixelWidth();
}

bool SceneManager::HideScene(unsigned int hash)
{
	CSceneEntry* const scene = m_scenes.Find(hash);
	if (scene == 0)
	{
		return 0;
	}
	return scene->HideScene();
}

bool SceneManager::ShowScene(unsigned int hash)
{
	CSceneEntry* const scene = m_scenes.Find(hash);
	if (scene == 0)
	{
		return 0;
	}
	return scene->ShowScene();
}

// Rendering a render list: a layer is sorted first when it changed, then each entry renders. The
// scene manager's default list is skipped while rendering is off; the extra lists are in a tree.

void SceneManager::RenderList(unsigned int id, bool layer0, bool layer1)
{
	SmoToolRenderList* const list = m_renderLists.Find(id);
	if (list != 0)
	{
		if (layer1)
		{
			list->Render(QUEUE_ID_Background);
		}
		if (layer0)
		{
			list->Render(QUEUE_ID_Scene);
		}
	}
}

void SceneManager::RenderScenes()
{
	if (m_renderOff == 0)
	{
		m_defaultLists.Render(QUEUE_ID_Scene);
	}
}

void SceneManager::RenderBGScenes()
{
	if (m_renderOff == 0)
	{
		m_defaultLists.Render(QUEUE_ID_Background);
	}
}

// the one scene manager is made empty when the program starts (g_SceneManager)
SceneManager::SceneManager()
{
	m_renderLists.m_pRoot = 0;
	m_renderOff = 0;
}

// a list drawn by id (in the tree of them) with its values and flags
void SceneManager::AddRenderList(unsigned int id, float width, float height, bool flag, bool onTop)
{
	void* const memory = SumoToolGlobalMalloc(sizeof(SmoToolRenderList), 1, 0, 0);
	SmoToolRenderList* const list = new (memory) SmoToolRenderList();
	list->m_viewWidth = width;
	list->m_id = id;
	list->m_viewHeight = height;
	list->m_designHeight = height;
	list->m_designWidth = width;
	list->m_isOverlay = flag;
	list->m_onTop = onTop;
	list->m_border = 0.0f;
	m_renderLists.Insert(list);
}

// the list with the id out of the tree, freed
void SceneManager::RemoveRenderList(unsigned int id)
{
	SmoToolRenderList* const list = m_renderLists.Find(id);
	if (list != 0)
	{
		m_renderLists.Remove(list);
		SumoToolGlobalFree(list, 0);
	}
}

// A scene library's scenes become scene entries (from the SumoTool allocator) in the tree. The
// tree is searched for the hash first and the result is not used; the insert clears the entry's links first.
// When the constructor throws, the entry goes back through CSceneEntry::operator delete.
void SceneManager::RegisterSceneLibrary(const char* library, SiffLoadSet* loadSet)
{
	const Siff::Object::SceneLibrary* const scenes = reinterpret_cast<const Siff::Object::SceneLibrary*>(library);
	const unsigned int count = scenes->m_sceneCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		CSceneEntry* const entry = new CSceneEntry(&scenes->m_scenes[i], loadSet);
		g_SceneManager.m_scenes.Find(entry->m_hash);
		g_SceneManager.m_scenes.Insert(entry);
	}
}

// The scene entries of a library: each one in the tree is killed, taken out and freed.
void SceneManager::UnregisterSceneLibrary(const char* library)
{
	const Siff::Object::SceneLibrary* const scenes = reinterpret_cast<const Siff::Object::SceneLibrary*>(library);
	const unsigned int count = scenes->m_sceneCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int hash = scenes->m_scenes[i].m_hash;
		CSceneEntry* const entry = g_SceneManager.m_scenes.Find(hash);
		if (entry == 0)
		{
			continue;
		}
		CSceneEntry* const live = g_SceneManager.m_scenes.Find(hash);
		if (live != 0)
		{
			live->KillScene();
		}
		g_SceneManager.m_scenes.Remove(entry);
		if (entry->m_pObjects != 0)
		{
			SumoToolGlobalFree(entry->m_pObjects, 1);
			entry->m_pObjects = 0;
		}
		if (entry->m_pAllocation != 0)
		{
			SumoToolGlobalFree(entry->m_pAllocation, 1);
			entry->m_pAllocation = 0;
		}
		SumoToolGlobalFree(entry, 0);
	}
}
