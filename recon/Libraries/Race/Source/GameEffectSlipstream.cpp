#include "Racer.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "GameEffectSlipstream.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlRender/Common/SlRenderer.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.inl"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SeRender/Common/SeWindow.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlRender/Common/SlTexture.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "World.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "DriftZone.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SlCore/Common/SlDebug.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>
#include <intrin.h>

class SeMenu;

// The slipstream node's switch, respot and scene tasks: the world matrix, started, in the scene, the point counts, the
// start time, 20 point records of 0xB0 bytes (more here: Slipstream_Points; two floats cleared on respot), two
// vectors, the material. Guessed: the names of the members cleared on Init / Start and of the point records' two floats.
//
// The scene tasks are queued with SlRenderer::QueueTask, which takes the address of
// the member function.
namespace
{
	const unsigned int kStream_WorldMatrixSize = 64;

	// Not in the original, which laid a point each 60 Hz tick in a ring of 20: a point is laid at every tick, and the
	// ring holds the same stretch of the stream, 19 60 Hz ticks.
	unsigned int Slipstream_Points()
	{
		return 19 * SeTickRate::TicksPerBaseTick() + 1;
	}

	// the points drawn in a batch, and the room for their vertices (two a profile point and two to join the strips, for
	// nine profile points)
	const unsigned int kStream_BatchPoints = 20;
	const unsigned int kStream_BatchVerts = 400;
	const unsigned int kStream_MaxVerts = kStream_BatchVerts * (SeTickRate::kMaxRate / SeTickRate::kBaseRate);

	// Render thread: the vertices of the batch being drawn, used up before the next stream's (the original had room for
	// a batch in each node)
	SlSimdMath::SlVector4 g_Slipstream_vertPositions[kStream_MaxVerts];
	SlColour<0, 1, 2, 3> g_Slipstream_vertColours[kStream_MaxVerts];
	SlSimdMath::SlVector4 g_Slipstream_vertUVs[kStream_MaxVerts];

	// Render thread, not in the original: the points of the stream being drawn. The first two are made for the frame
	// (Slipstream_PinHead), the rest are the tick's.
	SlipstreamPoint g_Slipstream_head[2];
	const SlipstreamPoint* g_Slipstream_rest;

	const SlipstreamPoint& Slipstream_DrawPoint(unsigned int index)
	{
		return index < 2 ? g_Slipstream_head[index] : g_Slipstream_rest[index - 2];
	}

	// the speed (squared) below which the car's forward axis is used, and the scale of the profile's narrowing
	const double kSlipstreamMinSpeedSq = 0.0001f;
	const double kSlipstreamProfileScale = 0.9f;

	struct SlipstreamVertex
	{
		float x;
		float y;
		float z;
		unsigned int colour;
		float u;
		float v;
	};
}

unsigned char g_Slipstream_AlphaTest = 1;  // 0x00B641B7

SeDefinitionNodeSlipstream::SeDefinitionNodeSlipstream()
{
}

SE_RTTI* SeDefinitionNodeSlipstream::GetSE_RTTI() const
{
	return &SeDefinitionNodeSlipstream::m_SE_RTTI;
}

SE_RTTI* SeDefinitionNodeSlipstream::GetSE_RTTIPtr() const
{
	return &SeDefinitionNodeSlipstream::m_SE_RTTI;
}

int SeInstanceNodeSlipstream::OnCreatedObjectFromFile()
{
	return 1;
}

void SeInstanceNodeSlipstream::Render()
{
}

// the render thread sync point (empty)
void SeDefinitionNodeSlipstream::OnCreateTask(SlRenderContext&, void*)
{
}

// 0x00666620 folded into SeDefinitionNodeDriftZone::OnCreate on PC (identical code)
int SeDefinitionNodeSlipstream::OnCreate()
{
	SlRenderer::AddRenderTask(this, &SeDefinitionNodeSlipstream::OnCreateTask, this, 0);
	return 1;
}

// The shared OnCreate of the nodes whose OnCreate only defers to the base: the base's "return 1" body.
int SeInstanceNodeSlipstream::OnCreate()
{
	return SeInstanceTransformNode::OnCreate();
}

int SeDefinitionNodeSlipstream::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionNodeSlipstream::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionNodeSlipstream::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeDefinitionNodeSlipstream::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
}

void SeInstanceNodeSlipstream::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_classShowInEditor = 0;
	m_SE_RTTI.m_managerListVisible = 0;
}

// the points older than the delay fade out over a fifth of a second
void SeInstanceNodeSlipstream::FadeOldPoints(float timeStep)
{
	const float fade = timeStep * 5.0f;
	const unsigned int points = Slipstream_Points();
	for (unsigned int i = 0; i < points; ++i)
	{
		SlipstreamPoint& point = m_points[i];
		const float age = m_time - point.m_birthTime;
		if (age > m_fadeDelay)
		{
			const float faded = point.m_fade - fade;
			point.m_fade = faded;
			if (0.0f > faded)
			{
				point.m_fade = 0.0f;
			}
		}
	}
}

// a point of the stream's cross-section (the model's Slip_*NN locators, nine at most); each
// stream point gets one vertex per profile point
void SeInstanceNodeSlipstream::AddProfilePoint(const SlSimdMath::SlVector4& point)
{
	if (m_vertsPerPoint < 9)
	{
		m_profilePoints[m_vertsPerPoint] = point;
		++m_vertsPerPoint;
	}
}

// the used points go newest first to the buffer being built; those past the last visible one are
// not drawn, and the texture coordinates are kept small by taking off the newest one's whole part
void SeInstanceNodeSlipstream::CopyPointsToDrawBuffer()
{
	float length = 0.0f;
	unsigned int count = 0;
	const int lastPoint = static_cast<int>(Slipstream_Points()) - 1;
	// not in the original: the points up to the one after the last visible are copied, none when none is visible (the
	// original copied every point in use)
	unsigned int shown = 0;
	for (unsigned int i = 1; i < m_pointsUsed; ++i)
	{
		const int index = static_cast<int>(m_nextPoint) - 1 - static_cast<int>(i);
		if (m_points[index < 0 ? index + lastPoint + 1 : index].m_fade > 1.1920929e-07f)
		{
			shown = i + 2;
		}
	}
	if (shown != 0)
	{
		int index = m_nextPoint - 1;
		if (index < 0)
		{
			index = lastPoint;
		}
		const float& newest = m_points[index].m_textureV;
		const float whole = newest - static_cast<float>(fmod(newest, 1.0f));
		unsigned int remaining = m_pointsUsed;
		SlSimdMath::SlVec previous = SlSimdMath::SlVec::Zero();
		for (; remaining != 0; --remaining)
		{
			const SlSimdMath::SlVec position(m_points[index].m_position);
			if (count != 0)
			{
				length += SlSimdMath::Sqrt(SlSimdMath::LengthSq3(previous - position)).X();
			}
			if (count < shown)
			{
				SlipstreamPoint& point = m_drawPoints[m_buildBuffer][count];
				position.Store(point.m_position);
				for (unsigned int i = 0; i < m_vertsPerPoint; ++i)
				{
					point.m_vertices[i] = m_points[index].m_vertices[i];
				}
				point.m_birthTime = m_time - m_points[index].m_birthTime;
				point.m_textureV = m_points[index].m_textureV - whole;
				point.m_flag = m_points[index].m_flag;
				point.m_fade = count == 0 ? 0.0f : m_points[index].m_fade;
			}
			previous = position;
			++count;
			if (--index < 0)
			{
				index = lastPoint;
			}
		}
		if (shown <= count)
		{
			count = shown;
		}
		if (count != 0)
		{
			--count;
		}
	}
	m_builtCount = count;
	m_builtLength = length;
}

namespace
{
	// Not in the original: what an update hands to the render thread, the points after it. An update runs at every tick,
	// so several may run while a frame is still drawn: the original's two buffers in turn would have the third
	// write into the one being drawn.
	struct SlipstreamHandOver
	{
		unsigned int m_tick;
		unsigned int m_count;
		float m_length;
		unsigned int m_pad;
	};
	static_assert(sizeof(SlipstreamHandOver) == 16, "the points after it stay aligned");
}

// render-thread task queued by OnPostUpdate (the original's data named the buffer to draw; now the points themselves)
void SeInstanceNodeSlipstream::SetRenderBuffer(SlRenderContext&, void* data)
{
	const SlipstreamHandOver* const handed = static_cast<const SlipstreamHandOver*>(data);
	m_drawTick = handed->m_tick;
	m_pointCount = handed->m_count;
	m_length = handed->m_length;
	if (handed->m_count != 0)
	{
		// (a segment ends at the point after its own)
		memcpy(static_cast<void*>(m_drawPoints[m_drawBuffer]), handed + 1, (handed->m_count + 1) * sizeof(SlipstreamPoint));
	}
}

void SeInstanceNodeSlipstream::Start(float time)
{
	if (m_started != 0)
	{
		return;
	}
	m_fadeInTime = time;
	m_started = 1;
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(m_vectorB);
	m_activeTime = 0.0f;
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(m_vectorA);
	m_lastPointTime = 0.0f;
	m_distance = 0.0f;
}

void SeInstanceNodeSlipstream::Stop()
{
	m_started = 0;
}

void SeInstanceNodeSlipstream::Respot()
{
	for (unsigned int i = 0; i < kMaxPoints; ++i)
	{
		m_points[i].m_fade = 0.0f;
		m_points[i].m_birthTime = 0.0f;
	}
	m_nextPoint = 0;
	m_pointsUsed = 0;
}

void SeInstanceNodeSlipstream::SetMaterial(unsigned int material)
{
	m_material = material;
}

SeManagerBase* SeDefinitionNodeSlipstream::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// a point of the stream: its position and vertices start at the origin (w = 1)
SlipstreamPoint::SlipstreamPoint()
{
	m_position = g_SlVector4_Origin;
	m_vertices[0] = g_SlVector4_Origin;
	m_vertices[1] = g_SlVector4_Origin;
	m_vertices[2] = g_SlVector4_Origin;
	m_vertices[3] = g_SlVector4_Origin;
	m_vertices[4] = g_SlVector4_Origin;
	m_vertices[5] = g_SlVector4_Origin;
	m_vertices[6] = g_SlVector4_Origin;
	m_vertices[7] = g_SlVector4_Origin;
	m_vertices[8] = g_SlVector4_Origin;
	m_fade = 0.0f;
	m_birthTime = 0.0f;
	m_flag = 0;
	m_textureV = 0.0f;
}

SeDefinitionNodeSlipstream::~SeDefinitionNodeSlipstream()
{
}

// The render thread's half of OnUpdatedWorldMatrix: the stream's scene entity (when made) takes the
// new world matrix and updates its cull sphere.
void SeInstanceNodeSlipstream::OnUpdatedWorldMatrixTask(SlRenderContext&, void* data)
{
	SlSceneEntity* const entity = m_sceneTask.Get();
	if (entity != 0)
	{
		const SlSimdMath::SlMatrix4* const matrix = static_cast<const SlSimdMath::SlMatrix4*>(data);
		entity->m_matrix.row[0] = matrix->row[0];
		entity->m_matrix.row[1] = matrix->row[1];
		entity->m_matrix.row[2] = matrix->row[2];
		entity->m_matrix.row[3] = matrix->row[3];
		entity->UpdateCullSphere();
	}
}

// where the slipstream's racer is: the world translation of its car entity, the origin without one
SlSimdMath::SlVector4 SeInstanceNodeSlipstream::GetRacerPosition() const
{
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVec(SlSimdMath::cZero).Store(position);
	if (m_pRacer != 0 && m_pRacer->GetEntity(eVehicleType_Current) != 0)
	{
		position = m_pRacer->GetEntity(eVehicleType_Current)->m_world.row[3];
	}
	return position;
}

// The cross-section of a new trail point: the profile points (their x scaled by the width,
// m_vectorC.x, and 0.9) are placed around the racer's car in a frame that faces along its
// velocity (its forward axis when it barely moves) with the car's up axis. The profile is first
// widened so that its widest point, seen in that frame, is as wide as it is in the car's own
// frame; then each point is stored, moved to the car's position, as the point's vertex.
void SeInstanceNodeSlipstream::GeneratePoints(unsigned int index)
{
	using namespace SlSimdMath;
	if (m_pRacer == 0 || m_pRacer->GetEntity(eVehicleType_Current) == 0)
	{
		return;
	}
	SlVec velocity = SlVec(m_pRacer->GetLinVelocity());
	const SlMatrix4& world = m_pRacer->GetEntity(eVehicleType_Current)->m_world;
	// the car's rotation (no translation) and its position
	const SlMat car(world.row[0], world.row[1], world.row[2], SlVec(g_SlVector4_Origin));
	const SlVec position = SlVec(world.row[3]);
	if (LengthSq3(velocity).X() < kSlipstreamMinSpeedSq)
	{
		velocity = car.r[2];
	}
	const SlVec forward = Normalise3(velocity);
	const SlVec up = car.r[1];
	const SlVec side = Normalise3(Cross3(forward, up));
	const SlMat frame(side, up, forward, SlVec(g_SlVector4_Origin));

	// the frame's inverse: the cofactor rows over the determinant (a refined reciprocal),
	// transposed, and its translation moved back through them
	SlMatrix4 inverse;
	{
		const SlVec c0 = Cross3(frame.r[1], frame.r[2]);
		const SlVec c1 = Cross3(frame.r[2], frame.r[0]);
		const SlVec c2 = Cross3(frame.r[0], frame.r[1]);
		const SlVec scale = Recip(Dot3Splat(c0, frame.r[0]));
		const SlVec lowA = Shuffle<0x44>(c0, c1);
		const SlVec lowB = Shuffle<0x44>(c2, frame.r[3]);
		const SlVec highA = Shuffle<0xEE>(c0, c1);
		const SlVec highB = Shuffle<0xEE>(c2, frame.r[3]);
		const SlVec row0 = Shuffle<0x88>(lowA, lowB);
		const SlVec row1 = Shuffle<0xDD>(lowA, lowB);
		const SlVec row2 = Shuffle<0x88>(highA, highB);
		(scale * row0).Store(inverse.row[0]);
		inverse.row[0].W() = 0.0f;
		(row1 * scale).Store(inverse.row[1]);
		inverse.row[1].W() = 0.0f;
		(row2 * scale).Store(inverse.row[2]);
		inverse.row[2].W() = 0.0f;
		const SlVec moved = (SplatX(frame.r[3]) * row0 + SplatY(frame.r[3]) * row1 + SplatZ(frame.r[3]) * row2) * scale;
		Xor(moved, SignMask()).Store(inverse.row[3]);
		inverse.row[3].W() = 1.0f;
	}
	const SlMat toFrame(inverse);

	// the widest profile point, in the car's frame and in the velocity frame
	float widest = 0.0f;
	float widestInFrame = 0.0f;
	for (unsigned int i = 0; i < m_vertsPerPoint; ++i)
	{
		SlVector4 point;
		point = m_profilePoints[i];
		point.X() = static_cast<float>(point.X() * m_vectorC.X() * kSlipstreamProfileScale);
		const float width = fabsf(point.X());
		const SlVec inFrame = TransformPoint(TransformPoint(SlVec(point), car), toFrame);
		if (width > widest)
		{
			widest = width;
		}
		const float widthInFrame = fabsf(inFrame.X());
		if (widthInFrame > widestInFrame)
		{
			widestInFrame = widthInFrame;
		}
	}
	const float widen = widestInFrame / widest;

	for (unsigned int i = 0; i < m_vertsPerPoint; ++i)
	{
		SlVector4 point;
		point = m_profilePoints[i];
		const float x = static_cast<float>(point.X() * m_vectorC.X() * kSlipstreamProfileScale);
		point.X() = x * widen;
		(TransformPoint(SlVec(point), frame) + position).Store(m_points[index].m_vertices[i]);
	}
}

void SeInstanceNodeSlipstream::AddVertPair(int index, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&)
{
	using namespace SlSimdMath;
	SlVector4 current[9];
	SlVector4 next[9];
	SlVec(g_SlVector4_Origin).Store(current[0]);
	SlVec(g_SlVector4_Origin).Store(next[0]);
	float fade = m_length / 30.0f;
	if (fade > 1.0f)
	{
		fade = 1.0f;
	}
	const SlipstreamPoint& point = Slipstream_DrawPoint(index);
	const SlipstreamPoint& following = Slipstream_DrawPoint(index + 1);
	const float v = point.m_textureV;
	const float nextV = following.m_textureV;
	float alpha = point.m_fade * fade;
	const unsigned char on = point.m_flag;
	float nextAlpha = fade * following.m_fade;
	if (on == 0)
	{
		alpha = 0.0f;
	}
	const unsigned char nextOn = following.m_flag;
	if (nextOn == 0)
	{
		nextAlpha = 0.0f;
	}
	bool bothOff = false;
	if (on == 0 && nextOn == 0)
	{
		bothOff = true;
	}
	if (m_vertsPerPoint != 0)
	{
		const unsigned int bytes = m_vertsPerPoint * sizeof(SlVector4);
		__movsd(reinterpret_cast<unsigned long*>(next), reinterpret_cast<const unsigned long*>(following.m_vertices), bytes / 4);
		__movsd(reinterpret_cast<unsigned long*>(current), reinterpret_cast<const unsigned long*>(point.m_vertices), bytes / 4);
	}
	const unsigned char alphaByte = static_cast<unsigned char>(alpha * 256.0f);
	const unsigned char nextAlphaByte = static_cast<unsigned char>(nextAlpha * 256.0f);
	const float step = 1.0f / (static_cast<float>(m_vertsPerPoint) - 1.0f);
	if (m_vertCount >= (kStream_BatchVerts / 2 * SeTickRate::TicksPerBaseTick() + 1 - m_vertsPerPoint) * 2)
	{
		return;
	}
	if (bothOff)
	{
		const float u = step * 0.0f;
		SlVec(next[0]).Store(g_Slipstream_vertPositions[m_vertCount]);
		g_Slipstream_vertColours[m_vertCount] = m_colour;
		g_Slipstream_vertColours[m_vertCount].m_v[3] = 0;
		g_Slipstream_vertUVs[m_vertCount].Y() = v;
		g_Slipstream_vertUVs[m_vertCount].X() = u;
		++m_vertCount;
		SlVec(next[0]).Store(g_Slipstream_vertPositions[m_vertCount]);
		g_Slipstream_vertColours[m_vertCount] = m_colour;
		g_Slipstream_vertColours[m_vertCount].m_v[3] = 0;
		g_Slipstream_vertUVs[m_vertCount].Y() = v;
		g_Slipstream_vertUVs[m_vertCount].X() = u;
		++m_vertCount;
		return;
	}
	if (index > 0)
	{
		SlVec(current[0]).Store(g_Slipstream_vertPositions[m_vertCount]);
		g_Slipstream_vertColours[m_vertCount] = m_colour;
		g_Slipstream_vertColours[m_vertCount].m_v[3] = 0;
		g_Slipstream_vertUVs[m_vertCount].Y() = v;
		g_Slipstream_vertUVs[m_vertCount].X() = step * 0.0f;
		++m_vertCount;
	}
	for (unsigned int i = 0; i < m_vertsPerPoint; ++i)
	{
		SlVec(current[i]).Store(g_Slipstream_vertPositions[m_vertCount]);
		g_Slipstream_vertColours[m_vertCount] = m_colour;
		g_Slipstream_vertColours[m_vertCount].m_v[3] = alphaByte;
		g_Slipstream_vertUVs[m_vertCount].Y() = -v;
		g_Slipstream_vertUVs[m_vertCount].X() = static_cast<float>(i) * step;
		++m_vertCount;
		SlVec(next[i]).Store(g_Slipstream_vertPositions[m_vertCount]);
		g_Slipstream_vertColours[m_vertCount] = m_colour;
		g_Slipstream_vertColours[m_vertCount].m_v[3] = nextAlphaByte;
		g_Slipstream_vertUVs[m_vertCount].Y() = -nextV;
		g_Slipstream_vertUVs[m_vertCount].X() = static_cast<float>(i) * step;
		++m_vertCount;
	}
	if (m_vertCount != 0)
	{
		SlVec(g_Slipstream_vertPositions[m_vertCount - 1]).Store(g_Slipstream_vertPositions[m_vertCount]);
		g_Slipstream_vertColours[m_vertCount] = m_colour;
		g_Slipstream_vertColours[m_vertCount].m_v[3] = 0;
		g_Slipstream_vertUVs[m_vertCount].Y() = nextV;
		g_Slipstream_vertUVs[m_vertCount].X() = 1.0f;
		++m_vertCount;
	}
}

// Not yet in the scene: the effect's entity gets a bounding sphere big enough never to be culled
// and goes in on the render thread.
void SeInstanceNodeSlipstream::OnAddToSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		static const SlSimdConst::Vec4 kNeverCulled = { { 0.0f, 0.0f, 0.0f, 10000.0f } };
		SlSimdMath::SlVec(kNeverCulled.f).Store(m_sceneTask->m_boundingSphere);
		m_sceneTask->UpdateCullSphere();
		{
			const SlSceneRef<SlSceneEntity> entity(m_sceneTask.Get());
			SeWindowManager::ms_pSceneManager->AddEntity(entity);
		}
		m_graphFlags |= SeInstanceNode::kGraphFlag_InScene;
	}
}

void SeInstanceNodeSlipstream::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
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

// a vertex pair for each point waiting to be drawn, at most twenty 60 Hz ticks' points a call (a lone
// waiting point makes none), and only while the window being drawn has a camera; the points are
// used up either way.
void SeInstanceNodeSlipstream::GenerateVerts(SlRenderContext& context, SlSimdMath::SlVector4*, SlColour<0, 1, 2, 3>*, SlSimdMath::SlVector4*)
{
	unsigned int count = m_pendingPoints;
	m_vertCount = 0;
	const unsigned int batch = kStream_BatchPoints * SeTickRate::TicksPerBaseTick();
	if (count > batch)
	{
		count = batch;
	}
	else if (count < 2)
	{
		m_pendingPoints -= count;
		m_firstPending += count;
		return;
	}
	if (context.m_pWindow->m_pCamera != 0)
	{
		SlSimdMath::SlVector4 unused;
		const unsigned int end = m_firstPending + count;
		for (unsigned int i = m_firstPending; i < end; ++i)
		{
			AddVertPair(i, unused, unused);
		}
	}
	m_pendingPoints -= count;
	m_firstPending += count;
}

// The trail's scene task: drawn in every window, in pass 2, in a fixed place in the sort order.
int SeInstanceNodeSlipstream::OnCreateObjects()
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

// The node's scene task, texture and material go with it.
SeInstanceNodeSlipstream::~SeInstanceNodeSlipstream()
{
	m_started = 0;
	m_pRacer = 0;
}

// A new slipstream: no racer, no points or vertices, nothing timed yet (fade delay 0.5), both
// vectors zero, the third (1.44, 1.44, 1, 0), the packed colour 0x7FFFFFFF, no texture, material
// or buffers.
SeInstanceNodeSlipstream::SeInstanceNodeSlipstream()
{
	m_pointCount = 0;
	m_pendingPoints = 0;
	m_vertCount = 0;
	m_time = 0.0f;
	m_lastPointTime = 0.0f;
	const SlSimdMath::SlVec zero = SlSimdMath::SlVec::Zero();
	zero.Store(m_vectorA);
	zero.Store(m_vectorB);
	m_fadeDelay = 0.5f;
	m_activeTime = 0.0f;
	m_colour = SlColourStatic<SlColourRGBA>::WHITE_AOVR2;
	m_unknown19C = 0.005f;
	m_pRacer = 0;
	m_pointsUsed = 0;
	m_nextPoint = 0;
	m_distance = 0.0f;
	m_wasStarted = 0;
	m_vertsPerPoint = 0;
	m_unknown6418 = 1.0f;
	SlSimdMath::SlVec(1.44f, 1.44f, 1.0f, 0.0f).Store(m_vectorC);    // the trail profile's width scale (x)
	m_material = 0;
	m_texture = SlResPtr<SlTexture>();
	m_buildBuffer = 0;
	m_drawBuffer = 1;  // (the original's 0: SlipstreamHandOver)
	m_builtCount = 0;
	m_runPoints = 0;
	m_builtLength = 0.0f;
	m_length = 0.0f;
	m_drawTick = 0;  // not in the original
}

SE_RTTI* SeInstanceNodeSlipstream::GetSE_RTTI() const
{
	return &SeInstanceNodeSlipstream::m_SE_RTTI;
}

SE_RTTI* SeInstanceNodeSlipstream::GetSE_RTTIPtr() const
{
	return &SeInstanceNodeSlipstream::m_SE_RTTI;
}

int SeInstanceNodeSlipstream::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceNodeSlipstream::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceNodeSlipstream::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeInstanceNodeSlipstream::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// the scene object, referenced
SlSceneRef<SlSceneObject> SeInstanceNodeSlipstream::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject>(m_sceneTask.Get());
}

void SeInstanceNodeSlipstream::OnUpdatedWorldMatrix()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeSlipstream::OnUpdatedWorldMatrixTask, &m_world, kStream_WorldMatrixSize);
}

void SeInstanceNodeSlipstream::OnRemovedFromGraph()
{
	m_pRacer = 0;
	SlRenderer::AddRenderTask(this, &SeInstanceNodeSlipstream::OnRemoveFromSceneManagerTask, 0, 0);
}

void SeInstanceNodeSlipstream::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	SlRenderer::AddRenderTask(this, &SeInstanceNodeSlipstream::OnAddToSceneManagerTask, 0, 0);
}

// The texture and the material are only found again when the node is next set up.
void SeInstanceNodeSlipstream::Destroy()
{
	m_texture.Reset();
	m_pMaterial.Reset();
}

// A render task, once the node has been scheduled for deletion: what the renderer may have been
// drawing with can now go.
void SeInstanceNodeSlipstream::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_sceneTask = SlSceneRef<SeSceneManagerTask>();
	m_texture.Reset();
	m_pMaterial.Reset();
}

SePtr<SeInstanceNode> SeDefinitionNodeSlipstream::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceNodeSlipstream>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceNodeSlipstream>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	static_cast<SeDefinitionTransformNode*>(this)->InstanceData(static_cast<SeInstanceTransformNode*>(instance.Get()));
	return SePtr<SeInstanceNode>(instance.Get());
}

// the trail's texture comes from the resource database by name
void SeInstanceNodeSlipstream::FindTex()
{
	static const unsigned int uiHASH = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/slipstream_a_diff.tga.texture", kFnvOffsetBasis);
	m_texture = SlResourceDatabase::FindResourceByHash<SlTexture>(uiHASH, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
}

// each step of the clock: the old points fade, a new one is added while the trail runs (and for one
// step after it stops, as a faint end), and the render thread is told which buffer to draw next
void SeInstanceNodeSlipstream::OnPostUpdate()
{
	if (m_texture.Get() == 0)
	{
		FindTex();
	}
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	const float timeStep = clock->m_frameTime;
	if (clock->m_stepMode != 0 && clock->m_stepRequested != 1)
	{
		return;
	}
	FadeOldPoints(timeStep);
	const float time = timeStep + m_time;
	m_time = time;
	m_fadeDelay = 0.2f;
	m_vectorC.X() = 1.0f;
	m_vectorC.Y() = 1.0f;
	if (m_started != 0 || m_wasStarted != 0)
	{
		m_activeTime += timeStep;
	}
	// (not in the original: at every tick, for the same stretch of stream: Slipstream_Points)
	const unsigned int perBase = SeTickRate::TicksPerBaseTick();
	const unsigned int points = Slipstream_Points();
	if (m_started != 0 || m_wasStarted != 0)
	{
		float fade = m_colour.Alpha() * 0.00390625f;
		if (m_fadeInTime > 0.0f)
		{
			float ratio = m_lastPointTime / m_fadeInTime;
			if (ratio > 1.0f)
			{
				ratio = 1.0f;
			}
			fade *= ratio;
		}
		const float kStartSpeed = 6.0f;  // metres a second (the original's 0.1 a step)
		float step = kStartSpeed * SeTickRate::Dt();
		if (m_lastPointTime > 0.001f && m_pointsUsed >= 3 * perBase)
		{
			int last = m_nextPoint - 1;
			if (last < 0)
			{
				last = points - 1;
			}
			const SlSimdMath::SlVec previous(m_points[last].m_position);
			step = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(GetRacerPosition()) - previous)).X();
		}
		SlipstreamPoint& point = m_points[m_nextPoint];
		point.m_position = GetRacerPosition();
		GeneratePoints(m_nextPoint);
		m_distance = step + m_distance;
		point.m_birthTime = time;
		point.m_fade = fade;
		point.m_textureV = m_distance / 12.8f;
		const bool running = m_started != 0 && m_wasStarted != 0;
		point.m_flag = running;
		m_runPoints = running ? m_runPoints + 1 : 0;
		if (!running)
		{
			point.m_fade = fade * 0.1f;
			// not in the original: a stream that stops fades out at this end over a 60 Hz tick's travel, the original's last
			// segment, whatever the tick rate
			for (unsigned int i = 1; i < perBase && i <= m_pointsUsed; ++i)
			{
				SlipstreamPoint& earlier = m_points[(m_nextPoint + points - i) % points];
				if (earlier.m_flag == 0)
				{
					break;
				}
				earlier.m_fade *= static_cast<float>(i) / static_cast<float>(perBase);
			}
		}
		else if (m_runPoints < perBase)
		{
			// and fades in over one where it starts
			point.m_fade = fade * static_cast<float>(m_runPoints) / static_cast<float>(perBase);
		}
		if (++m_pointsUsed > points)
		{
			m_pointsUsed = points;
		}
		if (++m_nextPoint >= points)
		{
			m_nextPoint = 0;
		}
		m_vectorB = m_vectorA;
		m_lastPointTime = time;
	}
	m_wasStarted = m_started;
	CopyPointsToDrawBuffer();
	const unsigned int pointBytes = m_builtCount != 0 ? (m_builtCount + 1) * sizeof(SlipstreamPoint) : 0;
	SlipstreamHandOver* const handed = static_cast<SlipstreamHandOver*>(SlRenderer::AllocRenderTask(this,
		&SeInstanceNodeSlipstream::SetRenderBuffer, sizeof(SlipstreamHandOver) + pointBytes));
	handed->m_tick = SeTickRate::g_simTick;
	handed->m_count = m_builtCount;
	handed->m_length = m_builtLength;
	memcpy(static_cast<void*>(handed + 1), m_drawPoints[m_buildBuffer], pointBytes);
	RenderCommand_Submit(handed);
}

int SeInstanceNodeSlipstream::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &SeInstanceNodeSlipstream::OnScheduledForDeletionTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

void SeInstanceNodeSlipstream::Init()
{
	m_time = 0.0f;
	m_lastPointTime = 0.0f;
	FindTex();
}

// The trail drawn (with a world): the material of the node's hash, or the plain textured one with
// the view-projection in its first constant buffer; the trail texture set and its sampler's
// filter bits cleared; culling off, alpha test from the global switch. The instance's own material
// is made on first use (an instance of the hashed one, bound to the effects' vertex declaration).
// With more than two points, the strip goes out as one temporary primitive: position, colour and
// texture coordinate per vertex, indices in order.
void SeInstanceNodeSlipstream::DrawVerts(SlRenderContext& context)
{
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	SlMaterial2* material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
		m_material, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1).Get();
	if (material == 0)
	{
		material = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
			SlStringIdHash<19>::Calc("simpletex.material", kFnvOffsetBasis), SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1).Get();
		if (material == 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameEffectSlipstream.cpp", 961);
			SlDebugPrintf(SlDebugLevel_Error, "SeInstanceParticleSystemNode::Draw() No material to draw with");
			return;
		}
		float* const data = material->LockConstants(context, 0);
		SlMatrix4_StoreTransposed(data, context.m_viewProjection);
		material->UnlockConstants(0);
	}

	if (m_texture.Get() != 0)
	{
		material->SetTexture(context, 0, &m_texture);
	}
	const SlResPtr<SlSampler> sampler = material->GetSampler(context, 0);
	if (sampler.Get() != 0)
	{
		SlSamplerState state;
		state.m_values[0] = sampler->m_state.m_values[0] & ~(SlSamplerMask_AddressU | SlSamplerMask_AddressV | SlSamplerMask_AddressW);
		state.m_values[1] = sampler->m_state.m_values[1];
		state.m_masks[0] = 0xFFFFFFFF;
		state.m_masks[1] = 0xFFFFFFFF;
		sampler->SetSamplerState(context, state);
	}

	SlRenderState renderState;
	renderState.m_bits2.m_cullCounterClockwise = 0;
	renderState.m_bits.m_cullCounterClockwise = 0;
	renderState.m_bits2.m_cullEnable = 0;
	renderState.m_bits.m_cullEnable = 0;
	renderState.m_bits2.m_alphaTestEnable = 0;
	renderState.m_bits.m_alphaTestEnable = g_Slipstream_AlphaTest;
	const unsigned short vertexCount = static_cast<unsigned short>(m_vertCount - 2);
	const unsigned short indexCount = static_cast<unsigned short>(m_vertCount - 2);
	renderState.m_masks[0] = SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable | SlRenderStateMask0_AlphaTestEnable;

	if (m_pMaterial.Get() == 0)
	{
		const SlResPtr<SlMaterial2> source = SlResourceDatabase::FindResourceByHash<SlMaterial2>(
			m_material, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		if (source.Get() == 0)
		{
			return;
		}
		m_pMaterial = SlMaterial2_Allocate();
		m_pMaterial->Instance(context, source);
		const SlResPtr<SlMaterialBinding> binding = SlMaterialBinding_Create();
		binding->Create(context, m_pMaterial->GetShader(context), RaceHandler::m_pWorld->m_pEffectsManager->GetVertexDeclaration());
		m_pMaterial->SetBinding(context, binding);
	}
	if (vertexCount > 2 && indexCount > 2)
	{
		SlRenderStateManager::PushState(context, renderState, 1);
		SlTempPrimitiveCreationParams params;
		params.m_type = SlPrimitiveType_TriangleStrip;
		params.m_vertexCount = vertexCount;
		params.m_indexCount = indexCount;
		params.m_material = SlResPtr<SlMaterial2>(m_pMaterial);
		params.m_declaration = RaceHandler::m_pWorld->m_pEffectsManager->GetVertexDeclaration();
		SlTempPrimitive primitive;
		primitive.Create(context, params);
		SlipstreamVertex* vertices;
		unsigned short* indices;
		primitive.m_platform.Begin(context, reinterpret_cast<void**>(&vertices), reinterpret_cast<void**>(&indices));
		for (unsigned short i = 0; i < vertexCount; ++i)
		{
			SlipstreamVertex& vertex = vertices[i];
			vertex.x = g_Slipstream_vertPositions[i].X();
			vertex.y = g_Slipstream_vertPositions[i].Y();
			vertex.z = g_Slipstream_vertPositions[i].Z();
			vertex.colour = g_Slipstream_vertColours[i].m_packed;
			vertex.u = g_Slipstream_vertUVs[i].X();
			vertex.v = g_Slipstream_vertUVs[i].Y();
			indices[i] = i;
		}
		primitive.m_platform.End(context);
		SlRenderStateManager::PopState(context, 1);
	}
}

namespace
{
	// the stream 'at' ticks behind its newest point, between the two points there; a point that is off counts as faded out
	void Slipstream_PointAt(SlipstreamPoint& out, const SlipstreamPoint* tick, unsigned int segments, unsigned int vertsPerPoint, float at)
	{
		using namespace SlSimdMath;
		unsigned int from = static_cast<unsigned int>(at);
		from = from > segments - 1 ? segments - 1 : from;
		const float f = at - static_cast<float>(from);
		const SlipstreamPoint& a = tick[from];
		const SlipstreamPoint& b = tick[from + 1];
		(SlVec(a.m_position) + (SlVec(b.m_position) - SlVec(a.m_position)) * f).Store(out.m_position);
		for (unsigned int i = 0; i < vertsPerPoint && i < 9; ++i)
		{
			(SlVec(a.m_vertices[i]) + (SlVec(b.m_vertices[i]) - SlVec(a.m_vertices[i])) * f).Store(out.m_vertices[i]);
		}
		const float fade = a.m_flag != 0 ? a.m_fade : 0.0f;
		out.m_fade = fade + ((b.m_flag != 0 ? b.m_fade : 0.0f) - fade) * f;
		out.m_birthTime = a.m_birthTime + (b.m_birthTime - a.m_birthTime) * f;
		out.m_textureV = a.m_textureV + (b.m_textureV - a.m_textureV) * f;
		out.m_flag = (a.m_flag != 0 && f < 1.0f) || (b.m_flag != 0 && f > 0.0f);
	}

	// Not in the original: the head for a frame, as the vapour trail's (VapourTrail_PinHead). The newest point (and its
	// ring of vertices) is where the car was at the newest tick, but the car is drawn 'behind' ticks earlier: the head
	// moves back along the stream to it, and the stream fades in from there over a 60 Hz tick's travel, the original's
	// first segment, whatever the tick rate. The points inside the fade are left out. Returns the segments to draw
	// (Slipstream_DrawPoint's points but one).
	unsigned int Slipstream_PinHead(const SlipstreamPoint* tick, unsigned int segments, unsigned int vertsPerPoint, float behind)
	{
		// (the stream has stopped when its newest point is not this tick's: its head stays where it is)
		float head = tick[0].m_birthTime > 0.0f || behind < 0.0f ? 0.0f : behind;
		float fadeEnd = head + static_cast<float>(SeTickRate::TicksPerBaseTick());
		// (not past the point where the stream started)
		unsigned int last = 1;
		while (last < segments && tick[last].m_flag != 0 && static_cast<float>(last) < fadeEnd)
		{
			++last;
		}
		const float end = static_cast<float>(last);
		head = head < end ? head : end;
		fadeEnd = fadeEnd < end ? fadeEnd : end;
		Slipstream_PointAt(g_Slipstream_head[0], tick, segments, vertsPerPoint, head);
		g_Slipstream_head[0].m_fade = 0.0f;
		g_Slipstream_head[0].m_flag = tick[0].m_flag;
		Slipstream_PointAt(g_Slipstream_head[1], tick, segments, vertsPerPoint, fadeEnd);
		const unsigned int rest = static_cast<unsigned int>(fadeEnd) + 1;
		g_Slipstream_rest = tick + rest;
		return segments + 2 - rest;
	}
}

// (not in the original: the head pinned to the drawn car)
void SeInstanceNodeSlipstream::RenderTask(SlRenderContext& context)
{
	if (m_pointCount == 0)
	{
		return;
	}
	const float behind = -SeTickRate::ClampFrameOffset(SeTickRate::FrameOffsetSince(m_drawTick));
	RenderTaskPoints(context, Slipstream_PinHead(m_drawPoints[m_drawBuffer], m_pointCount, m_vertsPerPoint,
		behind * static_cast<float>(SeTickRate::g_rate)));
}

// nothing unless a point of the buffer being drawn is visible; then the points go out
// a batch at a time, each with at least two quads drawn
void SeInstanceNodeSlipstream::RenderTaskPoints(SlRenderContext& context, unsigned int pointCount)
{
	m_firstPending = 0;
	m_pendingPoints = pointCount;
	// nothing to draw until a point has faded in; then the strips, a batch of vertices at a time
	for (unsigned int i = 0; i < pointCount; ++i)
	{
		if (Slipstream_DrawPoint(i).m_fade > 1.1920929e-07f)
		{
			while (GenerateVerts(context, g_Slipstream_vertPositions, g_Slipstream_vertColours, g_Slipstream_vertUVs), m_vertCount >= 4)
			{
				DrawVerts(context);
			}
			return;
		}
	}
}

// the slipstream's points are in world space, so it renders with an
// identity world matrix.
void SeInstanceNodeSlipstream::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4&, unsigned int)
{
	SlSimdMath::SlMatrix4 identity;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(identity.row[0]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(identity.row[1]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(identity.row[2]);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(identity.row[3]);
	SlModelLibrary::SetWorldMatrix(context, identity);
	RenderTask(context);
}
