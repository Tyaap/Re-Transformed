#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "GameEffectVapourTrail.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "GameEffectsManager.inl"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlMaths/Common/SlSimd.h"
#include "VapourTrailParams.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeClockManager.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlRenderState.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/World.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "RaceHandler.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "Libraries/Race/Source/DriftZone.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>

class SeMenu;

unsigned int VapourTrailParams_Hash(const void* params, unsigned int hash);

// The trail node's attachment, node ring and scene tasks: the world matrix, the attachment offset, the scene object,
// the ring's write index and node count (at most 20), the texture repeat, the start time, the texture size, the node
// attached to, the second node, destroyed. Guessed: m_pRacer (cleared on Destroy; its speed fades the trail), m_time /
// m_lastPointTime (cleared on Init and Respot), m_trailParam30 / 3C (from the parameters' values). The scene tasks are
// queued with SlRenderer::AddRenderTask, which takes the address of the member function; the scene object's matrix and
// cull sphere are set by OnUpdatedWorldMatrixTask.
namespace
{
	const unsigned int kTrail_WorldMatrixSize = 64;
	const unsigned int kNumTrailPoints = VapourTrailPoints::kMaxPoints;

	const unsigned int kMaxVerts = kNumTrailPoints * 4;

	const int kNearPlaneSteps = 4;
	const float kNearPlaneStepsF = 4.0f;
	const float kShortSegmentSpeed = 0.6f;  // metres a second (the original's centimetre an update)

	// Not in the original, which laid a point each 60 Hz tick in a ring of 20: a point is laid at every tick, and the
	// ring holds the same stretch of trail. (The drawn trail ends at the last point but one: 18 60 Hz ticks behind the
	// newest.)
	unsigned int VapourTrail_Points()
	{
		return 18 * SeTickRate::TicksPerBaseTick() + 2;
	}

	// a segment shorter than this (squared) is not drawn
	float VapourTrail_ShortSegmentSq()
	{
		const float shortest = kShortSegmentSpeed * SeTickRate::Dt();
		return shortest * shortest;
	}

	struct VapourTrailVertex
	{
		float x;
		float y;
		float z;
		unsigned int colour;
		float u;
		float v;
	};
}

unsigned int SeInstanceNodeVapourTrail::DefaultTextureHash = VapourTrailParams_Hash("assets/default/genericfx/sourceimages/contrail_diff.tga.texture", kFnvOffsetBasis);  // 0x00BC8EDC

char g_VapourTrail_KeepFacing;  // 0x00BC8E94

int g_VapourTrail_SubdivideNearPlane;  // 0x00BC8E98
float g_VapourTrail_NearBandStart;  // 0x00BC8EE8
float g_VapourTrail_FadeStart = 1.0f;  // 0x00B66FD8
float g_VapourTrail_FadeEnd = 1.5f;  // 0x00B66FDC
float g_VapourTrail_NearBandEnd = 3.0f;  // 0x00B66FE0

SeDefinitionNodeVapourTrail::SeDefinitionNodeVapourTrail()
{
}

SE_RTTI* SeDefinitionNodeVapourTrail::GetSE_RTTI() const
{
	return &SeDefinitionNodeVapourTrail::m_SE_RTTI;
}

SE_RTTI* SeDefinitionNodeVapourTrail::GetSE_RTTIPtr() const
{
	return &SeDefinitionNodeVapourTrail::m_SE_RTTI;
}

int SeInstanceNodeVapourTrail::OnCreatedObjectFromFile()
{
	return 1;
}

void SeInstanceNodeVapourTrail::Render()
{
}

// the render thread sync point (an empty body)
void SeDefinitionNodeVapourTrail::OnCreateTask(SlRenderContext&, void*)
{
}

// 0x00666620 folded into SeDefinitionNodeDriftZone::OnCreate on PC (identical code)
int SeDefinitionNodeVapourTrail::OnCreate()
{
	SlRenderer::AddRenderTask(this, &SeDefinitionNodeVapourTrail::OnCreateTask, this, 0);
	return 1;
}

// the instance node's OnCreate defers to the transform node's OnCreate.
int SeInstanceNodeVapourTrail::OnCreate()
{
	return SeInstanceTransformNode::OnCreate();
}

int SeDefinitionNodeVapourTrail::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionNodeVapourTrail::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionNodeVapourTrail::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeDefinitionNodeVapourTrail::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
}

void SeInstanceNodeVapourTrail::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	m_SE_RTTI.m_managerListVisible = 0;
}

void SeInstanceNodeVapourTrail::IncNodes()
{
	m_ringCount += 1;
	const unsigned int ringSize = VapourTrail_Points();
	if (m_ringCount > ringSize)
	{
		m_ringCount = ringSize;
	}
	m_ringWrite += 1;
	if (m_ringWrite >= ringSize)
	{
		m_ringWrite = 0;
	}
}

float SeInstanceNodeVapourTrail::GetTextureUAt(float distance)
{
	const float length = m_textureScale / m_textureLength * m_segmentLength * 2.0f;
	return distance / length;
}

void SeInstanceNodeVapourTrail::Destroy()
{
	m_pRacer = 0;
	m_destroyed = 1;
}

void SeInstanceNodeVapourTrail::Start()
{
	Start(m_startTime);
}

// attached to the first node, offset by the second node's local position
void SeInstanceNodeVapourTrail::Attach(SeInstanceTransformNode* node, SeInstanceTransformNode* second, SlSimdMath::SlVector4*)
{
	m_pAttachNode = 0;
	if (second != 0 && node != 0)
	{
		m_offset = second->m_local.row[3];
		m_pAttachNode = node;
		m_pSecondNode = second;
	}
}

namespace
{
	// Not in the original: what an update hands to the render thread. An update runs at every tick, so several may
	// run while a frame is still drawn: the original's two buffers in turn would have the third write into the one
	// being drawn. The points in use follow it: their positions, then their pairs.
	struct VapourTrailHandOver
	{
		unsigned int m_count;
		unsigned int m_tick;
		unsigned int m_pad[2];
	};
	static_assert(sizeof(VapourTrailHandOver) == 16, "the positions after it stay aligned");

	const unsigned int kPairBytes = 2 * sizeof(float);
}

// render-thread task queued by OnPostUpdate (the original's data named the buffer to draw; now the points themselves)
void SeInstanceNodeVapourTrail::SetRenderBuffer(SlRenderContext&, void* data)
{
	const VapourTrailHandOver* const handed = static_cast<const VapourTrailHandOver*>(data);
	const SlSimdMath::SlVector4* const positions = reinterpret_cast<const SlSimdMath::SlVector4*>(handed + 1);
	memcpy(static_cast<void*>(m_pointBuffers[m_buffer].m_positions), positions, handed->m_count * sizeof(SlSimdMath::SlVector4));
	memcpy(m_pointBuffers[m_buffer].m_pairs, positions + handed->m_count, handed->m_count * kPairBytes);
	m_pointCounts[m_buffer] = handed->m_count;
	m_bufferTick = handed->m_tick;
}

// a point's position (its w kept)
void VapourTrailPoints::SetPosition(unsigned int index, const SlSimdMath::SlVector4& position)
{
	if (index < kNumTrailPoints)
	{
		SlSimdMath::SetW(SlSimdMath::SlVec(position), SlSimdMath::SlVec(m_positions[index])).Store(m_positions[index]);
	}
}

// a point's position with w 1 (zero out of range)
void VapourTrailPoints::GetPosition(SlSimdMath::SlVector4* position, unsigned int index) const
{
	if (index < kNumTrailPoints)
	{
		SlSimdMath::SetW(SlSimdMath::SlVec(m_positions[index]), SlSimdMath::SlVec(SlSimdMath::cOne)).Store(*position);
		return;
	}
	*position = g_SlVector4_Zero;
}

float* VapourTrailPoints::GetFirst(unsigned int index)
{
	if (index < kNumTrailPoints)
	{
		return &m_pairs[index * 2];
	}
	return &m_pairs[0];
}

float* VapourTrailPoints::GetSecond(unsigned int index)
{
	if (index < kNumTrailPoints)
	{
		return &m_pairs[index * 2 + 1];
	}
	return &m_pairs[1];
}

// the parameters' defaults: no node, no offset, white, every value 1, mode 2, no material and
// the default texture
VapourTrailParams::VapourTrailParams()
{
	m_pNode = 0;
	m_offset = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f);
	m_colour = SlSimdMath::SlVec(1.0f, 1.0f, 1.0f, 1.0f);
	m_maxAlpha = 1.0f;
	m_width = 1.0f;
	m_decayRate = 1.0f;
	m_fadeDistance = 1.0f;
	m_fadeTime = 1.0f;
	m_splineIntervals = 2;
	m_materialHash = 0;
	m_textureHash = SeInstanceNodeVapourTrail::DefaultTextureHash;
}

// FNV-1 over the first 63 bytes, three at a time
unsigned int VapourTrailParams_Hash(const void* params, unsigned int hash)
{
	const char* bytes = static_cast<const char*>(params) + 1;
	for (int i = 0; i < 21; ++i)
	{
		hash = static_cast<int>(bytes[1]) ^ (((static_cast<int>(bytes[-1]) ^ hash * kFnvPrime) * kFnvPrime) ^ static_cast<int>(bytes[0])) * kFnvPrime;
		bytes += 3;
	}
	return hash;
}

SeManagerBase* SeDefinitionNodeVapourTrail::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

SeDefinitionNodeVapourTrail::~SeDefinitionNodeVapourTrail()
{
}

// on the render thread: the scene object takes the node's world matrix
void SeInstanceNodeVapourTrail::OnUpdatedWorldMatrixTask(SlRenderContext&, void* data)
{
	SlSceneEntity* const object = m_sceneTask.Get();
	if (object == 0)
	{
		return;
	}
	const SlSimdMath::SlMatrix4* const matrix = static_cast<const SlSimdMath::SlMatrix4*>(data);
	object->m_matrix.row[0] = matrix->row[0];
	object->m_matrix.row[1] = matrix->row[1];
	object->m_matrix.row[2] = matrix->row[2];
	object->m_matrix.row[3] = matrix->row[3];
	object->UpdateCullSphere();
}

// with a spiral offset set, the point moves by the offset turned (by the spiral angle, about the
// direction) into the frame of the direction of travel (right = direction x up, then up again), times the spiral
// scale. The angle then turns on by the speed and the scale grows, up to 2, over the time since the last point (not in
// the original, which laid 60 points a second and moved them by a point's amounts).
void SeInstanceNodeVapourTrail::AddSpiral(SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& direction, float seconds)
{
	const float kSpiralGrowth = 1.2f;  // a second (the original's 0.02 a point)
	using namespace SlSimdMath;
	if (LengthSq3(SlVec(m_spiralOffset)).X() < 0.01f)
	{
		return;
	}
	const SlVec forward = Normalise3(SetW(SlVec(direction), SlVec(cOne)));
	const SlVec right = Normalise3(Cross3(forward, SlVec(g_SlVector4_YAxis)));
	const SlVec up = Normalise3(Cross3(right, forward));
	SlMatrix4 spin;
	StoreIdentity(spin);
	SlMatrix_RotateLocalZ(m_spiralAngle, spin);
	const SlMat frame = Multiply(spin, SlMat(right, up, forward, SlVec(cWAxis)));
	const SlVec offset = TransformPoint(SlVec(m_spiralOffset), frame) * m_spiralScale;
	SetW(offset + SlVec(position), SlVec(cOne)).Store(position);
	m_spiralAngle += m_spiralSpeed * seconds;
	float scale = m_spiralScale + kSpiralGrowth * seconds;
	m_spiralScale = scale;
	if (scale < 0.0f)
	{
		scale = 0.0f;
	}
	else if (scale > 2.0f)
	{
		scale = 2.0f;
	}
	m_spiralScale = scale;
}

bool SeInstanceNodeVapourTrail::GetLocatorPos(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& back)
{
	using namespace SlSimdMath;
	const SeInstanceTransformNode* const node = m_pAttachNode;
	if (node != 0)
	{
		const SlMatrix4& m = node->m_world;
		TransformPoint(SlVec(m_offset), m).Store(position);
		TransformNormal(SlVec(0.0f, 0.0f, -1.0f, 0.0f), m).Store(back);
		const SeInstanceTransformNode* const second = m_pSecondNode;
		if (second != 0)
		{
			position = second->m_world.row[3];
		}
		return true;
	}
	return false;
}

void SeInstanceNodeVapourTrail::Decay(float dt)
{
	if (m_fadeDuration > 0.0f)
	{
		const float range = m_fadeEnd - m_fadeStart;
		float t = m_age / m_fadeDuration;
		if (t < 0.0f)
		{
			t = 0.0f;
		}
		else if (t > 1.0f)
		{
			t = 1.0f;
		}
		m_fadeTime = t * range + m_fadeStart;
	}
	const unsigned int ringSize = VapourTrail_Points();
	for (unsigned int i = 0; i < ringSize; ++i)
	{
		*m_points.GetFirst(i) -= 1.0f / m_fadeTime * dt;
		if (*m_points.GetFirst(i) < 0.0f)
		{
			*m_points.GetFirst(i) = 0.0f;
		}
	}
}

// The ring's visible points, newest first, go to the buffer being written: where a fully faded stretch ends the point
// starts a new run with no fade (if it is a real step from the previous one), then each drawn point follows with its
// fade and its distance measured from the newest point's whole distance. A point's w becomes its age.
void SeInstanceNodeVapourTrail::CopyPointsToBuffer()
{
	using namespace SlSimdMath;
	m_pointCounts[m_writeBuffer] = 0;
	if (m_ringCount == 0)
	{
		return;
	}
	const unsigned int ringSize = VapourTrail_Points();
	int index = static_cast<int>(m_ringWrite) - 1;
	unsigned int written = 0;
	if (index < 0)
	{
		index = ringSize - 1;
	}
	bool drawing = false;
	const float fraction = fmod(*m_points.GetSecond(index), 1.0f);
	const float offset = *m_points.GetSecond(index) - fraction;
	SlVector4 previous = SlVec(g_SlVector4_Zero);
	if (static_cast<unsigned int>(index) < kNumTrailPoints)
	{
		previous = SetW(SlVec(m_points.m_positions[index]), SlVec(cOne));
	}
	unsigned int last = 0xFFFFFFFF;
	for (unsigned int i = 0; i < ringSize; ++i)
	{
		const unsigned int point = static_cast<unsigned int>(index);
		bool draw = true;
		if (*m_points.GetFirst(point) < 0.00001f)
		{
			draw = drawing;
			drawing = false;
		}
		else
		{
			if (!drawing && last <= ringSize - 2)
			{
				VapourTrailPoints& buffer = m_pointBuffers[m_writeBuffer];
				SlVector4 lastPosition;
				SlVector4 start;
				buffer.GetPosition(&lastPosition, last);
				m_points.GetPosition(&start, point);
				const float stepSq = LengthSq3(SlVec(lastPosition) - SlVec(start)).X();
				if (stepSq > 0.0f)
				{
					buffer.m_positions[written] = SetW(SlVec(start), SlVec(buffer.m_positions[written]));
					*m_pointBuffers[m_writeBuffer].GetFirst(written) = 0.0f;
					const float time = point < kNumTrailPoints ? m_points.m_positions[point].W() : 0.0f;
					++last;
					const float age = m_time - time;
					m_pointBuffers[m_writeBuffer].m_positions[written].W() = age;
					++written;
				}
			}
			drawing = true;
		}
		if (point >= kNumTrailPoints || m_points.m_positions[point].W() <= 0.0f)
		{
			drawing = false;
		}
		else if (draw && written < ringSize)
		{
			const SlVec position = SetW(SlVec(m_points.m_positions[point]), SlVec(cOne));
			VapourTrailPoints& buffer = m_pointBuffers[m_writeBuffer];
			// the step from the previous drawn point is measured but nothing reads it
			float step;
			_mm_store_ss(&step, Sqrt(LengthSq3(position - SlVec(previous))).m);
			buffer.m_positions[written] = SetW(position, SlVec(buffer.m_positions[written]));
			*buffer.GetFirst(written) = *m_points.GetFirst(point);
			++last;
			const float age = m_time - m_points.m_positions[point].W();
			m_pointBuffers[m_writeBuffer].m_positions[written].W() = age;
			*m_pointBuffers[m_writeBuffer].GetSecond(written) = *m_points.GetSecond(point) - offset;
			++written;
			previous = position;
		}
		--index;
		if (index < 0)
		{
			index = ringSize - 1;
		}
	}
	m_pointCounts[m_writeBuffer] = written;
}

void SeInstanceNodeVapourTrail::InsertVerts(SlSimdMath::SlVector4& a, SlSimdMath::SlVector4& b, SlSimdMath::SlVector4& side, float u, float v, float alpha)
{
	using namespace SlSimdMath;
	const float widthScale = m_widthScale;
	const unsigned int count = m_vertCount;
	const SlVec d = SlVec(b) - a;
	if (count >= kMaxVerts || !(VapourTrail_ShortSegmentSq() < Dot3(d, d).X()))
	{
		return;
	}
	SlVec n = Normalise3(Cross3(SlVec(side), d));
	if (count != 0 && g_VapourTrail_KeepFacing != 0 && Dot3(SlVec(m_lastNormal), n).X() < 0.0f)
	{
		n = SlVec::Zero() - n;
	}
	n.Store(m_lastNormal);
	const float width = widthScale * u + m_segmentLength;
	const SlVec offset = SlVec::Splat(width) * n;
	const SlVec at = SlVec(a);
	(at + offset).Store(m_verts[count]);
	(at - offset).Store(m_verts[count + 1]);
	const unsigned char byteAlpha = static_cast<unsigned char>(static_cast<int>(alpha * 255.0f));
	// the alpha is the colour word's top byte
	m_vertColours[count].m_packed = m_colour;
	m_vertColours[count].m_v[3] = byteAlpha;
	m_vertColours[count + 1].m_packed = m_colour;
	m_vertColours[count + 1].m_v[3] = byteAlpha;
	m_verts[count + 1].W() = v;
	m_verts[count].W() = v;
	m_vertCount = m_vertCount + 2;
}

// A segment with an end in the band in front of the camera is drawn in four pieces, fading in over the band.
bool SeInstanceNodeVapourTrail::SubdivideSegmentNearPlane(int index, SlSimdMath::SlVector4& origin, SlSimdMath::SlVector4& facing)
{
	using namespace SlSimdMath;
	const unsigned int i = static_cast<unsigned int>(index);
	const unsigned int next = i + 1;
	SlVector4 start = SlVec(g_SlVector4_Zero);
	if (i < kNumTrailPoints)
	{
		start = SetW(SlVec(m_pointBuffers[m_buffer].m_positions[i]), SlVec(cOne));
	}
	SlVector4 end = SlVec(g_SlVector4_Zero);
	if (next < kNumTrailPoints)
	{
		end = SetW(SlVec(m_pointBuffers[m_buffer].m_positions[next]), SlVec(cOne));
	}
	const SlVec o(origin);
	const SlVec n(facing);
	const float startDistance = Dot3(SlVec(start) - o, n).X();
	const bool startInBand = g_VapourTrail_NearBandStart < startDistance && startDistance < g_VapourTrail_NearBandEnd;
	const float endDistance = Dot3(SlVec(end) - o, n).X();
	if (!(g_VapourTrail_NearBandStart < endDistance && endDistance < g_VapourTrail_NearBandEnd) && !startInBand)
	{
		return false;
	}

	float v = m_pointBuffers[m_buffer].m_pairs[i < kNumTrailPoints ? i * 2 + 1 : 1];
	const float nextV = m_pointBuffers[m_buffer].m_pairs[next < kNumTrailPoints ? next * 2 + 1 : 1];
	float alpha = m_pointBuffers[m_buffer].m_pairs[i < kNumTrailPoints ? i * 2 : 0];
	const float nextAlpha = m_pointBuffers[m_buffer].m_pairs[next < kNumTrailPoints ? next * 2 : 0];
	const float u = i < kNumTrailPoints ? m_pointBuffers[m_buffer].m_positions[i].W() : 0.0f;

	const SlVec delta = SlVec(end) - SlVec(start);
	static const float kNearPlanePiece = 1.0f / kNearPlaneStepsF;
	if (LengthSq3(delta).X() > VapourTrail_ShortSegmentSq())
	{
		const SlVec piece = delta * kNearPlanePiece;
		const float stepV = kNearPlanePiece * (nextV - v);
		const float stepAlpha = kNearPlanePiece * (nextAlpha - alpha);
		const float fadeFrom = (g_VapourTrail_FadeEnd - g_VapourTrail_FadeStart) * kNearPlanePiece + g_VapourTrail_FadeStart;
		SlVector4 from = start;
		for (int count = kNearPlaneSteps; count != 0; --count)
		{
			SlVector4 to = SlVec(from) + piece;
			SlVector4 side = SlVec(from) - o;
			float fade = (Dot3(SlVec(side), n).X() - fadeFrom) / g_VapourTrail_FadeEnd;
			if (fade > 1.0f)
			{
				fade = 1.0f;
			}
			else if (fade < 0.0f)
			{
				fade = 0.0f;
			}
			InsertVerts(from, to, side, u, v, fade * alpha);
			from = to;
			v += stepV;
			alpha += stepAlpha;
		}
		return true;
	}
	return false;
}

bool SeInstanceNodeVapourTrail::SubdivideSegmentStart(int index, SlSimdMath::SlVector4& origin, SlSimdMath::SlVector4&)
{
	using namespace SlSimdMath;
	const unsigned int i = static_cast<unsigned int>(index);
	SlVector4 start;
	if (i < kNumTrailPoints)
	{
		start = SetW(SlVec(m_pointBuffers[m_buffer].m_positions[i]), SlVec(cOne));
	}
	else
	{
		start = SlVec(g_SlVector4_Zero);
	}
	SlVec endValue = SlVec(g_SlVector4_Zero);
	if (i + 1 < kNumTrailPoints)
	{
		endValue = SetW(SlVec(m_pointBuffers[m_buffer].m_positions[i + 1]), SlVec(cOne));
	}
	SlVector4 end = endValue;
	const unsigned int buffer = m_buffer;
	const float* const pair = &m_pointBuffers[buffer].m_pairs[i < kNumTrailPoints ? i * 2 : 0];
	const float v = pair[1];
	const float alpha = i < kNumTrailPoints ? m_pointBuffers[buffer].m_pairs[i * 2] : m_pointBuffers[buffer].m_pairs[0];
	const float u = i < kNumTrailPoints ? m_pointBuffers[buffer].m_positions[i].W() : 0.0f;
	const float segment = m_segmentLength;
	const SlVec o = SlVec(origin);
	SlVector4 side = SlVec(start) - o;
	const SlVec d = SlVec(end) - SlVec(start);
	if (Dot3(d, d).X() < segment * segment)
	{
		InsertVerts(start, end, side, u, v, 0.0f);
		return false;
	}
	const float texture = m_textureScale / m_textureLength * m_segmentLength;
	SlVector4 middle = Normalise3(d) * SplatX(SlVec(_mm_load_ss(&segment))) + SlVec(start);
	side = SlVec(middle) - o;
	const float textureV = v - segment / (texture + texture);
	InsertVerts(start, middle, side, u, textureV, 0.0f);
	InsertVerts(middle, end, side, u, textureV, alpha);
	return true;
}

// One segment's pair of vertices, unless the near plane's band has drawn it in pieces.
void SeInstanceNodeVapourTrail::AddVertPair(int index, SlSimdMath::SlVector4& origin, SlSimdMath::SlVector4& facing)
{
	using namespace SlSimdMath;
	if (g_VapourTrail_SubdivideNearPlane != 0 && SubdivideSegmentNearPlane(index, origin, facing))
	{
		return;
	}
	const unsigned int i = static_cast<unsigned int>(index);
	SlVector4 start = SlVec(g_SlVector4_Zero);
	if (i < kNumTrailPoints)
	{
		start = SetW(SlVec(m_pointBuffers[m_buffer].m_positions[i]), SlVec(cOne));
	}
	SlVector4 end = SlVec(g_SlVector4_Zero);
	if (i + 1 < kNumTrailPoints)
	{
		end = SetW(SlVec(m_pointBuffers[m_buffer].m_positions[i + 1]), SlVec(cOne));
	}
	const float v = *(i < kNumTrailPoints ? &m_pointBuffers[m_buffer].m_pairs[i * 2 + 1] : &m_pointBuffers[m_buffer].m_pairs[1]);
	const float u = i < kNumTrailPoints ? m_pointBuffers[m_buffer].m_positions[i].W() : 0.0f;
	const float alpha = *(i < kNumTrailPoints ? &m_pointBuffers[m_buffer].m_pairs[i * 2] : &m_pointBuffers[m_buffer].m_pairs[0]);
	SlVector4 side = SlVec(start) - SlVec(origin);
	InsertVerts(start, end, side, u, v, alpha);
}

// The node's scene task, texture and material go with it.
SeInstanceNodeVapourTrail::~SeInstanceNodeVapourTrail()
{
}

void SeInstanceNodeVapourTrail::Respot()
{
	if (m_emitting == 0)
	{
		return;
	}
	VapourTrailPoints* const points = &m_points;
	for (unsigned int i = 0; i < kNumTrailPoints; ++i)
	{
		*points->GetFirst(i) = 0.0f;
		points->m_positions[i].W() = 0.0f;
	}
	m_time = 0.0f;
	m_lastPointTime = 0.0f;
	m_age = 0.0f;
	m_startTime = 1.0f;
	m_trailParam3C = 0.25f;
	m_ringWrite = 0;
	m_ringCount = 0;
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVector4 back;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(position);
	GetLocatorPos(position, back);
	m_currentPoint = position;
	m_lastPoint = position;
}

void SeInstanceNodeVapourTrail::Start(float time)
{
	m_emitting = 1;
	// the locator's position is written by GetLocatorPos; the second output starts as the zero vector
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVector4 back;
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(back);
	GetLocatorPos(position, back);
	m_startTime = time;
	m_age = 0.0f;
	m_length = 0.0f;
	m_currentPoint = position;
	m_lastPoint = position;
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender, 0);
}

void SeInstanceNodeVapourTrail::SetMaterial(const char* name)
{
	m_materialHash = FnvHashString(name);
}

void SeInstanceNodeVapourTrail::SetTexture(const char* name)
{
	m_textureHash = FnvHashString(name);
}

// SetParams takes a trail's parameters (VapourTrailParams.h): the colour as bytes (truncated, red lowest), the rest
// copied as words (half the width as a float), the texture (the default one when none); then the trail attaches to
// the node at the offset.
void SeInstanceNodeVapourTrail::SetParams(const VapourTrailParams& trail)
{
	const VapourTrailParams* const params = &trail;
	const SlSimdMath::SlVector4& colour = params->m_colour;
	SlSimdMath::SlVector4 scaled;
	(SlSimdMath::SlVec(colour) * 255.0f).Store(scaled);
	union
	{
		unsigned char bytes[4];
		unsigned int packed;
	} rgba;
	rgba.bytes[0] = static_cast<unsigned char>(static_cast<int>(scaled[0]));
	rgba.bytes[1] = static_cast<unsigned char>(static_cast<int>(scaled[1]));
	rgba.bytes[2] = static_cast<unsigned char>(static_cast<int>(scaled[2]));
	rgba.bytes[3] = static_cast<unsigned char>(static_cast<int>(scaled[3]));
	m_colour = rgba.packed;
	m_trailParam30 = params->m_maxAlpha;
	m_segmentLength = params->m_width * 0.5f;
	m_fadeTime = params->m_decayRate;
	m_trailParam3C = params->m_fadeDistance;
	m_startTime = params->m_fadeTime;
	m_mode = params->m_splineIntervals;
	m_materialHash = params->m_materialHash;
	const unsigned int texture = params->m_textureHash;
	m_textureHash = texture != 0 ? texture : DefaultTextureHash;
	Attach(static_cast<SeInstanceTransformNode*>(params->m_pNode), params->m_offset);
}

// Not yet in the scene: the trail's entity gets a large bounding sphere and goes in on the render
// thread.
void SeInstanceNodeVapourTrail::OnAddToSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		static const SlSimdConst::Vec4 kBoundingSphere = { { 0.0f, 0.0f, 0.0f, 1000.0f } };
		SlSimdMath::SlVec(kBoundingSphere.f).Store(m_sceneTask->m_boundingSphere);
		m_sceneTask->UpdateCullSphere();
		{
			const SlSceneRef<SlSceneEntity> entity(m_sceneTask.Get());
			SeWindowManager::ms_pSceneManager->AddEntity(entity);
		}
		m_graphFlags |= SeInstanceNode::kGraphFlag_InScene;
	}
}

void SeInstanceNodeVapourTrail::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) != 0)
	{
		{
			const SlSceneRef<SlSceneEntity> entity(m_sceneTask.Get());
			SeWindowManager::ms_pSceneManager->RemoveEntity(entity);
		}
		m_graphFlags &= ~SeInstanceNode::kGraphFlag_InScene;
	}
}

void SeInstanceNodeVapourTrail::GenerateVerts(SlRenderContext& context)
{
	using namespace SlSimdMath;
	const unsigned int points = m_pointCounts[m_buffer];
	m_vertCount = 0;
	if (points < 2)
	{
		return;
	}
	const SeWindowNode* const view = context.m_pWindow;
	if (view == 0)
	{
		return;
	}
	const SeInstanceCameraNode* const camera = view->m_pCamera;
	if (camera == 0)
	{
		return;
	}
	// not in the original: the camera from the window's view matrix, the render thread's own copy (it read the camera
	// node's, which the game's thread may be writing). A right handed view looks along its -z
	SlMatrix4 world;
	InverseN(SlMatN(SlVec(view->m_viewMatrix.row[0]), SlVec(view->m_viewMatrix.row[1]), SlVec(view->m_viewMatrix.row[2]),
		SlVec(view->m_viewMatrix.row[3]))).Store(world);
	const SlVec forward(world.row[2]);
	SlVector4 facing = Normalise3(camera->m_cameraFlags.m_leftHanded ? forward : -forward);
	SlVector4 eye = SlVec(world.row[3]);
	unsigned int i = SubdivideSegmentStart(0, eye, facing) ? 1 : 0;
	for (; i < points - 1; ++i)
	{
		AddVertPair(static_cast<int>(i), eye, facing);
	}
}

// The trail's scene task: drawn in every window, in pass 2, in a fixed place in the sort order.
int SeInstanceNodeVapourTrail::OnCreateObjects()
{
	m_sceneTask = SlSceneRef<SeSceneManagerTask>(SeSceneManagerTask::Create().Get());
	m_sceneTask->m_pNode = this;
	m_sceneTask->SetLayerMask(0);
	m_sceneTask->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	m_sceneTask->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	m_sceneTask->m_passFlags = SlScenePass_Translucent;
	m_sceneTask->m_sortKey = -12;
	m_sceneTask->m_sortKey2 = -1;
	return 1;
}

void SeInstanceNodeVapourTrail::Stop()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender);
	m_emitting = 0;
}

// A new vapour trail: empty point rings and buffers, not emitting or attached, white, the default
// texture, a point every 0.005 s, alpha scaled over 20..60 m/s, fading over 3 s, half width 0.2,
// texture length 64 and scale 2048, spiral speed 0.4.
SeInstanceNodeVapourTrail::SeInstanceNodeVapourTrail()
{
	m_segmentLength = 0.2f;
	m_pointCounts[1] = 0;
	m_pointCounts[0] = 0;
	m_vertCount = 0;
	m_time = 0.0f;
	m_lastPointTime = 0.0f;
	const SlSimdMath::SlVec zero = SlSimdMath::SlVec::Zero();
	zero.Store(m_lastPoint);
	m_minSpeed = 20.0f;
	zero.Store(m_currentPoint);
	m_pRacer = 0;
	m_maxSpeed = 60.0f;
	m_ringCount = 0;
	m_ringWrite = 0;
	m_fadeTime = 3.0f;
	m_mode = 0;
	m_pAttachNode = 0;
	m_age = 0.0f;
	m_pSecondNode = 0;
	m_widthScale = 0.0f;
	zero.Store(m_offset);
	m_pointInterval = 0.005f;
	m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
	m_textureLength = 64.0f;
	m_textureScale = 2048.0f;
	m_materialHash = 0;
	m_spiralAngle = 0.0f;
	m_writeBuffer = 0;
	m_buffer = 1;  // (the original's 0: VapourTrailHandOver)
	m_bufferTick = 0;  // not in the original
	m_spiralSpeed = 24.0f;  // a second (the original's 0.4 a point)
	m_emitting = 0;
	m_unknown184 = 0;
	m_spiralScale = 0.0f;
	m_destroyed = 0;
	m_lingerTime = 0.0f;
	m_textureHash = SeInstanceNodeVapourTrail::DefaultTextureHash;
	zero.Store(m_spiralOffset);
	m_trailParam3C = 0.25f;
	m_startTime = 0.1f;
	m_trailParam30 = 1.0f;
	m_fadeStart = 3.0f;
	m_fadeEnd = 3.0f;
	m_fadeDuration = 0.0f;
}

SE_RTTI* SeInstanceNodeVapourTrail::GetSE_RTTI() const
{
	return &SeInstanceNodeVapourTrail::m_SE_RTTI;
}

SE_RTTI* SeInstanceNodeVapourTrail::GetSE_RTTIPtr() const
{
	return &SeInstanceNodeVapourTrail::m_SE_RTTI;
}

int SeInstanceNodeVapourTrail::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceNodeVapourTrail::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceNodeVapourTrail::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeInstanceNodeVapourTrail::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void SeInstanceNodeVapourTrail::Attach(SeInstanceTransformNode* node, const SlSimdMath::SlVector4& offset)
{
	m_pAttachNode = 0;
	if (node != 0)
	{
		m_offset = offset;
		m_pAttachNode = node;
	}
}

// the scene object, referenced
SlSceneRef<SlSceneObject> SeInstanceNodeVapourTrail::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject>(m_sceneTask.Get());
}

void SeInstanceNodeVapourTrail::OnUpdatedWorldMatrix()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeVapourTrail::OnUpdatedWorldMatrixTask, &m_world, kTrail_WorldMatrixSize);
}

void SeInstanceNodeVapourTrail::OnRemovedFromGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeVapourTrail::OnRemoveFromSceneManagerTask, 0, 0);
}

void SeInstanceNodeVapourTrail::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	SlRenderer::AddRenderTask(this, &SeInstanceNodeVapourTrail::OnAddToSceneManagerTask, 0, 0);
}

// A render task, once the node has been scheduled for deletion: what the renderer may have been
// drawing with can now go.
void SeInstanceNodeVapourTrail::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_sceneTask = SlSceneRef<SeSceneManagerTask>();
	m_pTexture.Reset();
	m_pMaterial.Reset();
}

// creates the instance node under the given name, or else under the definition's own name
// ("NoName" when it has none) with its timestamp, and fills it in from the definition
SePtr<SeInstanceNode> SeDefinitionNodeVapourTrail::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceNodeVapourTrail>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceNodeVapourTrail>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	static_cast<SeDefinitionTransformNode*>(this)->InstanceData(static_cast<SeInstanceTransformNode*>(instance.Get()));
	return SePtr<SeInstanceNode>(instance.Get());
}

int SeInstanceNodeVapourTrail::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeVapourTrail::OnScheduledForDeletionTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// The trail's texture, looked up by its name's hash.
void SeInstanceNodeVapourTrail::FindTex()
{
	m_pTexture = SlResourceDatabase::FindResourceByHash<SlTexture>(m_textureHash, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
}

void SeInstanceNodeVapourTrail::Init()
{
	m_time = 0.0f;
	m_lastPointTime = 0.0f;
	FindTex();
}

void SeInstanceNodeVapourTrail::OnPostUpdate()
{
	using namespace SlSimdMath;
	if (m_pTexture.Get() == 0)
	{
		FindTex();
	}
	if (m_destroyed != 0)
	{
		return;
	}
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	const float dt = clock->m_frameTime;
	if ((clock->m_stepMode != 0 && clock->m_stepRequested != 1) || SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running == 0)
	{
		return;
	}
	Decay(dt);
	SlVector4 position;
	SlVector4 step;
	if (m_emitting != 0 && GetLocatorPos(position, step))
	{
		const float time = m_time + dt;
		m_time = time;
		const float age = m_age + dt;
		m_age = age;
		// (a point an update; the original's least time between points, 0.005 s, never held one back at 60 updates a second)
		if (m_lastPointTime < time)
		{
			SlVector4 point = position;
			float alpha = static_cast<float>(m_colour >> 24) * 0.00390625f;
			if (m_startTime > 0.0f)
			{
				const float fade = age / m_startTime;
				alpha *= fade > 1.0f ? 1.0f : fade;
			}
			float distance = 0.0f;
			const float since = time - m_lastPointTime;
			if (m_lastPointTime > 0.001f && since > 0.001f)
			{
				const SlVec delta = SlVec(position) - SlVec(m_currentPoint);
				delta.Store(step);
				distance = Sqrt(LengthSq3(delta)).X();
				const float speed = m_pRacer != 0 ? m_pRacer->GetVehicleSpeedMps() : m_maxSpeed;
				const float ratio = (speed - m_minSpeed) / (m_maxSpeed - m_minSpeed);
				const float scaled = ratio * alpha;
				if (scaled < alpha)
				{
					alpha = scaled;
				}
				if (scaled < 0.0f)
				{
					alpha = 0.0f;
				}
				AddSpiral(point, step, since);
			}
			if (distance < 0.0001f)
			{
				m_length += distance;
			}
			distance += m_length;
			m_length = distance;
			const float u = GetTextureUAt(distance);
			m_points.SetPosition(m_ringWrite, point);
			if (m_ringWrite < kNumTrailPoints)
			{
				m_points.m_positions[m_ringWrite].W() = time;
			}
			*m_points.GetFirst(m_ringWrite) = alpha;
			*m_points.GetSecond(m_ringWrite) = u * 0.5f;
			IncNodes();
			m_currentPoint = m_lastPoint;
			m_lastPointTime = time;
			m_lastPoint = position;
		}
	}
	CopyPointsToBuffer();
	VapourTrailHandOver* const handed = static_cast<VapourTrailHandOver*>(SlRenderer::AllocRenderTask(this,
		&SeInstanceNodeVapourTrail::SetRenderBuffer,
		sizeof(VapourTrailHandOver) + m_pointCounts[m_writeBuffer] * (sizeof(SlVector4) + kPairBytes)));
	const unsigned int pointCount = m_pointCounts[m_writeBuffer];
	SlVector4* const positions = reinterpret_cast<SlVector4*>(handed + 1);
	memcpy(static_cast<void*>(positions), m_pointBuffers[m_writeBuffer].m_positions, pointCount * sizeof(SlVector4));
	memcpy(static_cast<void*>(positions + pointCount), m_pointBuffers[m_writeBuffer].m_pairs, pointCount * kPairBytes);
	handed->m_count = pointCount;
	handed->m_tick = SeTickRate::g_simTick;
	RenderCommand_Submit(handed);
}

void SeInstanceNodeVapourTrail::CreateLocalMaterial(SlRenderContext& context)
{
	const unsigned int hash = m_materialHash;
	if (hash != 0)
	{
		const SlResPtr<SlMaterial2> source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
			hash, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		if (source.Get() != 0)
		{
			m_pMaterial = SlMaterial2_Allocate();
			m_pMaterial->Instance(context, source);
		}
	}
	m_defaultMaterial = 0;
	if (m_pMaterial.Get() == 0)
	{
		{
			const SlResPtr<SlMaterial2> source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
				SlStringIdHash<19>::Calc("simpletex.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			if (source.Get() != 0)
			{
				m_pMaterial = SlMaterial2_Allocate();
				m_pMaterial->Instance(context, source);
			}
			m_defaultMaterial = 1;
		}
		if (m_pMaterial.Get() == 0)
		{
			return;
		}
	}

	const SlResPtr<SlMaterialBinding> binding = SlMaterialBinding_Create();
	binding->Create(context, m_pMaterial->GetShader(context), RaceHandler::m_pWorld->m_pEffectsManager->GetVertexDeclaration());
	m_pMaterial->m_binding = binding;
	if (m_pTexture.Get() != 0)
	{
		m_pMaterial->SetTexture(context, 0, &m_pTexture);
	}
	const SlResPtr<SlSampler> sampler = m_pMaterial->GetSampler(context, 0);
	if (sampler.Get() != 0)
	{
		SlSamplerState state;
		state.m_values[0] = sampler->m_state.m_values[0] & ~(SlSamplerMask_AddressU | SlSamplerMask_AddressV | SlSamplerMask_AddressW);
		state.m_values[1] = sampler->m_state.m_values[1];
		state.m_masks[1] = 0xFFFFFFFF;
		state.m_masks[0] = 0xFFFFFFFF;
		sampler->SetSamplerState(context, state);
	}

	SlRenderState renderState;
	renderState.m_bits.m_cullCounterClockwise = 0;
	renderState.m_bits2.m_cullCounterClockwise = 0;
	renderState.m_bits.m_cullEnable = 0;
	renderState.m_bits2.m_cullEnable = 0;
	renderState.m_bits.m_depthEnable = 1;
	renderState.m_bits2.m_depthEnable = 0;
	renderState.m_bits.m_depthWriteEnable = 0;
	renderState.m_bits2.m_depthWriteEnable = 0;
	renderState.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	renderState.m_bits2.m_blendEnable = 0;
	renderState.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	renderState.m_bits2.m_srcBlend = 0;
	renderState.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	renderState.m_bits2.m_destBlend = 0;
	renderState.m_bits.m_alphaTestEnable = 0;
	renderState.m_bits2.m_alphaTestEnable = 0;
	renderState.m_masks[0] = SlRenderStateMask0_BlendEnable | SlRenderStateMask0_SrcBlend | SlRenderStateMask0_DestBlend | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable | SlRenderStateMask0_AlphaTestEnable;
	if (m_pMaterial->m_stateCount != 0)
	{
		m_pMaterial->m_pStates[0].Set(renderState);
	}
}

namespace
{
	// the trail 'at' ticks behind its newest point, between the two points there (their fade, texture coordinate and age too)
	void VapourTrail_PointAt(VapourTrailPoints& out, unsigned int index, const VapourTrailPoints& tick, unsigned int count, float at)
	{
		using namespace SlSimdMath;
		unsigned int from = static_cast<unsigned int>(at);
		from = from > count - 2 ? count - 2 : from;
		const float f = at - static_cast<float>(from);
		const SlVec a(tick.m_positions[from]);
		(a + (SlVec(tick.m_positions[from + 1]) - a) * f).Store(out.m_positions[index]);
		for (unsigned int k = 0; k < 2; ++k)
		{
			const float value = tick.m_pairs[from * 2 + k];
			out.m_pairs[index * 2 + k] = value + (tick.m_pairs[from * 2 + 2 + k] - value) * f;
		}
	}

	// Not in the original: the head for a frame. The newest point is where the trail's locator was at the newest tick, but
	// the car is drawn 'behind' ticks earlier: the head moves back along the trail to the drawn car; its fade and age stay
	// the newest point's, as the original drew the newest point at the car on every frame. The original's head faded in
	// from nothing over the first segment, a 60 Hz tick's travel: here too, whatever the tick rate and wherever the head is
	// between two ticks (a fade that stretched and shrank with the frame's place between them made the trail flicker). The
	// points inside the fade are left out. Returns the count to draw.
	unsigned int VapourTrail_PinHead(VapourTrailPoints& points, const VapourTrailPoints& tick, unsigned int count, float behind)
	{
		const float last = static_cast<float>(count - 1);
		// (the trail has left the car when its newest drawn point is not this tick's: its head stays where it is)
		float head = tick.m_positions[0].W() > 0.0f || behind < 0.0f ? 0.0f : behind;
		head = head < last ? head : last;
		float fadeEnd = head + static_cast<float>(SeTickRate::TicksPerBaseTick());
		fadeEnd = fadeEnd < last ? fadeEnd : last;
		VapourTrail_PointAt(points, 0, tick, count, head);
		points.m_positions[0].W() = tick.m_positions[0].W();
		points.m_pairs[0] = tick.m_pairs[0];
		VapourTrail_PointAt(points, 1, tick, count, fadeEnd);
		unsigned int drawn = 2;
		for (unsigned int i = static_cast<unsigned int>(fadeEnd) + 1; i < count; ++i, ++drawn)
		{
			points.m_positions[drawn] = tick.m_positions[i];
			points.m_pairs[drawn * 2] = tick.m_pairs[i * 2];
			points.m_pairs[drawn * 2 + 1] = tick.m_pairs[i * 2 + 1];
		}
		return drawn;
	}
}

void SeInstanceNodeVapourTrail::RenderTask(SlRenderContext& context)
{
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	if (m_pointCounts[m_buffer] >= 2)
	{
		// for this draw only: the buffer keeps the tick's points
		VapourTrailPoints& points = m_pointBuffers[m_buffer];
		const VapourTrailPoints tick = points;
		const unsigned int count = m_pointCounts[m_buffer];
		const float behind = -SeTickRate::ClampFrameOffset(SeTickRate::FrameOffsetSince(m_bufferTick));
		m_pointCounts[m_buffer] = VapourTrail_PinHead(points, tick, count, behind * static_cast<float>(SeTickRate::g_rate));
		GenerateVerts(context);
		points = tick;
		m_pointCounts[m_buffer] = count;
	}
	else
	{
		GenerateVerts(context);
	}
	if (m_vertCount < 4)
	{
		return;
	}
	if (m_pMaterial.Get() == 0)
	{
		CreateLocalMaterial(context);
		if (m_pMaterial.Get() == 0)
		{
			return;
		}
	}
	if (m_defaultMaterial != 0)
	{
		float* const data = m_pMaterial->LockConstants(context, 0);
		SlMatrix4_StoreTransposed(data, context.m_viewProjection);
		m_pMaterial->UnlockConstants(0);
	}
	const unsigned short count = static_cast<unsigned short>(m_vertCount);
	SlTempPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleStrip;
	params.m_vertexCount = count;
	params.m_indexCount = count;
	params.m_material = m_pMaterial;
	params.m_declaration = RaceHandler::m_pWorld->m_pEffectsManager->GetVertexDeclaration();
	SlTempPrimitive primitive;
	primitive.Create(context, params);
	VapourTrailVertex* vertices;
	unsigned short* indices;
	primitive.m_platform.Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));

	// the share of the trail, by vertices, that fades out at its end (not in the original: the head's fade, one segment
	// long, counts as the 60 Hz tick of points it spans, so that the share is the original's at any tick rate)
	const unsigned int length = count + 6 * (SeTickRate::TicksPerBaseTick() - 1);
	const unsigned int fade = static_cast<unsigned int>(m_trailParam3C * static_cast<float>(static_cast<int>(length)));
	float t = 0.0f;
	unsigned int processed = 0;
	if (fade != 0)
	{
		const unsigned int half = fade >> 1;
		unsigned int pairs = ((fade - 1) >> 1) + 1;
		pairs = pairs < count / 2u ? pairs : count / 2u;
		processed = pairs * 2;
		for (unsigned int j = 0; j < pairs; ++j)
		{
			unsigned char& last = m_vertColours[count - 1 - 2 * j].m_v[3];
			unsigned char& previous = m_vertColours[count - 2 - 2 * j].m_v[3];
			last = static_cast<unsigned char>(static_cast<unsigned int>(m_trailParam30 * 255.0f * t) * last >> 8);
			const unsigned int alpha = static_cast<unsigned int>(m_trailParam30 * 255.0f * t);
			t += 1.0f / static_cast<float>(half);
			previous = static_cast<unsigned char>(alpha * previous >> 8);
			if (t < 0.0f)
			{
				t = 0.0f;
			}
			else if (t > 1.0f)
			{
				t = 1.0f;
			}
		}
	}
	if (processed < count)
	{
		for (unsigned int i = count - processed; i-- != 0;)
		{
			m_vertColours[i].m_v[3] = static_cast<unsigned char>(static_cast<int>(m_trailParam30 * 255.0f));
		}
	}
	m_vertColours[0].m_v[3] = 0;
	m_vertColours[1].m_v[3] = 0;
	m_vertColours[2].m_v[3] = 0x10;
	m_vertColours[3].m_v[3] = 0x10;
	m_vertColours[count - 1].m_v[3] = 0;
	m_vertColours[count - 2].m_v[3] = 0;

	for (unsigned int i = 0; i < count; ++i)
	{
		VapourTrailVertex& vertex = vertices[i];
		const float u = (i & 1) != 0 ? 1.0f : 0.0f;
		vertex.colour = m_vertColours[i].m_packed;
		vertex.x = m_verts[i].X();
		vertex.y = m_verts[i].Y();
		vertex.z = m_verts[i].Z();
		vertex.u = u;
		vertex.v = m_verts[i].W();
		indices[i] = static_cast<unsigned short>(i);
	}
	primitive.m_platform.End(context);
}

void SeInstanceNodeVapourTrail::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4&, unsigned int)
{
	SlSimdMath::SlMatrix4 identity;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(identity.row[0]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(identity.row[1]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(identity.row[2]);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(identity.row[3]);
	SlModelLibrary::SetWorldMatrix(context, identity);
	RenderTask(context);
}
