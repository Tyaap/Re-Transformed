#include "SlMemory/Common/SlMemory.h"
#include "GameEffect.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

GameEffect::GameEffect()
{
	m_linger = 0;
	m_limboTime = 0;
	m_duration = 0.0f;
	m_reparentTimer = 0;
	m_isActive = false;
	m_unknown10 = 0;
	m_unknown14 = 0;
	m_unknown18 = 0;
	m_unknown1C = 0;
	m_finished = 0;
}

GameEffect::~GameEffect()
{
	m_isActive = false;
}

// Moves from 'from' towards 'to' by 1/divisor of the distance, on all four components.
SlSimdMath::SlVector4 GameEffect::LerpVec3(SlVector4& from, SlVector4& to, float divisor)
{
	using namespace SlSimdMath;
	divisor = 1.0f / divisor;
	return SlVec::Splat(divisor) * (SlVec(to) - from) + from;
}

void GameEffect::Start(float)
{
	m_isActive = true;
}

void GameEffect::Stop()
{
	m_isActive = false;
}

int GameEffect::Update(float)
{
	return 0;
}

void GameEffect::Destroy()
{
}

void GameEffect::Init()
{
}

void GameEffect::Render()
{
}
