// A marker of a SumoTool scene: its data (the table entry's, kept in m_pDefinition) names the key
// frames (found in the load set's key frame library) and the object it marks (found in the object
// manager); both are stored back in the data and kept in the object.
#include "Libraries/SeSumoTool/SumoTool/Siff/GouraudObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GroupObject.h"
#include "CMarkerObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"

#include "Libraries/Race/Source/GameEffect.h"
#include "Libraries/Race/Source/RacingGame/GameEffectAirDust.h"
#include "Libraries/Race/Source/RacingGame/GameEffectAllStar.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "KeyFrameManager.h"
#include "ObjectManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmTextureManager.h"
#include "SeUtils/Common/SeRamp.h"
#include "SePostFx/Common/SeFSAANode.h"
#include "SeUtils/Common/SeDynamicCubeMapRenderer.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherAllStarEffects.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncher_Rocket.h"
#include "SlMemory/Common/SlMemory.h"

CMarkerObject::CMarkerObject(const Siff::Object::TableEntry* entry)
{
	m_pTableEntry = entry;
	Siff::Object::MarkerObject* const data = static_cast<Siff::Object::MarkerObject*>(entry->m_pData);
	m_pDefinition = data;
	data->m_pKeyFrames = entry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(data->m_keyFrameHash);
	m_pKeyFrames = m_pDefinition->m_pKeyFrames;
	Siff::Object::MarkerObject* const same = m_pDefinition;
	same->m_pTarget = g_object_manager.GetSmObject(same->m_targetId);
	m_pLinkedParent = m_pDefinition->m_pTarget;
}

int CMarkerObject::GetObjectSize()
{
	return 316;
}

bool CMarkerObject::Render()
{
	return true;
}

// 0x0049B480 folded into CGroupObject::GetLayer on PC (identical code)
int CMarkerObject::GetLayer() const
{
	return m_pDefinition->m_layer;
}

// 0x0049CD50 folded into CGroupObject::SetLayer on PC (identical code)
void CMarkerObject::SetLayer(int layer)
{
	m_pDefinition->m_layer = layer;
}
