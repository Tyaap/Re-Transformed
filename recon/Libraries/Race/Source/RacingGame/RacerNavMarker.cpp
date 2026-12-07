#include "RacerNavMarker.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "CameraManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The marker keeps five sets of target, icon, colour and so on (RacerMarkerService shows them), and
// one arrow node in the world above the first target.

namespace
{
	const unsigned int kArrowDefinitionHash = 0xC0A7A48A;

	const unsigned int kNumPlayers = 5;
	const float kSpinRate = 4.0f;
}

void RacerNavMarker::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

void RacerNavMarker::Reset()
{
	for (unsigned int i = 0; i < kNumPlayers; ++i)
	{
		m_justEnabled[i] = 1;
	}
}

// whether the marker is on for that player (-1: the first)
unsigned int RacerNavMarker::IsEnabled(unsigned int player)
{
	if (player != 0xFFFFFFFF)
	{
		return m_enabled[player];
	}
	return m_enabled[0];
}

void RacerNavMarker::SetTargetPosn(const SlSimdMath::SlVector4& position, unsigned int player)
{
	m_targets[player] = position;
}

// the arrow spins (4 radians a second) three units above the first target
void RacerNavMarker::UpdateServicePostIntegrate(float time)
{
	using namespace SlSimdMath;
	if (m_pRacer == 0 || m_created == 0)
	{
		return;
	}
	const SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_pArrow.Get());
	if (node == 0)
	{
		return;
	}
	SlMatrix4R matrix;
	CopyMatrix(matrix.AsMatrix4(), node->m_local);
	SlMatrix4_PreRotateY(&matrix.AsMatrix4(), time * kSpinRate);
	SeInstanceTransformNode* const n = static_cast<SeInstanceTransformNode*>(m_pArrow.Get());
	SlMatrix4& out = n->m_local;
	static const __m128 kMarkerOffset = { 0.0f, 3.0f, 0.0f, 0.0f };
	const SlVec position = SlVec(kMarkerOffset) + m_targets[0];
	SlVec(matrix.row[0]).Store(out.row[0]);
	SlVec(matrix.row[1]).Store(out.row[1]);
	SlVec(matrix.row[2]).Store(out.row[2]);
	position.Store(out.row[3]);
	n->m_bLocalChanged = 1;
	n->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		CopyMatrix(n->m_initialMatrix, n->m_local);
	}
}

// SetTargetRacerID: the arrow is shown only in the viewport of the racer it marks: its render mask
// bits (m_renderMask of each racer viewport) are cleared in that viewport and set in the others.
void RacerNavMarker::SetTargetRacerID(int racerIndex)
{
	m_racerIndex = racerIndex;
	if (racerIndex == -1)
	{
		return;
	}
	const int racers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < racers; ++i)
	{
		Racer* const racer = (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace) ? 0 : RaceHandler::m_ppCar[i];
		const SePtr<SeGraphNode> viewport = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer);
		const SeWindowNode* const window = static_cast<const SeWindowNode*>(viewport.Get());
		if (window == 0)
		{
			continue;
		}
		const unsigned int mask = window->m_renderMask;
		if (mask == 0)
		{
			continue;
		}
		SeGraphNode* const marker = m_pArrow.Get();
		if (m_racerIndex == i)
		{
			marker->ModifyRenderMask(0, mask, 1);
		}
		else
		{
			marker->ModifyRenderMask(mask, 0, 1);
		}
	}
}

RacerNavMarker::RacerNavMarker()
{
	m_unknownE8 = 0;
	m_pRacer = 0;
	m_racerIndex = -1;
	for (unsigned int i = 0; i < kNumPlayers; ++i)
	{
		m_distanceScaled[i] = 0;
		m_scales[i] = 1.0f;
		m_edgeFade[i] = 0;
		m_icons[i] = 0;
		m_colours[i] = SlColourStatic<SlColourRGBA>::WHITE;
		m_clampToView[i] = 0;
		m_enabled[i] = 0;
		m_justEnabled[i] = 1;
	}
	m_pArrow = 0;
	m_created = 0;
}

// the old arrow leaves the graph; the arrow is instanced on the driver's model when asked (shown
// with bit 0 of m_transformFlags clear) and the marker counts as created (1 returned) once the racer
// has a driver
int RacerNavMarker::CreateObject(unsigned int instance)
{
	if (m_pArrow.Get() != 0)
	{
		m_pArrow->RemoveFromGraph(1);
		m_pArrow = 0;
	}
	{
		const SePtr<SeDefinitionNode> arrow =
			SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/gamemodes/scenes/arrowgreen_entity.mb:se_entity_arrowgreen.model");
	}
	if (m_pRacer->m_pDriver == 0)
	{
		return 0;
	}
	if (instance != 0)
	{
		SeDefinitionNode* definition;
		{
			const SePtr<SeDefinitionNode> found = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(kArrowDefinitionHash);
			definition = found.Get();
		}
		SeInstanceNode* const model = m_pRacer->m_pDriver->GetDriverModel();
		if (definition != 0 && model != 0)
		{
			const SePtr<SeGraphNode> made = definition->Instance(0, model, 1);
			m_pArrow = SePtr<SeInstanceNode>(made);
			static_cast<SeInstanceTransformNode*>(m_pArrow.Get())->m_bInheritTransforms = 0;
		}
	}
	m_created = 1;
	return 1;
}

// the arrow leaves the graph and is let go
RacerNavMarker::~RacerNavMarker()
{
	if (m_pArrow.Get() != 0)
	{
		m_pArrow->RemoveFromGraph(1);
		m_pArrow = 0;
	}
}

// turning a player's marker on makes the arrow first if need be (giving up when it cannot) and
// flags it just enabled; the arrow is shown only when asked and enabled
void RacerNavMarker::Enable(unsigned int show, unsigned int player, unsigned int enable)
{
	if (enable != 0 && m_created == 0 && CreateObject(1) == 0)
	{
		return;
	}
	if (player == 0xFFFFFFFF)
	{
		player = 0;
	}
	if (m_enabled[player] == 0 && enable != 0)
	{
		m_justEnabled[player] = 1;
	}
	m_enabled[player] = enable;
	SeNodeBase* const node = m_pArrow.Get();
	if (node != 0)
	{
		if (show != 0)
		{
			node->ModifyNodeBaseFlags(enable != 0, enable == 0);
		}
		else
		{
			node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

void RacerNavMarker::Disable(unsigned int player)
{
	m_enabled[(player == 0xFFFFFFFF ? 0 : player)] = 0;
	SeNodeBase* const node = m_pArrow.Get();
	if (node != 0)
	{
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	m_racerIndex = -1;
}

void RacerNavMarker::UpdateService(float)
{
}

void RacerNavMarker::InitialiseService()
{
}
