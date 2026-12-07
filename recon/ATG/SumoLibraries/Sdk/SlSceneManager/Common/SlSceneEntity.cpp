// The class is in SlSceneEntity.h. Not verified against the running game.
#include "SlSceneCamera.h"
#include "SlSceneEntity.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneSortList.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>

#include "SlSceneAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

// the entity's one renderable goes on the sort list with its sort keys
void SlSceneEntity::GatherRenderables(SlRenderContext&, unsigned int, unsigned int, SlSceneSortList* list)
{
	SlSceneSortEntry* const entry = list->Add();
	if (entry == 0)
	{
		return;
	}
	entry->m_key[0] = m_sortKey;
	entry->m_key[1] = m_sortKey2;
	entry->m_pEntity = this;
	entry->m_data = 0;
}

// drawn everywhere (all windows and passes), at the origin with no size, sorted first
SlSceneEntity::SlSceneEntity()
{
	m_layerMask = 0;
	m_drawFlags = 0;
	m_renderMask = 0;
	m_pCullSphere = 0;
	m_windowMask = 0xFFFFFFFF;
	m_passFlags = 0xFFFFFFFF;
	m_unknown20 = 0xFFFFFFFF;
	m_boundingSphere = g_SlVector4_Zero;
	m_cullSphere.m_sphere = g_SlVector4_Zero;
	m_sortKey = 0;
	m_sortKey2 = 0;
	m_unknownB8 = 0;
	m_viewState = SlSceneViewState_None;
	m_cell = 0;
	m_matrix = g_SlMatrix4_Identity;  // the shared identity is a float[16]
}

int SlSceneEntity::Id() const
{
	return SlSceneEntity::ClassId();
}

// The local sphere's centre through the matrix, its radius scaled by the matrix's scale (measured
// on the unit diagonal); also written to the sphere tree's copy when there is one.
void SlSceneEntity::UpdateCullSphere()
{
	using namespace SlSimdMath;
	const SlVec c(m_boundingSphere);
	const SlMatrix4& m = m_matrix;
	const SlVec centre = (SplatX(c) * m.row[0] + SplatY(c) * m.row[1]) + (SplatZ(c) * m.row[2] + m.row[3]);
	const SlVec d(0.577f, 0.577f, 0.577f, 0.0f);
	const SlVec scale = (SplatX(d) * m.row[0] + SplatY(d) * m.row[1]) + SplatZ(d) * m.row[2];
	const SlVec sphere = SetW(centre, SplatX(Sqrt(LengthSq3(scale))) * SplatW(c));
	sphere.Store(m_cullSphere.m_sphere);
	SlCullSphere* const out = m_pCullSphere;
	if (out != 0)
	{
		sphere.Store(out->m_sphere);
	}
}

// Is: the class's own id, then its bases' (inlined, or the next base's Is called). The scene object's base is the class of the
// stored id; a light is a scene entity; the PSSM task asks the scene task's Is.

int SlSceneObject::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneObject::ClassId()) || id == static_cast<unsigned int>(SlSceneCamera::ClassId());
}
