#include "Race_GameTypeDestruction.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class RacePosition;
class SlXMLAttribute;

void Race_GameTypeDestruction::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* name = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (name == 0)
	{
		name = "Destruction";
	}
	if (flags != 0)
	{
		SlXML::AccessAttribute(parent, name, flags, 1);
	}
}

Race_GameTypeDestruction::Race_GameTypeDestruction()
{
	Reset();
}

void Race_GameTypeDestruction::Reset()
{
}

// 0x00768710 folded on PC with Race_GameTypeVersus::EnableGameNodes
int Race_GameTypeDestruction::EnableGameNodes(unsigned int enable)
{
	return Race_GameTypeBase::EnableGameNodes(enable) != 0;
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeDestruction::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

// 0x0078FAD0 folded on PC with Race_GameTypeCheckpointChallenge::Init
void Race_GameTypeDestruction::Init()
{
	Reset();
}

// 0x007984F0 folded on PC with Race_GameTypeCheckpointChallenge::UpdateCurrentPositions
void Race_GameTypeDestruction::UpdateCurrentPositions(RacePosition* positions)
{
	this->::Race_GameTypeBase::UpdateCurrentPositions(positions);
}

// 0x007A9BC0 folded on PC with Race_GameTypeDeRez::OnNetMessage_RaceModeEvent
void Race_GameTypeDestruction::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	this->::Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}
