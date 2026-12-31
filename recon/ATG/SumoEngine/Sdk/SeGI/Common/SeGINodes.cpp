#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeApp.h"
#include "SeRender/Common/SeTexture.h"
#include "SeGIManager.h"
#include "SeGiDefinitionCameraVolume.h"
#include "SeGiDefinitionVolume.h"
#include "SeGINodes.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeRender/Common/SeWindow.h"
#include "SlInput/Common/SlKeyboard.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlGI/Common/SlGIDeferredShadingTask.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlAABB_MinMax.h"
#include "SlInput/Common/SlInput.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSoftwareHalf.h"
#include "SlRender/Common/SlTexture.inl"
#include "SeCore/Common/SeCreateNode.h"
#include "SlRender/Common/SlTexture.h"
#include <math.h>
#include <xmmintrin.h>
#include "SlMaths/Common/SlMathsConstants.h"

// The volume that follows the camera: three textures it fills with lighting on the render thread.
//
// Guessed: the names of everything but the editor attributes.

namespace
{
	// what OnRender hands the render thread (0x50 bytes): the volume's lighting settings for the
	// active window's deferred GI shading task, the window counted
	__declspec(align(16)) struct GiShadingData
	{
		SlSimdMath::SlVector4 m_diffuse; // +0x00 colour times intensity; w 0 when only GI is shown
		SlSimdMath::SlVector4 m_specular; // +0x10 colour times intensity; w the power
		SlAABB_MinMax m_bounds; // +0x20
		unsigned int m_enable; // +0x40
		SeWindowNode* m_pWindow; // +0x44 (one reference, dropped by the task)
	};
}

// The volume classes' constructors and type accessors.
SeGiDefinitionVolume::SeGiDefinitionVolume()
{
}

SeGiDefinitionCameraVolume::SeGiDefinitionCameraVolume()
{
}

SE_RTTI* SeGiDefinitionVolume::GetSE_RTTI() const  // 0x005121E0
{
	return &SeGiDefinitionVolume::m_SE_RTTI;
}

SE_RTTI* SeGiDefinitionVolume::GetSE_RTTIPtr() const
{
	return &SeGiDefinitionVolume::m_SE_RTTI;
}

SeManagerBase* SeGiDefinitionVolume::GetManager() const  // 0x005121F0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeGiDefinitionVolume::GetManagerListVisible()  // 0x00512210
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeGiDefinitionVolume::GetMetaFileSerialise() const  // 0x00512220
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeGiDefinitionVolume::SetMetaFileSerialise(unsigned int serialise)  // 0x00512230
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeGiDefinitionCameraVolume::GetSE_RTTI() const  // 0x00512240
{
	return &SeGiDefinitionCameraVolume::m_SE_RTTI;
}

SE_RTTI* SeGiDefinitionCameraVolume::GetSE_RTTIPtr() const
{
	return &SeGiDefinitionCameraVolume::m_SE_RTTI;
}

SeManagerBase* SeGiDefinitionCameraVolume::GetManager() const  // 0x00512250
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeGiDefinitionCameraVolume::GetManagerListVisible()  // 0x00512270
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeGiDefinitionCameraVolume::GetMetaFileSerialise() const  // 0x00512280
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeGiDefinitionCameraVolume::SetMetaFileSerialise(unsigned int serialise)  // 0x00512290
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Converts four floats into the four halfs of one 64-bit texel of a locked volume texture.
void SeGi_FloatsToHalfs(const float* values, half* texel)
{
	texel[0] = values[0];
	texel[1] = values[1];
	texel[2] = values[2];
	texel[3] = values[3];
}

// The volume joins the GI manager when registered and leaves it when scheduled for deletion.
void SeGiInstanceVolume::OnRegisterNode()
{
	SeGIManager::ms_pSE_RTTI_SINGLETON->AddVolume(this);
}

// The volume leaves the GI manager before the transform node's deletion
int SeGiInstanceVolume::OnScheduledForDeletion()
{
	SeGIManager::ms_pSE_RTTI_SINGLETON->RemoveVolume(this);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// The grid cell of a world position (-1 outside the volume).
int SeGiInstanceVolume::WorldPositionToGridIndex(const SlSimdMath::SlVector4& position) const
{
	const __m128 point = SlSimdMath::SlVec(position).m;
	const __m128 above = _mm_cmplt_ps(SlSimdMath::SlVec(m_boundsMax).m, point);
	const __m128 below = _mm_cmplt_ps(point, SlSimdMath::SlVec(m_boundsMin).m);
	if ((_mm_movemask_ps(_mm_or_ps(above, below)) & 7) != 0)
	{
		return -1;
	}
	SlSimdMath::SlVector4 offset;
	SlSimdMath::SlVec(_mm_sub_ps(point, SlSimdMath::SlVec(m_boundsMin).m)).Store(offset);
	const unsigned int cellsX = static_cast<unsigned int>(m_gridWidth / m_cellSize) + 1;
	const unsigned int cellsZ = static_cast<unsigned int>(m_gridDepth / m_cellSize) + 1;
	const unsigned int x = static_cast<unsigned int>(static_cast<float>(floor(offset.X() / m_cellSize)));
	const unsigned int y = static_cast<unsigned int>(static_cast<float>(floor(offset.Y() / m_cellSize)));
	const unsigned int z = static_cast<unsigned int>(static_cast<float>(floor(offset.Z() / m_cellSize)));
	if (x < cellsX && z < cellsZ && y < static_cast<unsigned int>(m_gridHeight / m_cellSize))
	{
		return (y * cellsZ + z) * cellsX + x;
	}
	return -1;
}

// The eight corner cells around a world position, with the position's fraction between them in
// corners.m_fraction; false outside the volume or when a corner is past the cells.
bool SeGiInstanceVolume::InterpolationSamplesFromWorldPosition(const SlSimdMath::SlVector4& position, InterpolationIndexResult& corners) const
{
	const __m128 point = SlSimdMath::SlVec(position).m;
	const __m128 above = _mm_cmplt_ps(SlSimdMath::SlVec(m_boundsMax).m, point);
	const __m128 below = _mm_cmplt_ps(point, SlSimdMath::SlVec(m_boundsMin).m);
	if ((_mm_movemask_ps(_mm_or_ps(above, below)) & 7) != 0)
	{
		return false;
	}
	SlSimdMath::SlVector4 cell;
	_mm_storeu_ps(&cell.X(), _mm_div_ps(_mm_sub_ps(point, SlSimdMath::SlVec(m_boundsMin).m), _mm_set1_ps(m_cellSize)));
	const unsigned int cellsX = static_cast<unsigned int>(m_gridWidth / m_cellSize) + 1;
	const unsigned int cellsZ = static_cast<unsigned int>(m_gridDepth / m_cellSize) + 1;
	const unsigned int cellsY = static_cast<unsigned int>(m_gridHeight / m_cellSize) + 1;
	SlSimdMath::SlVector4 whole;
	whole.X() = static_cast<float>(floor(cell.X()));
	whole.Y() = static_cast<float>(floor(cell.Y()));
	whole.Z() = static_cast<float>(floor(cell.Z()));
	whole.W() = static_cast<float>(floor(cell.W()));
	corners.m_fraction.X() = cell.X() - whole.X();
	corners.m_fraction.Y() = cell.Y() - whole.Y();
	corners.m_fraction.Z() = cell.Z() - whole.Z();
	corners.m_fraction.W() = cell.W() - whole.W();

	unsigned int x0 = static_cast<unsigned int>(whole.X());
	x0 = x0 < cellsX ? x0 : cellsX;
	unsigned int y0 = static_cast<unsigned int>(whole.Y());
	y0 = y0 < cellsY ? y0 : cellsY;
	unsigned int z0 = static_cast<unsigned int>(whole.Z());
	z0 = z0 < cellsZ ? z0 : cellsZ;
	const unsigned int x1 = x0 + 1 < cellsX ? x0 + 1 : cellsX;
	const unsigned int y1 = y0 + 1 < cellsY ? y0 + 1 : cellsY;
	const unsigned int z1 = z0 + 1 < cellsZ ? z0 + 1 : cellsZ;

	const unsigned int rowY0 = y0 * cellsZ * cellsX;
	const unsigned int rowY1 = y1 * cellsZ * cellsX;
	const unsigned int rowZ0 = z0 * cellsX;
	const unsigned int rowZ1 = z1 * cellsX;
	return (corners.m_corners[0] = (rowY0 + rowZ0 + x0 < m_cells.m_count ? m_cells.m_pData + (rowY0 + rowZ0 + x0) : 0)) != 0
		&& (corners.m_corners[1] = (rowY0 + rowZ0 + x1 < m_cells.m_count ? m_cells.m_pData + (rowY0 + rowZ0 + x1) : 0)) != 0
		&& (corners.m_corners[2] = (rowY1 + rowZ0 + x0 < m_cells.m_count ? m_cells.m_pData + (rowY1 + rowZ0 + x0) : 0)) != 0
		&& (corners.m_corners[3] = (rowY1 + rowZ0 + x1 < m_cells.m_count ? m_cells.m_pData + (rowY1 + rowZ0 + x1) : 0)) != 0
		&& (corners.m_corners[4] = (rowY0 + rowZ1 + x0 < m_cells.m_count ? m_cells.m_pData + (rowY0 + rowZ1 + x0) : 0)) != 0
		&& (corners.m_corners[5] = (rowY0 + rowZ1 + x1 < m_cells.m_count ? m_cells.m_pData + (rowY0 + rowZ1 + x1) : 0)) != 0
		&& (corners.m_corners[6] = (rowY1 + rowZ1 + x0 < m_cells.m_count ? m_cells.m_pData + (rowY1 + rowZ1 + x0) : 0)) != 0
		&& (corners.m_corners[7] = (rowY1 + rowZ1 + x1 < m_cells.m_count ? m_cells.m_pData + (rowY1 + rowZ1 + x1) : 0)) != 0;
}

// a counted reference to the window's deferred GI shading task
SlSceneRef<SlSceneDeferredGIShadingTask> SeWindowNode::GetDeferredGiTask() const
{
	return m_deferredGiTask;
}

SeGiInstanceVolume::SeGiInstanceVolume()
{
	static const __m128 emptyMin = { 1e7f, 1e7f, 1e7f, 1e7f };
	static const __m128 emptyMax = { -1e7f, -1e7f, -1e7f, -1e7f };
	SlSimdMath::SlVec(emptyMin).Store(m_boundsMin);
	SlSimdMath::SlVec(emptyMax).Store(m_boundsMax);
	m_width = 1024.0f;
	m_height = 1024.0f;
	m_depth = 1024.0f;
	m_gridSpacing = 64.0f;
}

SE_RTTI* SeGiInstanceVolume::GetSE_RTTI() const  // 0x00512B40
{
	return &SeGiInstanceVolume::m_SE_RTTI;
}

SE_RTTI* SeGiInstanceVolume::GetSE_RTTIPtr() const
{
	return &SeGiInstanceVolume::m_SE_RTTI;
}

SeManagerBase* SeGiInstanceVolume::GetManager() const  // 0x00512B50
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeGiInstanceVolume::GetManagerListVisible()  // 0x00512B70
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeGiInstanceVolume::GetMetaFileSerialise() const  // 0x00512B80
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeGiInstanceVolume::SetMetaFileSerialise(unsigned int serialise)  // 0x00512B90
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeGiInstanceVolume::~SeGiInstanceVolume()
{
}

SeGiInstanceCameraVolume::SeGiInstanceCameraVolume()
	: m_width(1024.0f), m_height(1024.0f), m_depth(1024.0f), m_snappedWidth(1024.0f), m_snappedHeight(1024.0f),
	m_snappedDepth(1024.0f), m_metersPerVoxel(64), m_voxelsX(16), m_voxelsY(16), m_voxelsZ(16),
	m_boundsMin(SlSimdMath::SlVec(SL_F32_AABB_MAX, SL_F32_AABB_MAX, SL_F32_AABB_MAX, SL_F32_AABB_MAX)),
	m_boundsMax(SlSimdMath::SlVec(-SL_F32_AABB_MAX, -SL_F32_AABB_MAX, -SL_F32_AABB_MAX, -SL_F32_AABB_MAX)),
	m_worldMin(SlSimdMath::SlVec(SL_F32_AABB_MAX, SL_F32_AABB_MAX, SL_F32_AABB_MAX, SL_F32_AABB_MAX)),
	m_worldMax(SlSimdMath::SlVec(-SL_F32_AABB_MAX, -SL_F32_AABB_MAX, -SL_F32_AABB_MAX, -SL_F32_AABB_MAX)),
	m_snappedPosition(SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f)),
	m_diffuseWeight(1.0f), m_giDiffuseIntensityMul(1.0f), m_giSpecularIntensityMul(1.0f), m_giSpecularPowerMul(1.0f)
{
	m_enableGILighing = 1;
	m_giDuffuseColourMul = SlColourf<0, 1, 2, 3>(1.0f, 1.0f, 1.0f, 1.0f);
	m_giSpecularColourMul = SlColourf<0, 1, 2, 3>(1.0f, 1.0f, 1.0f, 1.0f);
	m_showGiOnly = 0;
	m_lastVolumeCount = 0;
	m_pad18C = 0x0BADF00D;
}

SE_RTTI* SeGiInstanceCameraVolume::GetSE_RTTI() const  // 0x00512E00
{
	return &SeGiInstanceCameraVolume::m_SE_RTTI;
}

SE_RTTI* SeGiInstanceCameraVolume::GetSE_RTTIPtr() const
{
	return &SeGiInstanceCameraVolume::m_SE_RTTI;
}

SeManagerBase* SeGiInstanceCameraVolume::GetManager() const  // 0x00512E10
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeGiInstanceCameraVolume::GetManagerListVisible()  // 0x00512E30
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeGiInstanceCameraVolume::GetMetaFileSerialise() const  // 0x00512E40
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeGiInstanceCameraVolume::SetMetaFileSerialise(unsigned int serialise)  // 0x00512E50
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeGiInstanceCameraVolume::OnCreatedObjectFromFile()
{
	return 1;
}

SePtr<SeDefinitionTextureNode> SeGiInstanceCameraVolume::GetTexture(int index) const
{
	return m_textures[index];
}

SePtr<SeInstanceNode> SeGiDefinitionVolume::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeGiInstanceVolume> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeGiInstanceVolume>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeGiInstanceVolume>(this, ownName, m_uid);
	}
	SeGiInstanceVolume* const node = instance.Get();
	SeDefinitionNode::InstanceDataAndHeirarchy(static_cast<SeInstanceNode*>(node), parent, flags);
	InstanceData(static_cast<SeInstanceTransformNode*>(node));
	return SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(node));
}

SePtr<SeInstanceNode> SeGiDefinitionCameraVolume::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeGiInstanceCameraVolume> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeGiInstanceCameraVolume>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeGiInstanceCameraVolume>(this, ownName, m_uid);
	}
	SeGiInstanceCameraVolume* const node = instance.Get();
	SeDefinitionNode::InstanceDataAndHeirarchy(static_cast<SeInstanceNode*>(node), parent, flags);
	InstanceData(static_cast<SeInstanceTransformNode*>(node));
	return SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(node));
}

SeGiInstanceCameraVolume::~SeGiInstanceCameraVolume()
{
}

void SeDefinitionTextureNode::SetTexture(const SlResPtr<SlTexture>& texture)
{
	SlResPtr<SlTexture> copy(texture);
	m_texture = copy;
}

// Render thread: the three volume textures (four halfs a texel) made and filled; the first holds
// each voxel's normalised position, the other two start at zero. Each goes to a texture node.
void SeGiInstanceCameraVolume::CreateObjectsTask(SlRenderContext& context, void*)
{
	SlTextureCreationParams params;
	params.m_width = m_voxelsX;
	params.m_renderTarget = 0;
	params.m_cubeMap = 0;
	params.m_height = m_voxelsY;
	params.m_depth = m_voxelsZ;
	params.m_arraySize = 1;
	params.m_format = 14;
	SlResPtr<SlTexture> positions = SlTexture_Create();
	positions->Create(context, params);
	SlResPtr<SlTexture> second = SlTexture_Create();
	second->Create(context, params);
	SlResPtr<SlTexture> third = SlTexture_Create();
	third->Create(context, params);
	m_textures[0] = SeCreateNode<SeDefinitionTextureNode>();
	m_textures[1] = SeCreateNode<SeDefinitionTextureNode>();
	m_textures[2] = SeCreateNode<SeDefinitionTextureNode>();
	const float lastX = static_cast<float>(m_voxelsX) - 1.0f;
	const float lastY = static_cast<float>(m_voxelsY) - 1.0f;
	const float lastZ = static_cast<float>(m_voxelsZ) - 1.0f;
	for (unsigned int z = 0; z < m_voxelsZ; ++z)
	{
		SlTextureLock positionsLock;
		SlTextureLock secondLock;
		SlTextureLock thirdLock;
		positions->m_platform.Lock(context, &positionsLock, 0, z, 2);
		second->m_platform.Lock(context, &secondLock, 0, z, 2);
		third->m_platform.Lock(context, &thirdLock, 0, z, 2);
		// (not in the original: nothing to write to while the device is lost)
		const bool locked = positionsLock.m_pBits != 0 && secondLock.m_pBits != 0 && thirdLock.m_pBits != 0;
		for (unsigned int y = 0; locked && y < m_voxelsY; ++y)
		{
			for (unsigned int x = 0; x < m_voxelsX; ++x)
			{
				const float fy = static_cast<float>(y) / lastY;
				const float fz = static_cast<float>(z) / lastZ;
				__declspec(align(16)) float position[4];
				_mm_store_ps(position, _mm_set_ps(0.0f, fz, fy, static_cast<float>(x) / lastX));
				SeGi_FloatsToHalfs(position, reinterpret_cast< half*>(positionsLock.m_pBits + positionsLock.m_pitch * y + x * 8));
				__declspec(align(16)) float secondValue[4];
				_mm_store_ps(secondValue, _mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f));
				SeGi_FloatsToHalfs(secondValue, reinterpret_cast< half*>(secondLock.m_pBits + secondLock.m_pitch * y + x * 8));
				__declspec(align(16)) float thirdValue[4];
				_mm_store_ps(thirdValue, _mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f));
				SeGi_FloatsToHalfs(thirdValue, reinterpret_cast< half*>(thirdLock.m_pBits + thirdLock.m_pitch * y + x * 8));
			}
		}
		positions->m_platform.Unlock(context, &positionsLock, 0, z);
		second->m_platform.Unlock(context, &secondLock, 0, z);
		third->m_platform.Unlock(context, &thirdLock, 0, z);
	}
	m_textures[2]->SetTexture(third);
	m_textures[1]->SetTexture(second);
	m_textures[0]->SetTexture(positions);
}

// the smallest power of two not below a count
unsigned int nextBin2(unsigned int count)
{
	unsigned int result = 1;
	while (result < count)
	{
		result *= 2;
	}
	return result;
}

// Render thread: the voxel counts follow the volume's size (the next power of two of the size over
// the voxel size); when they change, the textures are dropped and made again at the new size.
void SeGiInstanceCameraVolume::CheckSampleSizes(SlRenderContext& context, void*)
{
	const unsigned int voxelsX = nextBin2(static_cast<unsigned int>(m_width) / m_metersPerVoxel);
	const unsigned int voxelsY = nextBin2(static_cast<unsigned int>(m_height) / m_metersPerVoxel);
	const unsigned int voxelsZ = nextBin2(static_cast<unsigned int>(m_depth) / m_metersPerVoxel);
	if (m_voxelsX == voxelsX && m_voxelsY == voxelsY && m_voxelsZ == voxelsZ)
	{
		return;
	}
	const SlResPtr<SlTexture> none;
	m_textures[2]->SetTexture(none);
	m_textures[1]->SetTexture(none);
	m_textures[0]->SetTexture(none);
	m_voxelsX = voxelsX;
	m_voxelsY = voxelsY;
	m_voxelsZ = voxelsZ;
	SlTextureCreationParams params;
	params.m_width = m_voxelsX;
	params.m_height = m_voxelsY;
	params.m_depth = m_voxelsZ;
	params.m_arraySize = 1;
	params.m_renderTarget = 0;
	params.m_cubeMap = 0;
	params.m_format = 14;
	SlResPtr<SlTexture> positions = SlTexture_Create();
	positions->Create(context, params);
	SlResPtr<SlTexture> second = SlTexture_Create();
	second->Create(context, params);
	SlResPtr<SlTexture> third = SlTexture_Create();
	third->Create(context, params);
	m_textures[2]->SetTexture(third);
	m_textures[1]->SetTexture(second);
	m_textures[0]->SetTexture(positions);
}

// Render thread: the window's deferred GI shading task takes the lighting settings, half a voxel
// in texture space and the three volume textures; then the window reference is dropped.
void SeGiInstanceCameraVolume::UpdateGiParams_Task(SlRenderContext&, void* data)
{
	GiShadingData* const shading = static_cast<GiShadingData*>(data);
	const SlSceneRef<SlSceneDeferredGIShadingTask> task = shading->m_pWindow->GetDeferredGiTask();
	const float halfX = 1.0f / static_cast<float>(m_voxelsX * 2);
	const float halfZ = 1.0f / static_cast<float>(m_voxelsZ * 2);
	const float halfY = 1.0f / static_cast<float>(m_voxelsY * 2);
	SlSimdMath::SlVector4 halfVoxel;
	SlSimdMath::SlVec(_mm_set_ps(halfX, halfZ, halfY, halfX)).Store(halfVoxel);
	task->SetEnableGi(shading->m_enable, shading->m_diffuse, shading->m_specular, shading->m_bounds, halfVoxel);
	task->SetGiTexture(GetTexture(0)->GetTexture(), GetTexture(1)->GetTexture(), GetTexture(2)->GetTexture());
	shading->m_pWindow->Release();
}

// Render thread: the volume drops its textures and every window's GI shading stops using them.
void SeGiInstanceCameraVolume::OnScheduledForDeletionTask(SlRenderContext&, void*)
{
	m_textures[0] = 0;
	m_textures[1] = 0;
	m_textures[2] = 0;
	SeWindowManager* const manager = SeWindowManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	SeManagedNodeMap::const_iterator node = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pInstances->begin();
	while (node != SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pInstances->end())
	{
		const SlSceneRef<SlSceneDeferredGIShadingTask> task = static_cast<SeWindowNode*>(node->second)->GetDeferredGiTask();
		if (task.Get() != 0)
		{
			task->SetGiTexture(SlResPtr<SlTexture>(), SlResPtr<SlTexture>(), SlResPtr<SlTexture>());
			task->SetEnableGi(0);
		}
		++node;
	}
	--SeWindowManager::ms_pSE_RTTI_SINGLETON->m_instanceWalks;
	SeWindowManager::ms_pSE_RTTI_SINGLETON->m_instanceLock.Unlock();
}

// Render thread: once the volume has its first texture, the textures follow the volume's size and
// every voxel takes the GI manager's lighting at its centre-aligned grid point around the snapped
// position (the three lighting rows into the three textures).
void SeGiInstanceCameraVolume::UpdateVolume_Task(SlRenderContext& context, void* data)
{
	if (GetTexture(0).Get() == 0)
	{
		return;
	}
	if (GetTexture(0)->GetTexture().Get() == 0)
	{
		return;
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeGINodes.cpp", 1062);
	const char* name = GetName();
	SlDebugPrintf(SlDebugLevel_Info, "Updated SeGiInstanceCameraVolume: %s ...", name);
	CheckSampleSizes(context, data);
	const SlResPtr<SlTexture> first = m_textures[0]->GetTexture();
	const SlResPtr<SlTexture> second = m_textures[1]->GetTexture();
	const SlResPtr<SlTexture> third = m_textures[2]->GetTexture();
	const float voxel = static_cast<float>(floor(static_cast<float>(m_metersPerVoxel)));
	SlSimdMath::SlVector4 position;
	position = m_world.row[3];
	const float x = static_cast<float>(floor(position.X() / voxel)) * voxel;
	const float y = static_cast<float>(floor(position.Y() / voxel)) * voxel;
	const float z = static_cast<float>(floor(position.Z() / voxel)) * voxel;
	const __m128 snapped = _mm_set_ps(1.0f, z, y, x);
	const float countX = static_cast<float>(m_voxelsX);
	const float countY = static_cast<float>(m_voxelsY);
	const float countZ = static_cast<float>(m_voxelsZ);
	const float half = voxel * 0.5f;
	const float halfX = countX * half;
	const float halfY = countY * half;
	const float halfZ = countZ * half;
	const __m128 high = _mm_set_ps(0.0f, halfZ, halfY, halfX);
	const __m128 low = _mm_set_ps(0.0f, -halfZ, -halfY, -halfX);
	SlSimdMath::SlVector4 extent;
	SlSimdMath::SlVec(_mm_sub_ps(high, low)).Store(extent);
	const __m128 origin = _mm_add_ps(low, snapped);
	const float stepX = extent.X() / countX;
	const float stepY = extent.Y() / countY;
	const float stepZ = extent.Z() / countZ;
	for (unsigned int k = 0; k < m_voxelsZ; ++k)
	{
		SlTextureLock firstLock;
		SlTextureLock secondLock;
		SlTextureLock thirdLock;
		first->m_platform.Lock(context, &firstLock, 0, k, 2);
		second->m_platform.Lock(context, &secondLock, 0, k, 2);
		third->m_platform.Lock(context, &thirdLock, 0, k, 2);
		// (not in the original: nothing to write to while the device is lost)
		const bool locked = firstLock.m_pBits != 0 && secondLock.m_pBits != 0 && thirdLock.m_pBits != 0;
		for (unsigned int j = 0; locked && j < m_voxelsY; ++j)
		{
			for (unsigned int i = 0; i < m_voxelsX; ++i)
			{
				SlSimdMath::SlVector4 point;
				SlSimdMath::SlVec(_mm_add_ps(_mm_set_ps(0.0f, static_cast<float>(k) * stepZ, static_cast<float>(j) * stepY, static_cast<float>(i) * stepX), origin)).Store(point);
				SeGiLightingCell lighting;
				SlSimdMath::SlVec(_mm_set1_ps(1.0f)).Store(lighting.m_rows[0]);
				SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(lighting.m_rows[1]);
				SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(lighting.m_rows[2]);
				SeGIManager::ms_pSE_RTTI_SINGLETON->GetLighting(point, lighting);
				SeGi_FloatsToHalfs(&lighting.m_rows[0].X(), reinterpret_cast< ::half*>(firstLock.m_pBits + firstLock.m_pitch * j + i * 8));
				SeGi_FloatsToHalfs(&lighting.m_rows[1].X(), reinterpret_cast< ::half*>(secondLock.m_pBits + secondLock.m_pitch * j + i * 8));
				SeGi_FloatsToHalfs(&lighting.m_rows[2].X(), reinterpret_cast< ::half*>(thirdLock.m_pBits + thirdLock.m_pitch * j + i * 8));
			}
		}
		first->m_platform.Unlock(context, &firstLock, 0, k);
		second->m_platform.Unlock(context, &secondLock, 0, k);
		third->m_platform.Unlock(context, &thirdLock, 0, k);
	}
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeGINodes.cpp", 1178);
	name = GetName();
	SlDebugPrintf(SlDebugLevel_Info, "Updated SeGiInstanceCameraVolume: %s <Done>", name);
}

// Created without two of the node flags (0x100 and 0x2000): OnRender and OnUpdate are called.
int SeGiInstanceCameraVolume::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceTransformNode::OnCreate();
}

int SeGiInstanceCameraVolume::OnCreateObjects()
{
	if (GetTexture(0).Get() == 0)
	{
		m_lastVolumeCount = 0;
		SlRenderer::AddRenderTask(this, &SeGiInstanceCameraVolume::CreateObjectsTask, 0, 0);
	}
	return 1;
}

// Main thread: while the active window draws deferred GI and the volume has its textures, a
// volume of some size hands its lighting settings to the render thread.
void SeGiInstanceCameraVolume::OnRender()
{
	const SePtr<SeWindowNode> window(SeWindowManager::ms_pActiveWindow);
	if (window.Get() != 0 && window->m_bRenderTaskPostProcessing && window->m_bRenderDeferred &&
		GetTexture(0).Get() != 0 && GetTexture(0)->GetTexture().Get() != 0)
	{
		const SlSceneRef<SlSceneDeferredGIShadingTask> task = window->GetDeferredGiTask();
		if (task.IsNull())
		{
			return;
		}
		SlSimdMath::SlVector4 extent;
		SlSimdMath::SlVec(_mm_sub_ps(SlSimdMath::SlVec(m_worldMax).m, SlSimdMath::SlVec(m_worldMin).m)).Store(extent);
		if (extent.X() > 0.01f)
		{
			GiShadingData data;
			data.m_pWindow = window.Get();
			data.m_pWindow->m_refCount.Increment();
			const float diffuseW = m_showGiOnly != 0 ? 0.0f : m_diffuseWeight;
			_mm_store_ps(&data.m_diffuse.X(), _mm_set_ps(diffuseW, m_giDuffuseColourMul[2] * m_giDiffuseIntensityMul,
				m_giDuffuseColourMul[1] * m_giDiffuseIntensityMul,
				m_giDuffuseColourMul[0] * m_giDiffuseIntensityMul));
			data.m_enable = m_enableGILighing;
			_mm_store_ps(&data.m_specular.X(), _mm_set_ps(m_giSpecularPowerMul, m_giSpecularIntensityMul * m_giSpecularColourMul[2],
				m_giSpecularIntensityMul * m_giSpecularColourMul[1],
				m_giSpecularIntensityMul * m_giSpecularColourMul[0]));
			data.m_bounds.m_min = m_worldMin;
			data.m_bounds.m_max = m_worldMax;
			SlRenderer::AddRenderTask(this, &SeGiInstanceCameraVolume::UpdateGiParams_Task, &data, sizeof(data));
		}
	}
}

// Main thread: the sizes are kept at least one voxel and snapped down to whole voxels, as is the
// node's position; the bounds are the snapped box around the snapped position. The textures are
// refreshed on the render thread when the manager's volume count changed since the last update,
// or (in the tools) when the first keyboard's key 0x2C was pressed.
void SeGiInstanceCameraVolume::OnUpdate()
{
	const float voxel = static_cast<float>(m_metersPerVoxel);
	m_width = m_width < voxel ? voxel : m_width;
	m_height = m_height < voxel ? voxel : m_height;
	m_depth = m_depth < voxel ? voxel : m_depth;
	const float snappedWidth = static_cast<float>(floor(m_width / voxel)) * voxel;
	m_snappedWidth = snappedWidth;
	const float snappedHeight = static_cast<float>(floor(m_height / voxel)) * voxel;
	m_snappedHeight = snappedHeight;
	const float snappedDepth = static_cast<float>(floor(m_depth / voxel)) * voxel;
	m_snappedDepth = snappedDepth;
	m_snappedPosition = m_world.row[3];
	float snapped[3] = { m_snappedPosition.X(), m_snappedPosition.Y(), m_snappedPosition.Z() };  // guessed name
	snapped[0] = static_cast<float>(floor(snapped[0] / voxel)) * voxel;
	snapped[1] = static_cast<float>(floor(snapped[1] / voxel)) * voxel;
	snapped[2] = static_cast<float>(floor(snapped[2] / voxel)) * voxel;
	SlSimdMath::SlVec(_mm_set_ps(1.0f, snapped[2], snapped[1], snapped[0])).Store(m_snappedPosition);
	const __m128 high = _mm_set_ps(0.0f, snappedDepth * 0.5f, snappedHeight * 0.5f,
		(snappedWidth * 0.5f));
	const __m128 low = _mm_set_ps(0.0f, -snappedDepth * 0.5f, -snappedHeight * 0.5f,
		(-snappedWidth * 0.5f));
	SlSimdMath::SlVec(_mm_min_ps(low, high)).Store(m_boundsMin);
	SlSimdMath::SlVec(_mm_max_ps(low, high)).Store(m_boundsMax);
	const __m128 position = SlSimdMath::SlVec(m_snappedPosition).m;
	const __m128 first = _mm_add_ps(SlSimdMath::SlVec(m_boundsMin).m, position);
	const __m128 second = _mm_add_ps(SlSimdMath::SlVec(m_boundsMax).m, position);
	SlSimdMath::SlVec(_mm_min_ps(first, second)).Store(m_worldMin);
	SlSimdMath::SlVec(_mm_max_ps(first, second)).Store(m_worldMax);
	bool refresh = false;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		const SlInputDeviceVector& keyboards = *SlInput::m_Keyboard;
		if (keyboards.size() > 0)
		{
			const SlKeyboard* const keyboard = static_cast<const SlKeyboard*>(keyboards[0]);
			if (keyboard != 0 && keyboard->GetKeyPressed(10, kSlKey_Space) != 0)
			{
				refresh = true;
			}
		}
	}
	const unsigned int count = static_cast<unsigned int>(InterlockedExchangeAdd(&SeGIManager::ms_pSE_RTTI_SINGLETON->m_volumes.m_count, 0));
	if (m_lastVolumeCount != count)
	{
		m_lastVolumeCount = count;
	}
	else if (!refresh)
	{
		return;
	}
	SlRenderer::AddRenderTask(this, &SeGiInstanceCameraVolume::UpdateVolume_Task, 0, 0);
}

int SeGiInstanceCameraVolume::OnScheduledForDeletion()
{
	SlRenderer::AddRenderTask(this, &SeGiInstanceCameraVolume::OnScheduledForDeletionTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}
