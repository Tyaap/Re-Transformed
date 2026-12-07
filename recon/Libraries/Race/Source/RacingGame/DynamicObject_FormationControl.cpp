#include "Libraries/Race/Source/DynamicObject.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "SeUtils/Common/SeSpline.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeApp.h"
#include "RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kCircle_Axis = 2,
		kCircle_Segments = 0x20
	};
}

int DynamicObjectInstanceNode::InitFormationControl()
{
	m_along = 0.0f;
	if (m_triggerRadius == 0.0f)
	{
		m_controlState = kControlState_FormationIdle;
	}
	m_waitTime = 0.0f;
	return 1;
}

// DebugRenderFormationControl: with the tools running, three circles in the object's plane
// (its world matrix; axis 2) show the trigger range (green), the lap trigger
// range (yellow) and the third range (red), 32 segments each
// (SeDebugRenderManager::Circle3D).
void DynamicObjectInstanceNode::DebugRenderFormationControl()
{
	const SlSimdMath::SlMatrix4 matrix = m_world;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		return;
	}
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Circle3D(matrix, m_triggerRadius, kCircle_Axis, SlColourStatic<SlColourRGBA>::GREEN, kCircle_Segments, false);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Circle3D(matrix, m_releaseRadius, kCircle_Axis, SlColourStatic<SlColourRGBA>::YELLOW, kCircle_Segments, false);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Circle3D(matrix, m_debugRadius, kCircle_Axis, SlColourStatic<SlColourRGBA>::RED, kCircle_Segments, false);
}

void DynamicObjectInstanceNode::UpdateFormationControl()
{
	if ((m_nodeFlags & SeNodeBaseFlag_Enabled) == 0)
	{
		return;
	}
	SeInstanceSplineNode* const spline = m_pSpline;
	if (spline != 0 && m_controlState != kControlState_Init)
	{
		SlSimdMath::SlVector4 tangent;
		const SlSimdMath::SlVector4 position = spline->GetSplinePos(m_along, &tangent);
		const float length = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(tangent))).X();
		SignalDirty();
		m_bLocalChanged = 1;
		AlignToDir(tangent, g_SlVector4_YAxis, g_SlVector4_XAxis, m_local);
		SignalDirty();
		m_bLocalChanged = 1;
		m_local.row[3] = position;
		if (m_controlState > kControlState_Ready)
		{
			const float along = (1.0f / length) * m_speed * SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_along;
			m_along = along;
			if ((spline->m_splineFlags & 1) == 0 && along > 1.0f)
			{
				ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
				m_along = 0.0f;
			}
		}
	}
	if (m_triggerRadius > 0.0f && m_controlState == kControlState_Ready)
	{
		bool triggered = false;
		for (int i = 0; i < 10; ++i)
		{
			if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
			{
				continue;
			}
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer == 0)
			{
				continue;
			}
			SignalDirty();
			m_bLocalChanged = 1;
			const SlSimdMath::SlVector4& position = racer->GetPhysPosition();
			if (SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_local.row[3]) - SlSimdMath::SlVec(position))).X() < m_triggerRadius)
			{
				triggered = true;
			}
		}
		if (triggered)
		{
			m_controlState = kControlState_FormationIdle;
			m_waitTime = 0.0f;
		}
		return;
	}
	const unsigned int mode = m_controlState;
	if (mode == kControlState_FormationIdle)
	{
		if (m_waitTime > 0.0f)
		{
			bool released = false;
			for (int i = 0; i < 10; ++i)
			{
				if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
				{
					continue;
				}
				Racer* const racer = RaceHandler::m_ppCar[i];
				if (racer == 0)
				{
					continue;
				}
				SignalDirty();
				m_bLocalChanged = 1;
				const SlSimdMath::SlVector4& position = racer->GetPhysPosition();
				if (SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_local.row[3]) - SlSimdMath::SlVec(position))).X() < m_releaseRadius)
				{
					released = true;
				}
			}
			if (released)
			{
				m_controlState = kControlState_FormationWait;
				m_controlTimer = m_time1;
				m_waitTimer = 0.0f;
			}
		}
	}
	else if (mode == kControlState_FormationWait || mode == kControlState_FormationLapWait)
	{
		m_controlTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (m_controlTimer < 0.0f)
		{
			m_waitTimer += 1.0f;
			if (m_waitTimer <= m_waitTime)
			{
				m_controlState = kControlState_FormationLapWait;
				m_controlTimer = m_time2;
				return;
			}
			m_controlState = kControlState_FormationIdle;
		}
	}
}
