// The class is in SlSceneSphereTree.h.
#include "SlSceneSphereTreeCallback.h"
#include "SlSceneSphereTree.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlSceneAllocator.h"
#include "SlCore/Common/SlCore.h"

namespace
{
	const unsigned int kInside = 0x80000000;
}

SlSceneSphereTreeFactory::SlSceneSphereTreeFactory()
{
	m_capacity = 0;
	m_highWater = 0;
	m_pSpheres = 0;
	m_pEntities = 0;
	m_pUsed = 0;
	m_pResults = 0;
}

// one block for the spheres, the entities, the used bits and the results, the bits cleared
void SlSceneSphereTreeFactory::Init(int capacity)
{
	m_capacity = capacity;
	const unsigned int words = (capacity + 31) >> 5;
	m_pSpheres = static_cast<SlCullSphere*>(g_SlSceneAllocator.m_pAllocLow(
		capacity * (sizeof(SlCullSphere) + sizeof(SlSceneEntity*) + sizeof(unsigned int)) + words * sizeof(unsigned int), 16));
	m_pEntities = reinterpret_cast<SlSceneEntity**>(m_pSpheres + m_capacity);
	m_pUsed = reinterpret_cast<unsigned int*>(m_pEntities + m_capacity);
	m_pResults = m_pUsed + words;
	for (unsigned int i = 0; i < words; ++i)
	{
		m_pUsed[i] = 0;
	}
}

// the first free slot takes the sphere and its entity; the slot's sphere (0 when full)
SlCullSphere* SlSceneSphereTreeFactory::AddSphere(const SlCullSphere& sphere, SlSceneEntity* entity)
{
	const unsigned int words = (m_capacity + 31) >> 5;
	for (unsigned int word = 0; word < words; ++word)
	{
		if (m_pUsed[word] == 0xFFFFFFFF)
		{
			continue;
		}
		const unsigned int slot = SlLowestBit_Slow(~m_pUsed[word]) + word * 32;
		if (slot == 0xFFFFFFFF)
		{
			return 0;
		}
		if (m_highWater <= slot)
		{
			m_highWater = slot + 1;
		}
		m_pUsed[static_cast<int>(slot) >> 5] |= 1u << (slot & 0x1F);
		m_pEntities[slot] = entity;
		SlCullSphere* const target = &m_pSpheres[slot];
		target->m_sphere = sphere.m_sphere;
		return target;
	}
	return 0;
}

// the sphere's slot freed; when that empties the last word in use the high-water mark drops to
// the highest slot still used below it
void SlSceneSphereTreeFactory::Remove(SlCullSphere* sphere)
{
	const unsigned int slot = static_cast<unsigned int>(sphere - m_pSpheres);
	if (slot >= m_capacity)
	{
		return;
	}
	const unsigned int word = slot >> 5;
	m_pUsed[word] &= ~(1u << (slot & 0x1F));
	if (m_pUsed[word] == 0 && m_highWater >> 5 == word)
	{
		if (word != 0)
		{
			m_highWater = SlHighestBit_Slow(m_pUsed[word - 1]) + 1 + (word - 1) * 32;
			return;
		}
		m_highWater = 0;
	}
}

// The spheres in the frustum: each centre through the view-projection matrix must lie within
// its radius of every plane (all four transformed components plus the radius not negative);
// inside when also minus the radius. The callback's visibility test gets each.
void SlSceneSphereTreeFactory::FrustumTest(SlRenderContext& context, const SlSimdMath::SlMatrix4& matrix, SlSceneSphereTreeCallback* callback)
{
	unsigned int found = 0;
	for (unsigned int slot = 0; slot < m_highWater; ++slot)
	{
		if ((m_pUsed[slot >> 5] & (1u << (slot & 0x1F))) == 0)
		{
			continue;
		}
		// the sphere's centre through the frustum's plane rows, widened and narrowed by its radius
		using namespace SlSimdMath;
		const SlVec sphere(m_pSpheres[slot].m_sphere);
		const SlVec planes = SplatY(sphere) * matrix.row[1] + SplatX(sphere) * matrix.row[0] + (SplatZ(sphere) * matrix.row[2] + matrix.row[3]);
		const SlVec radius = SplatW(sphere);
		if (MoveMask(CmpLe(SlVec(g_SlVector4_Zero), radius + planes)) == 0xF)
		{
			const bool inside = MoveMask(CmpLe(SlVec(g_SlVector4_Zero), planes - radius)) == 0xF;
			m_pResults[found++] = inside ? slot | kInside : slot;
		}
	}
	for (unsigned int i = 0; i < found; ++i)
	{
		const unsigned int slot = m_pResults[i] & ~kInside;
		callback->VisibilityCallback(context, matrix, &m_pSpheres[slot], m_pEntities[slot], static_cast<SlSceneViewState>((m_pResults[i] >> 31) | SlSceneViewState_Intersecting));
	}
}

// The spheres that reach within a radius of a point (inside when wholly within it); the
// callback's range test gets each.
void SlSceneSphereTreeFactory::RangeTest(const SlSimdMath::SlVector4& centre, float radius, SlSceneSphereTreeCallback* callback)
{
	unsigned int found = 0;
	for (unsigned int slot = 0; slot < m_highWater; ++slot)
	{
		if ((m_pUsed[slot >> 5] & (1u << (slot & 0x1F))) == 0)
		{
			continue;
		}
		const SlSimdMath::SlVector4& sphere = m_pSpheres[slot].m_sphere;
		const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(centre) - sphere)).X();
		if (distance < sphere.W() + radius)
		{
			m_pResults[found++] = radius - sphere.W() > distance ? slot | kInside : slot;
		}
	}
	for (unsigned int i = 0; i < found; ++i)
	{
		const unsigned int slot = m_pResults[i] & ~kInside;
		callback->RangeTestCallback(centre, radius, &m_pSpheres[slot], m_pEntities[slot], static_cast<SlSceneViewState>((m_pResults[i] >> 31) | SlSceneViewState_Intersecting));
	}
}

// the pool's block freed
SlSceneSphereTreeFactory::~SlSceneSphereTreeFactory()
{
	if (m_pSpheres != 0)
	{
		g_SlSceneAllocator.m_pFree(m_pSpheres);
	}
}
