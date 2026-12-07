#include "SeRender/Common/SeEntity.h"
#include "ShieldManager.h"
#include "ShieldRenderInfo.h"
#include "SeRender/Common/SeWindowCallbackData.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlRenderer.h"
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "WeaponLaunchProperties.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	struct ShieldWindowUpdate
	{
		SePtr<SeInstanceEntityNode> m_entity;              // +0x00
		SlSimdMath::SlMatrix4 m_windowMatrices[4];  // +0x10 (16-aligned rows)
		SeWindowNode* m_pWindows[4];                          // +0x110
	};
}

// the launch position a new launch starts with (the original's name ms_DefaultPosition): the zero vector
SlSimdMath::SlVec WeaponLaunchProperties::ms_DefaultPosition(g_SlVector4_Zero);   // 0x00BCF9B0

// The one shield manager.
ShieldManager g_ShieldManager;    // 0x00BCF98C

SlSimdMath::SlMatrix4A ShieldRenderInfo::GetRenderMatrix(unsigned int window)
{
	using namespace SlSimdMath;
	SlMatrix4A result;
	CopyMatrix(result.AsMatrix4(), g_SlMatrix4_Identity);
	const SlMatrix4& m = m_savedMatrix;
	const SlMatrix4& v = m_windowMatrices[window];
	SlMatN(Transform(SlVec(v.row[0]), m), Transform(SlVec(v.row[1]), m), Transform(SlVec(v.row[2]), m), Transform(SlVec(v.row[3]), m)).Store(result.Floats());
	return result;
}

void ShieldManager::UnregisterWindowCallbacks(SlRenderContext& context, void*)
{
	if (m_windowCallbacks != 0)
	{
		SeWindowManager::ms_pSE_RTTI_SINGLETON->RemoveWindowCallback(context, 0, this);
		SeWindowManager::ms_pSE_RTTI_SINGLETON->RemoveWindowCallback(context, 1, this);
		m_windowCallbacks = 0;
	}
}

// ShieldManager::UpdateWindowsTask: the render-thread half of the shield's submit (which queues 0x120 bytes): the entry of the
// data's entity takes the four window matrices (one block) and the four windows.
void ShieldManager::UpdateWindowsTask(SlRenderContext&, void* data)
{
	const ::ShieldWindowUpdate* const update = static_cast<const ::ShieldWindowUpdate*>(data);
	if (update == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_entries.GetSize(); ++i)
	{
		if (m_entries[i]->m_entity.Get() == update->m_entity.Get())
		{
			memcpy(m_entries[i]->m_windowMatrices, update->m_windowMatrices, sizeof(update->m_windowMatrices));
			ShieldRenderInfo* const entry = m_entries[i];
			entry->m_pWindows[0] = update->m_pWindows[0];
			entry->m_pWindows[1] = update->m_pWindows[1];
			entry->m_pWindows[2] = update->m_pWindows[2];
			entry->m_pWindows[3] = update->m_pWindows[3];
		}
	}
}

void ShieldRenderInfo::PreRenderCallback(SlRenderContext*, SeWindowNode* window)
{
	using namespace SlSimdMath;
	const SlSceneEntity* const info = m_entity->m_pSceneEntity.Get();
	CopyMatrix(m_savedMatrix, info->m_matrix);
	for (int i = 0; i < 4; ++i)
	{
		if (m_pWindows[i] == window)
		{
			SlSceneEntity* const target = m_entity->m_pSceneEntity.Get();
			if (target != 0)
			{
				CopyMatrix(target->m_matrix, GetRenderMatrix(i).AsMatrix4());
				target->UpdateCullSphere();
			}
			return;
		}
	}
}

void ShieldManager::OnSeCallback(SeCallback callback, void* data)
{
	if (callback == SeCallback_PreRender)
	{
		const int count = m_entries.GetSize();
		const SeWindowCallbackData* const window = static_cast<const SeWindowCallbackData*>(data);
		for (int i = 0; i < count; ++i)
		{
			ShieldRenderInfo* const entry = m_entries[i];
			entry->PreRenderCallback(window->m_pContext, window->m_pWindow);
		}
	}
	else if (callback == SeCallback_PostRender)
	{
		const int count = m_entries.GetSize();
		for (int i = 0; i < count; ++i)
		{
			const ShieldRenderInfo* const entry = m_entries[i];
			SlSceneEntity* const info = entry->m_entity->m_pSceneEntity.Get();
			SlSimdMath::CopyMatrix(info->m_matrix, entry->m_savedMatrix);
			info->UpdateCullSphere();
		}
	}
}

// ShieldManager::QueueReset: the window callbacks taken off on the render thread
// (UnregisterWindowCallbacks queued with no data).
void ShieldManager::QueueReset()
{
	SlRenderer::AddRenderTask(this, &ShieldManager::UnregisterWindowCallbacks, 0, 0);
}

void ShieldManager::AddEntryTask(SlRenderContext& context, void* data)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const memory = g_pGlobalAllocator->Alloc(sizeof(ShieldRenderInfo), 0x10, 0, 0);
	if (memory == 0)
	{
		return;
	}
	ShieldRenderInfo* const entry = new (memory) ShieldRenderInfo;
	entry->m_entity = static_cast<const ShieldRenderInfo*>(data)->m_entity;
	m_entries.Add(entry);
	if (m_windowCallbacks == 0)
	{
		SeWindowManager::ms_pSE_RTTI_SINGLETON->AddWindowCallback(context, 0, this);
		SeWindowManager::ms_pSE_RTTI_SINGLETON->AddWindowCallback(context, 1, this);
		m_windowCallbacks = 1;
	}
}

void ShieldManager::AddEntry(SeInstanceEntityNode* entity)
{
	ShieldRenderInfo entry;
	entry.m_entity = entity;
	SlRenderer::AddRenderTask(this, &ShieldManager::AddEntryTask, &entry, sizeof(entry));
}

// A shield's entity gone: its entry leaves the list (the last moved into its place) and is freed.
// The last one out takes the window callbacks with it.
void ShieldManager::RemoveEntryTask(SlRenderContext& context, void* entity)
{
	const unsigned int count = m_entries.GetSize();
	if (count == 0)
	{
		return;
	}
	ShieldRenderInfo** const entries = m_entries.m_ppItems;
	unsigned int found = 0;
	for (ShieldRenderInfo** walk = entries; (*walk)->m_entity.Get() != entity; ++walk)
	{
		++found;
		if (found >= count)
		{
			return;
		}
	}
	ShieldRenderInfo* const entry = entries[found];
	if (entry == 0)
	{
		return;
	}
	ShieldRenderInfo** walk = entries;
	for (unsigned int i = 0; i < count; ++i, ++walk)
	{
		if (*walk == entry)
		{
			entries[i] = entries[m_entries.GetSize() - 1];
			m_entries[m_entries.GetSize() - 1] = 0;
			--m_entries.m_count;
			break;
		}
	}
	entry->~ShieldRenderInfo();
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(entry, 0);
	if (m_entries.GetSize() == 0 && m_windowCallbacks != 0)
	{
		UnregisterWindowCallbacks(context, 0);
	}
}

// the game-thread half: a copy of the entity's window state for the render thread
void ShieldManager::SubmitWindows(SeInstanceEntityNode* entity, const SlSimdMath::SlMatrix4* matrices, SeWindowNode** windows)
{
	if (entity != 0 && matrices != 0 && windows != 0)
	{
		::ShieldWindowUpdate update;
		update.m_entity = entity;
		update.m_pWindows[0] = windows[0];
		update.m_pWindows[1] = windows[1];
		update.m_pWindows[2] = windows[2];
		update.m_pWindows[3] = windows[3];
		memcpy(update.m_windowMatrices, matrices, sizeof(update.m_windowMatrices));
		SlRenderer::AddRenderTask(this, &ShieldManager::UpdateWindowsTask, &update, sizeof(update));
	}
}

// Room for sixteen entries from the start; the array goes with the manager.
ShieldManager::ShieldManager() : m_unknown4(0), m_windowCallbacks(0)
{
	m_entries.Reserve(0x10);
}

ShieldManager::~ShieldManager()
{
}

// the entity's entry taken out on the render thread
void ShieldManager::RemoveEntry(SeInstanceEntityNode* entity)
{
	SlRenderer::AddRenderTask(this, &ShieldManager::RemoveEntryTask, entity, 0);
}
