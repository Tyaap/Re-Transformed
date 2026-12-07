// Identifiers that are not from the matched symbols are descriptive guesses: SumoAvatarInstance::m_SE_RTTI (the SE_RTTI
// object).
#include "SeCore/Common/SeRTTI.h"
#include "SumoAvatarInstance.h"

#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"

class SeMenu;

SeManagerBase* SumoAvatarInstance::GetManager() const
{
	SeManagerBase** const managerPtr = m_SE_RTTI.m_ppManager;
	if (managerPtr != 0 && *managerPtr != 0)
	{
		return *managerPtr;
	}
	return 0;
}

int SumoAvatarInstance::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SumoAvatarInstance::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SumoAvatarInstance::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The avatar instance registers no attributes of its own and does not call the base class.
void SumoAvatarInstance::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	SeInstanceTransformNode::m_SE_RTTI.m_classShowInEditor = 0;
}

// the scene object the avatar draws with, counted
SlSceneRef<SlSceneObject > SumoAvatarInstance::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject >(m_task.Get());
}
