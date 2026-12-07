#include "AudioDistanceBaseMixing.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Listener_Node.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <string.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "AudioGameSyncs.h"
#include "Libraries/Race/Source/AudioDebugMenu.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Ducks groups of sounds by how close the nearest sound of each "mix type" is to the listener.
// The registered sounds are a Se_TDataArray of 0x14 byte entries: owner, node, mix type,
// distance, flag. Per mix type (five) there are the nearest distance, the wanted mix
// level and the current one; a 2000 byte history follows.

namespace
{
	const int kMixTypes = 5;

	const int kHistoryLength = 100;
	const int kTextFont = 5;

	const unsigned int kAllGameObjects = 0xFFFFFFFF;
}

float g_AudioDistanceMixing_MinLevel = -48.0f;                                // 0x00B97AD4
float g_AudioDistanceMixing_RiseStep = 5.5f;                                  // 0x00B97B94
float g_AudioDistanceMixing_FallStep = 5.5f;                                  // 0x00B97C10
float g_AudioDistanceMixing_NearSq[5] = { 9.0f, 9.0f, 9.0f, 9.0f, 9.0f };     // 0x00B97C14
float g_AudioDistanceMixing_FarSq[5] = { 2500.0f, 100000.0f, 62500.0f, 22500.0f, 90000.0f };   // 0x00B97C28
const char* g_AudioDistanceMixing_TypeNames[5] =
{
	"kMix_VoiceVolume",
	"kMix_SetPeices",
	"kMix_Explosions",
	"kMix_WeaponFireExpire",
	"kMix_WeaponFlight",
};    // 0x00B97C3C
int g_AudioDistanceMixing_TypeShown[5] = { 1, 0, 1, 0, 1 };                   // 0x00B97C50
SlColourRGBA g_AudioDistanceMixing_TypeColours[5] =
{
	SlColourRGBA(0xFF0000FFu), SlColourRGBA(0xFF0034FFu), SlColourRGBA(0xFF0080FFu), SlColourRGBA(0xFF00C0FFu), SlColourRGBA(0xFF00FFFFu),
};    // 0x00B97C80

// the RTPC of each mix type
unsigned int g_DistanceMixingSyncIds[kMixTypes] =
{
	AudioGameSyncs::GetGameSync(AudioSwitch_Fast),
	AudioGameSyncs::GetGameSync(AudioSwitch_Swoosh_Side_Overhang_Size),
	AudioGameSyncs::GetGameSync(AudioSwitch_Slow),
	AudioGameSyncs::GetGameSync(AudioSwitch_Big),
	AudioGameSyncs::GetGameSync(AudioSwitch_Med_2)
};    // 0x00C4E880
float g_AudioDistanceMixing_MaxLevel;                                         // 0x00C4E834  (0 dB)

// DrawDebug: with the debug option on, a panel with the mix levels of the last 100 updates (0 dB at the top, -48 dB
// at the bottom, -24 dB marked) for the mix types that are shown, each in its colour and named at its newest point.
// The level of this update goes to the end of each history (moving it on once it is full).
void AudioDistanceBaseMixing::DrawDebug()
{
	if (g_AudioDistanceMixing_DrawOn == 0)
	{
		return;
	}
	const float kGraphLeft = 50.0f;
	const float kGraphRight = 225.0f;
	const float kGraphTop = 675.0f;
	const float kGraphMiddle = 762.5f;
	const float kGraphBottom = 850.0f;
	const float kGraphStep = 1.75f;                 // across per update
	const float kGraphPerDecibel = -3.6458333f;     // down per dB (175 for 48 dB)
	const float kLabelLeft = 20.0f;
	const float kTopLabelLeft = 35.0f;
	const float right = 265.0f;
	const float bottom = 890.0f;
	const float left = 10.0f;
	const float top = 635.0f;
	SlSimdMath::SlVector4 bottomRight;
	SlSimdMath::SlVec(_mm_setr_ps(right, bottom, -1.0f, 0.0f)).Store(bottomRight);
	SlSimdMath::SlVector4 topLeft;
	SlSimdMath::SlVec(_mm_setr_ps(left, top, -1.0f, 0.0f)).Store(topLeft);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Rect2D(topLeft, bottomRight, SlColourStatic<SlColourRGBA>::DARKGREY);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Line2D(kGraphLeft, kGraphTop, kGraphLeft, kGraphBottom, SlColourStatic<SlColourRGBA>::WHITE, SlColourStatic<SlColourRGBA>::WHITE);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Line2D(kGraphLeft, kGraphBottom, kGraphRight, kGraphBottom, SlColourStatic<SlColourRGBA>::WHITE, SlColourStatic<SlColourRGBA>::WHITE);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Line2D(kGraphLeft, kGraphMiddle, kGraphRight, kGraphMiddle, SlColourStatic<SlColourRGBA>::LIGHTGREY,
		SlColourStatic<SlColourRGBA>::LIGHTGREY);
	SlSimdMath::SlVector4 label;
	SlSimdMath::SlVec(_mm_setr_ps(kTopLabelLeft, kGraphTop, 0.0f, 0.0f)).Store(label);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(label, "0.0", SlColourStatic<SlColourRGBA>::WHITE, kTextFont, -1.0f, -1.0f);
	SlSimdMath::SlVec(_mm_setr_ps(kLabelLeft, kGraphMiddle, 0.0f, 0.0f)).Store(label);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(label, "-24.0", SlColourStatic<SlColourRGBA>::WHITE, kTextFont, -1.0f, -1.0f);
	SlSimdMath::SlVec(_mm_setr_ps(kLabelLeft, kGraphBottom, 0.0f, 0.0f)).Store(label);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(label, "-48.0", SlColourStatic<SlColourRGBA>::WHITE, kTextFont, -1.0f, -1.0f);
	for (unsigned int type = 0; type < kMixTypes; ++type)
	{
		if (g_AudioDistanceMixing_TypeShown[type] == 0)
		{
			continue;
		}
		float* const history = m_history[type];
		if (m_historyCount == kHistoryLength)
		{
			history[kHistoryLength - 1] = m_currentLevels[type];
			for (int i = 0; i < kHistoryLength - 1; ++i)
			{
				history[i] = history[i + 1];
			}
		}
		else
		{
			history[m_historyCount] = m_currentLevels[type];
		}
		for (int i = 0; i < m_historyCount - 1; ++i)
		{
			const float across0 = static_cast<float>(i) * kGraphStep;
			const float x0 = across0 + kGraphLeft;
			const float down0 = history[i] * kGraphPerDecibel;
			const float y0 = down0 + kGraphTop;
			const float across1 = static_cast<float>(i + 1) * kGraphStep;
			const float x1 = across1 + kGraphLeft;
			const float down1 = history[i + 1] * kGraphPerDecibel;
			const float y1 = down1 + kGraphTop;
			const SlColourRGBA& colour = g_AudioDistanceMixing_TypeColours[type];
			SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Line2D(x0, y0, x1, y1, colour, colour);
			if (i == m_historyCount - 2)
			{
				const SlSimdMath::SlVector4 label = SlSimdMath::SlVec(x1, y1, 0.0f, 0.0f);
				SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(label, g_AudioDistanceMixing_TypeNames[type], colour, kTextFont, -1.0f, -1.0f);
			}
		}
	}
	if (m_historyCount < kHistoryLength)
	{
		++m_historyCount;
	}
}

void AudioDistanceBaseMixing::Reset()
{
	memset(m_history, 0, sizeof(m_history));
	m_activeCount = 0;
	m_historyCount = 0;
	for (unsigned int i = 0; i < kMixTypes; ++i)
	{
		m_currentLevels[i] = 0.0f;
	}

	// drop every registered sound except the first
	if (m_sounds.m_count != 0)
	{
		for (unsigned int i = m_sounds.m_count - 1; i != 0; --i)
		{
			m_sounds.RemoveAtSwap(i);
		}
	}
}

// the sounds start empty and the mixing is reset
AudioDistanceBaseMixing::AudioDistanceBaseMixing()
{
	Reset();
}

// the sound array gives its storage back
AudioDistanceBaseMixing::~AudioDistanceBaseMixing()
{
}

void AudioDistanceBaseMixing::RemoveSound(SeInstanceTransformNode* node, void*, ::eMixType)
{
	const unsigned int count = m_sounds.m_count;
	unsigned int index = 0;
	for (; index < count; ++index)
	{
		if (m_sounds[index].m_node == node)
		{
			break;
		}
	}
	if (index != count)
	{
		m_sounds.RemoveAtSwap(index);
	}
}

// The sound's squared distance to the first listener; 0 without a listener.
void MixEntry::UpdateDistanceSq()
{
	m_distanceSq = 0.0f;
	SeAudio_WwiseManager* const audio = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON;
	if (audio->m_pListenerDefinition.Get() != 0 && audio->m_pListenerDefinition->GetInstances()->GetSize() != 0 &&
		audio->m_pListenerDefinition->GetInstance(0).Get() != 0)
	{
		SeAudio_Wwise_Listener_InstanceNode* const listener =
			static_cast<SeAudio_Wwise_Listener_InstanceNode*>(audio->m_pListenerDefinition->GetInstance(0).Get());
		m_distanceSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_node->m_world.row[3]) - SlSimdMath::SlVec(*listener->GetPosition())).X();
	}
}

// AddSound appends an entry (no distance yet: FLT_MAX); the array grows by its grow step.
void AudioDistanceBaseMixing::AddSound(SeInstanceTransformNode* node, void* owner, ::eMixType type)
{
	MixEntry entry;
	entry.m_owner = owner;
	entry.m_node = node;
	entry.m_mixType = static_cast<unsigned int>(type);
	entry.m_distance = FLT_MAX;
	entry.m_distanceSq = 0.0f;
	m_sounds.Add(entry);
}

// Update: the nearest sound of each mix type (squared distances), then per type the wanted level: -48 dB nearer than
// the type's near distance, 0 dB beyond its far distance and in between rising to 0 dB with the distance. The
// current level moves towards it by a step per update and goes to the type's RTPC when it changes. The debug graph
// is drawn last.
void AudioDistanceBaseMixing::Update(float)
{
	for (unsigned int type = 0; type < kMixTypes; ++type)
	{
		m_nearestDistance[type] = FLT_MAX;
	}
	for (unsigned int i = 0; i < m_sounds.m_count; ++i)
	{
		m_sounds[i].UpdateDistanceSq();
		const float distanceSq = m_sounds[i].m_distanceSq;
		if (distanceSq < m_nearestDistance[m_sounds[i].m_mixType])
		{
			m_nearestDistance[m_sounds[i].m_mixType] = distanceSq;
		}
	}
	for (int type = 0; type < kMixTypes; ++type)
	{
		float wanted = g_AudioDistanceMixing_MinLevel;
		if (g_AudioDistanceMixing_NearSq[type] < m_nearestDistance[type])
		{
			wanted = g_AudioDistanceMixing_MaxLevel;
			if (g_AudioDistanceMixing_FarSq[type] > m_nearestDistance[type])
			{
				wanted = (m_nearestDistance[type] - g_AudioDistanceMixing_FarSq[type]) / (g_AudioDistanceMixing_NearSq[type] - g_AudioDistanceMixing_FarSq[type]) *
					g_AudioDistanceMixing_MinLevel;
			}
		}
		m_wantedLevels[type] = wanted;
		float& level = m_currentLevels[type];
		if (level == wanted)
		{
			continue;
		}
		if (wanted < level)
		{
			level -= g_AudioDistanceMixing_FallStep;
			if (level < m_wantedLevels[type])
			{
				level = m_wantedLevels[type];
			}
			else if (level > g_AudioDistanceMixing_MaxLevel)
			{
				level = g_AudioDistanceMixing_MaxLevel;
			}
		}
		if (level < wanted)
		{
			level += g_AudioDistanceMixing_RiseStep;
			if (level < g_AudioDistanceMixing_MinLevel)
			{
				level = g_AudioDistanceMixing_MinLevel;
			}
			else if (level > m_wantedLevels[type])
			{
				level = m_wantedLevels[type];
			}
		}
		SlAudio_Wwise::SetRTPCValue(g_DistanceMixingSyncIds[type], level, kAllGameObjects);
	}
	DrawDebug();
}
