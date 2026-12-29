#include "SeCore/Common/SeRTTI.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SeCubeMapRenderer.h"
#include "SeDynamicCubeMapRenderer.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeUtilsManager.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeRender/Common/SeWindow.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeRender/Common/SeCamera.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlTexture.inl"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SeRender/Common/SeTexture.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlCore/Common/SlDebug.h"
#include <string.h>
#include <intrin.h>

class SeMenu;

namespace
{
	static const SlSimdConst::Vec4 kMinusOne = { { -1.0f, -1.0f, -1.0f, -1.0f } };
}

// The definition (shared by both cube map renderers): 256 pixels a side, the default grey
// clear colour, near plane 1 and far plane 100000, the flags clear
// with format 1 in the low byte.

SlColourfRGBA g_SeDefaultClearColour(0.5f, 0.5f, 0.5f, 1.0f);  // 0x00B12084

SeManagerBase* SeInstanceCubeMapRendererNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeInstanceCubeMapRendererNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceCubeMapRendererNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceCubeMapRendererNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The cube map renderer is laid out like the dynamic one (SeDynamicCubeMapRenderer.cpp): six windows,
// cameras and depth textures, the cube map texture, the render texture and the face flags. Its updates go
// to the second queue of the utilities manager (its frame callbacks; the dynamic renderer's go to the
// lasting ones), its render message (kind 6, its flag set) queues the face render task (RenderFacesTask,
// value 0x40) or the flush task (UpdateFaceCamerasTask, value 0x41). The class name hash accessor
// (GetClassNameIdHash) and OnDelete are shared with the other node classes and with the dynamic renderer.

// The editor attributes of both cube map definitions (one function for both): the resolution, the texture format
// (the low byte of the flag word, with its named values), the near and far planes, the clear colour, the flags
// "ForwardRender" (bit 12), "ContinuousUpdate" (bit 8) and "ForceWorldAligned" (bit 9), the cycle type (bits
// 10..11: faces per update) and the flag word as a whole.
void SeDefinitionCubeMapRendererNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("CubeMapResolution", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_resolution, 1, -1, -1, 0);
	SeAttribute* const format = attributes->AddChild("CubeMapFormat", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_flags, 8, 0, -1, 0);
	format->AddEnumValue("A8 R8 G8 B8", 1);
	format->AddEnumValue("L8", 2);
	format->AddEnumValue("G16 R16", 3);
	format->AddEnumValue("R16F", 11);
	format->AddEnumValue("G16F R16F", 12);
	format->AddEnumValue("A16F B16F G16F R16F", 13);
	format->AddEnumValue("R32F", 15);
	format->AddEnumValue("G32F R32F", 16);
	format->AddEnumValue("A32F B32F G32F R32F", 17);
	attributes->AddChild("NearPlane", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_nearPlane, 1, -1, -1, 0);
	attributes->AddChild("FarPlane", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_farPlane, 1, -1, -1, 0);
	attributes->AddChild("ClearColour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_clearColour, 1, -1, -1, 0);
	attributes->AddChild("ForwardRender", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 0xC, -1, 0);
	attributes->AddChild("ContinuousUpdate", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 8, -1, 0);
	attributes->AddChild("ForceWorldAligned", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 9, -1, 0);
	SeAttribute* const cycle = attributes->AddChild("CycleType", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_flags, 2, 0xA, -1, 0);
	cycle->AddEnumValue("6x1 Render", kCycleType_6x1);
	cycle->AddEnumValue("3x2 Renders", kCycleType_3x2);
	cycle->AddEnumValue("2x3 Renders", kCycleType_2x3);
	cycle->AddEnumValue("1x6 Renders", kCycleType_1x6);
	attributes->AddChild("SeDefinitionCubeMapRendererNodeFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_flags, 1, -1, -1, 0);
}

// Created without the render and update callbacks.
int SeInstanceCubeMapRendererNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceTransformNode::OnCreate();
}

SE_RTTI* SeInstanceCubeMapRendererNode::GetSE_RTTI() const
{
	return &SeInstanceCubeMapRendererNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceCubeMapRendererNode::GetSE_RTTIPtr() const
{
	return &SeInstanceCubeMapRendererNode::m_SE_RTTI;
}

int SeInstanceCubeMapRendererNode::OnCreatedObjectFromFile()
{
	return 1;
}

// 0x0056B980 folded on PC with SeInstanceDynamicCubeMapRendererNode::OnRegisterAttributes
void SeInstanceCubeMapRendererNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("CubeMapScene", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_renderTexture, 1, -1, -1, 0);
	attributes->AddChild("CaptureNextCycle", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_faceFlags, 1, 11, -1, 0);
	attributes->AddChild("CapturePath", SeDataType(11, 0, 0x7FFFFFFF), &m_capturePath, 1, -1, -1, 0);
}

// 0x0056C6C0 folded on PC with SeInstanceDynamicCubeMapRendererNode::OnScheduledForDeletion
int SeInstanceCubeMapRendererNode::OnScheduledForDeletion()
{
	DestroyObjects();
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// 0x0056D690 folded on PC with SeInstanceDynamicCubeMapRendererNode::OnTrigger
void SeInstanceCubeMapRendererNode::OnTrigger()
{
	// (m_faceFlags: changed in one step, not in the original: the main and the render thread each change bits of it)
	_InterlockedOr(reinterpret_cast<volatile long*>(&m_faceFlags), kFace_Triggered);
}

// 0x0056DAE0 folded on PC with SeInstanceDynamicCubeMapRendererNode::OnRegisterNode
void SeInstanceCubeMapRendererNode::OnRegisterNode()
{
	const char* name = GetName();
	SetObjectNames(name);
}

// 0x0056E5D0 folded on PC with SeInstanceDynamicCubeMapRendererNode::OnDelete
void SeInstanceCubeMapRendererNode::OnDelete()
{
	SeInstanceNode::OnDelete();
	DestroyObjects();
}

SeDefinitionCubeMapRendererNode::SeDefinitionCubeMapRendererNode()
{
	m_nearPlane = 1.0f;
	m_flags = 0;
	m_farPlane = 100000.0f;
	m_resolution = 256;
	m_clearColour = g_SeDefaultClearColour;
	m_format = 1;
}

// The run-time class information accessors of the definition.
SE_RTTI* SeDefinitionCubeMapRendererNode::GetSE_RTTI() const
{
	return &SeDefinitionCubeMapRendererNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionCubeMapRendererNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionCubeMapRendererNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionCubeMapRendererNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDefinitionCubeMapRendererNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionCubeMapRendererNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionCubeMapRendererNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeDefinitionCubeMapRendererNode::~SeDefinitionCubeMapRendererNode()
{
}

// a node queued for this frame's render callbacks (with a reference)
void SeUtilsManager::AddFrameCallback(SeNodeBase* node)
{
	// (the lock is not in the original: SeUtilsManager.cpp)
	const SlMutexLock lock(g_SeUtils_frameCallbackLock);
	m_frameCallbacks.PushBack(node);
}

void SeInstanceCubeMapRendererNode::OnUpdate()
{
	if ((m_faceFlags & kFace_Triggered) != 0)
	{
		_InterlockedAnd(reinterpret_cast<volatile long*>(&m_faceFlags), ~kFace_Triggered);
		SeUtilsManager::ms_pSE_RTTI_SINGLETON->AddFrameCallback(this);
	}
}

void SeInstanceCubeMapRendererNode::SetupFaceCamera(unsigned int face)
{
	using namespace SlSimdMath;
	const SeDefinitionCubeMapRendererNode* const definition = GetDefinitionPtr<const SeDefinitionCubeMapRendererNode*>();
	m_windows[face]->m_backgroundColour = definition->m_clearColour;
	const unsigned int worldAligned = definition->m_bits.m_forceWorldAligned;
	const float* x = worldAligned == 0 ? &m_world.row[0].X() : &g_SlVector4_XAxis.X();
	const float* y = &m_world.row[1].X();
	const float* z;
	if (worldAligned != 0)
	{
		y = &g_SlVector4_YAxis.X();
		z = &g_SlVector4_ZAxis.X();
	}
	else
	{
		z = &m_world.row[2].X();
	}
	SeInstanceCameraNode* camera = m_cameras[face].Get();
	SlVec row0(&camera->m_local.row[0].X());
	SlVec row1(&camera->m_local.row[1].X());
	SlVec row2(&camera->m_local.row[2].X());
	camera->m_bInheritTransforms = 0;
	camera = m_cameras[face].Get();
	camera->m_nearPlane = definition->m_nearPlane;
	camera->m_farPlane = definition->m_farPlane;
	const SlVec position(&m_world.row[3].X());
	switch (face)
	{
	case 0:
		row0 = SlVec(z) * SlVec(kMinusOne.f);
		row2 = SlVec(x);
		row1 = SlVec(y);
		break;
	case 1:
		row0 = SlVec(z);
		row2 = SlVec(x) * SlVec(kMinusOne.f);
		row1 = SlVec(y);
		break;
	case 2:
		row0 = SlVec(x);
		row1 = SlVec(z);
		row2 = SlVec(y);
		break;
	case 3:
		row0 = SlVec(x);
		row1 = SlVec(z) * SlVec(kMinusOne.f);
		row2 = SlVec(y) * SlVec(kMinusOne.f);
		break;
	case 4:
		row0 = SlVec(x) * SlVec(kMinusOne.f);
		row2 = SlVec(z) * SlVec(kMinusOne.f);
		row1 = SlVec(y);
		break;
	case 5:
		row0 = SlVec(x);
		row2 = SlVec(z);
		row1 = SlVec(y);
		break;
	}
	camera = m_cameras[face].Get();
	row0.Store(camera->m_local.row[0]);
	row1.Store(camera->m_local.row[1]);
	row2.Store(camera->m_local.row[2]);
	position.Store(camera->m_local.row[3]);
	camera->m_bLocalChanged = 1;
	camera->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		camera->m_initialMatrix.row[0] = camera->m_local.row[0];
		camera->m_initialMatrix.row[1] = camera->m_local.row[1];
		camera->m_initialMatrix.row[2] = camera->m_local.row[2];
		camera->m_initialMatrix.row[3] = camera->m_local.row[3];
	}
	m_cameras[face]->OnUpdateWorldTransform();
	m_cameras[face].Get()->BuildCameraMatrices();
}

void SeInstanceCubeMapRendererNode::ResetFacesTask(SlRenderContext&, void*)
{
	m_nextFace = 0;
	_InterlockedOr(reinterpret_cast<volatile long*>(&m_faceFlags), kFace_Rendering);
	const SeDefinitionCubeMapRendererNode* const definition = GetDefinitionPtr<const SeDefinitionCubeMapRendererNode*>();
	for (unsigned int face = 0; face < 6; ++face)
	{
		SeWindowNode* const window = m_windows[face].Get();
		if (window != 0)
		{
			unsigned int& flags = window->m_flags;
			flags ^= ((~(definition->m_flags >> 12) << 13) ^ flags) & 0x2000;
		}
	}
	SeUtilsManager::ms_pSE_RTTI_SINGLETON->AddFrameCallback(this);
}

void SeInstanceCubeMapRendererNode::UpdateFaceCamerasTask(SlRenderContext&, void*)
{
	if (m_nextFace < 0)
	{
		for (int face = 0; face < 6; ++face)
		{
			SeWindowNode* const window = m_windows[face].Get();
			SeInstanceCameraNode* const windowCamera = window->m_pCamera;
			if (windowCamera != 0)
			{
				windowCamera->SignalDirty();
				windowCamera->m_world.row[3] = m_world.row[3];  // (outside the test in the original)
			}
			SetupFaceCamera(face);
			window->UpdateRenderThreadCamera(SePtr<SeInstanceCameraNode>(m_cameras[face].Get()));
		}
	}
}

void SeInstanceCubeMapRendererNode::CreateObjectsTask(SlRenderContext& context, void*)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		const SeDefinitionCubeMapRendererNode* const definition = static_cast<const SeDefinitionCubeMapRendererNode*>(m_pDefinition.Get());
		if (definition != 0)
		{
			if (m_cubeTexture.Get() != 0)
			{
				SlTextureCreationParams params;
				params.m_width = definition->m_resolution;
				params.m_height = params.m_width;
				params.m_renderTarget = 1;
				params.m_cubeMap = 1;
				params.m_format = definition->m_bits.m_format;
				SlResPtr<SlTexture> texture = SlTexture_Create();
				texture->Create(context, params);
				m_cubeTexture->SetTexture(texture);
			}
			for (unsigned int face = 0; face < 6; ++face)
			{
				if (m_depthTextures[face].Get() != 0)
				{
					SlTextureCreationParams params;
					params.m_width = definition->m_resolution;
					params.m_height = params.m_width;
					params.m_format = 8;
					SlResPtr<SlTexture> texture = SlTexture_Create();
					texture->Create(context, params);
					m_depthTextures[face]->SetTexture(texture);
				}
				SeWindowNode* const window = m_windows[face].Get();
				const SePtr<SeDefinitionTextureNode>* target = &m_cubeTextureOverride;
				if (target->Get() == 0)
				{
					target = &m_cubeTexture;
				}
				window->SetRenderTarget(0, *target);
				m_windows[face].Get()->SetRenderTargetFaceOrSlice(0, face);
				m_windows[face].Get()->SetRenderTarget(1, m_depthTextures[face]);
			}
		}
	}
	_InterlockedOr(reinterpret_cast<volatile long*>(&m_faceFlags), kFace_ObjectsCreated);
	for (unsigned int face = 0; face < 6; ++face)
	{
		SeWindowNode* const window = m_windows[face].Get();
		if (window != 0)
		{
			SeWindowManager::AddActiveWindow(SePtr<SeWindowNode>(window));
		}
	}
}

void SeInstanceDynamicCubeMapRendererNode::OnDelete()
{
	SeInstanceNode::OnDelete();
	DestroyObjects();
}

// The object handling of the cube map renderer.
void SeInstanceCubeMapRendererNode::RemoveWindows()
{
	for (unsigned int face = 0; face < 6; ++face)
	{
		SeWindowNode* const window = m_windows[face].Get();
		if (window != 0)
		{
			SeWindowManager::RemoveActiveWindow(SePtr<SeWindowNode>(window));
		}
	}
}

void SeInstanceCubeMapRendererNode::AddWindows()
{
	for (unsigned int face = 0; face < 6; ++face)
	{
		SeWindowNode* const window = m_windows[face].Get();
		if (window != 0)
		{
			SeWindowManager::AddActiveWindow(SePtr<SeWindowNode>(window));
		}
	}
}

void SeInstanceCubeMapRendererNode::HideFace(unsigned int face)
{
	if (face >= 6 || m_windows[face].Get() == 0)
	{
		return;
	}
	SeNodeBase* window = m_windows[face].Get();
	window->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	window = m_windows[face].Get();
	window->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
}

void SeInstanceCubeMapRendererNode::DestroyObjects()
{
	RemoveWindows();
	for (unsigned int face = 0; face < 6; ++face)
	{
		m_depthTextures[face] = 0;
		m_windows[face] = 0;
		m_cameras[face] = 0;
	}
	m_cubeTexture = 0;
	m_renderTexture = static_cast<SeNodeBase*>(0);
}

void SeInstanceCubeMapRendererNode::SetObjectNames(const char* name)
{
	const char* const kFaces[6] = { "_xp", "_xn", "_yp", "_yn", "_zp", "_zn" };  // a local table (0x0056D7B0)
	for (unsigned int face = 0; face < 6; ++face)
	{
		if (m_cameras[face].Get() != 0)
		{
			SlStringT<char> text(name);
			SlStringT<char>::IntConcat(text, "_Camera", SlStringT<char>::IntGetLength("_Camera"));
			SlStringT<char>::IntConcat(text, kFaces[face], SlStringT<char>::IntGetLength(kFaces[face]));
			m_cameras[face].Get()->SetUidName(text.AsChar(), 1);
		}
		if (m_windows[face].Get() != 0)
		{
			SlStringT<char> text(name);
			SlStringT<char>::IntConcat(text, "_Window", SlStringT<char>::IntGetLength("_Window"));
			SlStringT<char>::IntConcat(text, kFaces[face], SlStringT<char>::IntGetLength(kFaces[face]));
			m_windows[face].Get()->SetUidName(text.AsChar(), 1);
		}
		if (m_depthTextures[face].Get() != 0)
		{
			SlStringT<char> text(name);
			SlStringT<char>::IntConcat(text, "_DepthTexture", SlStringT<char>::IntGetLength("_DepthTexture"));
			SlStringT<char>::IntConcat(text, kFaces[face], SlStringT<char>::IntGetLength(kFaces[face]));
			m_depthTextures[face].Get()->SetUidName(text.AsChar(), 1);
		}
	}
	if (m_cubeTexture.Get() != 0)
	{
		SlStringT<char> text(name);
		SlStringT<char>::IntConcat(text, "_CubeMapTexture", SlStringT<char>::IntGetLength("_CubeMapTexture"));
		m_cubeTexture.Get()->SetUidName(text.AsChar(), 1);
	}
}

void SeInstanceCubeMapRendererNode::FinishFacesTask(SlRenderContext& context, void* data)
{
	if ((m_faceFlags & kFace_Capture) != 0)
	{
		_InterlockedAnd(reinterpret_cast<volatile long*>(&m_faceFlags), ~kFace_Capture);
		if (m_capturePath.m_pData != 0 && *m_capturePath.m_pData != 0)
		{
			if (m_cubeTextureOverride.Get() != 0)
			{
				SlResPtr<SlTexture> texture = m_cubeTextureOverride.Get()->GetTexture();
				texture->m_platform.SaveToFile(context, m_capturePath.AsChar());
			}
			else
			{
				SlResPtr<SlTexture> texture = m_cubeTexture.Get()->GetTexture();
				texture->m_platform.SaveToFile(context, m_capturePath.AsChar());
			}
		}
	}
	const SeDefinitionCubeMapRendererNode* const definition = GetDefinitionPtr<const SeDefinitionCubeMapRendererNode*>();
	int faces = -1;
	switch (definition->m_bits.m_cycleType)
	{
	case SeDefinitionCubeMapRendererNode::kCycleType_6x1:
		faces = 1;
		break;
	case SeDefinitionCubeMapRendererNode::kCycleType_3x2:
		faces = 2;
		break;
	case SeDefinitionCubeMapRendererNode::kCycleType_2x3:
		faces = 3;
		break;
	case SeDefinitionCubeMapRendererNode::kCycleType_1x6:
		faces = 6;
		break;
	}
	for (int face = m_nextFace - faces; face < 6; ++face)
	{
		if (static_cast<unsigned int>(face) < 6 && m_windows[face].Get() != 0)
		{
			SeNodeBase* window = m_windows[face].Get();
			window->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			window = m_windows[face].Get();
			window->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
		}
	}
	if (definition->m_bits.m_continuousUpdate != 0)
	{
		ResetFacesTask(context, data);
	}
	_InterlockedAnd(reinterpret_cast<volatile long*>(&m_faceFlags), ~kFace_Rendering);
	_InterlockedOr(reinterpret_cast<volatile long*>(&m_faceFlags), 0xFF);
	m_cubeTextureOverride = 0;
}

void SeInstanceCubeMapRendererNode::RenderFacesTask(SlRenderContext& context, void* data)
{
	const signed char counter = m_nextFace;
	if (counter < 0)
	{
		ResetFacesTask(context, data);
		return;
	}
	const SeDefinitionDynamicCubeMapRendererNode* const definition =
		GetDefinitionPtr<const SeDefinitionDynamicCubeMapRendererNode*>();
	if (counter < 6)
	{
		int faces = -1;
		switch (definition->m_bits.m_cycleType)
		{
		case SeDefinitionDynamicCubeMapRendererNode::kCycleType_6x1:
			faces = 1;
			break;
		case SeDefinitionDynamicCubeMapRendererNode::kCycleType_3x2:
			faces = 2;
			break;
		case SeDefinitionDynamicCubeMapRendererNode::kCycleType_2x3:
			faces = 3;
			break;
		case SeDefinitionDynamicCubeMapRendererNode::kCycleType_1x6:
			faces = 6;
			break;
		}
		for (int face = counter - faces; face < m_nextFace; ++face)
		{
			if (face >= 0)
			{
				HideFace(face);
			}
		}
		for (int shown = 0; shown < definition->GetFacesPerUpdate(); ++shown)
		{
			const unsigned int face = m_nextFace;
			if (face < 6 && m_windows[face].Get() != 0)
			{
				SeNodeBase* window = m_windows[face].Get();
				window->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
				window = m_windows[face].Get();
				window->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
			}
			++m_nextFace;
		}
		SeUtilsManager::ms_pSE_RTTI_SINGLETON->AddFrameCallback(this);
	}
	else
	{
		FinishFacesTask(context, data);
	}
}

void SeInstanceCubeMapRendererNode::OnMessage(SeMessageBase* message)
{
	SeInstanceNode::OnMessage(message);
	if (message->m_group != 0 && message->m_kind == SeMessageKind_Class)
	{
		if (message->m_id == SeUtilsManager::kRenderCallback_PostDisplayLists)
		{
			SlRenderer::AddRenderTask(this, &SeInstanceCubeMapRendererNode::RenderFacesTask, 0, 0);
		}
		if (message->m_id == SeUtilsManager::kRenderCallback_PostTraversal)
		{
			SlRenderer::AddRenderTask(this, &SeInstanceCubeMapRendererNode::UpdateFaceCamerasTask, 0, 0);
		}
	}
}

int SeInstanceCubeMapRendererNode::Initialise()
{
	m_renderTexture = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
	float clearColour[4];
	clearColour[0] = 0.0f;
	clearColour[1] = 0.0f;
	clearColour[2] = 0.0f;
	clearColour[3] = 1.0f;
	for (unsigned int face = 0; face < 6; ++face)
	{
		m_cameras[face] = SeCreateNode<SeInstanceCameraNode>();
		m_cameras[face]->m_fov = 90.0f;
		m_cameras[face]->SetAspect(1.0f);
		m_cameras[face]->m_nearPlane = 0.5f;
		m_cameras[face]->m_farPlane = 100000.0f;
		m_cameras[face]->m_cameraFlags.m_perspective = 1;
		SeNodeBase* const camera = m_cameras[face].Get();
		camera->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
		m_windows[face] = SeCreateNode<SeWindowNode>();
		m_windows[face]->m_pCamera = SePtr<SeInstanceCameraNode>(m_cameras[face].Get());
		m_windows[face]->m_bUnknownBit11 = 0;
		m_windows[face]->AddScene(SePtr<SeInstanceSceneNode>(static_cast<SeInstanceSceneNode*>(m_renderTexture.Get())));
		m_windows[face]->m_bClearColourRGBA = 1;
		m_windows[face]->m_bClearDepth = 1;
		m_windows[face]->m_bClearStencil = 1;
		SeWindowNode* const window = m_windows[face].Get();
		window->m_backgroundColour[0] = clearColour[0];
		window->m_backgroundColour[1] = clearColour[1];
		window->m_backgroundColour[2] = clearColour[2];
		window->m_backgroundColour[3] = clearColour[3];
		m_windows[face]->m_bRenderDeferred = 1;
		m_windows[face]->m_bEnableRenderDebug = 0;
		m_windows[face]->m_bAutoAspectCamera = 0;
		m_windows[face]->m_bRenderTaskPostProcessing = 0;
		m_windows[face]->m_renderMask = SlSceneLayer_View0 | SlSceneLayer_Light0;
		SeNodeBase* node = m_windows[face].Get();
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRenderDebug);
		m_windows[face]->m_bEnableRenderDebug = 0;
		node = m_windows[face].Get();
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
		node = m_windows[face].Get();
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_DontShow, 0);
		SlRenderer::AddRenderTask(m_windows[face].Get(), &SeWindowNode::UpdateTargets_Task, 0, 0);
		const char* windowName = m_windows[face]->GetName();
		SlStringT<char> name(windowName);
		SlStringT<char> faceName;
		faceName.Sprintf("CubeMapRender_Face_%d_%s", face, name.AsChar());
		m_depthTextures[face] = SeCreateNode<SeDefinitionTextureNode>();
		node = m_depthTextures[face].Get();
		node->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	}
	m_cubeTexture = SeCreateNode<SeDefinitionTextureNode>();
	SeNodeBase* const cube = m_cubeTexture.Get();
	cube->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	SlRenderer::AddRenderTask(this, &SeInstanceCubeMapRendererNode::CreateObjectsTask, 0, 0);
	const char* ownName = GetName();
	SetObjectNames(ownName);
	return 1;
}

// Render task: the objects are renamed "<name>_DEAD_<time stamp>" and destroyed, the node is
// initialised again (new objects) and its windows added.
void SeInstanceCubeMapRendererNode::FlushAndResetObjectsTask(SlRenderContext&, void*)
{
	const char* name = GetName();
	SlStringT<char> dead;
	dead.Sprintf("%s_DEAD_", name);
	SeNodeBase::AppendTimeStamp(dead);
	SetObjectNames(dead.AsChar());
	DestroyObjects();
	Initialise();
	AddWindows();
}

// The definition makes its instance under the given name or under its own (with its timestamp), fills it in and
// initialises it.
SePtr<SeInstanceNode> SeDefinitionCubeMapRendererNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceCubeMapRendererNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceCubeMapRendererNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceCubeMapRendererNode>(this, ownName, m_uid);
	}
	SeInstanceCubeMapRendererNode* const node = instance.Get();
	SeDefinitionNode::InstanceDataAndHeirarchy(node, parent, flags);
	InstanceData(node);
	node->Initialise();
	return SePtr<SeInstanceNode>(node);
}

SeOnGameResult SeInstanceCubeMapRendererNode::OnGameStop(unsigned int stopType)
{
	if (stopType == 0 && SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		const SeDefinitionCubeMapRendererNode* const definition = GetDefinitionPtr<const SeDefinitionCubeMapRendererNode*>();
		if (m_cubeTexture.Get() != 0)
		{
			int changed = 0;
			if (m_cubeTexture->GetTexture()->m_width != definition->m_resolution)
			{
				changed = 1;
			}
			if (m_cubeTexture->GetTexture()->m_format != (definition->m_flags & 0xFF) || changed != 0)
			{
				RemoveWindows();
				SlRenderer::AddRenderTask(this, &SeInstanceCubeMapRendererNode::FlushAndResetObjectsTask, 0, 0);
			}
		}
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}
