// The physics manager (Libraries/Race/Source/RacingGame/SlPhysicsManagerClass.h): bodies join the collision world and
// one of the body arrays, the listeners (SlPhysicsListener) hear of each. An update cuts the
// frame's time into fixed steps (the remainder kept for the next update, at most m_maxSteps when
// limiting); a step integrates the active bodies (forces, then the body's sub-steps), updates the
// collision world (the full broad phase every m_broadPhasePeriod steps), wakes bodies that are
// hit, solves the contacts and constraints and puts bodies that stay still long enough to sleep.
// A body's sleep state: 0 asleep, 2 awake, 3 frozen, 4 never sleeps.
#include "SlPhysics.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlBodyClass.h"
#include "SlCollisionListener.h"
#include "SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Shared/SlCollisionGlobalsClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlPhysics/Common/Shared/SlPhysicsBody.h"
#include <math.h>
#include <string.h>

class SlRcListener;

void* MemAllocTemp(unsigned int size, unsigned int alignment);  // 0x0042C660
// SlPhysicsAllocator::ms_pAllocateFunc / ms_pFreeFunc (SlPhysicsArray.h): the temporary heap
void* (*SlPhysicsAllocator::ms_pAllocateFunc)(unsigned int size, unsigned int alignment) = &MemAllocTemp;  // 0x00BC1344
void (*SlPhysicsAllocator::ms_pFreeFunc)(void* memory) = &MemFreeTemp;  // 0x00BC1348

SlRcListener* SlPhysicsManager::ms_pConnectionListener;  // 0x00E9A46C

int g_SlPhysics_MaxBodies = 256;  // 0x00BC1B40
unsigned int g_SlCollisionWorld_maxPairs = 64u;  // 0x00BC1B48
unsigned int g_SlPhysics_MaxSolverBodies = 128;  // 0x00BC1B4C  the solver's reserve (Reset)
unsigned int g_SlPhysics_MaxConstraints = 16;  // 0x00BC1B50

// the solver, the collision world and the lock made, the arrays sized (Reset) and the update
// defaults set
SlPhysicsManager::SlPhysicsManager()
{
	m_pSolver = SlPhysicsAllocator::Construct<SlPhysicsSolver>();
	Reset();
	m_gravityScale = 1.0f;
	m_maxSteps = 3;
	m_broadPhaseCountdown = 0;
	m_stepLength = 1.0f / 60.0f;
	m_stepsSkipped = 0;
	m_totalStepsSkipped = 0;
	m_pExposedVariables = 0;
	m_stepScale = 1.0f;
	m_limitSteps = 1;
	m_timeScale = 1.0f;
	SetDefaultUpdateParams();
}

inline void SlPhysicsManager::SetDefaultUpdateParams()
{
	m_solverIterations = 5;
	m_sleepTime = 1.0f;
	m_broadPhasePeriod = 1;
	g_CollisionGlobals.m_mergeDistance = 0.05f;
	g_CollisionGlobals.m_allowedPenetration = 0.05f;
	g_CollisionGlobals.m_penetrationCorrection = 0.2f;
}

// the solver goes, every body leaves, the constraints are taken out, then the lock, the world and
// the arrays go
SlPhysicsManager::~SlPhysicsManager()
{
	SlPhysicsAllocator::Destruct(m_pSolver);
	while (m_dynamicBodies.m_count != 0)
	{
		RemoveBody(m_dynamicBodies[m_dynamicBodies.m_count - 1]);
	}
	while (m_staticBodies.m_count != 0)
	{
		RemoveBody(m_staticBodies[m_staticBodies.m_count - 1]);
	}
	while (m_constraints.m_count != 0)
	{
		RemoveConstraint(m_constraints[m_constraints.m_count - 1]);
	}
}

// the arrays sized for the body limits, every body reset, the update state cleared and the
// world's pairs reset
void SlPhysicsManager::Reset()
{
	m_dynamicBodies.Reserve(g_SlPhysics_MaxBodies);
	m_activeBodies.Reserve(g_SlPhysics_MaxBodies);
	m_bodiesToWake.Reserve(g_SlPhysics_MaxBodies);
	m_staticBodies.Reserve(g_SlPhysics_MaxBodies / 2);
	m_pSolver->Reserve(g_SlPhysics_MaxSolverBodies);
	m_constraints.Reserve(g_SlPhysics_MaxConstraints);
	for (unsigned int i = 0; i < m_dynamicBodies.m_count; ++i)
	{
		m_dynamicBodies[i]->Reset();
	}
	for (unsigned int i = 0; i < m_staticBodies.m_count; ++i)
	{
		m_staticBodies[i]->Reset();
	}
	m_timeRemainder = 0.0f;
	m_running = 0;
	m_singleStep = 0;
	m_singleStepDone = 0;
	m_world.Reset();
}

// the frame's time cut into whole steps of the step length (the rest kept for the next update; a
// given step count overrides), at most the step limit when limiting (the steps skipped counted);
// the listeners hear before, around each step and after
void SlPhysicsManager::OnUpdate(float dt, unsigned int steps)
{
	m_mutex.Lock();
	m_singleStepDone = 0;
	if (m_running != 0 && dt != 0.0f)
	{
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnPreUpdate();
		}
		const unsigned int limit = m_maxSteps;
		if (m_singleStep != 0)
		{
			m_maxSteps = 1;
		}
		const float step = m_stepLength * m_stepScale;
		if (!(step <= 0.0f))
		{
			const float scale = m_stepScale / m_timeScale;
			const float elapsed = scale * dt + m_timeRemainder;
			float exact = elapsed / step;
			unsigned int count = static_cast<unsigned int>(floorf(exact));
			if (steps != 0xFFFFFFFF)
			{
				exact = static_cast<float>(steps);
				count = steps;
			}
			m_stepsSkipped = 0;
			const float remainder = exact - static_cast<float>(count);
			m_timeRemainder = remainder * step;
			const unsigned int most = m_maxSteps;
			if (m_limitSteps != 0 && most != 0 && most < count)
			{
				m_totalStepsSkipped += count - most;
				m_stepsSkipped = count - most;
				count = most;
			}
			for (; count != 0; --count)
			{
				for (unsigned int i = 0; i < m_listeners.m_count; ++i)
				{
					m_listeners[i]->OnPreIntegrate(step);
				}
				DoTimeStep(step);
				for (unsigned int i = 0; i < m_listeners.m_count; ++i)
				{
					m_listeners[i]->OnPostIntegrate(step);
				}
			}
			m_maxSteps = limit;
			if (m_singleStep != 0)
			{
				m_running = 0;
				m_singleStep = 0;
				m_singleStepDone = 1;
			}
		}
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnPostUpdate();
		}
	}
	m_mutex.Unlock();
}

namespace
{
	unsigned int g_SlPhysics_ticksOpen;  // BeginTicks let steps run
	unsigned int g_SlPhysics_ticksRun;   // the steps run since BeginTicks
}

unsigned int SlPhysicsManager::BeginTicks(float dt)
{
	m_mutex.Lock();
	m_singleStepDone = 0;
	g_SlPhysics_ticksOpen = 0;
	g_SlPhysics_ticksRun = 0;
	if (m_running != 0 && dt != 0.0f)
	{
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnPreUpdate();
		}
		g_SlPhysics_ticksOpen = 1;
	}
	m_mutex.Unlock();
	return g_SlPhysics_ticksOpen;
}

unsigned int SlPhysicsManager::TicksOpen()
{
	return g_SlPhysics_ticksOpen;
}

void SlPhysicsManager::Tick()
{
	if (g_SlPhysics_ticksOpen == 0)
	{
		return;
	}
	m_mutex.Lock();
	const float step = m_stepLength * m_stepScale;
	// single step mode: one step in the update
	if (!(step <= 0.0f) && (m_singleStep == 0 || g_SlPhysics_ticksRun == 0))
	{
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnPreIntegrate(step);
		}
		DoTimeStep(step);
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnPostIntegrate(step);
		}
		++g_SlPhysics_ticksRun;
	}
	m_mutex.Unlock();
}

void SlPhysicsManager::EndTicks()
{
	if (g_SlPhysics_ticksOpen == 0)
	{
		return;
	}
	m_mutex.Lock();
	const float step = m_stepLength * m_stepScale;
	if (!(step <= 0.0f))
	{
		// the scheduler gives whole steps: nothing left over, none skipped
		m_stepsSkipped = 0;
		m_timeRemainder = 0.0f;
		if (m_singleStep != 0)
		{
			m_running = 0;
			m_singleStep = 0;
			m_singleStepDone = 1;
		}
	}
	for (unsigned int i = 0; i < m_listeners.m_count; ++i)
	{
		m_listeners[i]->OnPostUpdate();
	}
	g_SlPhysics_ticksOpen = 0;
	m_mutex.Unlock();
}

unsigned int SlPhysicsManager::HashBodies() const
{
	unsigned int hash = 2166136261u;
	for (unsigned int i = 0; i < m_dynamicBodies.m_count; ++i)
	{
		const unsigned char* const bytes = reinterpret_cast<const unsigned char*>(&m_dynamicBodies[i]->m_bodyTransform);
		for (unsigned int b = 0; b < sizeof(SlSimdMath::SlMatrix4); ++b)
		{
			hash = (hash ^ bytes[b]) * 16777619u;
		}
	}
	return hash;
}

// one step: forces and sub-step integration of the active bodies, collision detection, the
// transforms brought back, collisions reported, constraints solved, sleep updated, positions
// moved and the previous transform kept, then the step's end
void SlPhysicsManager::DoTimeStep(float dt)
{
	SlBodyTimeStep step;
	step.m_timeStep = dt;
	step.m_inverseTimeStep = 1.0f / dt;
	unsigned int active = GenerateActiveList();
	for (unsigned int i = 0; i < active; ++i)
	{
		SlBody* const body = m_activeBodies[i];
		body->PrePhysics(dt);
		const int subSteps = body->m_integrationSubSteps;
		float step = dt;
		if (subSteps > 1)
		{
			step = dt / static_cast<float>(subSteps);
		}
		SlBodyTimeStep subStep;
		subStep.m_timeStep = step;
		subStep.m_inverseTimeStep = 1.0f / step;
		for (int s = 0; s < subSteps; ++s)
		{
			body->Integrate(subStep);
		}
	}
	unsigned int fullBroadPhase = 0;
	if (m_broadPhaseCountdown == 0 || m_singleStep != 0)
	{
		fullBroadPhase = 1;
		m_broadPhaseCountdown = m_broadPhasePeriod;
	}
	--m_broadPhaseCountdown;
	m_world.Update(fullBroadPhase);
	for (unsigned int i = 0; i < active; ++i)
	{
		SlBody* const body = m_activeBodies[i];
		SlSimdMath::SlMat(body->m_previousTransform).Store(body->m_bodyTransform);
		SlBody_UpdateWorldInertia(body);
	}
	NotifyBodiesOfCollisions();
	SolveConstraints(step, m_solverIterations);
	UpdateBodyStatus(step);
	active = GenerateActiveList();
	for (unsigned int i = 0; i < active; ++i)
	{
		SlBody* const body = m_activeBodies[i];
		body->UpdatePosition(step.m_timeStep);
		SlSimdMath::SlMat(body->m_bodyTransform).Store(body->m_previousTransform);
	}
	for (unsigned int i = 0; i < active; ++i)
	{
		m_activeBodies[i]->PostPhysics(dt);
	}
}

// the dynamic bodies that are active, not frozen and awake; their count
unsigned int SlPhysicsManager::GenerateActiveList()
{
	m_activeBodies.m_count = 0;
	const unsigned int count = m_dynamicBodies.m_count;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlBody* const body = m_dynamicBodies[i];
		const unsigned int flags = body->m_stateFlags;
		if ((flags & SlCollisionObjectBase::kState_Active) != 0 &&
			(flags & SlCollisionObjectBase::kState_Frozen) != SlCollisionObjectBase::kState_Frozen &&
			(flags & SlBody::kState_Asleep) == 0)
		{
			m_activeBodies.PushBack(body);
		}
	}
	return m_activeBodies.m_count;
}

// a result with a new point (age 0) wakes its sleeping bodies, as does a sleeping body moving
// faster than its sleep speeds
void SlPhysicsManager::NotifyBodiesOfCollisions()
{
	const unsigned int count = m_world.m_pResultPairManager->m_numPairs;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlCollisionResult& result = m_world.m_pResultPairManager->m_results[m_world.m_pResultPairManager->m_pPairs[i].m_resultIndex];
		SlBody* const first = result.m_pObjectA->GetAsPhysicsBody();
		SlBody* const second = result.m_pObjectB->GetAsPhysicsBody();
		int wakeFirst = first != 0 && (static_cast<unsigned char>(first->m_stateFlags) & SlBody::kState_Asleep) != 0 &&
			first->m_sleepState != SlBody::kSleep_Never;
		int wakeSecond = second != 0 && (static_cast<unsigned char>(second->m_stateFlags) & SlBody::kState_Asleep) != 0 &&
			second->m_sleepState != SlBody::kSleep_Never;
		for (unsigned int p = 0; p < result.m_points.m_count; ++p)
		{
			if (result.m_points[p].m_age == 0.0f)
			{
				if (wakeFirst != 0)
				{
					wakeFirst = 0;
					m_bodiesToWake.Append(first);
				}
				if (wakeSecond != 0)
				{
					wakeSecond = 0;
					m_bodiesToWake.Append(second);
				}
			}
		}
		if (first != 0 && wakeFirst != 0 && first->BodyPracticallyStill() == 0)
		{
			m_bodiesToWake.Append(first);
		}
		if (second != 0 && wakeSecond != 0 && second->BodyPracticallyStill() == 0)
		{
			m_bodiesToWake.Append(second);
		}
	}
}

// sleep: an awake body practically still for longer than the sleep time falls asleep, a moving
// one restarts its timer; the bodies to wake wake
void SlPhysicsManager::UpdateBodyStatus(const SlBodyTimeStep& step)
{
	const unsigned int count = m_activeBodies.m_count;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlBody* const body = m_activeBodies[i];
		const int state = body->m_sleepState;
		if (state == SlBody::kSleep_Held || state == SlBody::kSleep_Never)
		{
			continue;
		}
		if (state != SlBody::kSleep_Asleep)
		{
			if (body->BodyPracticallyStill() == 0)
			{
				body->m_sleepTimer = 0.0f;
			}
			else
			{
				body->m_sleepTimer += step.m_timeStep;
			}
		}
		if (state == SlBody::kSleep_Asleep || body->m_sleepTimer > m_sleepTime)
		{
			if (state != SlBody::kSleep_Never && state != SlBody::kSleep_Asleep)
			{
				body->m_stateFlags |= SlBody::kState_Asleep;
				body->m_sleepState = SlBody::kSleep_Asleep;
				body->m_sleepTimer = 0.0f;
			}
		}
		else if (state != SlBody::kSleep_Held && state != SlBody::kSleep_Awake)
		{
			body->m_stateFlags &= ~static_cast<unsigned int>(SlBody::kState_Asleep);
			body->m_sleepState = SlBody::kSleep_Awake;
			body->m_sleepTimer = 0.0f;
		}
	}
	for (unsigned int i = 0; i < m_bodiesToWake.m_count; ++i)
	{
		SlBody* const body = m_bodiesToWake[i];
		if (body->m_sleepState != SlBody::kSleep_Awake)
		{
			body->m_sleepTimer = 0.0f;
			body->m_sleepState = SlBody::kSleep_Awake;
			body->m_stateFlags &= ~static_cast<unsigned int>(SlBody::kState_Asleep);
		}
	}
	m_bodiesToWake.m_count = 0;
}

// with the broad phase locked: the touching results' contacts set up, the active constraints'
// rows added, the solver run, each result's objects told and the results written back
void SlPhysicsManager::SolveConstraints(const SlBodyTimeStep& step, unsigned int iterations)
{
	SlCollisionSweepAndPrune* const sap = m_world.m_pSAP;
	sap->Lock();
	const unsigned int count = m_world.m_pResultPairManager->m_numPairs;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlCollisionResult& result = m_world.m_pResultPairManager->m_results[m_world.m_pResultPairManager->m_pPairs[i].m_resultIndex];
		if (result.m_points.m_count != 0)
		{
			m_pSolver->SolveSetupContacts(&result, step);
		}
	}
	for (unsigned int i = 0; i < m_constraints.m_count; ++i)
	{
		if (m_constraints[i]->m_active != 0)
		{
			m_pSolver->SolveSetupConstraint(m_constraints[i], step);
		}
	}
	m_pSolver->SolveAllConstraints(step, iterations);
	for (unsigned int i = 0; i < count; ++i)
	{
		SlCollisionResult& result = m_world.m_pResultPairManager->m_results[m_world.m_pResultPairManager->m_pPairs[i].m_resultIndex];
		if (result.m_points.m_count == 0)
		{
			continue;
		}
		SlCollisionObject* const objectA = result.m_pObjectA;
		SlCollisionObject* const objectB = result.m_pObjectB;
		if (objectA != 0 && objectA->m_pListener != 0)
		{
			objectA->m_pListener->OnPostSolve(&result, step);
		}
		if (objectB != 0 && objectB->m_pListener != 0)
		{
			objectB->m_pListener->OnPostSolve(&result, step);
		}
	}
	m_pSolver->WriteSolverResults();
	sap->Unlock();
}

// a body of this manager leaves the world and both body arrays; the listeners hear
void SlPhysicsManager::RemoveBody(SlBody* body)
{
	m_mutex.Lock();
	if (body != 0 && body->m_pManager == this)
	{
		m_world.Remove(body);
		m_staticBodies.Remove(body);
		m_dynamicBodies.Remove(body);
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnRemoveRigidBody(body);
		}
		body->m_pManager = 0;
	}
	m_mutex.Unlock();
}

// a body not yet in a manager joins the world and the static bodies (one without a unique id is
// frozen); the listeners hear
void SlPhysicsManager::AddStaticBody(SlBody* body)
{
	m_mutex.Lock();
	if (body != 0 && body->m_pManager == 0)
	{
		if (body->m_uniqueID == SlCollisionObjectBase::kNoUniqueID)
		{
			body->m_stateFlags |= SlCollisionObjectBase::kState_Frozen;
		}
		body->m_pManager = this;
		m_world.Add(body);
		m_staticBodies.Append(body);
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnAddRigidBody(body);
		}
	}
	m_mutex.Unlock();
}

// a body not yet in a manager joins the world and the dynamic bodies (one without a unique id is
// unfrozen); the listeners hear
void SlPhysicsManager::AddDynamicBody(SlBody* body)
{
	m_mutex.Lock();
	if (body != 0 && body->m_pManager == 0)
	{
		if (body->m_uniqueID == SlCollisionObjectBase::kNoUniqueID)
		{
			body->m_stateFlags &= ~static_cast<unsigned int>(SlCollisionObjectBase::kState_Frozen);
		}
		body->m_pManager = this;
		m_world.Add(body);
		m_dynamicBodies.Append(body);
		for (unsigned int i = 0; i < m_listeners.m_count; ++i)
		{
			m_listeners[i]->OnAddRigidBody(body);
		}
	}
	m_mutex.Unlock();
}

void SlPhysicsManager::RemoveConstraint(SlConstraintBase* constraint)
{
	m_mutex.Lock();
	if (constraint != 0)
	{
		m_constraints.Remove(constraint);
	}
	m_mutex.Unlock();
}

void SlPhysicsManager::AddConstraint(SlConstraintBase* constraint)
{
	m_mutex.Lock();
	if (constraint != 0)
	{
		m_constraints.Append(constraint);
	}
	m_mutex.Unlock();
}

void SlPhysicsManager::ExposeVariables()
{
}

void SlPhysicsManager::UnExposeVariables()
{
}

void SlPhysicsManager::CreateConnection(int)
{
}

void SlPhysicsManager::DestroyConnection()
{
}

void SlPhysicsManager::UpdateConnection()
{
}

void MemFreeTemp(void* memory)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 1);
}

void* MemAllocTemp(unsigned int size, unsigned int alignment)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, alignment, 1, 0);
}

float SlFabsf(float value)
{
	return fabsf(value);
}
