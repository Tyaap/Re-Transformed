// Names: the data members are named after the XML attribute strings that serialise them
// ("BoostLevel" -> m_boostLevel and so on), so those are original data names in member form.
// Guesses: m_type, m_pName, m_accelPressMax (0x10 is never serialised, see Serialise),
// GetBoostDuration / GetBoostLevel, the kGameMode_*
// and k* constants, all parameter and local names, and the meaning of the SlXML::Access*
// trailing arguments (flags; minimum, maximum, step).
// BoostTypeDataDefault::m_useCameraEffects (the constructor's last argument) is named after
// BoostSystemSetup::GetUseCameraEffects, which returns it.
#include "Libraries/Race/Source/BoostTypeSetup.h"

#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SlPhysics/Common/SlXML.h"
#include "GameEventTypeHashes.h"
#include <stdio.h>

// RaceHandler::m_pCurrentEvent. The layout of the event is not recovered; its
// first word is the hashed game mode id, which is all this file reads.
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

namespace
{
	const int kBoostLevelMin = 0;
	const int kBoostLevelMax = 6;
	const unsigned int kNumStartLineLevels = 3;
}

// BoostTypeDataDefault

BoostTypeDataDefault::BoostTypeDataDefault(BoostType type, unsigned int boostLevel, const char* name,
	float durationOverride, unsigned int useCameraEffects)
{
	m_type = type;
	m_pName = name;
	m_boostLevel = boostLevel;
	m_durationOverride = durationOverride;
	m_useCameraEffects = useCameraEffects;
}

void BoostTypeDataDefault::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const attribute = SlXML::AccessAttribute(parent, name, flags, 0);
	SlXML::AccessU32(attribute, "BoostLevel", &m_boostLevel, flags, kBoostLevelMin, kBoostLevelMax);
	SlXML::AccessF32(attribute, "DurationOverride", &m_durationOverride, flags, 0.0f, 5.0f, 0.01f);
}

// BoostTypeDataPad

BoostTypeDataPad::BoostTypeDataPad(BoostType type, const char* name)
{
	m_type = type;
	m_pName = name;
	m_boostLevelGeneral = 1;
	m_boostLevelRace = 2;
}

void BoostTypeDataPad::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const attribute = SlXML::AccessAttribute(parent, name, flags, 0);
	SlXML::AccessU32(attribute, "BoostLevelGeneral", &m_boostLevelGeneral, flags, kBoostLevelMin, kBoostLevelMax);
	SlXML::AccessU32(attribute, "BoostLevelRace", &m_boostLevelRace, flags, kBoostLevelMin, kBoostLevelMax);
}

unsigned int BoostTypeDataPad::GetLevel() const
{
	const unsigned int gameMode = RaceHandler::m_pCurrentEvent->m_nameHash;

	if (gameMode == HASH_BattleRace || gameMode == HASH_Race ||
		gameMode == HASH_SingleRace || gameMode == HASH_SingleRaceNoIntro ||
		gameMode == HASH_GrandPrixRace || gameMode == HASH_BoostRace ||
		gameMode == HASH_Versus)
	{
		return m_boostLevelRace;
	}
	return m_boostLevelGeneral;
}

// BoostTypeDataStartLine

BoostTypeDataStartLine::BoostTypeDataStartLine(BoostType type, const char* name)
{
	m_type = type;
	m_pName = name;

	m_accelPressMin = 0.8f;
	m_accelPressMax = 1.0f;
	m_startTimeThreshold = 0.5f;
	m_failureNoAccelDuration = 0.25f;
	m_feedbackAfterFailing = 0;

	m_boostDuration[0] = 0.25f;
	m_triggers[0].m_boostLevel = 1;
	m_triggers[1].m_boostLevel = 1;
	m_boostDuration[1] = 0.5f;
	m_triggers[2].m_boostLevel = 1;
	m_boostDuration[2] = 1.0f;

	m_triggers[0].m_triggerTimeRemaining = 3.0f;
	m_triggers[0].m_triggerThreshold = 0.5f;
	m_triggers[1].m_triggerTimeRemaining = 2.0f;
	m_triggers[1].m_triggerThreshold = 0.375f;
	m_triggers[2].m_triggerTimeRemaining = 1.0f;
	m_triggers[2].m_triggerThreshold = 0.25f;
}

void BoostTypeDataStartLine::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	char label[256];

	SlXMLAttribute* const attribute = SlXML::AccessAttribute(parent, name, flags, 0);

	SlXML::AccessGap(attribute, "Common", flags);
	SlXML::AccessF32(attribute, "AccelPressMin", &m_accelPressMin, flags, 0.0f, 1.0f, 0.01f);
	// The address of the minimum (m_accelPressMin) is passed here as well, so "AccelPressMax"
	// overwrites the minimum and the next field keeps its constructor value. Reproduced as it is.
	SlXML::AccessF32(attribute, "AccelPressMax", &m_accelPressMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(attribute, "StartTimeThreshold", &m_startTimeThreshold, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(attribute, "FailureNoAccelDuration", &m_failureNoAccelDuration, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessBool(attribute, "FeedbackAfterFailing", &m_feedbackAfterFailing, flags);

	SlXML::AccessGap(attribute, "BoostDurations", flags);
	for (unsigned int i = 0; i < kNumStartLineLevels; ++i)
	{
		sprintf_s(label, sizeof(label), "BoostDuration_%i", i + 1);
		SlXML::AccessF32(attribute, label, &m_boostDuration[i], flags, 0.0f, 5.0f, 0.01f);
	}

	BoostTriggerCondition* const conditions = m_triggers;
	for (unsigned int i = 0; i < kNumStartLineLevels; ++i)
	{
		sprintf_s(label, sizeof(label), "TriggerCondition%i", i + 1);
		SlXML::AccessGap(attribute, label, flags);
		sprintf_s(label, sizeof(label), "TriggerTimeRemaining_%i", i + 1);
		SlXML::AccessF32(attribute, label, &conditions[i].m_triggerTimeRemaining, flags, 0.0f, 3.0f, 0.001f);
		sprintf_s(label, sizeof(label), "TriggerThreshold_%i", i + 1);
		SlXML::AccessF32(attribute, label, &conditions[i].m_triggerThreshold, flags, 0.0f, 3.0f, 0.001f);
		sprintf_s(label, sizeof(label), "BoostLevel_%i", i + 1);
		SlXML::AccessU32(attribute, label, &conditions[i].m_boostLevel, flags, kBoostLevelMin, kBoostLevelMax);
	}
}

// count = how many trigger conditions were hit (1..3); 0 means none.
float BoostTypeDataStartLine::GetBoostDuration(unsigned int count) const
{
	if (count == 0)
	{
		return 0.0f;
	}
	return m_boostDuration[count - 1];
}

unsigned int BoostTypeDataStartLine::GetBoostLevel(unsigned int count) const
{
	if (count == 0)
	{
		return 0;
	}
	return m_triggers[count - 1].m_boostLevel;
}

// BoostTypeDataDrift

BoostTypeDataDrift::BoostTypeDataDrift(BoostType type, const char* name)
{
	m_type = type;
	m_pName = name;

	BoostDriftLevel* const levels = m_levels;
	for (unsigned int i = 0; i < kNumDriftLevels; ++i)
	{
		if (i == 0)
		{
			levels[i].m_startTime = 1.8f;
		}
		else if (i == 1)
		{
			levels[i].m_startTime = 4.4f;
		}
		else if (i == 2)
		{
			levels[i].m_startTime = 7.0f;
		}
		else
		{
			levels[i].m_startTime = -1.0f;
		}
		levels[i].m_boostLevel = i + 1;
	}

	m_driftChainTimer = 0.175f;
	m_countersteerRatioFullBoost = 0.8f;
	m_countersteerRatioNoBoost = 0.9f;
	m_afterBoostDriftBoostWaitTime = 0.5f;
}

void BoostTypeDataDrift::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	char label[256];

	SlXMLAttribute* const attribute = SlXML::AccessAttribute(parent, name, flags, 0);

	SlXML::AccessGap(attribute, "Common", flags);
	SlXML::AccessF32(attribute, "DriftChainTimer", &m_driftChainTimer, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(attribute, "AfterBoostDriftBoostWaitTime", &m_afterBoostDriftBoostWaitTime, flags, 0.0f, 5.0f, 0.01f);

	SlXML::AccessGap(attribute, "CountersteerMul", flags);
	SlXML::AccessF32(attribute, "Countersteer_Ratio_FullBoost", &m_countersteerRatioFullBoost, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(attribute, "Countersteer_Ratio_NoBoost", &m_countersteerRatioNoBoost, flags, 0.0f, 1.0f, 0.01f);

	BoostDriftLevel* const levels = m_levels;
	for (unsigned int i = 0; i < kNumDriftLevels; ++i)
	{
		sprintf_s(label, sizeof(label), "DriftLevel_%i", i + 1);
		SlXML::AccessGap(attribute, label, flags);
		sprintf_s(label, sizeof(label), "StartTime_%i", i + 1);
		SlXML::AccessF32(attribute, label, &levels[i].m_startTime, flags, -1.0f, 20.0f, 0.1f);
		sprintf_s(label, sizeof(label), "BoostLevel_%i", i + 1);
		SlXML::AccessU32(attribute, label, &levels[i].m_boostLevel, flags, kBoostLevelMin, kBoostLevelMax);
	}
}

// BoostTypeDataStunts

BoostTypeDataStunts::BoostTypeDataStunts(BoostType type, const char* name)
{
	m_type = type;
	m_pName = name;
	m_single = 1;
	m_double = 2;
	m_triple = 3;
	m_tripleUnique = 4;
}

void BoostTypeDataStunts::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const attribute = SlXML::AccessAttribute(parent, name, flags, 0);
	SlXML::AccessU32(attribute, "Single", &m_single, flags, kBoostLevelMin, kBoostLevelMax);
	SlXML::AccessU32(attribute, "Double", &m_double, flags, kBoostLevelMin, kBoostLevelMax);
	SlXML::AccessU32(attribute, "Triple", &m_triple, flags, kBoostLevelMin, kBoostLevelMax);
	SlXML::AccessU32(attribute, "Triple_Unique", &m_tripleUnique, flags, kBoostLevelMin, kBoostLevelMax);
}
