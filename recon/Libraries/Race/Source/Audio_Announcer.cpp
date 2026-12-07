#include "Libraries/Race/Source/Audio_Announcer.h"
#include "AudioGameSyncs.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "GameDatabaseRecords.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kSndCat_Announcer = 0xE;
}

void Announcer::PlayDynamicAudioEvent(DialogueArgs event, DialogueArgs argument, unsigned int queued, unsigned int priority)
{
	if ((GameManager::ms_pSE_RTTI_SINGLETON->m_noMusic != 0))
	{
		return;
	}
	const unsigned int id = AudioGameSyncs::GetDialogueArg(event);
	unsigned int arguments[1] = { AudioGameSyncs::GetDialogueArg(argument) };
	if (queued == 0)
	{
		const unsigned int sequence = SlAudio_Wwise::OpenDynamicSequence(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[0]);
		SlAudio_Wwise::DynamicPlayListEnqueue(sequence, SlAudio_Wwise::ResolveDialogueEvent(id, arguments, 1, sequence));
		SlAudio_Wwise::PlayDynamicSequence(sequence);
		SlAudio_Wwise::CloseDynamicSequence(sequence);
		return;
	}
	RaceHandler::m_pWorld->m_pAudioManager->AddAnnouncerEvent(id, arguments[0], 0x80, 2000, priority, RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None, kSndCat_Announcer), 0);
}

unsigned int Announcer::PlayAnnouncerShout(unsigned int shout, unsigned int queued, unsigned int wait, unsigned int priority)
{
	if ((GameManager::ms_pSE_RTTI_SINGLETON->m_noMusic != 0) || (g_ASNProfile != 0 && static_cast<int>(g_ASNProfile->m_announcerVolume) == 0))
	{
		return 0;
	}
	AnnouncerShout* const entry = GameDatabase_GetAnnouncerEntry(static_cast<int>(shout));
	if (entry == 0)
	{
		return 0;
	}
	if (entry->m_idCount <= 1)
	{
		SlDebugPrintfNoLevel(" Announcer::PlayAnnouncerShout, Need at least 2 arguments please check AnnouncerDataBase.xls\n");
		return 0;
	}
	if (queued == 0)
	{
		SlAudio_Wwise::PostEvent("Stop_AnnouncerWithFade", 0xFFFFFFFF, 0, 0);
		const unsigned int sequence = SlAudio_Wwise::OpenDynamicSequence(SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_2DObjects[0]);
		const unsigned int item = SlAudio_Wwise::ResolveDialogueEvent(entry->m_ids[0], &entry->m_ids[1], 1, sequence);
		if (item == 0)
		{
			SlDebugPrintfNoLevel(" Announcer::PlayAnnouncerShout failed to resolve sound: Arguments are ( %s )\n",
				entry->m_arguments);
		}
		SlAudio_Wwise::DynamicPlayListEnqueue(sequence, item);
		SlAudio_Wwise::PlayDynamicSequence(sequence);
		SlAudio_Wwise::CloseDynamicSequence(sequence);
		return sequence;
	}
	RaceHandler::m_pWorld->m_pAudioManager->AddAnnouncerEvent(entry->m_ids[0], entry->m_ids[1], 0x80, priority, wait, RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None, kSndCat_Announcer),
		entry->m_arguments);
	return 0;
}
