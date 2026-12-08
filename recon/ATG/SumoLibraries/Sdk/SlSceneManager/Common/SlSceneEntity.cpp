// The class is in SlSceneEntity.h.
#include "SlSceneEntity.h"
#include "SlSceneRef.h"
#include "SlSceneSortList.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneAllocator.h"
#include "SlMaths/Common/SlVector4.h"
#include <new>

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
	const SlVec centre = (SplatX(c) * m_matrix.row[0] + SplatY(c) * m_matrix.row[1]) + (SplatZ(c) * m_matrix.row[2] + m_matrix.row[3]);
	const SlVec d(0.577f, 0.577f, 0.577f, 0.0f);
	const SlVec scale = (SplatX(d) * m_matrix.row[0] + SplatY(d) * m_matrix.row[1]) + SplatZ(d) * m_matrix.row[2];
	const SlVec sphere = SetW(centre, SplatX(Sqrt(LengthSq3(scale))) * SplatW(c));
	sphere.Store(m_cullSphere.m_sphere);
	SlCullSphere* const out = m_pCullSphere;
	if (out != 0)
	{
		sphere.Store(out->m_sphere);
	}
}

// the scene object's own class id, or SlSceneRtti's.
int SlSceneObject::Is(unsigned int id)
{
	return id == static_cast<unsigned int>(SlSceneObject::ClassId()) || id == static_cast<unsigned int>(SlSceneRtti::ClassId());
}
