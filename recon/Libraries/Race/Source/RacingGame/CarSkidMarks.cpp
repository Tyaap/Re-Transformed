#include "CarSkidMarks.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SlPhysics/Common/Car/CarTyreMarksPool.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMaths/Common/SlSoftwareHalf.h"
#include "SlRender/Common/SlStreamLock.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialBinding.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderTarget.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SkidSegmentState.h"
#include "SlCore/Common/SlCore.h"
#include "SlCore/Common/SlColour.h"
#include "SlSceneManager/Common/SlSceneDeferredShadingTask.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlRender/Common/SlPrimitiveType.h"
#include "SurfaceType.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>
#include <new>
#include "SeCore/Common/SeTickRate.h"

// The SeInstanceNode run-time information accessors. The tyre marks' scene node. Members: the vertex streams are
// made, the number of marks, the delta buffers (0x34 bytes each), the delta being filled. Nothing is drawn in the
// ApprovalsViewer event (hash 0x1D31179F, the GameConfig's event). The scene tasks are queued with
// SlRenderer::QueueTask, which takes the address of the member function, and the static LateInit with
// SlRenderer::QueueFunctionTask.

namespace
{
	const unsigned int kWindowFlag_NoMarks = 0x40;

	const unsigned int kNumSegments = 150;
	const unsigned int kNumDeltas = 4;
	const unsigned int kStreamVertexSize = 36;

	// a vertex of the stream (the declaration CreateVertexDeclaration makes): the point, the
	// colour, the normal and the direction across (halves), then u and v (halves)
	struct SkidStreamVertex
	{
		float m_point[3];
		unsigned int m_colour;
		unsigned short m_normal[4];
		unsigned short m_across[4];
		unsigned short m_texCoord[2];
	};
	static_assert(sizeof(SkidStreamVertex) == kStreamVertexSize, "skid mark stream vertex");
	// Not in the original: the skid marks' points are laid at every tick (SeTickRate; Racer::Update, the racer's
	// part), so a segment holds that many times the original's 64 points and a delta (a display frame's changes) that
	// many times its two a segment: a mark keeps its length and the segments their count. With the racer's
	// part held (SART_HOLDMASK) the original's sizes. Set when the marks are made (CarSkidMarks::CarSkidMarks).
	unsigned int kMaxSegmentVertices = 64;   // points a segment
	unsigned int kVerticesPerSegment = 128;  // stream vertices a segment (two a point)
	unsigned int kDeltaVertices = 2;         // points a segment a delta holds

	unsigned int CarSkidMarks_PointsPerTick()
	{
		return SeTickRate::PartFast(SeTickRate::kPart_Racer) ? SeTickRate::TicksPerBaseTick() : 1;
	}
	const unsigned char kSurface_None = 4;

	// the first set bit at or after `from` in a set of five words (150 or more when none; `from` is at most 150, no word past the fifth)
	unsigned int NextBit(const unsigned int* bits, unsigned int from)
	{
		unsigned int word = from >> 5;
		unsigned int value = bits[word] & ~((1u << (from & 0x1F)) - 1u);
		while (value == 0 && word < 4)
		{
			value = bits[++word];
		}
		return static_cast<unsigned int>(SlLowestBit_Slow(value)) + word * 32;
	}
}

unsigned int g_CarSkidMarks_MaterialFaded = SlStringIdHash<79>::Calc("materials/genericfx/tyretrack_lambertdn_01.dae:tyretrack_lambertdn_01.material", kFnvOffsetBasis);  // 0x00C4EA04
unsigned int g_CarSkidMarks_MaterialSolid = SlStringIdHash<75>::Calc("materials/genericfx/tyretrack_blinndn_01.dae:tyretrack_blinndn_01.material", kFnvOffsetBasis);  // 0x00C4EA08
// the diffuse and normal textures of the four skid mark materials (the names are guesses)
unsigned int g_CarSkidMarks_Diffuse0 = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/tyretracks_a_diff.tga.texture", kFnvOffsetBasis);  // 0x00C4EA0C
unsigned int g_CarSkidMarks_Normal0 = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/tyretracks_a_norm.tga.texture", kFnvOffsetBasis);  // 0x00C4EA10
unsigned int g_CarSkidMarks_Diffuse3 = SlStringIdHash<72>::Calc("assets/default/genericfx/sourceimages/tyretrackssand_a_diff.tga.texture", kFnvOffsetBasis);  // 0x00C4EA14
unsigned int g_CarSkidMarks_Normal3 = SlStringIdHash<72>::Calc("assets/default/genericfx/sourceimages/tyretrackssand_a_norm.tga.texture", kFnvOffsetBasis);  // 0x00C4EA18
unsigned int g_CarSkidMarks_Diffuse2 = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/tyretracks_a_diff.tga.texture", kFnvOffsetBasis);  // 0x00C4EA1C
unsigned int g_CarSkidMarks_Normal2 = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/tyretracks_a_norm.tga.texture", kFnvOffsetBasis);  // 0x00C4EA20
unsigned int g_CarSkidMarks_Diffuse1 = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/tyretracks_a_diff.tga.texture", kFnvOffsetBasis);  // 0x00C4EA24
unsigned int g_CarSkidMarks_Normal1 = SlStringIdHash<68>::Calc("assets/default/genericfx/sourceimages/tyretracks_a_norm.tga.texture", kFnvOffsetBasis);  // 0x00C4EA28

// The marks: 150 segments (one per tyre slot, the interfaces, 0x1C bytes each: "continuing",
// the segment, the marks). Each segment keeps its newest vertex (0x2C
// bytes: the inner and outer points, then half floats: the normal, the direction
// across with 1, the texture u, then the alpha and the surface; surface 4 is no vertex) and its
// state (4 bytes: the vertex count up to 64 (kMaxSegmentVertices), the decay, the vertices added since the last
// delta). The main thread writes changes into a delta (0x34 bytes each, four in use, taken
// from the slot pool, the open one): two bit sets over the segments (reset, changed), the segments'
// states and up to two vertices each. The render thread folds the sealed deltas into its
// vertex streams (two, 128 vertices (kVerticesPerSegment) of 0x24 bytes per segment; the one drawn is the current) and draws
// each segment with two or more vertices with its surface's material (0x14 bytes each: the material,
// its current fade, the constant buffer and offset of gColourMul, whether that is full floats) faded by
// the decay.

CarSkidMarks* CarSkidMarks::ms_pInstance;  // 0x00C4E9C0

unsigned int g_CarTyreMarksPool_Usage = 0;  // 0x00BC1CE4

// a skid mark segment: in no chain, empty, room for 0x40 points
CarSkidMarkInterface::CarSkidMarkInterface()
{
	m_pNext = 0;
	m_maxPoints = kMaxSegmentVertices;
	m_numPoints = 0;
	m_tipActive = 0;  // not in the original
	m_tipSeal = 0;
	m_decayCarry = 0.0f;
}

// the interfaces are destroyed with their array
CarSkidMarkInterface::~CarSkidMarkInterface()
{
}

// the delta being filled: one is taken from the pool (its bits and count cleared) when none is open
CarSkidMarkDelta* CarSkidMarks::OpenDelta()
{
	if (m_pOpenDelta == 0)
	{
		CarSkidMarkDelta* const delta = m_pDeltas + m_slots.ClaimBit();
		m_pOpenDelta = delta;
		for (unsigned int word = 0; word < 5; ++word)
		{
			delta->m_reset[word] = 0;
		}
		for (unsigned int word = 0; word < 5; ++word)
		{
			delta->m_changed[word] = 0;
		}
	}
	return m_pOpenDelta;
}

// A vertex of the segment into the open delta: the first two of a frame each take a slot (the
// segment's count grows, up to 64: kMaxSegmentVertices), later ones replace the second.
void CarSkidMarkInterface::AddVertex(const SkidMarkVertex* vertex)
{
	if (vertex->m_surface == kSurface_None)
	{
		return;
	}
	CarSkidMarkDelta* const delta = m_pMarks->m_pOpenDelta != 0 ? m_pMarks->m_pOpenDelta : m_pMarks->OpenDelta();
	if (delta == 0)
	{
		return;
	}
	SkidSegmentState& state = delta->m_pStates[m_segment];
	if ((delta->m_changed[m_segment >> 5] & (1u << (m_segment & 0x1F))) == 0)
	{
		delta->m_changed[m_segment >> 5] |= 1u << (m_segment & 0x1F);
		state = m_pMarks->m_pStates[m_segment];
		state.m_added = 0;
	}
	unsigned int slot = state.m_added;
	if (slot < kDeltaVertices)
	{
		++state.m_added;
		if (state.m_count < kMaxSegmentVertices)
		{
			++state.m_count;
			m_pMarks->m_pStates[m_segment].m_count = state.m_count;
		}
	}
	else
	{
		--slot;
		++SeTickRate::g_statSkidOverwritten;  // not in the original: self test
	}
	memcpy(&delta->m_pVertices[slot + m_segment * kDeltaVertices], vertex, sizeof(SkidMarkVertex));
}

// the segment's decay in the open delta
void CarSkidMarkInterface::SetDecay(unsigned char decay)
{
	CarSkidMarks* const marks = m_pMarks;
	CarSkidMarkDelta* const delta = marks->m_pOpenDelta != 0 ? marks->m_pOpenDelta : marks->OpenDelta();
	if (delta != 0)
	{
		SkidSegmentState& state = delta->m_pStates[m_segment];
		if ((delta->m_changed[m_segment >> 5] & (1u << (m_segment & 0x1F))) == 0)
		{
			delta->m_changed[m_segment >> 5] |= 1u << (m_segment & 0x1F);
			state = m_pMarks->m_pStates[m_segment];
			state.m_added = 0;
		}
		state.m_decay = decay;
	}
}

// the segment emptied (in the open delta and in the marks)
void CarSkidMarkInterface::ResetSegment()
{
	CarSkidMarks* const marks = m_pMarks;
	CarSkidMarkDelta* const delta = marks->m_pOpenDelta != 0 ? marks->m_pOpenDelta : marks->OpenDelta();
	if (delta == 0)
	{
		return;
	}
	delta->m_reset[m_segment >> 5] |= 1u << (m_segment & 0x1F);
	delta->m_changed[m_segment >> 5] |= 1u << (m_segment & 0x1F);
	SkidSegmentState& state = delta->m_pStates[m_segment];
	state = SkidSegmentState();
	m_pMarks->m_pStates[m_segment] = state;
	m_tipActive = 0;  // not in the original
	m_decayCarry = 0.0f;
}

// A width of tyre mark: the vertex across it (inner and outer points, the normal and the
// direction across as half floats, the alpha from the strength, the surface: 1 for grass
// (1, 2), 2 for snow (15), 3 for mud and dirt (3, 10, 11), 0 otherwise; types 0 and 9 leave none). Its
// texture u runs on from the segment's last vertex by the distance its edges moved.
bool CarSkidMarkInterface::OnAddWidth(const SlSimdMath::SlVector4& inner, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& outer,
	unsigned int surface, float strength)
{
	SkidMarkVertex vertex;
	if (!BuildWidth(inner, normal, outer, surface, strength, vertex, 0))
	{
		return false;
	}
	m_pMarks->m_pVertices[m_segment] = vertex;
	AddVertex(&vertex);
	++SeTickRate::g_statSkidPoints;  // not in the original: self test
	return true;
}

bool CarSkidMarkInterface::BuildWidth(const SlSimdMath::SlVector4& inner, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& outer,
	unsigned int surface, float strength, SkidMarkVertex& vertex, int tip)
{
	if (surface == SurfaceType_Default || surface == SurfaceType_Ice)
	{
		return false;
	}
	unsigned char type = 0;
	if (surface == SurfaceType_Grass || surface == SurfaceType_DeepGrass)
	{
		type = 1;
	}
	else if (surface == SurfaceType_Snow)
	{
		type = 2;
	}
	else if (surface == SurfaceType_DirtGravel || surface == SurfaceType_Dirt || surface == SurfaceType_Mud)
	{
		type = 3;
	}
	CarSkidMarks* const marks = m_pMarks;
	const unsigned int segment = m_segment;
	SkidMarkVertex* const last = &marks->m_pVertices[segment];
	int alpha = static_cast<int>(strength * 128.0f);
	if (alpha > 0xFF)
	{
		alpha = 0xFF;
	}
	else if (alpha < 0)
	{
		alpha = 0;
	}
	using namespace SlSimdMath;
	vertex.m_inner[0] = inner.X();
	vertex.m_inner[1] = inner.Y();
	vertex.m_inner[2] = inner.Z();
	vertex.m_outer[0] = outer.X();
	vertex.m_outer[1] = outer.Y();
	vertex.m_outer[2] = outer.Z();
	const SlVec a(inner);
	const SlVec b(outer);
	const SlVec across = a - b;
	const SlVec halfWidth = SlVec::Splat(0.5f) * across;
	const SlVector4 innerEdge = a + halfWidth;
	const SlVector4 outerEdge = b - halfWidth;
	const SlVector4 direction = Normalise3(across);
	vertex.m_alpha = static_cast<unsigned char>(alpha);
	vertex.m_surface = type;
	vertex.m_normal[0] = half(normal.X()).m_bits;
	vertex.m_normal[1] = half(normal.Y()).m_bits;
	vertex.m_normal[2] = half(normal.Z()).m_bits;
	vertex.m_normal[3] = 0;
	vertex.m_across[0] = half(direction.X()).m_bits;
	vertex.m_across[1] = half(direction.Y()).m_bits;
	vertex.m_across[2] = half(direction.Z()).m_bits;
	vertex.m_across[3] = 0x3C00;                       // 1.0
	if (tip != 0 && (marks->m_pStates[segment].m_count == 0 || m_numPoints == 0))
	{
		return false;
	}
	if (marks->m_pStates[segment].m_count == 0)
	{
		vertex.m_u = 0;
	}
	else if (m_numPoints == 0)
	{
		vertex.m_u = 0;
		ResetSegment();
	}
	else
	{
		SlVector4 lastInner;
		lastInner.X() = last->m_inner[0];
		lastInner.Y() = last->m_inner[1];
		lastInner.Z() = last->m_inner[2];
		SlVector4 lastOuter;
		lastOuter.X() = last->m_outer[0];
		lastOuter.Y() = last->m_outer[1];
		lastOuter.Z() = last->m_outer[2];
		const float lastU = half::_toFloat[last->m_u].f;
		const SlVec innerMoved = SlVec(innerEdge) - SlVec(lastInner);
		const SlVec outerMoved = SlVec(outerEdge) - SlVec(lastOuter);
		const float moved = (Sqrt(LengthSq3(outerMoved)) + Sqrt(LengthSq3(innerMoved))).X();
		vertex.m_u = half(moved * 1.25f + lastU).m_bits;
	}
	return true;
}

// Not in the original. The tip goes after the accepted points (the segment's last vertex, which the next accepted
// point's u runs on from, is not changed); one that could not be added is not kept.
void CarSkidMarkInterface::OnSetTip(const SlSimdMath::SlVector4& inner, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& outer,
	unsigned int surface, float strength)
{
	OnClearTip();
	CarSkidMarks* const marks = m_pMarks;
	const unsigned int count = marks->m_pStates[m_segment].m_count;
	if (count == 0 || count >= kMaxSegmentVertices)
	{
		return;
	}
	// the open delta holds two vertices a segment: with both taken (two accepted points since the last upload, frames
	// slower than 60 Hz) a tip would write over the second
	const CarSkidMarkDelta* const open = marks->m_pOpenDelta;
	if (open != 0 && (open->m_changed[m_segment >> 5] & (1u << (m_segment & 0x1F))) != 0 && open->m_pStates[m_segment].m_added >= kDeltaVertices)
	{
		return;
	}
	SkidMarkVertex vertex;
	if (!BuildWidth(inner, normal, outer, surface, strength, vertex, 1))
	{
		return;
	}
	AddVertex(&vertex);
	if (marks->m_pStates[m_segment].m_count == count + 1)
	{
		m_tipActive = 1;
		m_tipSeal = marks->m_sealedDeltas;
		++SeTickRate::g_statSkidTips;
	}
}

// Not in the original: the tip taken off the segment's count (and, still in the open delta, off the vertices it
// added), so the next vertex takes its place; with nothing after it the draw just stops before it
void CarSkidMarkInterface::OnClearTip()
{
	if (m_tipActive == 0)
	{
		return;
	}
	m_tipActive = 0;
	CarSkidMarks* const marks = m_pMarks;
	SkidSegmentState& marked = marks->m_pStates[m_segment];
	CarSkidMarkDelta* const delta = marks->m_pOpenDelta != 0 ? marks->m_pOpenDelta : marks->OpenDelta();
	if (delta == 0)
	{
		if (marked.m_count > 0)
		{
			--marked.m_count;
		}
		return;
	}
	SkidSegmentState& state = delta->m_pStates[m_segment];
	const unsigned int bit = 1u << (m_segment & 0x1F);
	const bool fresh = (delta->m_changed[m_segment >> 5] & bit) == 0;
	if (fresh)
	{
		delta->m_changed[m_segment >> 5] |= bit;
		state = marked;
		state.m_added = 0;
	}
	if (!fresh && m_tipSeal == marks->m_sealedDeltas && state.m_added > 0)
	{
		--state.m_added;
	}
	if (state.m_count > 0)
	{
		--state.m_count;
	}
	marked.m_count = state.m_count;
}

// the mark continues another segment's: its last vertex (the texture u rounded down) starts it
void CarSkidMarkInterface::OnContinueFrom(CarTyreMarkSegment* from)
{
	CarSkidMarks* const marks = m_pMarks;
	SkidMarkVertex* const vertices = marks->m_pVertices;
	SkidMarkVertex* const vertex = &vertices[m_segment];
	*vertex = vertices[static_cast<const CarSkidMarkInterface*>(from)->m_segment];
	vertex->m_u = half(floorf(half::_toFloat[vertex->m_u].f)).m_bits;
	ResetSegment();
	AddVertex(vertex);
}

// the mark fades (255 a second, at least 1 a call); one faded out (or of a single vertex) is
// emptied and reported
int CarSkidMarkInterface::OnDecay(float dt)
{
	if (dt == 0.0f)
	{
		return 0;
	}
	int step;
	const unsigned int ticks = CarSkidMarks_PointsPerTick();
	if (ticks == 1)
	{
		step = static_cast<int>(dt * 255.0f);
		if (step < 1)
		{
			step = 1;
		}
	}
	else
	{
		// not in the original: at every tick (CarSkidMarks_PointsPerTick) the decay is carried, with the
		// original's least step of 1 a 60 Hz tick (1/ticks a tick): the original truncated each tick's
		const float least = 1.0f / static_cast<float>(ticks);
		m_decayCarry += dt * 255.0f > least ? dt * 255.0f : least;
		step = static_cast<int>(m_decayCarry);
		m_decayCarry -= static_cast<float>(step);
		if (step == 0)
		{
			return 0;
		}
	}
	SkidSegmentState& state = m_pMarks->m_pStates[m_segment];
	const unsigned int decay = state.m_decay + step;
	if (state.m_count >= 2 && decay < 256)
	{
		state.m_decay = static_cast<unsigned char>(decay);
		SetDecay(static_cast<unsigned char>(decay));
		return 0;
	}
	ResetSegment();
	return 1;
}

// every segment emptied and stopped
int CarSkidMarks::OnReset()
{
	if (m_pInterfaces != 0)
	{
		CarSkidMarkInterface* mark = m_pInterfaces;
		for (unsigned int i = 0; i < m_hasMarks; ++i, ++mark)
		{
			mark->m_numPoints = 0;
			mark->ResetSegment();
		}
	}
	m_time = 0.0f;
	return SeGraphNode::OnReset();
}

void CarSkidMarks::OnAddToSceneManagerTask(SlRenderContext&, void*)
{
	if ((g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer) || (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) != 0)
	{
		return;
	}
	m_sceneTask->m_matrix = g_SlMatrix4_Identity;
	m_sceneTask->UpdateCullSphere();
	m_sceneTask->m_boundingSphere = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 10000.0f);
	m_sceneTask->UpdateCullSphere();
	SeWindowManager::ms_pSceneManager->AddEntity(SlSceneRef<SlSceneEntity>(m_sceneTask.Get()));
	m_graphFlags |= SeInstanceNode::kGraphFlag_InScene;
}

// the scene entity taken out of the scene
void CarSkidMarks::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	if ((g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer) || (m_graphFlags & SeInstanceNode::kGraphFlag_InScene) == 0)
	{
		return;
	}
	SeWindowManager::ms_pSceneManager->RemoveEntity(SlSceneRef<SlSceneEntity>(m_sceneTask.Get()));
	m_graphFlags &= ~SeInstanceNode::kGraphFlag_InScene;
}

// Sealed deltas folded into a vertex stream (the newest last): newer resets clear older bits;
// each changed segment's vertex range is locked and written (each delta vertex makes two stream
// vertices, inner and outer), its draw info (the surface, the decay, the count) and its
// drawn bit set.
void CarSkidMarks::RefreshVertexStream(SlRenderContext& context, CarSkidMarkDelta** deltas, int count)
{
	const int last = count - 1;
	CarSkidMarkDelta* const newest = deltas[last];
	unsigned int changed[5];
	for (int w = 0; w < 5; ++w)
	{
		changed[w] = newest->m_changed[w];
	}
	if (last > 0)
	{
		for (int d = last - 1; d >= 0; --d)
		{
			CarSkidMarkDelta* const older = deltas[d];
			for (int w = 0; w < 5; ++w)
			{
				older->m_changed[w] &= ~newest->m_reset[w];
			}
			for (int w = 0; w < 5; ++w)
			{
				older->m_reset[w] &= ~newest->m_reset[w];
			}
			for (int w = 0; w < 5; ++w)
			{
				changed[w] |= older->m_changed[w];
			}
		}
	}
	unsigned int* const info = m_pDrawInfo;
	for (unsigned int segment = NextBit(changed, 0); segment < kNumSegments; segment = NextBit(changed, segment + 1))
	{
		const unsigned int bit = 1u << (segment & 0x1F);
		const unsigned int word = segment >> 5;
		// the vertex range the deltas wrote
		const SkidSegmentState& newestState = newest->m_pStates[segment];
		const unsigned int newestChanged = newest->m_changed[word] & bit;
		// the same bit as a rotate for the older deltas and the write
		const unsigned int mask = _rotl(1, segment);
		int first = kMaxSegmentVertices;
		int lastIndex = -1;
		if (newestChanged != 0)
		{
			if (newestState.m_added != 0)
			{
				first = newestState.m_count - newestState.m_added;
				lastIndex = newestState.m_count - 1;
			}
		}
		// then the older ones
		for (int d = 0; d < last; ++d)
		{
			const CarSkidMarkDelta* const delta = deltas[d];
			if ((delta->m_changed[word] & mask) == 0)
			{
				continue;
			}
			const SkidSegmentState& state = delta->m_pStates[segment];
			if (state.m_added != 0)
			{
				if (state.m_count - state.m_added < first)
				{
					first = state.m_count - state.m_added;
				}
				if (lastIndex < state.m_count - 1)
				{
					lastIndex = state.m_count - 1;
				}
			}
		}
		if (first <= lastIndex)
		{
			SlVertexStream* const stream = m_streams[m_currentStream].Get();
			SlVertexStreamLockResult lock;
			lock.stride = stream->m_stride;
			stream->m_platform.Lock(context, (segment * kMaxSegmentVertices + first) * 2 * kStreamVertexSize,
				((lastIndex - first) + 1) * 2 * kStreamVertexSize, &lock);
			if (lock.data != 0)
			{
				unsigned int surface = info[segment] & 0xFF;
				for (int d = 0; d <= last; ++d)
				{
					const CarSkidMarkDelta* const delta = deltas[d];
					if ((delta->m_changed[word] & mask) == 0)
					{
						continue;
					}
					const SkidSegmentState& state = delta->m_pStates[segment];
					const SkidMarkVertex* source = &delta->m_pVertices[segment * kDeltaVertices];
					SkidStreamVertex* target = static_cast<SkidStreamVertex*>(lock.data) + ((state.m_count - state.m_added) - first) * 2;
					for (unsigned int v = state.m_added; v != 0; --v)
					{
						// white with the vertex alpha
						const SlColourRGBA colour(0xFF, 0xFF, 0xFF, source->m_alpha);
						// the inner vertex then the outer one: the point, the colour, the normal, the
						// direction across, then u and v
						SkidStreamVertex& inner = target[0];
						SkidStreamVertex& outer = target[1];
						for (int c = 0; c < 3; ++c)
						{
							inner.m_point[c] = source->m_inner[c];
							outer.m_point[c] = source->m_outer[c];
						}
						inner.m_colour = colour.m_packed;
						outer.m_colour = colour.m_packed;
						for (int h = 0; h < 4; ++h)
						{
							inner.m_normal[h] = source->m_normal[h];
							outer.m_normal[h] = source->m_normal[h];
							inner.m_across[h] = source->m_across[h];
							outer.m_across[h] = source->m_across[h];
						}
						inner.m_texCoord[0] = 0x3C00;   // 1.0 (half)
						inner.m_texCoord[1] = source->m_u;
						outer.m_texCoord[0] = 0;
						outer.m_texCoord[1] = source->m_u;
						surface = source->m_surface;
						++source;
						target += 2;
					}
					info[segment] = surface | (static_cast<unsigned int>(state.m_decay) << 8) | (static_cast<unsigned int>(state.m_count) << 16);
					if (state.m_count >= 2)
					{
						m_drawn[word] |= mask;
					}
					else
					{
						m_drawn[word] &= ~mask;
					}
				}
				stream->m_platform.Unlock(context);
			}
		}
		else
		{
			// no new vertices: only the latest state that changed counts
			const CarSkidMarkDelta* latest = 0;
			if (newestChanged != 0)
			{
				latest = newest;
			}
			else
			{
				for (int d = last - 1; d >= 0; --d)
				{
					if ((deltas[d]->m_changed[word] & bit) != 0)
					{
						latest = deltas[d];
						break;
					}
				}
			}
			if (latest != 0)
			{
				const SkidSegmentState& latestState = latest->m_pStates[segment];
				info[segment] = (info[segment] & 0xFF) | (static_cast<unsigned int>(latestState.m_decay) << 8) | (static_cast<unsigned int>(latestState.m_count) << 16);
				if (latestState.m_count >= 2)
				{
					m_drawn[word] |= bit;
				}
				else
				{
					m_drawn[word] &= ~bit;
				}
			}
		}
	}
}

// The marks' scene entity (drawn by this node, in pass 4 with the flags it needs) made and kept;
// the node is not to be saved (flag 0x100 cleared).
int CarSkidMarks::OnCreateObjects()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	m_sceneTask = SlSceneRef<SeSceneManagerTask>(SeSceneManagerTask::Create().Get());
	m_sceneTask.Get()->m_pNode = this;
	m_sceneTask.Get()->SetLayerMask(SlSceneLayer_Views | SlSceneLayer_Camera);
	m_sceneTask.Get()->SetWindowMask(SlSceneLayer_AllViews | SlSceneLayer_ViewsExtra);
	m_sceneTask.Get()->SetDrawFlags(SlSceneLayer_Views | SlSceneLayer_Camera);
	m_sceneTask.Get()->m_passFlags = SlScenePass_Translucent;
	SeSceneManagerTask* const entity = m_sceneTask.Get();
	entity->m_sortKey = -111;
	entity->m_sortKey2 = -1;
	return 1;
}

// the destructor: the sealed deltas back to the pool, the pool's buffers and the interfaces freed,
// the pool shut down, then the streams, declaration and entity let go
CarSkidMarks::~CarSkidMarks()
{
	for (unsigned int i = 0; i < 2; ++i)
	{
		CarSkidMarkDelta*& sealed = m_pSealed[i];
		if (sealed != 0)
		{
			CarSkidMarkDelta* const released = sealed;
			sealed = 0;
			m_slots.ReleaseBit(released->m_slot);
		}
	}
	g_TyreMarkPool.m_pReturned = 0;
	g_TyreMarkPool.m_pSegments = 0;
	g_TyreMarkPool.m_pFree = 0;
	g_TyreMarkPool.m_numFree = 0;
	g_TyreMarkPool.m_numSegments = 0;
	delete[] m_pInterfaces;
	m_pInterfaces = 0;
	operator delete[](m_pDrawInfo);
	m_pDrawInfo = 0;
	delete[] m_pStateBuffer;
	m_pStateBuffer = 0;
	m_pStates = 0;
	delete[] m_pSampleBuffer;
	m_pSampleBuffer = 0;
	delete[] m_pDeltas;
	m_pDeltas = 0;
	delete[] m_pVertices;
	m_pVertices = 0;
	if (CarSkidMarks::ms_pInstance == this)
	{
		CarSkidMarks::ms_pInstance = 0;
	}
}

// The delta OnRender sealed reaches the render thread: it goes with the previous one into the next
// vertex stream (a stream is two frames behind), and the older of the two goes back to the pool.
void CarSkidMarks::ReceivedNewDeltaBuffer(SlRenderContext& context, CarSkidMarkDelta* delta)
{
	m_pSealed[1] = delta;
	CarSkidMarkDelta* deltas[2];
	int count = 0;
	if (m_pSealed[0] != 0)
	{
		deltas[0] = m_pSealed[0];
		count = 1;
	}
	if (m_pSealed[1] != 0)
	{
		deltas[count] = m_pSealed[1];
		++count;
	}
	++m_currentStream;
	if (m_currentStream >= 2)
	{
		m_currentStream = 0;
	}
	RefreshVertexStream(context, deltas, count);
	CarSkidMarkDelta* const released = m_pSealed[0];
	m_pSealed[0] = m_pSealed[1];
	m_pSealed[1] = 0;
	if (released != 0)
	{
		m_slots.ReleaseBit(released->m_slot);
	}
}

// the scene object (the scene manager task), referenced
SlSceneRef<SlSceneObject> CarSkidMarks::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject>(m_sceneTask);
}

void CarSkidMarks::SealedBuffer(SlRenderContext& context, void* data)
{
	const int slot = *static_cast<const int*>(data);
	if (slot >= 0)
	{
		ReceivedNewDeltaBuffer(context, m_pDeltas + slot);
	}
}

SE_RTTI* SeInstanceNode::GetSE_RTTI() const
{
	return &SeInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceNode::GetSE_RTTIPtr() const
{
	return &SeInstanceNode::m_SE_RTTI;
}

void CarSkidMarks::OnRemovedFromGraph()
{
	if (!(g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
	{
		SlRenderer::AddRenderTask(this, &CarSkidMarks::OnRemoveFromSceneManagerTask, 0, 0);
	}
}

void CarSkidMarks::OnAddedToGraph()
{
	if (!(g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
	{
		SeGraphNode::OnAddedToGraph();
		SlRenderer::AddRenderTask(this, &CarSkidMarks::OnAddToSceneManagerTask, 0, 0);
	}
}

// the render resources let go before the node is deleted (the materials' fades forgotten)
void CarSkidMarks::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_declaration.Reset();
	m_indices.Reset();
	m_ready = 0;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_materials[i].m_material.Reset();
		m_materials[i].m_decay = 0xFFFFFFFF;
	}
	for (unsigned int i = 0; i < 2; ++i)
	{
		m_streams[i].Reset();
		m_primitives[i].Reset();
	}
}

// The marks made: 150 segments with their interfaces (in the tyre marks pool, linked in order),
// the state and sample buffers, four deltas over them (the first three with their state and
// vertex parts carved from the buffers, the slot pool of four), the vertex records, the five
// material slots and the draw info; the node registers with the scene manager's root.
CarSkidMarks::CarSkidMarks(bool)
{
	m_ready = 0;
	m_sealedDeltas = 0;  // not in the original
	kMaxSegmentVertices = 64 * CarSkidMarks_PointsPerTick();  // not in the original (above)
	kVerticesPerSegment = kMaxSegmentVertices * 2;
	kDeltaVertices = 2 * CarSkidMarks_PointsPerTick();
	m_hasMarks = kNumSegments;
	for (unsigned int w = 0; w < 5; ++w)
	{
		m_drawn[w] = 0;
	}
	m_currentStream = 0;
	unsigned int* const info = new (32) unsigned int[kNumSegments];
	m_pDrawInfo = info;
	memset(info, 0, kNumSegments * sizeof(unsigned int));
	for (unsigned int i = 0; i < 5; ++i)
	{
		SkidMaterialSlot& slot = m_materials[i];
		slot.m_material.Reset();
		slot.m_decay = 0xFFFFFFFF;
		slot.m_colourBuffer = -1;
		slot.m_colourOffset = 0;
		slot.m_colourIsFloat = 1;
	}
	unsigned int numStates = (kNumDeltas + 1) * kNumSegments;
	SkidSegmentState* const states = new (32) SkidSegmentState[numStates];
	m_pStateBuffer = states;
	memset(states, 0, (kNumDeltas + 1) * kNumSegments * sizeof(SkidSegmentState));
	SlDebugPrintf(SlDebugLevel_Info, "size of CarSkidMarks::m_pStateBuffer == %dK", 2);
	unsigned int numSamples = kNumDeltas * kNumSegments * kDeltaVertices;
	m_pSampleBuffer = new (32) SkidMarkVertex[numSamples];
	SlDebugPrintf(SlDebugLevel_Info, "size of CarSkidMarks::m_pSampleBuffer == %dK", 51);
	m_pDeltas = new CarSkidMarkDelta[kNumDeltas];
	SlDebugPrintf(SlDebugLevel_Info, "size of CarSkidMarks::m_pAllDeltas == %dK", 0);
	m_pOpenDelta = 0;
	m_pSealed[0] = 0;
	m_pSealed[1] = 0;
	m_slots.Init(kNumDeltas, SlThBlockingBitDoler::kMode_Default);
	SkidSegmentState* state = m_pStateBuffer;
	SkidMarkVertex* vertices = m_pSampleBuffer;
	for (unsigned int d = 0; d < kNumDeltas; ++d)
	{
		m_pDeltas[d].m_pStates = state;
		m_pDeltas[d].m_pVertices = vertices;
		m_pDeltas[d].m_slot = d;
		state += kNumSegments;
		vertices += kNumSegments * kDeltaVertices;
	}
	m_pStates = state;
	unsigned int numVertices = kNumSegments;
	m_pVertices = new (16) SkidMarkVertex[numVertices];
	unsigned int numInterfaces = kNumSegments;
	CarSkidMarkInterface* const interfaces = new (16) CarSkidMarkInterface[numInterfaces];
	m_pInterfaces = interfaces;
	for (unsigned int i = 0; i < kNumSegments; ++i)
	{
		m_pInterfaces[i].m_pMarks = this;
		m_pInterfaces[i].m_segment = i;
	}
	// the pool's free list runs through the interfaces in order
	CarSkidMarkInterface* const segments = m_pInterfaces;
	g_TyreMarkPool.m_numFree = m_hasMarks;
	g_TyreMarkPool.m_pReturned = 0;
	g_TyreMarkPool.m_pSegments = segments;
	g_TyreMarkPool.m_pFree = segments;
	g_TyreMarkPool.m_numSegments = g_TyreMarkPool.m_numFree;
	if (static_cast<int>(g_TyreMarkPool.m_numFree) > 0)
	{
		CarSkidMarkInterface* const last = segments + g_TyreMarkPool.m_numFree - 1;
		last->m_pNext = 0;
		for (CarSkidMarkInterface* segment = segments; segment != last; ++segment)
		{
			segment->m_pNext = segment + 1;
		}
	}
	if (CarSkidMarks::ms_pInstance == 0)
	{
		CarSkidMarks::ms_pInstance = this;
	}
	if (m_hasMarks == 1)
	{
		m_hasMarks = 0;
	}
	g_CarTyreMarksPool_Usage = 0x8C0E;
	SePtr<SeGraphNode> root = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
	root->AddChildTail(SePtr<SeGraphNode>(this));
	OnCreateObjects();
}

int CarSkidMarks::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &CarSkidMarks::OnScheduledForDeletionTask, 0, 0);
	return SeInstanceNode::OnScheduledForDeletion();
}

// the vertex declaration: the position (three floats), the colour, the normal and the direction
// across (four halves each) and the texture coordinates (two halves)
void CarSkidMarks::CreateVertexDeclaration(SlRenderContext& context)
{
	if (m_declaration.Get() != 0)
	{
		return;
	}
	m_declaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_declaration->SetNumElements(context, 5);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour);
	elements[2].Set(0, 16, SlVertexElementType_Half, 4, SlVertexElementUsage_Normal);
	elements[3].Set(0, 24, SlVertexElementType_Half, 4, SlVertexElementUsage_Tangent);
	elements[4].Set(0, 32, SlVertexElementType_Half, 2, SlVertexElementUsage_TexCoord);
	m_declaration->Create(context);
}

// the two vertex streams (128 vertices (kVerticesPerSegment) of 0x24 bytes per segment) and their primitives (triangle
// strips over the shared indices)
void CarSkidMarks::CreateVertexBuffers(SlRenderContext& context)
{
	for (unsigned int i = 0; i < 2; ++i)
	{
		SlResPtr<SlVertexStream>& stream = m_streams[i];
		if (stream.Get() != 0)
		{
			continue;
		}
		SlVertexStreamCreationParams params;
		params.vertexCount = m_hasMarks * kVerticesPerSegment;
		params.stride = kStreamVertexSize;
		params.dynamic = 0;
		stream = SlVertexStream_Create();
		stream.Get()->Create(context, &params);
		SlDebugPrintf(SlDebugLevel_Info, "CarSkidMarks: vertex buffer size=%dK", static_cast<int>((params.vertexCount * params.stride) >> 10));
		SlPrimitiveCreationParams creation;
		creation.m_type = SlPrimitiveType_TriangleStrip;
		creation.m_baseVertex = 0;
		creation.m_minIndex = 0;
		creation.m_vertexCount = params.vertexCount;
		creation.m_startIndex = 0;
		creation.m_indexCount = params.vertexCount;
		creation.m_pass = 0;
		creation.m_material = SlResPtr<SlMaterial2>();
		creation.m_declaration = m_declaration;
		creation.m_streams[0] = stream;
		creation.m_indices = m_indices;
		SlResPtr<SlPrimitive>& primitive = m_primitives[i];
		primitive = SlPrimitive_Create();
		primitive.Get()->Create(context, &creation);
	}
}

// the index stream: 0..127 (a strip over one segment's vertices)
void CarSkidMarks::CreateIndexBuffer(SlRenderContext& context)
{
	if (m_indices.Get() != 0)
	{
		return;
	}
	SlIndexStreamCreationParams params;
	params.indexCount = kVerticesPerSegment;
	params.dynamic = 0;
	m_indices = SlIndexStream_Create();
	m_indices.Get()->Create(context, &params);
	SlIndexStreamLockResult lock;
	lock.indexSize = m_indices->m_indexSize;
	m_indices->m_platform.Lock(context, 0, 0, &lock);
	unsigned short* const data = static_cast<unsigned short*>(lock.data);
	for (unsigned int i = 0; i < kVerticesPerSegment; ++i)
	{
		data[i] = static_cast<unsigned short>(i);
	}
	m_indices->m_platform.Unlock(context);
	SlDebugPrintf(SlDebugLevel_Info, "CarSkidMarks: index buffer size=%dK", static_cast<int>((params.indexSize * params.indexCount) >> 10));
}

// A surface's material (once): the marks material (solid or faded) instanced with the surface's two
// textures and bound to the declaration; its gColourMul constant (a float4 or a half4 vector in a
// constant buffer, first element) is remembered for fading.
void CarSkidMarks::SetupMaterial(SlRenderContext& context, int index, unsigned int texture0, unsigned int texture1, unsigned int solid)
{
	SkidMaterialSlot& slot = m_materials[index];
	if (slot.m_material.Get() != 0)
	{
		return;
	}
	slot.m_colourBuffer = -1;
	const unsigned int materialHash = solid != 0 ? g_CarSkidMarks_MaterialSolid : g_CarSkidMarks_MaterialFaded;
	const SlResPtr<SlMaterial2> found = SlResourceDatabase::FindResourceByHash<SlMaterial2>(materialHash, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
	const SlResPtr<SlTexture> first = SlResourceDatabase::FindResourceByHash<SlTexture>(texture0, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
	const SlResPtr<SlTexture> second = SlResourceDatabase::FindResourceByHash<SlTexture>(texture1, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
	if (found.Get() == 0 || first.Get() == 0 || second.Get() == 0)
	{
		return;
	}
	SlResPtr<SlMaterial2>& material = slot.m_material;
	material = SlMaterial2_Allocate();
	material.Get()->Instance(context, found);
	material.Get()->SetTexture(context, 0, &first);
	material.Get()->SetTexture(context, 1, &second);
	const SlResPtr<SlMaterialBinding> binding = SlMaterialBinding_Create();
	binding.Get()->Create(context, material.Get()->GetShader(context), m_declaration);
	material.Get()->SetBinding(context, binding);
	unsigned int buffer = 0;
	const SlShaderConstantDesc* const member = material.Get()->FindBufferMember(context, SlStringIdHash<11>::Calc("gColourMul", kFnvOffsetBasis), &buffer);
	if (member != 0 && member->m_class == 1 && member->m_columns == 4
		&& (member->m_type == 0 || member->m_type == 1) && member->m_arraySize == 0)
	{
		slot.m_colourBuffer = static_cast<int>(buffer);
		slot.m_colourOffset = member->m_componentSize * 3 + member->m_offset;
		slot.m_colourIsFloat = member->m_type == 0;
	}
}

// with marks to draw it builds the vertex declaration, index and vertex buffers and the four surface materials (the
// texture / material hash pairs for road, then the slots 1, 2, 3 in the order the code sets them up); the marks are
// ready when all four materials, both index pieces and both vertex streams exist. Without marks it is simply marked
// ready.
void CarSkidMarks::CreateMaterialsOnLoad(SlRenderContext& context, void*)
{
	if (m_ready != 0)
	{
		return;
	}
	if (static_cast<int>(m_hasMarks) == 0)
	{
		m_ready = 1;
		return;
	}
	CreateVertexDeclaration(context);
	CreateIndexBuffer(context);
	CreateVertexBuffers(context);
	SetupMaterial(context, 0, g_CarSkidMarks_Diffuse0, g_CarSkidMarks_Normal0, 0);
	SetupMaterial(context, 1, g_CarSkidMarks_Diffuse1, g_CarSkidMarks_Normal1, 0);
	SetupMaterial(context, 2, g_CarSkidMarks_Diffuse2, g_CarSkidMarks_Normal2, 0);
	SetupMaterial(context, 3, g_CarSkidMarks_Diffuse3, g_CarSkidMarks_Normal3, 0);
	unsigned int ready = m_materials[0].m_material.Get() != 0 ? 1u : 0u;
	for (int i = 1; i < 4; ++i)
	{
		if (m_materials[i].m_material.Get() == 0)
		{
			ready = 0;
		}
	}
	m_ready = ready & ((m_indices.Get() != 0 && m_declaration.Get() != 0) ? 1u : 0u);
	if (m_streams[0].Get() == 0)
	{
		m_ready = 0;
	}
	if (m_streams[1].Get() == 0)
	{
		m_ready = 0;
	}
}

SeManagerBase* SeInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// A tyre mark segment's destructor has nothing to do.
CarTyreMarkSegment::~CarTyreMarkSegment()
{
}

// The marks drawn (not in the no-marks mode): at the origin, alpha blended without depth writes;
// each segment with two or more vertices as a strip of its vertices with its surface's material
// faded by its decay (gColourMul = 1 - decay / 256, set when the fade changes).
void CarSkidMarks::OnSceneManager_Task(SlRenderContext& context, const SlSimdMath::SlMatrix4&, unsigned int pass)
{
	if ((g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
	{
		return;
	}
	SlModelLibrary::SetWorldMatrix(context, g_SlMatrix4_Identity);
	const unsigned int* const drawn = m_drawn;
	unsigned int segment = NextBit(drawn, 0);
	if (segment >= kNumSegments)
	{
		return;
	}
	if (m_ready == 0)
	{
		CreateMaterialsOnLoad(context, 0);
		if (m_ready == 0)
		{
			segment = kNumSegments;
		}
	}
	SlRenderState state;
	state.m_bits.m_blendEnable = SlRenderStateBlendEnable_Target0;
	state.m_bits2.m_blendEnable = 0;
	state.m_bits.m_srcBlend = SlBlendFactor_SrcAlpha;
	state.m_bits2.m_srcBlend = 0;
	state.m_bits.m_destBlend = SlBlendFactor_InvSrcAlpha;
	state.m_bits2.m_destBlend = 0;
	state.m_bits.m_blendOp = SlBlendOp_Add;
	state.m_bits2.m_blendOp = 0;
	state.m_bits.m_depthEnable = 1;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_bits.m_cullEnable = 0;
	state.m_bits2.m_cullEnable = 0;
	state.m_bits.m_cullCounterClockwise = 0;
	state.m_bits2.m_cullCounterClockwise = 0;
	state.m_bits.m_stencilEnable = 0;
	state.m_bits2.m_stencilEnable = 0;
	state.m_masks[0] = SlRenderStateMask0_Blend | SlRenderStateMask0_DepthEnable | SlRenderStateMask0_DepthWriteEnable | SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	state.m_masks[2] = SlRenderStateMask2_StencilEnable;
	SlRenderStateManager::PushState(context, state, 0);
	SlMaterial2* current = 0;
	for (; segment < kNumSegments; segment = NextBit(drawn, segment + 1))
	{
		const unsigned int info = m_pDrawInfo[segment];
		SkidMaterialSlot& slot = m_materials[info & 0xFF];
		SlMaterial2* const material = slot.m_material.Get();
		const unsigned int decay = (info >> 8) & 0xFF;
		if (decay != slot.m_decay && slot.m_colourBuffer >= 0)
		{
			slot.m_decay = decay;
			if (current == material)
			{
				material->Unset(context);
				current = 0;
			}
			const unsigned int bufferIndex = static_cast<unsigned int>(slot.m_colourBuffer);
			SlConstantBuffer* const buffer = bufferIndex < 8 ? material->m_pConstantBuffers[bufferIndex] : 0;
			char* const data = buffer != 0 ? reinterpret_cast<char*>(buffer->Lock(context)) : 0;
			const float fade = 1.0f - static_cast<float>(decay) * 0.00390625f;
			if (slot.m_colourIsFloat == 0)
			{
				*reinterpret_cast<unsigned short*>(data + slot.m_colourOffset) = half(fade).m_bits;
			}
			else
			{
				*reinterpret_cast<float*>(data + slot.m_colourOffset) = fade;
			}
			if (buffer != 0)
			{
				buffer->Unlock();
			}
		}
		if (material != current)
		{
			if (current != 0)
			{
				current->Unset(context);
			}
			current = material;
			material->Set(context, pass, 0);
		}
		SlPrimitive* const primitive = m_primitives[m_currentStream].Get();
		const unsigned int vertices = (info >> 16) * 2;
		primitive->m_baseVertex = segment * kVerticesPerSegment;
		primitive->m_vertexCount = vertices;
		primitive->m_indexCount = vertices;
		primitive->m_minIndex = 0;
		primitive->m_startIndex = 0;
		primitive->m_platform.CalcNumPrims();
		primitive->Draw(context);
	}
	if (current != 0)
	{
		current->Unset(context);
	}
	SlRenderStateManager::PopState(context, 1);
}

void CarSkidMarks::OnActivateRender()
{
	if (!(g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
	{
		SlRenderer::AddRenderTask(this, &CarSkidMarks::CreateMaterialsOnLoad, 0, 0);
	}
}

// the render-thread task OnRender queues: the live skid marks build their materials
void CarSkidMarks::LateInit(SlRenderContext& context, void* data)
{
	if (ms_pInstance != 0)
	{
		ms_pInstance->CreateMaterialsOnLoad(context, data);
	}
}

// before the streams exist the render thread is asked to make them; afterwards the marks decay
// and the delta filled this frame is sealed and handed over
void CarSkidMarks::OnRender()
{
	if (m_ready == 0)
	{
		if (m_hasMarks != 0 && !(g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
		{
			SlRenderer::QueueFunctionTask(&CarSkidMarks::LateInit, 0, 0);
		}
		return;
	}
	if ((g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer) || (SeWindowManager::ms_pActiveWindow->m_flags & kWindowFlag_NoMarks) != 0)
	{
		return;
	}
	g_TyreMarkPool.Decay();
	int delta = -1;
	const CarSkidMarkDelta* const open = m_pOpenDelta;
	if (open != 0)
	{
		delta = open->m_slot;
		m_pOpenDelta = 0;
		++m_sealedDeltas;  // not in the original
	}
	SlRenderer::AddRenderTask(this, &CarSkidMarks::SealedBuffer, &delta, sizeof(delta));
}
