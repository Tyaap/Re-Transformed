#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeUtils/Common/SeSpline.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <xmmintrin.h>
#include "SlMemory/Common/SlMemory.h"
#include "SePostFx/Common/SeDOFNode.h"
#include <new>

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include <math.h>
#include "SlUtils/Common/SlSplineInterpolation.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeSpline_Attributes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMaths/Common/SlMathsConstants.h"

using SlSimdMath::SlVec;

// The constructor of the instance spline: the transform node base, no frames, not looped with a
// subdivision of 10 and the red debug colour.

namespace
{
	// m_splineFlags: bit 0 looped, bits 1-7 the subdivision, bit 8 show the direction
	const unsigned int kSpline_Looped = 1;
	const unsigned int kSpline_DefaultSubdivision = 10 << 1;

	static const __m128 kSplineDown = { 0.0f, -1.0f, 0.0f, 0.0f };
}

// The run-time class information accessors of the node classes above: GetManager returns the manager the class'
// SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or write words of
// the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is declared
// extern below. The g_<Class>_RTTI names are descriptive.

SeManagerBase* SeDefinitionSplinePoint::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDefinitionSplinePoint::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionSplinePoint::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionSplinePoint::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceSplinePoint::GetSE_RTTI() const
{
	return &SeInstanceSplinePoint::m_SE_RTTI;
}

SE_RTTI* SeInstanceSplinePoint::GetSE_RTTIPtr() const
{
	return &SeInstanceSplinePoint::m_SE_RTTI;
}

SeManagerBase* SeInstanceSplinePoint::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeInstanceSplinePoint::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceSplinePoint::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceSplinePoint::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionSplineNode::GetSE_RTTI() const
{
	return &SeDefinitionSplineNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionSplineNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionSplineNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionSplineNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDefinitionSplineNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionSplineNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionSplineNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0056A9F0 (folded on PC with the other empty SeDefinitionTransformNode-derived destructors: the class has nothing
// of its own to free)
SeDefinitionSplineNode::~SeDefinitionSplineNode()
{
}

// 0x0056AA00 (folded on PC with the other empty SeInstanceTransformNode-derived destructors: the class has nothing
// of its own to free)
SeInstanceSplinePoint::~SeInstanceSplinePoint()
{
}

namespace
{
	// The same conversion as SlCameraBlender.cpp's OrientationOf and SlCameraComponentEulers.cpp's QuatFromFrame.
	// The rotation in the upper three rows of a matrix as a quaternion (x, y, z, w).
	inline SlSimdMath::SlVector4 FrameRotation(const SlSimdMath::SlMatrix4& m)
	{
		float x;
		float y;
		float z;
		float w;
		const float m00 = m.row[0].X();
		const float m11 = m.row[1].Y();
		const float m22 = m.row[2].Z();
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float root = sqrt(trace + 1.0f);
			const float scale = 0.5f / root;
			x = (m.row[1].Z() - m.row[2].Y()) * scale;
			y = (m.row[2].X() - m.row[0].Z()) * scale;
			z = (m.row[0].Y() - m.row[1].X()) * scale;
			w = root * 0.5f;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float root = sqrt(m00 + 1.0f - m11 - m22);
			const float scale = 0.5f / root;
			x = root * 0.5f;
			y = (m.row[1].X() + m.row[0].Y()) * scale;
			z = (m.row[2].X() + m.row[0].Z()) * scale;
			w = (m.row[1].Z() - m.row[2].Y()) * scale;
		}
		else if (m11 > m22)
		{
			const float root = sqrt(m11 + 1.0f - m00 - m22);
			const float scale = 0.5f / root;
			x = (m.row[1].X() + m.row[0].Y()) * scale;
			y = root * 0.5f;
			z = (m.row[2].Y() + m.row[1].Z()) * scale;
			w = (m.row[2].X() - m.row[0].Z()) * scale;
		}
		else
		{
			const float root = sqrt(m22 + 1.0f - m00 - m11);
			const float scale = 0.5f / root;
			x = (m.row[2].X() + m.row[0].Z()) * scale;
			y = (m.row[2].Y() + m.row[1].Z()) * scale;
			z = root * 0.5f;
			w = (m.row[0].Y() - m.row[1].X()) * scale;
		}
		return SlSimdMath::SlVec(x, y, z, w);
	}

// Positions along the spline. Each segment runs between two point frames, a Hermite curve in world
// space from their translations and z axes.

	// An index wrapped round a looped spline, then held within the points.
	// The same wrap and clamp is used at 18 sites in 9 functions.
	inline int SplinePointIndex(int index, int count, unsigned int looped)
	{
		int wrapped = index;
		if (looped != 0)
		{
			wrapped = index % count;
			if (index < 0)
			{
				wrapped += count;
			}
		}
		if (wrapped < 0)
		{
			return 0;
		}
		return wrapped > count - 1 ? count - 1 : wrapped;
	}
}

// the segment count: one per point when the spline is closed, else one fewer
int SeInstanceSplineNode::GetSegmentCount() const
{
	const int count = m_frames.m_count;
	if ((static_cast<unsigned char>(m_splineFlags) & kSpline_Looped) != 0)
	{
		return count;
	}
	return count - 1;
}

// The world position at a fraction of the whole spline, and its direction when asked for.
SlSimdMath::SlVector4 SeInstanceSplineNode::GetSplinePos(float t, SlSimdMath::SlVector4* tangent) const
{
	using namespace SlSimdMath;
	const int count = m_frames.m_count;
	if (count == 0)
	{
		return SlVec(g_SlVector4_Zero);
	}
	const unsigned int looped = m_splineFlags & kSpline_Looped;
	const unsigned int segments = looped != 0 ? count : count - 1;
	const float position = static_cast<float>(segments) * t;
	const int whole = static_cast<int>(position);
	const float fraction = position - floor(position);
	const SlMatrix4& first = m_frames.m_pData[SplinePointIndex(whole, count, looped)];
	const SlMatrix4& second = m_frames.m_pData[SplinePointIndex(whole + 1, count, looped)];
	const SlVector4 p0 = TransformPoint(SlVec(first.row[3]), m_world);
	const SlVector4 p1 = TransformPoint(SlVec(second.row[3]), m_world);
	const SlVector4 t0 = TransformNormal(SlVec(first.row[2]), m_world);
	const SlVector4 t1 = TransformNormal(SlVec(second.row[2]), m_world);
	if (tangent != 0)
	{
		const SlVector4 at = SimdFloat(fraction);
		*tangent = SlSplineInterpolation::HermiteDerivativeInterp4(p0, p1, t0, t1, at);
	}
	const SlVector4 at = SimdFloat(fraction);
	return SlSplineInterpolation::HermiteInterp4(p0, p1, t0, t1, at);
}

// The length of the whole spline.
float SeInstanceSplineNode::GetSplineLength() const
{
	using namespace SlSimdMath;
	float total = 0.0f;
	for (unsigned int i = 0; i < static_cast<unsigned int>(GetSegmentCount());)
	{
		const int count = m_frames.m_count;
		const unsigned int looped = m_splineFlags & kSpline_Looped;
		const SlSimdMath::SlMatrix4& first = m_frames.m_pData[SplinePointIndex(i, count, looped)];
		const int next = i + 1;
		const SlSimdMath::SlMatrix4& second = m_frames.m_pData[SplinePointIndex(next, count, looped)];
		const SlVector4 p0 = TransformPoint(SlVec(first.row[3]), m_world);
		const SlVector4 p1 = TransformPoint(SlVec(second.row[3]), m_world);
		const SlVector4 t0 = TransformNormal(SlVec(first.row[2]), m_world);
		const SlVector4 t1 = TransformNormal(SlVec(second.row[2]), m_world);
		total += SlSplineInterpolation::HermiteArcLength(p0, p1, t0, t1, 0.0f, 1.0f);
		i = next;
	}
	return total;
}

// The spline fraction a distance on from the fraction t, with the segment lengths at hand from
// CacheArcLengths; the end of the spline when the distance runs past it.
float SeInstanceSplineNode::CatmullRomSplineParameterFromArcLength(float t, float distance, Se_TDataArray<float>& lengths) const
{
	using namespace SlSimdMath;
	const int count = m_frames.m_count;
	const unsigned int looped = m_splineFlags & kSpline_Looped;
	const unsigned int segments = looped != 0 ? count : count - 1;
	const float position = static_cast<float>(segments) * t;
	const int whole = static_cast<int>(position);
	unsigned int index = SplinePointIndex(whole, count, looped);
	float fraction = position - floor(position);
	float result = static_cast<float>(segments);
	while ((m_splineFlags & kSpline_Looped) != 0 || index < static_cast<unsigned int>(GetSegmentCount()))
	{
		if (!(distance > 0.0f))
		{
			result = static_cast<float>(index) + fraction;
			break;
		}
		const SlMatrix4& first = m_frames.m_pData[SplinePointIndex(index, m_frames.m_count, m_splineFlags & kSpline_Looped)];
		const SlMatrix4& second = m_frames.m_pData[SplinePointIndex(index + 1, m_frames.m_count, m_splineFlags & kSpline_Looped)];
		const SlVector4 p0 = TransformPoint(SlVec(first.row[3]), m_world);
		const SlVector4 p1 = TransformPoint(SlVec(second.row[3]), m_world);
		const SlVector4 t0 = TransformNormal(SlVec(first.row[2]), m_world);
		const SlVector4 t1 = TransformNormal(SlVec(second.row[2]), m_world);
		const float length = fraction == 0.0f ? lengths.m_pData[index] : SlSplineInterpolation::HermiteArcLength(p0, p1, t0, t1, fraction, 1.0f);
		if (length > distance)
		{
			const float parameter = SlSplineInterpolation::HermiteFindArcParameter(p0, p1, t0, t1, distance, fraction);
			if (parameter > 0.0f)
			{
				result = static_cast<float>(index) + parameter;
				break;
			}
		}
		else
		{
			distance -= length;
			fraction = 0.0f;
		}
		index = SplinePointIndex(index + 1, m_frames.m_count, m_splineFlags & kSpline_Looped);
	}
	return result / static_cast<float>(static_cast<unsigned int>(GetSegmentCount()));
}

// the cached arc length of a segment: wrapped round on a looped spline, else 0 past either end
float SeInstanceSplineNode::GetArcLength(int index, const Se_TDataArray<float>& lengths) const
{
	if ((m_splineFlags & kSpline_Looped) != 0)
	{
		const int count = static_cast<int>(lengths.m_count);
		if (index < 0)
		{
			return lengths.m_pData[index % count + count];
		}
		return lengths.m_pData[index % count];
	}
	float length;
	if (index >= 0 && index < static_cast<int>(lengths.m_count) - 1)
	{
		length = lengths.m_pData[index];
	}
	else
	{
		length = 0.0f;
	}
	return length;
}

// A spline point's instance gets the definition's spline point data (the SeSplinePoint base) after
// the transform node's own instancing, and its local matrix is built from that frame (bitangent,
// normal, tangent, position) with the dirty bit and transform flag 4 set.
void SeDefinitionSplinePoint::InstanceDataAndHeirarchy(SeInstanceNode* instance, SeInstanceNode* parent, unsigned int flags)
{
	SeDefinitionTransformNode::InstanceDataAndHeirarchy(instance, parent, flags);
	SeInstanceSplinePoint* const point = static_cast<SeInstanceSplinePoint*>(instance);
	const SeSplinePoint* const from = this;
	SeSplinePoint* const to = point;
	if (from != 0)
	{
		to->m_position = from->m_position;
		to->m_normal = from->m_normal;
		to->m_tangent = from->m_tangent;
		to->m_bitangent = from->m_bitangent;
		to->m_tangentH = from->m_tangentH;
		to->m_roll = from->m_roll;
	}
	instance->SignalDirty();
	point->m_bLocalChanged = 1;
	point->m_local.row[0] = point->m_bitangent;
	point->m_local.row[1] = point->m_normal;
	point->m_local.row[2] = point->m_tangent;
	point->m_local.row[3] = point->m_position;
}

SeInstanceSplineNode::SeInstanceSplineNode()
{
	m_splineFlags = 0;
	m_debugColour = SlColourStatic<SlColourRGBA>::BLUE.m_packed;
	m_splineFlags = kSpline_DefaultSubdivision;
}

SE_RTTI* SeInstanceSplineNode::GetSE_RTTI() const  // 0x00570830
{
	return &SeInstanceSplineNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceSplineNode::GetSE_RTTIPtr() const
{
	return &SeInstanceSplineNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceSplineNode::GetManager() const  // 0x00570840
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceSplineNode::GetManagerListVisible()  // 0x00570860
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceSplineNode::GetMetaFileSerialise() const  // 0x00570870
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceSplineNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00570880
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeInstanceSplinePoint::OnCreatedObjectFromFile()
{
	return 1;
}

SeInstanceSplineNode::~SeInstanceSplineNode()
{
}

// The world frame at a fraction of the whole spline. The position and direction come from the
// segment's Hermite curve, and the up vector from blending the rotations of the segment's two end
// frames, by distance along the segment rather than by the curve parameter. Returns the curve's
// speed there. Segment lengths are measured here unless the caller has them cached.
float SeInstanceSplineNode::GetSplineFrame(float t, SlSimdMath::SlMatrix4& frame, const Se_TDataArray<float>* lengths) const
{
	using namespace SlSimdMath;
	const int count = m_frames.m_count;
	const unsigned int looped = m_splineFlags & kSpline_Looped;
	const unsigned int segments = looped != 0 ? count : count - 1;
	const float position = static_cast<float>(segments) * t;
	const int whole = static_cast<int>(position);
	const float fraction = position - floor(position);

	SlMatrix4 first;
	MultiplyStored(m_frames.m_pData[SplinePointIndex(whole, count, looped)], m_world).Store(first);
	SlMatrix4 second;
	MultiplyStored(m_frames.m_pData[SplinePointIndex(whole + 1, count, looped)], m_world).Store(second);

	{
		const SlVector4 at = SimdFloat(fraction);
		frame.row[3] = SlSplineInterpolation::HermiteInterp4(first.row[3], second.row[3], first.row[2], second.row[2], at);
	}
	{
		const SlVector4 at = SimdFloat(fraction);
		frame.row[2] = SlSplineInterpolation::HermiteDerivativeInterp4(first.row[3], second.row[3], first.row[2], second.row[2], at);
	}
	const SlVec lengthSq = Dot3(SlVec(frame.row[2]), SlVec(frame.row[2]));
	const SlVec inverse = SplatX(InvLength(lengthSq));
	(inverse * SlVec(frame.row[2])).Store(frame.row[2]);
	const float speed = (lengthSq * inverse).X();

	const float length = lengths != 0 ? GetArcLength(whole, *lengths)
		: SlSplineInterpolation::HermiteArcLength(first.row[3], second.row[3], first.row[2], second.row[2], 0.0f, 1.0f);
	float along = 0.0f;
	if (length != 0.0f)
	{
		along = SlSplineInterpolation::HermiteArcLength(first.row[3], second.row[3], first.row[2], second.row[2], 0.0f, fraction) / length;
	}

	Normalise3(SlVec(second.row[2])).Store(second.row[2]);
	Normalise3(SlVec(first.row[2])).Store(first.row[2]);
	const SlVector4 from = FrameRotation(first);
	const SlVector4 to = FrameRotation(second);

	float cosine = Dot4(SlSimdMath::SlVec(to), SlSimdMath::SlVec(from)).X();
	SlVec start = SlVec(from);
	if (cosine < 0.0f)
	{
		cosine = -cosine;
		start = SlVec(_mm_setzero_ps()) - start;
	}
	float startWeight;
	float endWeight;
	if (cosine < static_cast<double>(kSlerpLimit))
	{
		const float angle = acos(cosine);
		const float inverseSine = 1.0f / sin(angle);
		startWeight = sin((1.0f - along) * angle) * inverseSine;
		endWeight = sin(angle * along) * inverseSine;
	}
	else
	{
		startWeight = 1.0f - along;
		endWeight = along;
	}
	const SlVector4 blended = SlVec::Splat(startWeight) * start + SlVec::Splat(endWeight) * SlVec(to);

	const SlVec up = RotatedUp(&blended.X());
	Cross3(up, SlVec(frame.row[2])).Store(frame.row[0]);
	Normalise3(SlVec(frame.row[0])).Store(frame.row[0]);
	Cross3(SlVec(frame.row[2]), SlVec(frame.row[0])).Store(frame.row[1]);
	return speed;
}

// Fills the array with the length of each segment, and returns the whole length.
float SeInstanceSplineNode::CacheArcLengths(Se_TDataArray<float>& lengths) const
{
	using namespace SlSimdMath;
	const unsigned int segments = (m_splineFlags & kSpline_Looped) != 0 ? m_frames.m_count : m_frames.m_count - 1;
	lengths.Reserve(segments + 1);
	float total = 0.0f;
	lengths.m_count = 0;
	for (unsigned int i = 0; i < static_cast<unsigned int>(GetSegmentCount());)
	{
		const int count = m_frames.m_count;
		const unsigned int looped = m_splineFlags & kSpline_Looped;
		const SlSimdMath::SlMatrix4& first = m_frames.m_pData[SplinePointIndex(i, count, looped)];
		const int next = i + 1;
		const SlSimdMath::SlMatrix4& second = m_frames.m_pData[SplinePointIndex(next, count, looped)];
		const SlVector4 p0 = TransformPoint(SlVec(first.row[3]), m_world);
		const SlVector4 p1 = TransformPoint(SlVec(second.row[3]), m_world);
		const SlVector4 t0 = TransformNormal(SlVec(first.row[2]), m_world);
		const SlVector4 t1 = TransformNormal(SlVec(second.row[2]), m_world);
		const float length = SlSplineInterpolation::HermiteArcLength(p0, p1, t0, t1, 0.0f, 1.0f);
		lengths.Add(length);
		total += length;
		i = next;
	}
	return total;
}

template <class TPoint>
void GetPointsT(SePtr<SeGraphNode> node, Se_TPointerArray<TPoint>& points)
{
	while (node.Get() != 0)
	{
		SeGraphNode* const current = node.Get();
		if (current->DerivesFrom(TPoint::m_SE_RTTI) != 0)
		{
			points.Add(static_cast<TPoint*>(current));
		}
		node = current->m_pNextSibling;
	}
}

template void GetPointsT<SeInstanceSplinePoint>(SePtr<SeGraphNode>, Se_TPointerArray<SeInstanceSplinePoint >&);
template void GetPointsT<SeDefinitionSplinePoint>(SePtr<SeGraphNode>, Se_TPointerArray<SeDefinitionSplinePoint >&);

// creates the instance node under the given name, or else under the definition's own name
// ("NoName" when it has none) with its timestamp, and fills it in from the definition
SePtr<SeInstanceNode > SeDefinitionSplinePoint::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceSplinePoint>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceSplinePoint>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode >(instance.Get());
}

// creates the instance node under the given name, or else under the definition's own name
// ("NoName" when it has none) with its timestamp, and fills it in from the definition
SePtr<SeInstanceNode > SeDefinitionSplineNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceSplineNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceSplineNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode >(instance.Get());
}

// the spline's frame array takes one frame per point (bitangent, normal, horizontal tangent, position)
// ReCachePointFrames copies the frames of a spline's points into the spline's frame array (grown 16-byte aligned).
void SeInstanceSplineNode::ReCachePointFrames(const Se_TPointerArray<SeInstanceSplinePoint >& points)
{
	const unsigned int count = points.GetSize();
	if (count > m_frames.m_count && count > m_frames.m_capacity)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		SlSimdMath::SlMatrix4* const frames = static_cast<SlSimdMath::SlMatrix4*>(g_pGlobalAllocator->Alloc(count << 6, 0x10, 1, 0));
		// the old frames copy-constructed into the new block (placement new: skipped for a null slot)
		const SlSimdMath::SlMatrix4* from = m_frames.m_pData;
		SlSimdMath::SlMatrix4* to = frames;
		for (unsigned int i = m_frames.m_count; i != 0; --i)
		{
			if (to != 0)
			{
				to->row[0] = from->row[0];
				to->row[1] = from->row[1];
				to->row[2] = from->row[2];
				to->row[3] = from->row[3];
			}
			++to;
			++from;
		}
		SlSimdMath::SlMatrix4* const old = m_frames.m_pData;
		if (old != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(old, 1);
		}
		if (m_frames.m_pData != frames)
		{
			m_frames.m_pData = frames;
		}
		m_frames.m_capacity = count;
	}
	m_frames.m_count = count;
	for (unsigned int i = 0; i < points.GetSize(); ++i)
	{
		const SeInstanceSplinePoint* const point = points[i];
		SlSimdMath::SlMatrix4& frame = m_frames.m_pData[i];
		frame.row[0] = point->m_bitangent;
		frame.row[1] = point->m_normal;
		frame.row[2] = point->m_tangentH;
		frame.row[3] = point->m_position;
	}
}

template <class TPoint>
void UpdateFrenetT(Se_TPointerArray<TPoint>& points, unsigned int index)
{
	using namespace SlSimdMath;
	const int count = points.GetSize();
	TPoint* const point = points[index];
	const SePtr<SeGraphNode>& parent = point->GetParent();
	const unsigned int looped = (parent.Get() != 0 && parent->DerivesFrom(SeInstanceSplineNode::m_SE_RTTI) != 0
		? static_cast<SeInstanceSplineNode*>(parent.Get()) : 0)->m_splineFlags & kSpline_Looped;
	const int next = SplinePointIndex(index + 1, count, looped);
	const int previous = SplinePointIndex(index - 1, count, looped);
	(SlVec(points[next]->m_position) - SlVec(points[previous]->m_position)).Store(point->m_tangentH);
	(SlVec(point->m_tangentH) * SlVec(cHalf)).Store(point->m_tangentH);
	point->m_tangent = point->m_tangentH;
	if (Sqrt(LengthSq3(SlVec(point->m_tangentH))).X() < 0.0001f)
	{
		SlVec(cZero).Store(point->m_tangentH);
		SlVec(cZAxis).Store(point->m_tangent);
	}
	else
	{
		Normalise3(SlVec(point->m_tangent)).Store(point->m_tangent);
	}
	const SlVec upright = Abs(Dot3(SlVec(kSplineDown), SlVec(point->m_tangent)));
	if (upright.X() > 0.999f)
	{
		(SplatX(upright) * SlVec(cZAxis)).Store(point->m_normal);
	}
	else
	{
		SlVec(cYAxis).Store(point->m_normal);
	}
	Cross3(SlVec(point->m_normal), SlVec(point->m_tangent)).Store(point->m_bitangent);
	Normalise3(SlVec(point->m_bitangent)).Store(point->m_bitangent);
	const float halfRoll = point->m_roll * 0.5f;
	Cross3(SlVec(point->m_tangent), SlVec(point->m_bitangent)).Store(point->m_normal);
	const float cosine = cos(halfRoll);
	const float sine = sin(halfRoll);
	const SlVector4 rotation = SetW(SlVec::Splat(sine) * SlVec(point->m_tangent), SlVec::Splat(cosine));
	SlVector4 row0;
	SlVector4 row1;
	SlVector4 row2;
	QuaternionToRows(&rotation.X(), row0, row1, row2);
	const SlVec normal(point->m_normal);
	(SplatX(normal) * SlSimdMath::SlVec(row0) + SplatY(normal) * SlSimdMath::SlVec(row1) + SplatZ(normal) * SlSimdMath::SlVec(row2)).Store(point->m_normal);
	const SlVec bitangent(point->m_bitangent);
	(SplatY(bitangent) * SlSimdMath::SlVec(row1) + SplatX(bitangent) * SlSimdMath::SlVec(row0) + SplatZ(bitangent) * SlSimdMath::SlVec(row2)).Store(point->m_bitangent);
	point->SignalDirty();
	point->m_bLocalChanged = 1;
	point->m_local.row[0] = point->m_bitangent;
	point->m_local.row[1] = point->m_normal;
	point->m_local.row[2] = point->m_tangent;
	point->m_local.row[3] = point->m_position;
}

template void UpdateFrenetT<SeInstanceSplinePoint>(Se_TPointerArray<SeInstanceSplinePoint >&, unsigned int);

void SeInstanceSplineNode::OnMessage(SeMessageBase* message)
{
	SeInstanceNode::OnMessage(message);
}

// a moved point changes its own frame and those of the points either side
void SeInstanceSplineNode::NotifySplinePointDirty(SeInstanceSplinePoint* point)
{
	Se_TPointerArray<SeInstanceSplinePoint > points;
	GetPointsT<SeInstanceSplinePoint>(m_pFirstChild, points);
	const int index = points.IndexOf(point);
	if (index != -1)
	{
		UpdateFrenetT(points, index);
		const int previous = SplinePointIndex(index - 1, points.GetSize(), m_splineFlags & kSpline_Looped);
		if (previous != index)
		{
			UpdateFrenetT(points, previous);
		}
		const int next = SplinePointIndex(index + 1, points.GetSize(), m_splineFlags & kSpline_Looped);
		if (next != index)
		{
			UpdateFrenetT(points, next);
		}
		ReCachePointFrames(points);
	}
}

// OnAddedToGraph: a point added under a spline tells the spline it changed.

void SeInstanceSplinePoint::OnAddedToGraph()
{
	const SePtr<SeGraphNode>& parent = GetParent();
	if ((parent.Get() != 0 && parent->DerivesFrom(SeInstanceSplineNode::m_SE_RTTI) != 0
		? static_cast<SeInstanceSplineNode*>(parent.Get()) : 0) != 0)
	{
		const SePtr<SeGraphNode>& spline = GetParent();
		(spline.Get() != 0 && spline->DerivesFrom(SeInstanceSplineNode::m_SE_RTTI) != 0
			? static_cast<SeInstanceSplineNode*>(spline.Get()) : 0)->NotifySplinePointDirty(this);
	}
}

// instancing a spline copies its looped flag and caches the frames of the new points
void SeDefinitionSplineNode::InstanceDataAndHeirarchy(SeInstanceNode* instance, SeInstanceNode* parent, unsigned int flags)
{
	SeDefinitionTransformNode::InstanceDataAndHeirarchy(instance, parent, flags);
	SeDefinitionTransformNode::InstanceData(static_cast<SeInstanceTransformNode*>(instance));
	SeInstanceSplineNode* const spline = instance != 0 && instance->DerivesFrom(SeInstanceSplineNode::m_SE_RTTI) != 0
		? static_cast<SeInstanceSplineNode*>(instance) : 0;
	spline->m_splineFlags ^= (spline->m_splineFlags ^ m_splineFlags) & kSpline_Looped;
	Se_TPointerArray<SeInstanceSplinePoint > points;
	GetPointsT<SeInstanceSplinePoint>(spline->m_pFirstChild, points);
	Se_TPointerArray<SeDefinitionSplinePoint > definitions;
	GetPointsT<SeDefinitionSplinePoint>(m_pFirstChild, definitions);
	spline->ReCachePointFrames(points);
}

// a point taken off the spline: the points either side of the gap get new frames
void SeInstanceSplineNode::OnChildRemoveFromGraph(const SePtr<SeNodeBase>& child)
{
	SeInstanceSplinePoint* const point = child.Get() != 0 && child->DerivesFrom(SeInstanceSplinePoint::m_SE_RTTI) != 0
		? static_cast<SeInstanceSplinePoint*>(child.Get()) : 0;
	if (point != 0)
	{
		Se_TPointerArray<SeInstanceSplinePoint > points;
		GetPointsT<SeInstanceSplinePoint>(m_pFirstChild, points);
		const int index = points.IndexOf(point);
		if (static_cast<unsigned int>(index) < points.GetSize())
		{
			const unsigned int next = index + 1;
			if (next < points.GetSize())
			{
				memmove(&points[index], &points[next], points.GetSize() * 4 - next);
			}
			--points.m_count;
		}
		if (points.GetSize() != 0)
		{
			UpdateFrenetT(points, SplinePointIndex(index - 1, points.GetSize(), m_splineFlags & kSpline_Looped));
			UpdateFrenetT(points, SplinePointIndex(index, points.GetSize(), m_splineFlags & kSpline_Looped));
		}
		ReCachePointFrames(points);
	}
}
