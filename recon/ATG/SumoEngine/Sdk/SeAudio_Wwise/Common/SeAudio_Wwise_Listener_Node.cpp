// A listener node keeps the window it follows, its Wwise listener index, whether it is spatialized,
// its speaker volumes and whether it feeds the audio and the motion pipelines; listener 0 always
// feeds the audio. Its position is its world matrix's translation.
#include "SeCore/Common/SeRTTI.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeCamera.h"

#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeRender/Common/SeWindow.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/SpeakerVolumes.h"
#include <new>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeAudio_WwiseManager.h"

void SeAudio_Wwise_Listener_InstanceNode::SetAttachedNode(SeWindowNode* window)
{
	m_pAttached = window;
}

void SeAudio_Wwise_Listener_InstanceNode::SetListenerIndex(unsigned int index)
{
	m_listenerIndex = index;
	if (index == 0)
	{
		m_audioEnabled = 1;
	}
}

SlSimdMath::SlVector4* SeAudio_Wwise_Listener_InstanceNode::GetPosition()
{
	return &m_world.row[3];
}

unsigned int SeAudio_Wwise_Listener_InstanceNode::GetListenerIndex() const
{
	return m_listenerIndex;
}

void SeAudio_Wwise_Listener_InstanceNode::SetSpatialized(int spatialized)
{
	m_spatialized = spatialized;
	SlAudio_Wwise::SetListenerSpatialization(m_listenerIndex, spatialized != 0, 0);
}

// Every render a listener takes the followed window camera's place (for a camera with flag 0x8,
// a frame looking down the camera's -z) as Wwise's listener and as its own local matrix (and the
// editor's initial matrix).

void SeAudio_Wwise_Listener_InstanceNode::SetSpeakerVolumes(const SpeakerVolumes& volumes)
{
	SpeakerVolumes* const own = &m_speakerVolumes;
	own->m_frontLeft = volumes.m_frontLeft;
	own->m_frontRight = volumes.m_frontRight;
	own->m_centre = volumes.m_centre;
	own->m_rearLeft = volumes.m_rearLeft;
	own->m_rearRight = volumes.m_rearRight;
	own->m_sideLeft = volumes.m_sideLeft;
	own->m_sideRight = volumes.m_sideRight;
	own->m_lfe = volumes.m_lfe;
	SlAudio_Wwise::SetListenerSpatialization(m_listenerIndex, m_spatialized != 0, own);
}

void SeAudio_Wwise_Listener_InstanceNode::SetAudioEnabled(int enabled)
{
	m_audioEnabled = enabled;
	SlAudio_Wwise::SetListenerPipeLine(m_listenerIndex, enabled != 0, m_motionEnabled != 0);
}

void SeAudio_Wwise_Listener_InstanceNode::SetMotionEnabled(int enabled)
{
	m_motionEnabled = enabled;
	SlAudio_Wwise::SetListenerPipeLine(m_listenerIndex, m_audioEnabled != 0, enabled != 0);
}

SE_RTTI* SeAudio_Wwise_Listener_InstanceNode::GetSE_RTTI() const  // 0x004FBC80
{
	return &SeAudio_Wwise_Listener_InstanceNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Listener_InstanceNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Listener_InstanceNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Listener_InstanceNode::GetManager() const  // 0x004FBC90
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Listener_InstanceNode::GetManagerListVisible()  // 0x004FBCB0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Listener_InstanceNode::GetMetaFileSerialise() const  // 0x004FBCC0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_Listener_InstanceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FBCD0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 20; the class's own override)
int SeAudio_Wwise_Listener_InstanceNode::OnReset()
{
	return 1;
}

// 0x0065AC90 folded into SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile on PC (vtable slot 38; the class's own override)
int SeAudio_Wwise_Listener_InstanceNode::OnPostLoadResolve()
{
	OnCreate();
	return 1;
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int SeAudio_Wwise_Listener_InstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

// the followed window's camera, none without a window
SeInstanceCameraNode* SeAudio_Wwise_Listener_InstanceNode::GetAttachedCamera() const
{
	const SeWindowNode* const window = m_pAttached;
	if (window != 0)
	{
		return window->m_pCamera.Get();
	}
	return 0;
}

// The listener definition: a transform definition node with node flag 0x20000 set.
SeAudio_Wwise_Listener_DefinitionNode::SeAudio_Wwise_Listener_DefinitionNode()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
}

SE_RTTI* SeAudio_Wwise_Listener_DefinitionNode::GetSE_RTTI() const  // 0x004FBD50
{
	return &SeAudio_Wwise_Listener_DefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeAudio_Wwise_Listener_DefinitionNode::GetSE_RTTIPtr() const
{
	return &SeAudio_Wwise_Listener_DefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeAudio_Wwise_Listener_DefinitionNode::GetManager() const  // 0x004FBD60
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAudio_Wwise_Listener_DefinitionNode::GetManagerListVisible()  // 0x004FBD80
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAudio_Wwise_Listener_DefinitionNode::GetMetaFileSerialise() const  // 0x004FBD90
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAudio_Wwise_Listener_DefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004FBDA0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 19; the class's own override)
void SeAudio_Wwise_Listener_DefinitionNode::OnUpdate()
{
}

// made: not hidden (flag 0x100), node flag 0x2000 cleared, flags 1, 2 and 4 set, the local matrix
// not yet dirty (transform flag bit 0); then the base part
int SeAudio_Wwise_Listener_InstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoRenderCallback);
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	m_bInheritTransforms = 0;
	return 1;
}

void SeAudio_Wwise_Listener_InstanceNode::OnRender()
{
	const SeWindowNode* const window = m_pAttached;
	if (window == 0 || window->m_pCamera.Get() == 0)
	{
		return;
	}
	const SeInstanceCameraNode* const camera = window->m_pCamera.Get();
	SlSimdMath::SlMatrix4 world;
	SlSimdMath::CopyMatrix(world, camera->m_world);
	const bool lookAlongZ = window->m_pCamera.Get()->m_cameraFlags.m_leftHanded != 0;
	if (lookAlongZ)
	{
		using SlSimdMath::SlVec;
		const SlVec forward = SlSimdMath::Normalise3(SlVec(world.row[2]) * -1.0f);
		const SlVec right = SlSimdMath::Normalise3(SlSimdMath::Cross3(SlVec(world.row[1]), forward));
		const SlVec up = SlSimdMath::Normalise3(SlSimdMath::Cross3(forward, right));
		SlSimdMath::SlMatrix4 frame;
		right.Store(frame.row[0]);
		up.Store(frame.row[1]);
		forward.Store(frame.row[2]);
		frame.row[3] = world.row[3];
		SlAudio_Wwise::SetListenersPosition(frame, m_listenerIndex);
		SlSimdMath::CopyMatrix(m_local, frame);
		m_bLocalChanged = 1;
		SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_initialMatrix, m_local);
		}
	}
	else
	{
		SlAudio_Wwise::SetListenersPosition(world, m_listenerIndex);
		SlSimdMath::CopyMatrix(m_local, world);
		m_bLocalChanged = 1;
		SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_initialMatrix, m_local);
		}
	}
}

SePtr<SeInstanceNode> SeAudio_Wwise_Listener_DefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeAudio_Wwise_Listener_InstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeAudio_Wwise_Listener_InstanceNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeAudio_Wwise_Listener_InstanceNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return SePtr<SeInstanceNode>(instance.Get());
}
