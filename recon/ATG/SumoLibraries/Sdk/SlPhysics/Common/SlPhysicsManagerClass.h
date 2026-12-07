#pragma once
// Hand-written (docs/Overrides.csv: hand). SlPhysics' manager: the bodies, constraints and listeners of one physics world, the
// collision world, the solver and the fixed-step update.
// Known: the member function names (the original's symbols), the layout and how each member is used. Assumed: the member names.
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

class SlBody;
class SlBodyTimeStep;
class SlConstraintBase;
class SlPhysicsListener;
class SlPhysicsSolver;
class SlRcListener;

class SlPhysicsManager
{
public:
	static SlRcListener* ms_pConnectionListener;  // 0x00E9A46C
	SlPhysicsManager();                                             // 0x0042FF40
	~SlPhysicsManager();                                            // 0x00430090
	void Reset();                                                   // 0x004302C0 (the manager in EDI)
	void SetDefaultUpdateParams();                                  // inline in the constructor
	void OnUpdate(float dt, unsigned int steps);                    // 0x004304D0
	void DoTimeStep(float dt);                                      // 0x00430700 (the manager in EAX)
	unsigned int GenerateActiveList();                              // 0x004308F0 (the manager in ESI)
	void ExposeVariables();                                         // 0x0075B850 (folded empty body; called by SePhysicsManager::OnOpen/ResetWorld)
	void UnExposeVariables();                                       // 0x0075B850 (folded empty body; called by SePhysicsManager::ResetWorld)
	static void CreateConnection(int port);                         // 0x0075B850 (folded empty body; called by SePhysicsManager::OnOpen)
	static void DestroyConnection();                                // 0x0075B850 (folded empty body; called by SePhysicsManager::OnClose)
	static void UpdateConnection();                                 // 0x0075B850 (folded empty body; called by SePhysicsManager::OnPreUpdate)
	void NotifyBodiesOfCollisions();                                // 0x00430A10
	void UpdateBodyStatus(const SlBodyTimeStep& step);            // 0x00430C70 (the manager in ESI)
	void SolveConstraints(const SlBodyTimeStep& step, unsigned int iterations);  // 0x00430E00 (the manager in EAX)
	void RemoveBody(SlBody* body);                                // 0x00430F50
	void AddDynamicBody(SlBody* body);                            // 0x00430FE0
	void AddStaticBody(SlBody* body);                             // 0x00431070
	void RemoveConstraint(SlConstraintBase* constraint);          // 0x00431100
	void AddConstraint(SlConstraintBase* constraint);             // 0x00431130

	int m_singleStep;                       // +0x00 one step requested (the debug step): the next update runs one step, then stops
	int m_singleStepDone;                   // +0x04
	float m_stepLength;                     // +0x08 seconds (1/60)
	float m_stepScale;                      // +0x0C (1)
	float m_timeRemainder;                  // +0x10 the time left over from the last update
	int m_running;                          // +0x14
	int m_broadPhaseCountdown;              // +0x18 steps until the next full broad phase
	int m_broadPhasePeriod;                 // +0x1C (1)
	float m_timeScale;                      // +0x20 (1)
	unsigned int m_maxSteps;                // +0x24 per update (3)
	unsigned int m_stepsSkipped;            // +0x28 by the last update
	unsigned int m_totalStepsSkipped;       // +0x2C
	int m_limitSteps;                       // +0x30 (1)
	unsigned int m_solverIterations;        // +0x34 (5)
	float m_sleepTime;                      // +0x38 how long a still body waits before it sleeps (1 s)
	float m_gravityScale;                   // +0x3C (1)
	SlPhysicsSolver* m_pSolver;           // +0x40
	SlCoreArray<SlBody* > m_dynamicBodies;         // +0x44
	SlCoreArray<SlBody* > m_staticBodies;          // +0x50
	SlCoreArray<SlConstraintBase* > m_constraints; // +0x5C
	SlCoreArray<SlBody* > m_activeBodies;          // +0x68 rebuilt every step (GenerateActiveList)
	SlCoreArray<SlBody* > m_bodiesToWake;          // +0x74
	void RemoveListener(SlPhysicsListener* listener);     // 0x006F5E90 inline (SlPhysicsManager.inl)
	SlCoreArray<SlPhysicsListener* > m_listeners;  // +0x80
	SlCollisionWorld m_world;             // +0x8C
	void* m_pExposedVariables;              // +0x120 the debug variables (UnExposeVariables; not built on PC)
	SlMutex m_mutex;                      // +0x124
};
