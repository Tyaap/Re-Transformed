// The manager keeps every global illumination volume in the level. A volume is a grid of lighting
// cells aligned to its spacing; a position is looked up in the first volume containing it.
//
// Guessed: every name here, and that the cells hold lighting.
#include "SeCore/Common/SeRTTI.h"
#include "SeGIManager.h"
#include "SeGI/Common/SeGINodes.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>
#include <xmmintrin.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SeGIManager* SeGIManager::ms_pSE_RTTI_SINGLETON;                                                        // 0x00E9A3C8

struct SeGiArrayHeap
{
};

static const SeGiArrayHeap g_SeGiArrayHeap = SeGiArrayHeap();

inline void* operator new[](size_t size, SeGiArrayHeap)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, 0x10, 1, 0);
}

namespace
{
	typedef SeNodeBase* NodePointer;
}

void SeGIManager::AddVolume(SeGiInstanceVolume* volume)
{
	Se_TRefCountPtrArray<SeNodeBase >& volumes = m_volumes;
	SeNodeBase* const node = static_cast<SeNodeBase*>(volume);
	unsigned int index = 0;
	if (InterlockedExchangeAdd(&volumes.m_count, 0) != 0)
	{
		do
		{
			if (volumes.m_items[index] == node)
			{
				break;
			}
			++index;
		} while (index < static_cast<unsigned int>(InterlockedExchangeAdd(&volumes.m_count, 0)));
	}
	if (index == static_cast<unsigned int>(InterlockedExchangeAdd(&volumes.m_count, 0)) || index == 0xFFFFFFFF)
	{
		if (InterlockedExchangeAdd(&volumes.m_count, 0) == InterlockedExchangeAdd(&volumes.m_capacity, 0))
		{
			unsigned int capacity;
			if (InterlockedExchangeAdd(&volumes.m_capacity, 0) == 0)
			{
				capacity = 4;
			}
			else
			{
				const long current = InterlockedExchangeAdd(&volumes.m_capacity, 0);
				capacity = InterlockedExchangeAdd(&volumes.m_capacity, 0) / 2 + current;
			}
			SeNodeBase** const items = new (g_SeGiArrayHeap) NodePointer[capacity];
			memcpy(items, volumes.m_items, InterlockedExchangeAdd(&volumes.m_count, 0) * 4);
			if (volumes.m_items != 0)
			{
				if (g_pGlobalAllocator == 0)
				{
					g_pGlobalAllocator = GetGlobalAllocator();
				}
				g_pGlobalAllocator->Free(volumes.m_items, 1);
			}
			volumes.m_items = items;
			InterlockedExchange(&volumes.m_capacity, capacity);
		}
		volumes.m_items[InterlockedIncrement(&volumes.m_count) - 1] = node;
		if (node != 0)
		{
			node->m_refCount.Increment();
		}
		InterlockedExchangeAdd(&volumes.m_count, 0);
	}
}

SeGIManager::SeGIManager()
{
}

SeGIManager::~SeGIManager()
{
	Se_TRefCountPtrArray<SeNodeBase >& volumes = m_volumes;
	const unsigned int count = InterlockedExchangeAdd(&volumes.m_count, 0);
	InterlockedExchange(&volumes.m_count, 0);
	for (unsigned int i = 0; i < count; ++i)
	{
		SeNodeRelease::Release(volumes.m_items[i]);
	}
	if (volumes.m_items != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(volumes.m_items, 1);
	}
	volumes.m_items = 0;
	InterlockedExchange(&volumes.m_capacity, 0);
}

SE_RTTI* SeGIManager::GetSE_RTTI() const  // 0x00510E10
{
	return &SeGIManager::m_SE_RTTI;
}

SE_RTTI* SeGIManager::GetSE_RTTIPtr() const
{
	return &SeGIManager::m_SE_RTTI;
}

SeManagerBase* SeGIManager::GetManager() const  // 0x00510E20
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeGIManager::GetManagerListVisible()  // 0x00510E40
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeGIManager::GetMetaFileSerialise() const  // 0x00510E50
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeGIManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00510E60
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeGIManager::GetLighting(const SlSimdMath::SlVector4& position, SeGiLightingCell& lighting)
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_volumes.m_count, 0)); ++i)
	{
		const SePtr<SeGiInstanceVolume> volume(static_cast<SeGiInstanceVolume*>(m_volumes.m_items[i]));
		const SeGiLightingCell* const cell = volume->GetSamplePtrForWorldPoint(position);
		if (cell != 0)
		{
			lighting.m_rows[0] = cell->m_rows[0];
			lighting.m_rows[1] = cell->m_rows[1];
			lighting.m_rows[2] = cell->m_rows[2];
			return 1;
		}
	}
	return 0;
}

int SeGIManager::GetInterpolatedLighting(const SlSimdMath::SlVector4& position, SeGiLightingCell& lighting)
{
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_volumes.m_count, 0)); ++i)
	{
		const SePtr<SeGiInstanceVolume> volume(static_cast<SeGiInstanceVolume*>(m_volumes.m_items[i]));
		SeGiInstanceVolume::InterpolationIndexResult found;
		if (volume->InterpolationSamplesFromWorldPosition(position, found))
		{
			const __m128 fraction = SlSimdMath::SlVec(found.m_fraction).m;
			const __m128 alongX = _mm_shuffle_ps(fraction, fraction, 0x00);
			const __m128 alongY = _mm_shuffle_ps(fraction, fraction, 0x55);
			const __m128 alongZ = _mm_shuffle_ps(fraction, fraction, 0xAA);
			SeGiLightingCell x[4];
			SeGiLightingCell y[2];
			((SlSimdMath::SlVec(found.m_corners[1]->m_rows[0]) - SlSimdMath::SlVec(found.m_corners[0]->m_rows[0])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[0]->m_rows[0])).Store(x[0].m_rows[0]);
			((SlSimdMath::SlVec(found.m_corners[1]->m_rows[1]) - SlSimdMath::SlVec(found.m_corners[0]->m_rows[1])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[0]->m_rows[1])).Store(x[0].m_rows[1]);
			((SlSimdMath::SlVec(found.m_corners[1]->m_rows[2]) - SlSimdMath::SlVec(found.m_corners[0]->m_rows[2])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[0]->m_rows[2])).Store(x[0].m_rows[2]);
			((SlSimdMath::SlVec(found.m_corners[3]->m_rows[0]) - SlSimdMath::SlVec(found.m_corners[2]->m_rows[0])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[2]->m_rows[0])).Store(x[1].m_rows[0]);
			((SlSimdMath::SlVec(found.m_corners[3]->m_rows[1]) - SlSimdMath::SlVec(found.m_corners[2]->m_rows[1])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[2]->m_rows[1])).Store(x[1].m_rows[1]);
			((SlSimdMath::SlVec(found.m_corners[3]->m_rows[2]) - SlSimdMath::SlVec(found.m_corners[2]->m_rows[2])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[2]->m_rows[2])).Store(x[1].m_rows[2]);
			((SlSimdMath::SlVec(found.m_corners[5]->m_rows[0]) - SlSimdMath::SlVec(found.m_corners[4]->m_rows[0])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[4]->m_rows[0])).Store(x[2].m_rows[0]);
			((SlSimdMath::SlVec(found.m_corners[5]->m_rows[1]) - SlSimdMath::SlVec(found.m_corners[4]->m_rows[1])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[4]->m_rows[1])).Store(x[2].m_rows[1]);
			((SlSimdMath::SlVec(found.m_corners[5]->m_rows[2]) - SlSimdMath::SlVec(found.m_corners[4]->m_rows[2])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[4]->m_rows[2])).Store(x[2].m_rows[2]);
			((SlSimdMath::SlVec(found.m_corners[7]->m_rows[0]) - SlSimdMath::SlVec(found.m_corners[6]->m_rows[0])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[6]->m_rows[0])).Store(x[3].m_rows[0]);
			((SlSimdMath::SlVec(found.m_corners[7]->m_rows[1]) - SlSimdMath::SlVec(found.m_corners[6]->m_rows[1])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[6]->m_rows[1])).Store(x[3].m_rows[1]);
			((SlSimdMath::SlVec(found.m_corners[7]->m_rows[2]) - SlSimdMath::SlVec(found.m_corners[6]->m_rows[2])) * SlSimdMath::SlVec(alongX) + SlSimdMath::SlVec(found.m_corners[6]->m_rows[2])).Store(x[3].m_rows[2]);
			((SlSimdMath::SlVec(x[1].m_rows[0]) - SlSimdMath::SlVec(x[0].m_rows[0])) * SlSimdMath::SlVec(alongY) + SlSimdMath::SlVec(x[0].m_rows[0])).Store(y[0].m_rows[0]);
			((SlSimdMath::SlVec(x[1].m_rows[1]) - SlSimdMath::SlVec(x[0].m_rows[1])) * SlSimdMath::SlVec(alongY) + SlSimdMath::SlVec(x[0].m_rows[1])).Store(y[0].m_rows[1]);
			((SlSimdMath::SlVec(x[1].m_rows[2]) - SlSimdMath::SlVec(x[0].m_rows[2])) * SlSimdMath::SlVec(alongY) + SlSimdMath::SlVec(x[0].m_rows[2])).Store(y[0].m_rows[2]);
			((SlSimdMath::SlVec(x[3].m_rows[0]) - SlSimdMath::SlVec(x[2].m_rows[0])) * SlSimdMath::SlVec(alongY) + SlSimdMath::SlVec(x[2].m_rows[0])).Store(y[1].m_rows[0]);
			((SlSimdMath::SlVec(x[3].m_rows[1]) - SlSimdMath::SlVec(x[2].m_rows[1])) * SlSimdMath::SlVec(alongY) + SlSimdMath::SlVec(x[2].m_rows[1])).Store(y[1].m_rows[1]);
			((SlSimdMath::SlVec(x[3].m_rows[2]) - SlSimdMath::SlVec(x[2].m_rows[2])) * SlSimdMath::SlVec(alongY) + SlSimdMath::SlVec(x[2].m_rows[2])).Store(y[1].m_rows[2]);
			((SlSimdMath::SlVec(y[1].m_rows[0]) - SlSimdMath::SlVec(y[0].m_rows[0])) * SlSimdMath::SlVec(alongZ) + SlSimdMath::SlVec(y[0].m_rows[0])).Store(lighting.m_rows[0]);
			((SlSimdMath::SlVec(y[1].m_rows[1]) - SlSimdMath::SlVec(y[0].m_rows[1])) * SlSimdMath::SlVec(alongZ) + SlSimdMath::SlVec(y[0].m_rows[1])).Store(lighting.m_rows[1]);
			((SlSimdMath::SlVec(y[1].m_rows[2]) - SlSimdMath::SlVec(y[0].m_rows[2])) * SlSimdMath::SlVec(alongZ) + SlSimdMath::SlVec(y[0].m_rows[2])).Store(lighting.m_rows[2]);
			return 1;
		}
	}
	return 0;
}

void SeGIManager::RemoveVolume(SeGiInstanceVolume* volume)
{
	Se_TRefCountPtrArray<SeNodeBase >& volumes = m_volumes;
	unsigned int index = 0;
	if (InterlockedExchangeAdd(&volumes.m_count, 0) != 0)
	{
		do
		{
			if (volumes.m_items[index] == static_cast<SeNodeBase*>(volume))
			{
				break;
			}
			++index;
		} while (index < static_cast<unsigned int>(InterlockedExchangeAdd(&volumes.m_count, 0)));
	}
	if (index != static_cast<unsigned int>(InterlockedExchangeAdd(&volumes.m_count, 0)) && index != 0xFFFFFFFF)
	{
		volumes.RemoveAt(index, 0);
	}
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 18; the class's own override)
void SeGIManager::OnRender()
{
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 59; the class's own override)
int SeGIManager::OnOpen()
{
	return 1;
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 62; the class's own override)
void SeGIManager::OnDeleteObjects()
{
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63; the class's own override)
void SeGIManager::OnClose()
{
}
