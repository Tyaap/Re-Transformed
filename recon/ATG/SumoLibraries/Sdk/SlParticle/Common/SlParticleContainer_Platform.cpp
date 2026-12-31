#include "SlParticleContainer_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticleSystem.h"
#include "SlParticleContainer.h"
#include "SlParticleStyle.h"
#include "SlParticleUtils.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlInterlockedS32.h"
#include "SlParticleEmitter.h"
#include "SlParticleStyleTypes.h"
#include "SlParticle_Platform.h"
#include "SlParticle.h"
#include <math.h>
#include <windows.h>
#include <xmmintrin.h>
#include <string.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	typedef SlSimdMath::SlVector4 Vec4;

	const float kBoundsEmpty = SL_F32_AABB_MAX;

	typedef SlParticleContainerTaskData SpriteTaskData;

	const unsigned int kStreamsCarried = 8;
}

const float SlParticleTable::ms_SinTable[1024] =
{
	#include "SlParticleSinTable.inl"
}; // 0x009F1300
const float SlParticleTable::ms_CosTable[1024] =
{
	#include "SlParticleCosTable.inl"
}; // 0x009F2300

// each spawn event given the particle slots that fit (data: the container)
unsigned int SLP::SpawnEventReserveAll_ThreadFunc(void* data)
{
	SlParticleContainer* const container = static_cast<SlParticleContainer*>(data);
	for (unsigned int i = 0; i < container->m_events.m_used; ++i)
	{
		SlParticleSpawnEvent& event = container->m_events.m_pData[i];
		SlParticleContainerBuffer& buffer = container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
		if (buffer.m_streams[kStream_Age] != 0)
		{
			const unsigned int first = buffer.m_count + buffer.m_spawned;
			unsigned int granted = buffer.m_capacity - first;
			if (event.m_requested < granted)
			{
				granted = event.m_requested;
			}
			event.m_first = first;
			buffer.m_spawned += granted;
			event.m_granted = granted;
		}
	}
	return 0;
}

unsigned int SLP::ContainerUpdate_Sprite_ThreadFunc_Platform(void* data)
{
	const SpriteTaskData& task = *static_cast<const SpriteTaskData*>(data);
	SlParticleContainer* const container = task.m_pContainer;
	unsigned int random = task.m_random;
	const SlParticleStyle* const style = container->m_pStyle;
	const SlParticleStyleParams& params = style->m_params;
	const LONG index = SlParticle::ms_ContainerWriteBuffer.Get();
	SlParticleContainerBuffer& buffer = container->m_buffers[index];
	const LONG previousIndex = SlParticle::ms_ContainerWriteBuffer.Get() ^ 1;
	const SlParticleContainerBuffer& previous = container->m_buffers[previousIndex];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	const unsigned int count = buffer.m_count;
	const unsigned int bytes = count * sizeof(Vec4);
	const float dt = container->m_dt;
	const Vec4& dtv = container->m_dtSplat;
	const SlSimdMath::SlVec ageStep(dt, 0.0f, 1.0f, 0.0f);
	for (unsigned int i = 0; i < count; ++i)
	{
		(SlSimdMath::SlVec(previous.m_streams[kStream_Age][i]) + ageStep).Store(buffer.m_streams[kStream_Age][i]);
	}
	const float drag = params.m_acceleration;
	if (drag == 0.0f)
	{
		memcpy(buffer.m_streams[kStream_Velocity], previous.m_streams[kStream_Velocity], bytes);
	}
	else
	{
		const SlSimdMath::SlVec factor = SlSimdMath::SlVec(drag, drag, drag, 0.0f) * SlSimdMath::SlVec(dtv);
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlSimdMath::SlVec v(previous.m_streams[kStream_Velocity][i]);
			(factor * v + v).Store(buffer.m_streams[kStream_Velocity][i]);
		}
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		(SlSimdMath::SlVec(buffer.m_streams[kStream_Velocity][i]) * SlSimdMath::SlVec(dtv) +
			SlSimdMath::SlVec(previous.m_streams[kStream_Position][i])).Store(buffer.m_streams[kStream_Position][i]);
	}
	const float growth = params.m_scalePerSecond;
	if (growth == 0.0f)
	{
		memcpy(buffer.m_streams[kStream_Size], previous.m_streams[kStream_Size], bytes);
	}
	else
	{
		for (unsigned int i = 0; i < count; ++i)
		{
			(SlSimdMath::SlVec::Splat(growth) * SlSimdMath::SlVec(dtv) + SlSimdMath::SlVec(previous.m_streams[kStream_Size][i])).Store(buffer.m_streams[kStream_Size][i]);
		}
	}
	memcpy(buffer.m_streams[kStream_Colour], previous.m_streams[kStream_Colour], bytes);
	Vec4* const rects = buffer.m_streams[kStream_TexRect];
	const Vec4* const ages = buffer.m_streams[kStream_Age];
	switch (params.m_uvMode)
	{
	case SlParticleUVMode_Static:
	case SlParticleUVMode_Random:
		memcpy(rects, previous.m_streams[kStream_TexRect], bytes);
		break;
	case SlParticleUVMode_PerFrameRandom:
	{
		const unsigned int frames = params.m_numTilesY * params.m_numTilesX;
		if (frames != 0)
		{
			const float width = 1.0f / params.m_numTilesX;
			const float height = 1.0f / params.m_numTilesY;
			const SlSimdMath::SlVec tileSize(width, height, width, height);
			const SlSimdMath::SlVec tilesOffset(params.m_uvTilesRect.X(), params.m_uvTilesRect.Y(), 0.0f, 0.0f);
			const SlSimdMath::SlVec tilesSize(params.m_uvTilesRect.Z(), params.m_uvTilesRect.W(), params.m_uvTilesRect.Z(), params.m_uvTilesRect.W());
			for (unsigned int i = 0; i < count; ++i)
			{
				const unsigned int frame = SlParticleTable::ms_RandomTableInt[random & 0x1FF] % frames;
				++random;
				(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
					tileSize * tilesSize + tilesOffset).Store(rects[i]);
			}
		}
		break;
	}
	case SlParticleUVMode_Lifetime:
	{
		const unsigned int frames = params.m_numTilesY * params.m_numTilesX;
		if (frames != 0 && params.m_tileAnimDuration > 0.0f)
		{
			const float inverseLength = 1.0f / params.m_tileAnimDuration;
			const float width = 1.0f / params.m_numTilesX;
			const float height = 1.0f / params.m_numTilesY;
			const SlSimdMath::SlVec tileSize(width, height, width, height);
			const SlSimdMath::SlVec tilesOffset(params.m_uvTilesRect.X(), params.m_uvTilesRect.Y(), 0.0f, 0.0f);
			const SlSimdMath::SlVec tilesSize(params.m_uvTilesRect.Z(), params.m_uvTilesRect.W(), params.m_uvTilesRect.Z(), params.m_uvTilesRect.W());
			const float last = static_cast<float>(frames) - 0.1f;
			if (params.m_tileAnimTimeAsLifetime)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() / ages[i].Y() * inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const unsigned int frame = static_cast<unsigned int>(t * last * static_cast<float>(params.m_numTileAnimLoops)) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
			else
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() * inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const unsigned int frame = static_cast<unsigned int>(t * last * static_cast<float>(params.m_numTileAnimLoops)) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
		}
		break;
	}
	case SlParticleUVMode_Bounce:
	{
		const unsigned int frames = params.m_numTilesY * params.m_numTilesX;
		if (frames != 0)
		{
			const float inverseLength = 1.0f / params.m_tileAnimDuration;
			const float width = 1.0f / params.m_numTilesX;
			const float height = 1.0f / params.m_numTilesY;
			const SlSimdMath::SlVec tileSize(width, height, width, height);
			const SlSimdMath::SlVec tilesOffset(params.m_uvTilesRect.X(), params.m_uvTilesRect.Y(), 0.0f, 0.0f);
			const SlSimdMath::SlVec tilesSize(params.m_uvTilesRect.Z(), params.m_uvTilesRect.W(), params.m_uvTilesRect.Z(), params.m_uvTilesRect.W());
			const float last = static_cast<float>(frames) - 0.1f;
			if (params.m_tileAnimTimeAsLifetime)
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() / ages[i].Y() - params.m_tileAnimStart;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					t *= inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float phase = static_cast<float>(fmod(static_cast<float>(params.m_numTileAnimLoops) * t, 1.0f));
					const float wave = 1.0f - fabsf((phase + phase) - 1.0f);
					const unsigned int frame = static_cast<unsigned int>(wave * last) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
			else
			{
				for (unsigned int i = 0; i < count; ++i)
				{
					float t = ages[i].X() - params.m_tileAnimStart;
					if (t < 0.0f)
					{
						t = 0.0f;
					}
					t *= inverseLength;
					if (t > 1.0f)
					{
						t = 1.0f;
					}
					const float phase = static_cast<float>(fmod(static_cast<float>(params.m_numTileAnimLoops) * t, 1.0f));
					const float wave = 1.0f - fabsf((phase + phase) - 1.0f);
					const unsigned int frame = static_cast<unsigned int>(wave * last) % frames;
					(SlSimdMath::SlVec(static_cast<float>(frame % params.m_numTilesX), static_cast<float>(frame / params.m_numTilesX), 1.0f, 1.0f) *
						tileSize * tilesSize + tilesOffset).Store(rects[i]);
				}
			}
		}
		break;
	}
	default:
		break;
	}
	if (style->m_pColourRamp == 0 && params.m_alphaMode == SlParticleFadeMode_None)
	{
		memcpy(buffer.m_streams[kStream_ColourScale], previous.m_streams[kStream_ColourScale], bytes);
	}
	else
	{
		for (unsigned int i = 0; i < count; ++i)
		{
			SlSimdMath::SlVec(SlSimdMath::cOne).Store(buffer.m_streams[kStream_ColourScale][i]);
		}
	}
	if (style->m_pScaleRamp == 0 && params.m_scaleMode == SlParticleFadeMode_None)
	{
		memcpy(buffer.m_streams[kStream_Scale], previous.m_streams[kStream_Scale], bytes);
	}
	else
	{
		for (unsigned int i = 0; i < count; ++i)
		{
			SlSimdMath::SlVec(SlSimdMath::cOne).Store(buffer.m_streams[kStream_Scale][i]);
		}
	}
	SLP::PerformScaleAndAlphaFade(*style, buffer, 0, count);
	SLP::PerformScaleAndAlphaNoise(*style, buffer, 0, count);
	SLP::PerformScaleAndAlphaRamps(*style, buffer, 0, count);
	unsigned int live = count;
	unsigned int i = 0;
	while (i < live)
	{
		const Vec4& age = buffer.m_streams[kStream_Age][i];
		if (age.X() > age.Y())
		{
			SlInstanceParticleEmitter* const deathEmitter = container->m_pEmitter;
			if (deathEmitter != 0)
			{
				// the death emitter fires where the particle was, facing its velocity
				const SlSimdMath::SlVec forward = SlSimdMath::Normalise3(SlSimdMath::SetW(SlSimdMath::SlVec(buffer.m_streams[kStream_Velocity][i]),
					SlSimdMath::SlVec(g_SlVector4_Zero)));
				const SlSimdMath::SlVec right = SlSimdMath::Normalise3(SlSimdMath::Cross3(forward, SlSimdMath::SlVec(g_SlVector4_YAxis)));
				SlSimdMath::SlMatrix4 world;
				right.Store(world.row[0]);
				SlSimdMath::Cross3(right, forward).Store(world.row[1]);
				forward.Store(world.row[2]);
				SlSimdMath::SetW(SlSimdMath::SlVec(buffer.m_streams[kStream_Position][i]), SlSimdMath::SlVec(SlSimdMath::cOne)).Store(world.row[3]);
				const int spawn = static_cast<int>(deathEmitter->m_pDefinition->m_timingParams.m_fSpawnRate);
				deathEmitter->m_pStyle->AddSpawnEvent(static_cast<unsigned int>(spawn), deathEmitter, world, world, dt);
			}
			--live;
			for (unsigned int stream = 0; stream < kStreamsCarried; ++stream)
			{
				buffer.m_streams[stream][i] = buffer.m_streams[stream][live];
			}
		}
		else
		{
			++i;
		}
	}
	buffer.m_count = live;
	return 0;
}

// the sprites' corner vectors from their size, scale and rotation (data: the container)
unsigned int SLP::RenderPrepare_Sprite_ThreadFunc_Platform(void* data)
{
	SlParticleContainerBuffer& buffer = static_cast<SlParticleContainer*>(data)->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	const Vec4* const positions = buffer.m_streams[kStream_Position];
	const Vec4* const scales = buffer.m_streams[kStream_Scale];
	const Vec4* const sizes = buffer.m_streams[kStream_Size];
	Vec4* const cornersX = buffer.m_streams[kStream_CornerX];
	Vec4* const cornersY = buffer.m_streams[kStream_CornerY];
	for (unsigned int i = 0; i < buffer.m_count; ++i)
	{
		const unsigned int angle = static_cast<unsigned int>(static_cast<int>(positions[i].W() * 1024.0f)) & 0x3FF;
		const float sine = SlParticleTable::ms_SinTable[angle];
		const float cosine = SlParticleTable::ms_CosTable[angle];
		__declspec(align(16)) Vec4 half;
		(SlSimdMath::SlVec(sizes[i]) * SlSimdMath::SlVec(scales[i]) * SlSimdMath::SlVec(SlSimdMath::cHalf)).Store(half);
		const float halfX = half.X();
		const float halfY = half.Y();
		SlSimdMath::SlVec(cosine * halfX, -sine * halfX, 0.0f, 0.0f).Store(cornersX[i]);
		SlSimdMath::SlVec(halfY * sine, cosine * halfY, 0.0f, 0.0f).Store(cornersY[i]);
	}
	return 0;
}

// the spawned particles made live and the bounds of the live ones (data: the container); 1 when
// the container has no buffers
unsigned int SLP::ContainerOnUpdateEnd_ThreadTask(void* data)
{
	SlParticleContainer* const container = static_cast<SlParticleContainer*>(data);
	SlParticleContainerBuffer& buffer = container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
	if (buffer.m_streams[kStream_Age] == 0)
	{
		return 1;
	}
	buffer.m_count += buffer.m_spawned;
	buffer.m_spawned = 0;
	using namespace SlSimdMath;
	buffer.m_min = SlVec::Splat(kBoundsEmpty);
	SlVec maximum = SlVec::Splat(-kBoundsEmpty);
	buffer.m_max = maximum;
	const SlParticleStyle* const style = container->m_pStyle;
	const SlVec half = Abs(SlVec(style->m_scaleRandom)) + SlVec(style->m_scale) * SlVec(cHalf);
	const Vec4* const end = buffer.m_streams[kStream_Position] + buffer.m_count;
	for (const Vec4* p = buffer.m_streams[kStream_Position]; p != end; ++p)
	{
		const SlVec high = SetW(SlVec(*p) + half, SlVec(g_SlVector4_One));
		buffer.m_min = Min(SlVec(buffer.m_min), high);
		maximum = Max(maximum, high);
		buffer.m_max = maximum;
		const SlVec low = SetW(SlVec(*p) - half, SlVec(g_SlVector4_One));
		buffer.m_min = Min(SlVec(buffer.m_min), low);
		maximum = Max(maximum, low);
		buffer.m_max = maximum;
	}
	return 0;
}

// a system's bounds from its containers' (data: the system)
unsigned int SLP::ParticleSystemUpdateAABB(void* data)
{
	using namespace SlSimdMath;
	SlInstanceParticleSystem* const system = static_cast<SlInstanceParticleSystem*>(data);
	SlAABB_MinMax& reset = system->m_bounds[SlParticle::ms_ContainerWriteBuffer.Get()];
	reset.m_min = SlVec::Splat(kBoundsEmpty);
	reset.m_max = SlVec::Splat(-kBoundsEmpty);
	volatile LONG& count = system->m_semaphore.m_count;
	if (InterlockedDecrement(&count) < 0 && WaitForSingleObject(system->m_semaphore.m_hSemaphore, INFINITE) != WAIT_OBJECT_0)
	{
		InterlockedIncrement(&count);
	}
	for (unsigned int i = 0; i < system->m_containers.m_uCount; ++i)
	{
		const SlParticleContainer* const container = static_cast<const SlParticleContainer*>(system->m_containers.m_ppData[i]);
		const SlParticleContainerBuffer& buffer = container->m_buffers[SlParticle::ms_ContainerWriteBuffer.Get()];
		SlAABB_MinMax& bounds = system->m_bounds[SlParticle::ms_ContainerWriteBuffer.Get()];
		bounds.m_min = Min(SlVec(buffer.m_min), SlVec(bounds.m_min));
		bounds.m_max = Max(SlVec(buffer.m_max), SlVec(bounds.m_max));
	}
	const LONG maximumCount = system->m_semaphore.m_max;
	LONG value;
	do
	{
		value = InterlockedExchangeAdd(&count, 0);
		if (static_cast<unsigned long>(maximumCount - value) < 1)
		{
			return 0;
		}
	} while (InterlockedCompareExchange(&count, value + 1, value) != value);
	if (value + 1 < 1)
	{
		ReleaseSemaphore(system->m_semaphore.m_hSemaphore, 1, 0);
	}
	return 0;
}
