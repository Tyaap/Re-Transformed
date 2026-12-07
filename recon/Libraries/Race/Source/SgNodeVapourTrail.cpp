#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeManagedNode.h"
#include "Libraries/Race/Source/SgNodeVapourTrail.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeApp.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeSceneGraph/Common/SeTransform.h"

#include "Libraries/Race/Source/DriftZone.h"

#include "Libraries/Race/Source/GameEffectSlipstream.h"

#include "SlRender/Common/SlVertexDeclaration.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The run-time class information accessors of the node classes above: GetManager returns the manager the class' SE_RTTI block points
// at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns the block
// itself. The blocks are statics; each is declared extern below. The g_<Class>_RTTI names are descriptive.

class SeMenu;

SeTrailManager* SeTrailManager::ms_pSE_RTTI_SINGLETON;       // 0x00E9A430

void SeTrailManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

// the vertex declaration starts empty (its SlResPtr constructor)
SeTrailManager::SeTrailManager()
{
}

SE_RTTI* SeTrailManager::GetSE_RTTI() const
{
	return &SeTrailManager::m_SE_RTTI;
}

SE_RTTI* SeTrailManager::GetSE_RTTIPtr() const
{
	return &SeTrailManager::m_SE_RTTI;
}

int SeTrailManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeTrailManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeTrailManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* SeTrailManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// the vertex declaration goes with the manager (a counted member), then the manager base
SeTrailManager::~SeTrailManager()
{
}

void SeTrailManager::OnClose()
{
}

void SeTrailManager::OnDeleteObjects()
{
}

// 0x0067F970 folded on PC with DriftZoneMarkerManager::OnOpen
int SeTrailManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 2);
	return 1;
}

// OnPostUpdate: with any trails registered (m_pInstances, under m_instanceLock, kept in use by m_instanceWalks while walked) each trail
// that is not disabled or a template (flags 0x5000) does its post update.
void SeTrailManager::OnPostUpdate()
{
	m_instanceLock.Lock();
	const int count = static_cast<int>(m_pInstances->size());
	m_instanceLock.Unlock();
	if (count == 0)
	{
		return;
	}
	m_instanceLock.Lock();
	++m_instanceWalks;
	for (SeManagedNodeMap::const_iterator node = m_pInstances->begin(); node != m_pInstances->end(); ++node)
	{
		SeNodeBase* const trail = node->second;
		if (trail != 0 && (trail->m_nodeFlags & (SeNodeBaseFlag_InLimbo | SeNodeBaseFlag_ReadyForDeletion)) == 0)
		{
			trail->OnPostUpdate();
		}
	}
	--m_instanceWalks;
	m_instanceLock.Unlock();
}

void SeTrailManager::CreateObjectsTask(SlRenderContext& context, void*)
{
	m_vertexDeclaration = SlVertexDeclaration_Create();
	SlVertexElement* const elements = m_vertexDeclaration.Get()->SetNumElements(context, 3);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 0xC, SlVertexElementType_Float, 4, SlVertexElementUsage_Colour);
	elements[2].Set(0, 0x1C, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord);
	m_vertexDeclaration.Get()->Create(context);
}

// the trails' render objects made on the render thread
int SeTrailManager::OnCreateObjects()
{
	SlRenderer::AddRenderTask(this, &SeTrailManager::CreateObjectsTask, 0, 0);
	return 1;
}
