#include "SeCore/Common/SeRTTI.h"
#include "SeDefinitionRampNode.h"
#include "SeUtils/Common/SeRamp.h"
#include "SlUtils/Common/SlRamp.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeUtilsManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

// Both classes keep their ramp (an SlRampf32, 0x14 bytes; an SlRampVector4, 0x50 bytes).
// Identifiers that are not from the matched symbols are descriptive guesses: SeDefinitionRampNode::m_SE_RTTI,
// SeDefinitionRampNodeVector4::m_SE_RTTI, the k* constants, the locals, and the names requested for
// SlRampVector4::SetKeyTime and SlRampVector4::~SlRampVector4.

using SlSimdMath::SlVector4;

namespace
{
	// Bit in SeNodeBase::m_nodeFlags; OnDelete leaves the ramp alone when it is set.

	const unsigned int kDefaultKeyCount = 2;
}

// Gives a ramp that has no keys yet the default two: 0 at time 0 and 1 at time 1.
int SeDefinitionRampNode::OnCreateObjects()
{
	SlRampf32& ramp = m_ramp;
	if (ramp.m_count == 0)
	{
		ramp.Init(kDefaultKeyCount, 0);
		if (0 < ramp.m_count)
		{
			ramp.m_pPositions[0] = 0.0f;
			ramp.m_lookupDirty = 1;
		}
		if (1 < ramp.m_count)
		{
			ramp.m_pPositions[1] = 1.0f;
			ramp.m_lookupDirty = 1;
		}
		if (0 < ramp.m_count)
		{
			ramp.m_pValues[0] = 0.0f;
		}
		if (1 < ramp.m_count)
		{
			ramp.m_pValues[1] = 1.0f;
		}
	}
	return 1;
}

SE_RTTI* SeDefinitionRampNode::GetSE_RTTI() const
{
	return &SeDefinitionRampNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionRampNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionRampNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionRampNode::GetManager() const
{
	if (m_SE_RTTI.m_ppManager != 0 && *m_SE_RTTI.m_ppManager != 0)
	{
		return *m_SE_RTTI.m_ppManager;
	}
	return 0;
}

int SeDefinitionRampNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionRampNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionRampNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeDefinitionRampNode::~SeDefinitionRampNode()
{
	m_ramp.ShutDown();
}

int SeDefinitionRampNodeVector4::OnCreatedObjectFromFile()
{
	return 1;
}

void SeDefinitionRampNode::OnDelete()
{
	if ((m_nodeFlags & SeNodeBaseFlag_FromFile) == 0)
	{
		m_ramp.ShutDown();
	}
	SeDefinitionNode::OnDelete();
}

// Gives a ramp that has no keys yet the default two: (0, 0, 0, 1) at time 0 and (1, 1, 1, 1) at time 1.
int SeDefinitionRampNodeVector4::OnCreateObjects()
{
	SlRampVector4& ramp = m_ramp;
	if (ramp.m_count == 0)
	{
		ramp.Init(kDefaultKeyCount, 0);
		// The time is passed as the first float of a 16-byte vector whose other floats are zero.
		ramp.SetKeyTime(0, SlSimdMath::SlSimdFloat(0.0f));
		ramp.SetKeyTime(1, SlSimdMath::SlSimdFloat(1.0f));
		if (0 < ramp.m_count)
		{
			SlSimdMath::SlVec(g_SlVector4_WAxis).Store(ramp.m_values.m_pData[0]);
		}
		if (1 < ramp.m_count)
		{
			SlSimdMath::SlVec(SlSimdMath::cOne).Store(ramp.m_values.m_pData[1]);
		}
	}
	return 1;
}

SE_RTTI* SeDefinitionRampNodeVector4::GetSE_RTTI() const
{
	return &SeDefinitionRampNodeVector4::m_SE_RTTI;
}

SE_RTTI* SeDefinitionRampNodeVector4::GetSE_RTTIPtr() const
{
	return &SeDefinitionRampNodeVector4::m_SE_RTTI;
}

SeManagerBase* SeDefinitionRampNodeVector4::GetManager() const
{
	if (m_SE_RTTI.m_ppManager != 0 && *m_SE_RTTI.m_ppManager != 0)
	{
		return *m_SE_RTTI.m_ppManager;
	}
	return 0;
}

int SeDefinitionRampNodeVector4::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionRampNodeVector4::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionRampNodeVector4::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeDefinitionRampNodeVector4::OnDelete()
{
	if ((m_nodeFlags & SeNodeBaseFlag_FromFile) == 0)
	{
		m_ramp.ShutDown();
	}
	SeDefinitionNode::OnDelete();
}

// 0x005748D0 folded on PC with SeDefinitionRampNodeVector4::OnCreatedObjectFromFile
int SeDefinitionRampNode::OnCreatedObjectFromFile()
{
	return 1;
}
