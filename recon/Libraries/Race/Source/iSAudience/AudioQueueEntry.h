#pragma once
#include "SlCore/Common/SlStringT.h"
#include "iSQueuePriTTL.h"
#include "SlAudio_Wwise/Common/SlAudio_WwiseCallBackObject.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"

class SeInstanceTransformNode;

class AudioQueueEntry : public iSQueueEntryPriTTL, public SlAudio_WwiseCallBackObject
{
public:
	virtual ~AudioQueueEntry(); // 0x00811270
	virtual void Trigger() override; // 0x00810EF0
	virtual int Update(unsigned int) override; // 0x00810BD0
	virtual void DrawDebug(int&, int&) override; // 0x00810F70
	virtual bool IsMatch(iSQueueEntryPriTTL*) override; // 0x00811330
	virtual void MarkAsDead() override; // 0x00810C00

	AudioQueueEntry(SlStringT<char> name, unsigned int gameObject);
	SlStringT<char> GetEventName() const;
	virtual void OnCallBack(unsigned int, int, unsigned int*, float*);

	SlStringT<char> m_name; // +0x1C
	unsigned int m_gameObject; // +0x3C
	char m_playing; // +0x40
	unsigned int m_playingId; // +0x44
};

class AudioQueueEntryDialogue : public AudioQueueEntry
{
public:
	virtual ~AudioQueueEntryDialogue(); // 0x00811450
	virtual void Trigger() override; // 0x00810C20
	virtual bool IsMatch(iSQueueEntryPriTTL*) override; // 0x00810CB0
	virtual void MarkAsDead() override; // 0x00810CE0

	AudioQueueEntryDialogue(unsigned int event, unsigned int argument, unsigned int gameObject, const char* text);

	unsigned int m_event; // +0x48
	unsigned int m_argument; // +0x4C
	unsigned int m_sequence; // +0x50
	const char* m_pText; // +0x54
};

class AudioCharacerVoiceEvent : public AudioQueueEntryDialogue
{
public:
	// Guessed: the values' names.
	enum VoiceGender
	{
		VoiceGender_None = 0,
		VoiceGender_Male = 1,
		VoiceGender_Female = 2,
	};

	virtual ~AudioCharacerVoiceEvent(); // 0x00811520
	virtual void Trigger() override; // 0x00810D20

	AudioCharacerVoiceEvent(unsigned int event, unsigned int argument, unsigned int gameObject, unsigned int isHuman, SeInstanceTransformNode* sound,
		eDriveMode driveMode, VoiceGender gender);

	unsigned int m_isHuman; // +0x58  Guessed: the name.
	SeInstanceTransformNode* m_pSound; // +0x5C  Guessed: the name.
	eDriveMode m_driveMode; // +0x60
	VoiceGender m_gender; // +0x64
};
