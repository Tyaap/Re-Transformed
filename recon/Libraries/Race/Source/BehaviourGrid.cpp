#include <math.h>
#include "MessageManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "BehaviourBase.h"
#include "BehaviourGrid.h"
#include "BoostStart.h"
#include "Libraries/Race/Source/RacingGame/Message.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

BehaviourGrid::BehaviourGrid()
{
	m_pBoostStart = 0;
	Reset();
}

// 0x0083A100 folded on PC with BehaviourAIBoatBase::OnUpdate
void BehaviourGrid::OnUpdate()
{
	this->::BehaviourBase::OnUpdate();
}
// the start signal (message 0x13) decides the racer's automatic boost
void BehaviourGrid::OnMsg(Message* message)
{
	if (message == 0 || message->m_id != MSG_RACE_DIRECTOR_PROFILE_SET)
	{
		return;
	}
	BoostStart* const boost = m_pBoostStart;
	if (boost != 0)
	{
		boost->DetermineAutoBoost();
	}
}

// On the grid the racer is held in place: OnEnter makes its boost start and remembers the
// vehicle's transform (the body of the racer's third vehicle model); every
// update clears the controls, forces and velocity and turns the vehicle half way back to the
// remembered heading about the vertical axis, at the remembered ground position. OnExit sends
// message 0x2E (grid left), lets the boost start finish, clears the plane's grid flag (state bit 2
// of the second vehicle model's body) and, outside race states 7 to 9 (Racer::m_control), runs the
// fruit machine. The destructor frees the boost start.
BehaviourGrid::~BehaviourGrid()
{
	BoostStart* const boost = m_pBoostStart;
	if (boost != 0)
	{
		delete boost;
	}
	BehaviourBase::Reset();
}

void BehaviourGrid::OnEnter()
{
	BehaviourBase::OnEnter();
	m_pBoostStart = new BoostStart(m_pRacer);
	SlSimdMath::CopyMatrix(m_startTransform, m_pRacer->m_models[::eVehicleType_Boat].m_pBody->m_worldTransform);
}

void BehaviourGrid::OnExit()
{
	Racer* const racer = m_pRacer;
	::MessageManager::Send(MSG_EXIT_GRID_BEHAVIOUR, this, racer, 4, 1);
	if (m_pBoostStart != 0)
	{
		m_pBoostStart->OnExit();
	}
	SlBody* const plane = m_pRacer->m_models[::eVehicleType_Plane].m_pBody;
	if (plane != 0)
	{
		plane->m_stateFlags &= ~SlBody::kState_Static;
	}
	const int control = m_pRacer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		ProcessFruitMachine();
	}
}

void BehaviourGrid::UpdateControls()
{
	if (m_pRacer == 0)
	{
		return;
	}
	if (m_pBoostStart != 0)
	{
		m_pBoostStart->Update();
	}
	m_pRacer->HandleInputAccel(0.0f);
	m_pRacer->HandleInputBrake(0.0f);
	m_pRacer->HandleInputSteer(0.0f, 0);
	m_pRacer->HandleInputPitch(0.0f);
	m_pRacer->HandleInputDrift(0.0f);
	m_pRacer->HandleInputReverse(0.0f);
	m_pRacer->HandleInputHandBrake(0.0f);
	m_pRacer->HandleInputClutch(0.0f);
	m_pRacer->HandleInputGear(0);
	m_pRacer->HandleInputFlightStick(0.0f, 0.0f);
	m_pRacer->m_models[::eVehicleType_Plane].m_pBody->ClearForces();
	const SlSimdMath::SlVector4 still = SlSimdMath::SlVec::Splat(0.0f);
	m_pRacer->SetLinVelocity(still);

	// the heading (about the vertical axis) of the start and of the current forward rows
	SlBody* const physics = m_pRacer->m_models[::eVehicleType_Boat].m_pBody;
	const SlSimdMath::SlMatrix4& start = m_startTransform;
	const SlSimdMath::SlMatrix4& now = physics->m_worldTransform;
	const float startHeading = static_cast<float>(atan2(start.row[2][0], start.row[2][2]));
	const float nowHeading = static_cast<float>(atan2(now.row[2][0], now.row[2][2]));
	const float turn = startHeading - nowHeading;   // held as a float before it is halved (0x0083C9AC)
	const float half = turn * 0.5f;

	// the rotation by twice "half" about y applied to the current rows
	using namespace SlSimdMath;
	const SlVector4 rotation = QuaternionAxisAngle(SlVec(g_SlVector4_YAxis), half);
	SlVec row0, row1, row2;
	QuaternionRows(rotation, row0, row1, row2);
	SlMatrix4 turned;
	const SlMat rows = Multiply(SlMat(row0, row1, row2, SlVec(cWAxis)), now);
	rows.r[0].Store(turned.row[0]);
	rows.r[1].Store(turned.row[1]);
	rows.r[2].Store(turned.row[2]);
	// the remembered ground position at the current height
	turned.row[3] = start.row[3];
	turned.row[3].Y() = now.row[3].Y();
	SetW(SlVec(turned.row[3]), SlVec(now.row[3])).Store(turned.row[3]);
	physics->SetWorldTransform(turned);
}
