#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"

#include "Libraries/Race/Source/ViewportManager.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "World.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Init: the number of views comes from the camera manager;
// with more than one, the views are laid out for one fewer when some racer is a GamePad player
// (Racer::IsDRCPlayer, a shared "return 0" body). Every racer with a local view then has
// its view set up; Init fails as soon as one view does.
bool CViewPortManager::Init()
{
	const int views = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse;
	m_numViews = views;
	int layoutViews = views;
	if (layoutViews > 1)
	{
		for (int i = RaceHandler::m_iNumActiveRacers - 1; i >= 0; --i)
		{
			const Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->IsDRCPlayer() != 0)
			{
				--layoutViews;
				break;
			}
		}
	}
	for (int i = RaceHandler::m_iNumActiveRacers; i != 0;)
	{
		--i;
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int view = static_cast<int>(racer->m_view);
		if (view == -1)
		{
			continue;
		}
		m_views[static_cast<unsigned int>(view)].SetRacerIndex(racer->m_index);
		if (!m_views[static_cast<unsigned int>(view)].Init(view, layoutViews))
		{
			return false;
		}
	}
	return true;
}
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_numViews, the locals, and the requested names
// CRacerView::Release and
// CRacerView::Update.
// Layout: an int m_numViews, the five CRacerView (0x10C bytes each), indexed by the racer's
// local view index. The object is a global.

void CViewPortManager::Release()
{
	CRacerView* view = m_views + m_numViews;
	for (int i = m_numViews; i != 0; --i)
	{
		--view;
		view->Release();
	}
}

void CViewPortManager::Update()
{
	CRacerView* view = m_views + m_numViews;
	for (int i = m_numViews; i != 0; --i)
	{
		--view;
		view->Update();
	}
}

bool CViewPortManager::SequenceComplete()
{
	CRacerView* view = m_views + m_numViews;
	for (int i = m_numViews; i != 0; --i)
	{
		--view;
		if (!view->SequenceComplete())
		{
			return false;
		}
	}
	return true;
}

void CViewPortManager::Hide(unsigned int viewIndex)
{
	CRacerView& view = m_views[viewIndex];
	if (view.SequenceStarted() && !view.SequenceComplete())
	{
		view.Hide();
	}
}

// Showing a viewport's racer view again (the twin of Hide) only acts while its pre-race
// sequence runs.
void CViewPortManager::Show(unsigned int index)
{
	CRacerView& view = m_views[index];
	if (view.SequenceStarted() && !view.SequenceComplete())
	{
		view.Show();
	}
}

void CViewPortManager::SetViewportFlags(int hideHud, int hideScene)
{
	for (int i = 0; i < m_numViews; ++i)
	{
		CRacerView& view = m_views[i];
		view.SetHudVisible(hideHud == 0);
		view.SetSceneVisible(hideScene == 0);
	}
}

void CRacerView::SetHudVisible(int visible)
{
	m_hudVisible = visible;
}

void CRacerView::SetSceneVisible(int visible)
{
	m_sceneVisible = visible;
}

// The one manager: its views are built at start up and destroyed at exit.
CViewPortManager g_ViewportManager;
