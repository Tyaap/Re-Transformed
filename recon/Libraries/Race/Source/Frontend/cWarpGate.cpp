// The world tour warp gate: when it finishes, the selected chapter moves on (or back) and the
// event selection opens on the first open node of the next chapter (or on the forward warp gate
// of the previous one).
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cWarpGate.h"
#include "cWorldTourSelectEvent.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "cWorldTourChapterSelect.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

cWarpGate::cWarpGate()
{
}

void cWarpGate::PreUpdate()
{
	NextState();
}

void cWarpGate::Update()
{
	NextState();
}

void cWarpGate::PostUpdate()
{
	NextState();
}

void cWarpGate::Finish()
{
	const unsigned int chapter = cWorldTourChapterSelect::m_uiSelectedChapter;
	WTBaseNodeInfo* const gate = &GameDatabase::m_pWTChapterInfo[chapter]->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[chapter]];
	if (gate->m_startWarp != 0)
	{
		// back: the forward warp gate of the previous chapter
		WTChapterInfo* const previous = GameDatabase::m_pWTChapterInfo[chapter - 1];
		cWorldTourChapterSelect::m_uiSelectedChapter = chapter - 1;
		for (unsigned int i = 0; i < previous->m_numNodes; ++i)
		{
			if (!previous->m_nodes[i].m_startWarp && previous->m_nodes[i].m_islandType == Hash("WarpGate"))
			{
				cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter] = i;
				break;
			}
		}
	}
	else
	{
		// forward: the first open node of the next chapter
		WTChapterInfo* const next = GameDatabase::m_pWTChapterInfo[chapter + 1];
		cWorldTourChapterSelect::m_uiSelectedChapter = chapter + 1;
		for (unsigned int i = 0; i < next->m_numNodes; ++i)
		{
			if (next->m_nodes[i].m_startNode)
			{
				cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter] = i;
				break;
			}
		}
	}
	cWorldTourSelectEvent* const events = new cWorldTourSelectEvent();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWorldTourSelectEvent", events, 3);
}

cWarpGate::~cWarpGate()
{
}
