#include "Libraries/Race/Source/RacerAllStarPower.h"
#include "Libraries/Race/Source/AnimationState.h"
#include "Libraries/Race/Source/AnimationStateAllStar.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GouraudObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GroupObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/Race_GameTypeCheckpointChallenge.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeJetSetTag.h"
#include "Libraries/Race/Source/RacingGame/RacerNavMarker.h"
#include "SeCore/Common/SeClockManager.h"
#include "StatDriftTotal.h"
#include "StatTimer.h"
#include "Libraries/StatData/Common/Source/StatTimerParams.h"

StatDriftTotal::StatDriftTotal(::Stat_BaseParams* params)
	: m_params(*static_cast<StatDriftTotal_Params*>(params))
{
	m_pParams = &m_params;
}

int StatDriftTotal::Update()
{
	++m_params.m_total;
	return 0;
}

// 0x004EC020 folded into StatTimer::GetStatSize on PC (identical code)
void StatDriftTotal::GetStatSize()
{
	m_params.GetStatSize();
}

// 0x004EC030 folded into StatTimer::Write on PC (identical code)
void StatDriftTotal::Write(unsigned char*& buffer, unsigned int& size)
{
	m_params.Write(buffer, size);
}

// 0x00609E70 folded into StatTimer::GetHash on PC (identical code)
unsigned int StatDriftTotal::GetHash()
{
	return m_params.m_hash;
}

StatDriftTotal::~StatDriftTotal()
{
}
