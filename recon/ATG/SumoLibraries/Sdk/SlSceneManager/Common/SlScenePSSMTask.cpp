#include "SlMaths/Common/SlSimd.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneModel.h"
#include "SlScenePSSMTask.h"
#include "SlSceneManager/PcDx9/SlScenePSSMTask_Platform.h"
#include "SlSceneTask.h"
#include "SlSceneSphereTree.h"
#include "SlSceneSortList.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlSceneManager.h"
#include "SlSceneLight.h"
#include "SlMaths/Common/SlMatrixStack.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager.inl"
#include "SlCore/Common/SlDebug.h"
#include "GenHashTable_SceneManagerHashes.h"
#include <math.h>
#include <string.h>
#include <new>

namespace
{
	const unsigned int kMaxSplits = 4;
	const unsigned int kMaxInstances = 512;
	const unsigned int kShadowConstants = 7;                 // the constant buffer slot of the shadow constants

	// Not in the original: the materials that read the shadows themselves (water, glass, particles) are compiled for three
	// splits, so of four they get the first, third and fourth: the same detail nearby and the same reach as the mask.
	const unsigned int kMaterialSplits = 3;
	unsigned int GetMaterialSplit(unsigned int slot, unsigned int splits)
	{
		const unsigned int split = splits > kMaterialSplits && slot != 0 ? slot + splits - kMaterialSplits : slot;
		return split < splits ? split : splits - 1;
	}
}

unsigned int g_SlVector4_SignMask[4] = { 0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u };  // 0x00BC1B30
int g_SlScene_InstanceBatches;  // 0x00BC6A94
unsigned int g_GameModeHash;  // 0x00BCC530

unsigned int g_SlScenePSSMTask_statSize = 0;
unsigned int g_SlScenePSSMTask_statColumns = 0;
unsigned int g_SlScenePSSMTask_statRows = 0;
unsigned int g_SlScenePSSMTask_statSplits = 0;
float g_SlScenePSSMTask_statFarthest = 0.0f;
unsigned int SlScenePSSMTask::s_quality = 0;
unsigned int g_SlSceneShaders_statMade = 0;
unsigned int g_SlSceneShaders_statBroken = 0;

void SlScenePSSMTask::Invalidate()
{
	for (unsigned int i = 0; i < m_cascadeCount; ++i)
	{
		if (m_useWorldSphere[i] != 0)
		{
			m_splitDirty[i] = 1;
		}
	}
}

void SlScenePSSMTask::SetLightMatrix(const SlSimdMath::SlMatrix4& matrix)
{
	// compared word by word, the difference kept
	const unsigned int* const light = reinterpret_cast<const unsigned int*>(&m_lightSource);
	const unsigned int* const words = reinterpret_cast<const unsigned int*>(&matrix);
	int diff = 0;
	for (unsigned int i = 0; i < 16 && diff == 0; ++i)
	{
		diff = light[i] - words[i];
	}
	if (diff == 0)
	{
		return;
	}
	SlSimdMath::SlMatrixStack::PushUnitMatrix();
	const SlSimdMath::SlVector4 origin = SlSimdMath::SlVec(SlSimdMath::cZero);
	SlSimdMath::SlMatrixStack::LookAt(matrix.row[2], origin, matrix.row[1]);
	SlSimdMath::SlMatrixStack::GetMatrix(&m_lightMatrix);
	SlSimdMath::SlMatrixStack::PopMatrix();
	SlSimdMath::CopyMatrix(m_lightSource, matrix);
	m_worldSphere.m_sphere = g_SlVector4_Zero;
}

// The world sphere: every shadow caster within a million units of the origin merged into it
// (through RangeTestCallback); the splits that use it are marked dirty, and one game mode
// widens it.
void SlScenePSSMTask::EstimateWorldSphere(SlRenderContext&, SlSceneManager* manager)
{
	m_pSceneManager = manager;
	m_worldSphere.m_sphere = g_SlVector4_Zero;
	m_casterTop = -FLT_MAX;
	manager->m_pSphereTreeFactory->RangeTest(g_SlVector4_Zero,
		1000000.0f, this);
	for (unsigned int i = 0; i < kMaxSplits; ++i)
	{
		if (m_useWorldSphere[i] != 0)
		{
			m_splitDirty[i] = 1;
		}
	}
	float scale = 1.0f;
	const float radius = m_worldSphere.m_sphere.W();
	if (g_GameModeHash == HASH_goldenaxe)
	{
		if (m_maxCascades > 3)  // not in the original: the fourth split's
		{
			scale = 1.17f;
		}
		else if (m_splitDirty[1] != 0)
		{
			scale = 1.25f;
		}
		else if (m_splitDirty[2] != 0)
		{
			scale = 1.17f;
		}
	}
	m_worldSphere.m_sphere.W() = radius * scale;
}

// The splits (at most four) of a given size: the render state (depth writes, no colour, the
// clear), then the platform part's targets.
void SlScenePSSMTask::Init(SlRenderContext& context, unsigned int size, unsigned int splits)
{
	const unsigned int count = splits > kMaxSplits ? kMaxSplits : splits;
	m_cascadeCount = count;
	m_maxCascades = count;
	// not in the original (one column): the splits in a grid, two columns from two splits
	m_columns = count > 1 ? 2 : 1;
	m_rows = (count + m_columns - 1) / m_columns;
	// no colour writes for the deferred renderer
	const unsigned int colourWrites = SlRenderer_IsDeferredShading() != 0 ? 0 : 0xF;
	m_renderState.m_masks[1] |= SlRenderStateMask1_ColourWriteMask;
	m_renderState.m_bits2.m_colourWriteMask = 0;
	m_renderState.m_masks[0] |= SlRenderStateMask0_CullCounterClockwise | SlRenderStateMask0_CullEnable;
	m_renderState.m_bits2.m_cullCounterClockwise = 0;
	m_renderState.m_bits2.m_cullEnable = 0;
	m_renderState.m_bits.m_colourWriteMask = colourWrites;
	m_renderState.m_bits.m_cullCounterClockwise = 0;
	m_renderState.m_bits.m_cullEnable = 1;
	m_modelMask = SlScenePass_Opaque | SlScenePass_AlphaTest | SlScenePass_ForceForward;
	m_renderTarget.m_depthFlags = kDepthFlag_Write;
	if (SlRenderer_IsDeferredShading() == 0)
	{
		m_clear.m_colour[2] = 1.0f;
		m_clear.m_colour[1] = 0.0f;
		m_clear.m_colour[0] = 0.0f;
		m_clear.m_colour[3] = 0.0f;
		m_clear.m_flags = kClear_ColourMask | kClear_Depth;
		m_renderMode = 12;
	}
	else
	{
		m_clear.m_flags = kClear_Depth;
		m_renderMode = 10;
	}
	m_gatherFlags = 2;
	// not in the original: the split size the device and its memory allow, up to the size asked for
	m_size = m_platform.Init(context, size, m_columns, m_rows);
	g_SlScenePSSMTask_statSize = m_size;
	g_SlScenePSSMTask_statColumns = m_columns;
	g_SlScenePSSMTask_statRows = m_rows;
}

// Each split's sphere and matrices: its near and far distances (given, or blended between even
// and logarithmic steps), the sphere around that slice of the view frustum (or the world
// sphere), its centre snapped to the texel grid in light space, then the light's view from the
// extent away along its direction and an orthographic projection as wide as the sphere.
void SlScenePSSMTask::UpdateSplits(SlRenderContext&, SlSceneManager*)
{
	SlSceneCamera* const view = m_sceneCamera.Get();
	const SlResPtr<SlCamera> camera = view->m_pCamera;
	const float nearest = camera->m_near;
	const float farthest = m_farthest;
	// the half angles, rounded up to 1/64 radian, and the wider tangent (at least 1)
	const float halfY = camera->GetFovY() * 0.5f;
	const float fovX = camera->m_fovY;
	const float stepsY = halfY * 64.0f;
	const float halfFovY = static_cast<float>(ceil(stepsY)) * 0.015625f;
	const float halfX = fovX * 0.5f;
	const float stepsX = halfX * 64.0f;
	const float halfFovX = static_cast<float>(ceil(stepsX)) * 0.015625f;
	const float spreadY = tanf(halfFovY);
	const float spreadX = tanf(halfFovX);
	float spread = spreadY > spreadX ? spreadY : spreadX;
	if (spread < 1.0f)
	{
		spread = 1.0f;
	}
	const float lambda = m_lambda;
	// not in the original: a fourth split of the whole world isn't one of those the track's distance is shared between
	const bool worldLast = m_maxCascades > 3 && m_useWorldSphere[m_maxCascades - 1] != 0;
	const unsigned int fitted = worldLast ? m_maxCascades - 1 : m_maxCascades;
	// Not in the original: a split as large as the world or larger would hold the same and no sharper. The world's takes its
	// place as the last one then, so neither it nor those after it are drawn.
	unsigned int count = m_maxCascades;
	for (unsigned int i = 0; worldLast && i < fitted; ++i)
	{
		m_useWorldSphere[i] = 0;
	}
	using namespace SlSimdMath;
	m_reach = m_extent;
	SlVector4 centres[kMaxSplits];
	for (unsigned int i = 0; i < count; ++i)
	{
		float splitNear;
		float splitFar;
		if (m_autoSplitDistances == 0)
		{
			splitNear = i == 0 ? nearest : m_splitDistance[i - 1];
			splitFar = m_splitDistance[i];
		}
		else
		{
			const float steps = static_cast<float>(fitted);
			const float from = static_cast<float>(i) / steps;
			const float to = static_cast<float>(i + 1) / steps;
			const float ratio = farthest / nearest;
			splitNear = (from * (farthest - nearest) + nearest) * (1.0f - lambda) + lambda * powf(ratio, from) * nearest;
			splitFar = lambda * nearest * powf(ratio, to) + (to * (farthest - nearest) + nearest) * (1.0f - lambda);
		}
		// the sphere around the slice: its centre along the view axis, its radius to a far corner
		const float nearWidth = spread * splitNear * 2.0f;
		const float farWidth = splitFar * spread * 2.0f;
		float offset = ((splitFar - splitNear) + ((nearWidth - farWidth) * (farWidth + nearWidth)) / ((splitFar - splitNear) * 4.0f)) * 0.5f;
		if (offset < 0.0f)
		{
			offset = 0.0f;
		}
		const float depth = -(splitFar - offset);
		const float corner = -spread * splitFar;
		const SlVec middle(0.0f, 0.0f, depth, 0.0f);
		const SlVec farCorner(corner, corner, -splitFar, 0.0f);
		float radius = Sqrt(LengthSq3(farCorner - middle)).X();
		SlVector4 centre = TransformPoint(middle, view->m_worldMatrix);
		if (worldLast && i != 0 && i < fitted && radius >= m_worldSphere.m_sphere.W())
		{
			m_useWorldSphere[i] = 1;
			count = i + 1;
		}
		if (m_useWorldSphere[i] == 0 || worldLast)  // (not in the original: a fourth split's world too, for what moves in it)
		{
			m_splitDirty[i] = 1;
		}
		if (m_useWorldSphere[i] != 0)
		{
			radius = m_worldSphere.m_sphere.W();
			centre = SlVec(m_worldSphere.m_sphere);
		}
		// the centre in light space, snapped, and back into the world
		const float halfSize = static_cast<float>(m_size) * 0.5f;
		const float snapX = radius * static_cast<float>(ceil(Dot3(SlVec(centre), SlVec(m_lightMatrix.row[0])).X() * halfSize / radius)) / halfSize;
		const float snapY = radius * static_cast<float>(ceil(Dot3(SlVec(m_lightMatrix.row[1]), SlVec(centre)).X() * halfSize / radius)) / halfSize;
		const float snapZ = radius * static_cast<float>(ceil(Dot3(SlVec(m_lightMatrix.row[2]), SlVec(centre)).X() * halfSize / radius)) / halfSize;
		const SlVec world = SlVec::Splat(snapX) * SlVec(m_lightMatrix.row[0]) + SlVec(m_lightMatrix.row[1]) * SlVec::Splat(snapY) +
			SlVec(m_lightMatrix.row[2]) * SlVec::Splat(snapZ);
		// the split's sphere in view space (for the shader) and in the world
		SlVector4& viewSphere = m_viewSpheres[i];
		viewSphere = TransformPoint(world, view->m_viewMatrix);
		viewSphere.W() = radius;
		SlVector4& worldSphere = m_worldSpheres[i];
		worldSphere = world;
		worldSphere.W() = radius * radius;
		world.Store(centres[i]);
		// not in the original (always m_extent, 285 units on Temple Trouble, whose islands are up to 900 above the last
		// split's centre): the light's view starts far enough back to hold the casters nearest the light. They were cut
		// off, so their shadows were missing in the distance and grew in as the camera came near.
		if (m_useWorldSphere[i] == 0)
		{
			const float needed = m_casterTop - Dot3(world, SlVec(m_lightMatrix.row[2])).X();
			m_reach = needed > m_reach ? needed : m_reach;
			m_reach = worldLast && radius > m_reach ? radius : m_reach;  // (and the far side of a split that reaches further)
		}
		m_splitDistance[i] = splitFar;
	}
	m_worldDepth = 0.0f;
	if (worldLast)
	{
		m_cascadeCount = count;
		m_worldDepth = 4.0f * m_worldSphere.m_sphere.W();
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		const float radius = m_viewSpheres[i].W();
		const float extent = m_useWorldSphere[i] == 0 ? m_reach : radius;
		// the light's view: the light basis at the eye, the extent back along its direction
		const SlVec eye = SlVec(m_lightMatrix.row[2]) * SlVec::Splat(extent) + SlVec(centres[i]);
		InverseAffine(m_splitViews[i], SlMat(SlVec(m_lightMatrix.row[0]), SlVec(m_lightMatrix.row[1]), SlVec(m_lightMatrix.row[2]), eye));
		SlMatrixStack::PushUnitMatrix();
		SlMatrixStack::OrthoRH(-radius, radius, -radius, radius, 0.0f, m_useWorldSphere[i] != 0 && m_worldDepth != 0.0f ? m_worldDepth : extent + extent);
		SlMatrixStack::GetMatrix(&m_splitProjections[i]);
		SlMatrixStack::PopMatrix();
	}
}

// a scene task named "ShadowTask": both light matrices the identity, the default splits (5, 40,
// 200 and 600 units far; the platform part reaching back to the task), the world sphere empty
SlScenePSSMTask::SlScenePSSMTask()
{
	m_lambda = 0.9f;
	m_cascadeCount = 0;
	m_farthest = 400.0f;
	m_extent = 800.0f;
	m_reach = 800.0f;
	m_casterTop = -FLT_MAX;
	m_worldDepth = 0.0f;
	m_platform.m_pTask = this;
	m_columns = 1;
	m_rows = 1;
	m_autoSplitDistances = 1;
	m_lightLayerMask = 0xFFFFFFFF;
	m_worldSphere.m_sphere = g_SlVector4_Zero;
	m_name = "ShadowTask";
	SlSimdMath::CopyMatrix(m_lightMatrix, sSlMatrix4Identity);
	SlSimdMath::CopyMatrix(m_lightSource, sSlMatrix4Identity);
	m_minModelSize[0] = 0.0f;
	m_minModelSize[1] = 3.5f;
	m_minModelSize[2] = 7.0f;
	m_minModelSize[3] = 14.0f;
	m_useWorldSphere[0] = 0;
	m_useWorldSphere[1] = 0;
	m_useWorldSphere[2] = 0;
	m_useWorldSphere[3] = 0;
	m_splitDistance[0] = 5.0f;
	m_splitDistance[1] = 40.0f;
	m_splitDistance[2] = 200.0f;
	m_splitDistance[3] = 600.0f;
}

int SlScenePSSMTask::Id() const  // 0x00643D70
{
	return ClassId();
}

int SlScenePSSMTask::Is(unsigned int id)
{
	if (id == static_cast<unsigned int>(SlScenePSSMTask::Id()))
	{
		return 1;
	}
	return SlSceneTask::Is(id) != 0;
}

// One split: the shadow texture as the target with the viewport on its band, the clear, the
// split's matrices, the casters in its view gathered and sorted, then drawn (ThreadProcess).
void SlScenePSSMTask::RenderScene(SlRenderContext& context, SlSceneManager* manager, unsigned int split, float minimumSize)
{
	m_renderTarget.m_depth = m_shadowTexture;
	const int size = static_cast<int>(m_size);
	// not in the original (the split's band in one column): the split's cell in the grid
	unsigned int column;
	unsigned int row;
	GetCell(split, column, row);
	const unsigned short x = static_cast<unsigned short>(size * column);
	const unsigned short y = static_cast<unsigned short>(size * row);
	m_viewport.m_x = x;
	m_viewport.m_y = y;
	m_viewport.m_scissorY = y;
	m_renderTarget.m_rectY = y;
	m_viewport.m_width = static_cast<unsigned short>(size);
	m_viewport.m_height = static_cast<unsigned short>(size);
	m_viewport.m_scissorX = x;
	m_viewport.m_scissorWidth = static_cast<unsigned short>(size);
	m_viewport.m_scissorHeight = static_cast<unsigned short>(size);
	m_renderTarget.m_rectX = x;
	m_renderTarget.m_rectWidth = size;
	m_renderTarget.m_rectHeight = size;
	m_platform.PrepareRender(context, split);
	SlRenderer::SetRenderTarget(context, m_renderTarget, 0, 0);
	SlRenderer::PushViewport(context, m_viewport);
	SlRenderStateManager::PushState(context, m_renderState, 1);
	SlRenderer_Platform::ClearRenderTarget(context, m_clear);
	SlModelLibrary::SetViewMatrix(context, m_splitViews[split]);
	SlModelLibrary::SetProjectionMatrix(context, m_splitProjections[split]);
	m_pSceneManager = manager;
	manager->SetCullMatrix(0);
	manager->m_pSphereTreeFactory->FrustumTest(context, context.m_vpFrustum, this);
	manager->GatherRenderables(context, m_sceneCamera->m_gatherMask, m_modelMask, m_gatherFlags, 0);
	// the task's ThreadProcess
	m_smallestCaster = minimumSize;
	static_cast<SlSceneTask*>(this)->ThreadProcess(context, manager->m_pSortList, static_cast<unsigned int>(minimumSize));
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
}

// The sorted casters drawn: runs of instances of one model (big enough for this split) batched
// into the instance records and drawn together; other entities draw themselves.
void SlScenePSSMTask::ThreadProcess(SlRenderContext& context, SlSceneSortList* list, unsigned int)
{
	if (list->m_count == 0)
	{
		return;
	}
	if (list->m_count >= list->m_capacity)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlSceneManager/Common/SlSceneSortList.h", 154);
		SlDebugPrintf(SlDebugLevel_Error, "SlSceneSortList tables are too small! Raise to at least %d\n", list->m_overflow + list->m_capacity);
	}
	list->m_platform.Sort();
	SlSceneEntity** const instances = static_cast<SlSceneEntity**>(_alloca(kMaxInstances * sizeof(SlSceneEntity*)));
	unsigned int next = 0;
	while (next < list->m_count)
	{
		const SlSceneSortEntry* entry = next < list->m_count ? &list->m_pEntries[list->m_pIndices[next]] : 0;
		SlSceneEntity* const renderable = entry->m_pEntity;
		if (renderable->Is(SlSceneModel::ClassId()) == 0 || renderable->NeedsProcess() != 0)
		{
			renderable->Process(context, m_renderMode, entry->m_data, m_modelMask);
			++next;
			continue;
		}
		// a run of the same sort key, taken when its first entity is big enough to cast in this split
		const unsigned int keyHigh = entry->m_key[1];
		const unsigned int keyLow = entry->m_key[0];
		unsigned int count = 0;
		while (count < kMaxInstances)
		{
			const float radius = renderable->m_cullSphere.m_sphere.W();
			if (radius > m_smallestCaster)
			{
				instances[count++] = entry->m_pEntity;
			}
			++next;
			if (next >= list->m_count)
			{
				break;
			}
			entry = &list->m_pEntries[list->m_pIndices[next]];
			if (entry->m_key[0] != keyLow || entry->m_key[1] != keyHigh)
			{
				break;
			}
		}
		if (count == 0)
		{
			continue;
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlSceneModel* const instance = static_cast<const SlSceneModel*>(instances[i]);
			SlModelInstanceData& record = m_instances[i];
			record.m_matrix.row[0] = instance->m_matrix.row[0];
			record.m_matrix.row[1] = instance->m_matrix.row[1];
			record.m_matrix.row[2] = instance->m_matrix.row[2];
			record.m_matrix.row[3] = instance->m_matrix.row[3];
			const int viewState = instance->m_viewState;
			record.m_cull = static_cast<unsigned short>(viewState);
			record.m_mask = m_modelMask & instance->m_passFlags;
			record.m_selectorWord = instance->m_lod;
		}
		const SlResPtr<SlModel> model = static_cast<SlSceneModel*>(instances[0])->GetModel();
		++g_SlScene_InstanceBatches;
		if (SlRenderer_IsDeferredShading() != 0)
		{
			model->m_platform.RenderInstances(context, count, m_instances, 10);
		}
		else
		{
			model->m_platform.RenderInstances(context, count, m_instances, 12);
		}
	}
}

// The shadow pass: the first light that casts shadows on this task's layers sets the light
// matrix; the world sphere when unknown; the splits; their spheres into the shadow constants;
// each dirty split rendered; then each split's texture band and shadow matrix into the
// constants and the shadow texture bound to sampler 7.
void SlScenePSSMTask::Process(SlRenderContext& context, SlSceneManager* manager)
{
	for (unsigned int i = 0; i < manager->GetLightCount(); ++i)
	{
		const SlSceneRef<SlSceneLight> light = manager->m_lights[i];
		if (light->m_castShadows != 0 && (m_lightLayerMask & light->m_layerMask) != 0)
		{
			SetLightMatrix(light->m_matrix);
			break;
		}
	}
	if (m_worldSphere.m_sphere.W() == 0.0f)
	{
		EstimateWorldSphere(context, manager);
	}
	UpdateSplits(context, manager);
	const unsigned int splits = m_cascadeCount;
	g_SlScenePSSMTask_statSplits = splits;
	g_SlScenePSSMTask_statFarthest = m_useWorldSphere[splits - 1] != 0 ? m_worldSphere.m_sphere.W() : m_splitDistance[splits - 1];
	SlConstantBuffer* const constants = context.m_boundBuffers[kShadowConstants];
	float* cb = constants->Lock(context);
	// (not in the original: with the world's split in the second's place they get it twice)
	const unsigned int slots = splits < kMaterialSplits && m_maxCascades <= kMaterialSplits ? splits : kMaterialSplits;
	for (unsigned int i = 0; i < slots; ++i)
	{
		memcpy(cb + i * 4, &m_worldSpheres[GetMaterialSplit(i, splits)], sizeof(float) * 4);
	}
	// (not in the original: kept the same in world units when the light's view is deeper than the track's setting, which the
	// fourth split doubles in the menus)
	const float bias = (splits > 3 && m_useWorldSphere[splits - 1] == 0 ? 0.5f : 1.0f) * m_extent / m_reach;
	cb[16] = -1.25e-5f * bias;
	cb[17] = 6.25e-5f * bias;
	cb[18] = 0.0f;
	cb[19] = 0.0f;
	constants->Unlock();
	SlDisplay::BeginScene(context, 0);
	g_SlScene_InstanceBatches = 0;
	for (unsigned int i = 0; i < splits; ++i)
	{
		if (m_splitDirty[i] != 0)
		{
			// (the original's limits end up in whole units) not in the original: from quality 2 a caster is too small only
			// when its sphere is under two of the split's texels
			const float texel = 2.0f * sqrtf(m_worldSpheres[i].W()) / static_cast<float>(m_size);
			RenderScene(context, manager, i, s_quality >= 2 ? 2.0f * texel : floorf(m_minModelSize[i]));
			m_splitDirty[i] = 0;
		}
	}
	SlDisplay::EndScene(context, 0);
	cb = constants->Lock(context);
	// each split's scale and offset into the shadow texture, for the materials that read it themselves (sampler 7): not
	// the original's band of one column, a split's height and its texel's half (the last split drawn's viewport, the
	// split size), but the split's cell in the grid and the whole texture's half texel
	const float columns = static_cast<float>(m_columns);
	const float rows = static_cast<float>(m_rows);
	const float width = static_cast<float>(m_size * m_columns);
	const float height = static_cast<float>(m_size * m_rows);
	for (unsigned int i = 0; i < slots; ++i)
	{
		const unsigned int split = GetMaterialSplit(i, splits);
		float* const band = cb + 80 / 4 + i * 4;
		unsigned int column;
		unsigned int row;
		GetCell(split, column, row);
		band[0] = 0.5f / columns;
		band[1] = -0.5f / rows;
		band[2] = (static_cast<float>(column) + 0.5f) / columns + 0.5f / width;
		band[3] = (static_cast<float>(row) + 0.5f) / rows + 0.5f / height;
		SlSimdMath::SlMatrix4 shadow;
		SlSimdMath::SlMatrixStack::PushLoadMatrix(m_splitProjections[split]);
		SlSimdMath::SlMatrixStack::MultiMatrix(m_splitViews[split]);
		SlSimdMath::SlMatrixStack::GetMatrix(&shadow);
		SlSimdMath::SlMatrixStack::PopMatrix();
		SlMatrix4_StoreTransposed3x4(cb + 144 / 4 + i * 12, shadow);
	}
	constants->Unlock();
	SlSamplerState sampler;
	sampler.SetMinFilter(SlTextureFilter_Point);
	sampler.SetMagFilter(SlTextureFilter_Point);
	sampler.SetMipFilter(SlTextureFilter_Point);
	sampler.SetDepthCompare(1);
	SlRenderer_SetSampler(context, 7, &sampler, &m_shadowTexture);
	const int kConstantsSlot = 7;
	context.m_vertexConstantsSet &= ~(1u << kConstantsSlot);
	context.m_pixelConstantsSet &= ~(1u << kConstantsSlot);
}

// A caster near the world: a model entity whose model has no skeleton bone set, is on this
// task's layers and is an "entityshadow" model widens the world sphere by its own.
void SlScenePSSMTask::RangeTestCallback(const SlSimdMath::SlVector4&, float, SlCullSphere*, SlSceneEntity* entity, SlSceneViewState)
{
	SlSceneModel* const sceneModel = static_cast<SlSceneModel*>(entity);
	// (the model is compared with an empty reference)
	const bool hasModel = entity->Is(SlSceneModel::ClassId()) != 0 && sceneModel->GetModel() != SlResPtr<SlModel>();
	if (hasModel)
	{
		bool skinned;
		{
			const SlResPtr<SlModel> model = sceneModel->GetModel();
			const SlModelResource* const resource = model->m_pResource.Get();
			skinned = resource == 0 || resource->m_centreBone != -1;
		}
		if (!skinned && (entity->m_passFlags & m_modelMask) != 0)
		{
			if (strstr(sceneModel->GetModel()->m_pName, "entityshadow") != 0)
			{
				m_worldSphere.Integrate(entity->m_cullSphere);
				// not in the original: how far towards the light the casters go (UpdateSplits)
				const SlSimdMath::SlVector4& sphere = entity->m_cullSphere.m_sphere;
				const SlSimdMath::SlVector4& light = m_lightMatrix.row[2];
				const float top = sphere[0] * light[0] + sphere[1] * light[1] + sphere[2] * light[2] + sphere[3];
				m_casterTop = top > m_casterTop ? top : m_casterTop;
			}
		}
	}
}
