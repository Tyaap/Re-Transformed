#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "World.h"

class SlInputDevice;

void PopUpManager::UpdateRenderLists()
{
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	m_pKeptGamepad = m_pGamepad;
	m_pGamepad = 0;
	const unsigned int viewport = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
	for (unsigned int i = 0; i < m_requests.GetSize(); ++i)
	{
		m_requests[i].m_defaultButton = viewport;
	}
	if (m_current.m_displayed != 0)
	{
		m_current.m_defaultButton = viewport;
		RequeueShownDialog();
	}
}

void PopUpManager::FlushRequests()
{
	for (unsigned int i = 0; i < m_requests.GetSize(); ++i)
	{
		m_requests[i].m_defaultButton = 0;
	}
	if (m_current.m_displayed != 0)
	{
		m_current.m_defaultButton = 0;
		RequeueShownDialog();
	}
	SlInputDevice* const kept = m_pKeptGamepad;
	m_pKeptGamepad = 0;
	m_pGamepad = kept;
}
