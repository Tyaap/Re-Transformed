#include "SeCore/Common/SeNodeBase.inl"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Racer.h"
#include "CarRaceStats.h"
#include "Track_LightSetInfo.h"
#include "SeRender/Common/SeWindowCallbackData.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "SePostFx/Common/SeFogNode.h"
#include "SePostFx/Common/SeToneMappingRefNode_Attributes.h"
#include "SeRender/Common/SeShadow.h"
#include "SeRender/Common/SeShadow_Attributes.h"
#include "SlSceneManager/Common/SlSceneLight.h"
#include "SeRender/Common/SeLight.h"
#include "SlModel/Common/SlModelLibrary.h"    // the fog: SetFogParams, SetFogColour, SetGroundFogParams
#include "SlMemory/Common/SlMemory.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "World.h"
#include "Driver.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeSceneGraph/Common/SeLocatorManager.h"
#include "Libraries/Race/Source/RacingGame/TrackParts.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include <utility>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <malloc.h>
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeClockManager.h"

// The transition lists ({count, capacity, pairs (an array new of 0x8C-byte pairs), the light set
// table: two 12-byte entries {name hash, ...} per pair}) and the window maps
// (std::map<SeWindowNode*, {pair, blend, current set hash}>).

namespace
{
	const char* const kLightSetFile = "..\\..\\Libraries\\Race\\Source\\Track_LightSetInfo.cpp";

	// the blend of the item's two orientations as matrix rows: a spherical blend unless the cosine
	// reaches kSlerpLimit (nearly the same), the shorter way round
	inline void SlerpRows(const BlendItem* item, float t, SlSimdMath::SlMatrix4R& matrix)
	{
		using namespace SlSimdMath;
		const SlVec to = SlVec(item->m_toRotation);
		const SlVec fromValue = SlVec(item->m_fromRotation);
		float cosine = Dot4(fromValue, to).X();
		SlVector4 from;
		if (cosine < 0.0f)
		{
			cosine = -cosine;
			from = SlVec::Zero() - fromValue;
		}
		else
		{
			from = fromValue;
		}
		float a;
		float b;
		if (cosine < static_cast<double>(kSlerpLimit))
		{
			const float angle = acosf(cosine);
			const float inverse = 1.0f / sinf(angle);
			a = sinf((1.0f - t) * angle) * inverse;
			b = sinf(angle * t) * inverse;
		}
		else
		{
			a = 1.0f - t;
			b = t;
		}
		const SlVector4 q = SplatX(SlVec(_mm_load_ss(&b))) * to + SplatX(SlVec(_mm_load_ss(&a))) * SlVec(from);
		SlVector4 row0;
		SlVector4 row1;
		SlVector4 row2;
		QuaternionToRows(&q.X(), row0, row1, row2);
		SlVec(row0).Store(matrix.row[0]);
		SlVec(row1).Store(matrix.row[1]);
		SlVec(row2).Store(matrix.row[2]);
	}
}

LightSetInfo g_LightSetInfo;  // 0x00C52868 (descriptive name)

float g_LightSetInfo_DebugDistance;  // 0x00C52824

// the lap a light set's name is for ("lap<n>", n below 15), or 0
unsigned int GetLapFromName(const char* name)
{
	for (unsigned int lap = 1; lap < 15; ++lap)
	{
		char text[16];
		sprintf_s(text, sizeof(text), "lap%d", lap);
		if (strstr(name, text) != 0)
		{
			return lap;
		}
	}
	return 0;
}

// the marker entry whose node's name starts like the record's node's name up to its first '_', or -1
int LightSetInfo::FindLightSetEndMarker(LightSet* record, LightSet* entries, unsigned int count)
{
	const SeNodeBase* const node = record->m_pNode;
	if (node == 0)
	{
		return -1;
	}
	const char* name = node->GetName();
	char prefix[256];
	size_t length = 0;
	while (name[length] != '\0' && name[length] != '_')
	{
		prefix[length] = name[length];
		++length;
	}
	prefix[length] = '\0';
	for (unsigned int i = 0; i < count; ++i)
	{
		const SeNodeBase* const other = entries[i].m_pNode;
		if (other == 0)
		{
			continue;
		}
		const char* otherName = other->GetName();
		if (strncmp(prefix, otherName, length) == 0)
		{
			return static_cast<int>(i);
		}
	}
	return -1;
}

// A track's light sets keep two lists of transitions (0x8C bytes each; counted and stored).
// A transition runs between two marker distances on a lap (1-based) and caches their track distances (-1 until computed).
void LightSetInfo::FirstTimeInit()
{
	for (unsigned int list = 0; list < 2; ++list)
	{
		for (unsigned int i = 0; i < m_transitions[list].m_count; ++i)
		{
			TrackTransitionPair* const transition = &m_transitions[list].m_pPairs[i];
			if (transition != 0 && -1.0f == transition->m_startDistance)
			{
				const unsigned int lap = transition->m_lap - 1;
				transition->m_startDistance = RacerStats::GetCurrentTrackDistance(transition->m_startMarker, lap, 0);
				transition->m_endDistance = RacerStats::GetCurrentTrackDistance(transition->m_endMarker, lap, 0);
			}
		}
	}
}

// the transition a track distance is inside (inside, before = -1) or else the last one that ended
// before it (before); false when there are none
int LightSetInfo::FindTransitionAt(const LightSetData* pairs, float distance, unsigned int* inside, unsigned int* before)
{
	if (pairs->m_count == 0)
	{
		return 0;
	}
	*inside = 0xFFFFFFFF;
	*before = 0xFFFFFFFF;
	for (unsigned int i = 0; i < pairs->m_count; ++i)
	{
		const TrackTransitionPair* const pair = &pairs->m_pPairs[i];
		const float end = pair->m_endDistance;
		if (pair->m_startDistance <= distance && distance <= end)
		{
			*before = 0xFFFFFFFF;
			*inside = i;
			return 1;
		}
		if (end < distance)
		{
			*before = i;
		}
	}
	return 1;
}

int BlendItem::GetType(SeNodeBase* node, SeNodeBase* from, SeNodeBase* to)
{
	if (node->GetSE_RTTIPtr() != from->GetSE_RTTIPtr() || node->GetSE_RTTIPtr() != to->GetSE_RTTIPtr())
	{
		return 0;
	}
	if (node->IsA(SeInstanceLightNode::m_SE_RTTI) != 0)
	{
		const unsigned int type = static_cast<SeInstanceLightNode*>(node)->m_lightFlags & kLightFlag_TypeMask;
		if (type == (static_cast<SeInstanceLightNode*>(from)->m_lightFlags & kLightFlag_TypeMask) && type == (static_cast<SeInstanceLightNode*>(to)->m_lightFlags & kLightFlag_TypeMask))
		{
			if (type == 2)
			{
				return kKind_PointLight;
			}
			if (type == 0)
			{
				return kKind_AmbientLight;
			}
			if (type == 1)
			{
				return kKind_DirectionLight;
			}
			if (type == 3)
			{
				return kKind_SpotLight;
			}
		}
	}
	if (node->IsA(SeFogInstanceNode::m_SE_RTTI) != 0)
	{
		return kKind_Fog;
	}
	if (node->IsA(SeToneMappingRefInstanceNode::m_SE_RTTI) != 0)
	{
		return kKind_ToneMapper;
	}
	return node->IsA(SeInstanceShadowNode::m_SE_RTTI) != 0 ? kKind_Shadow : kKind_None;
}

void LerpColour(const SlColourf<0, 1, 2, 3>& from, const SlColourf<0, 1, 2, 3>& to, SlColourf<0, 1, 2, 3>& out, float t)
{
	const float w = from[3];
	out[3] = w + (to[3] - w) * t;
	const float x = from[0];
	out[0] = x + (to[0] - x) * t;
	const float y = from[1];
	out[1] = y + (to[1] - y) * t;
	const float z = from[2];
	out[2] = z + (to[2] - z) * t;
}

void BlendItem::Blend_AmbientLight(SlRenderContext& context, float t)
{
	SeInstanceLightNode* const shown = static_cast<SeInstanceLightNode*>(m_pShown.Get());
	LerpColour(static_cast<SeInstanceLightNode*>(m_pFrom.Get())->m_colour, static_cast<SeInstanceLightNode*>(m_pTo.Get())->m_colour, shown->m_colour, t);
	shown->SetLightParams(context, static_cast<const SeLightData*>(shown));
}

// the fog: colour scaled by intensity, near / far, density and the ground fog, each mixed by t and
// given to the render context
void SeFogInstanceNode::SetBlend(SlRenderContext& renderContext, SeFogInstanceNode* from, SeFogInstanceNode* to, float t)
{
	float colour[4];
	for (int i = 0; i < 4; ++i)
	{
		const float a = from->m_params.m_colour[i] * from->m_params.m_intensity;
		colour[i] = t * (to->m_params.m_intensity * to->m_params.m_colour[i] - a) + a;
	}
	const float farDistance = from->m_params.m_far + t * (to->m_params.m_far - from->m_params.m_far);
	const float nearDistance = from->m_params.m_near + t * (to->m_params.m_near - from->m_params.m_near);
	const float density = from->m_params.m_density + t * (to->m_params.m_density - from->m_params.m_density);
	const float shapeA = from->m_params.m_groundFog[0] + t * (to->m_params.m_groundFog[0] - from->m_params.m_groundFog[0]);
	const float shapeB = from->m_params.m_groundFog[1] + t * (to->m_params.m_groundFog[1] - from->m_params.m_groundFog[1]);
	const float shapeC = from->m_params.m_groundFog[2] + (to->m_params.m_groundFog[2] - from->m_params.m_groundFog[2]) * t;
	SlSimdMath::SlVector4 params;
	params = SlSimdMath::SlVec(nearDistance, farDistance, density, nearDistance == farDistance ? 0.0f : 1.0f / (farDistance - nearDistance));
	SlModelLibrary::SetFogParams(renderContext, params);
	SlSimdMath::SlVector4 fogColour;
	fogColour = SlSimdMath::SlVec(colour[0], colour[1], colour[2], colour[3]);
	SlModelLibrary::SetFogColour(renderContext, fogColour);
	SlModelLibrary::SetGroundFogParams(renderContext, shapeA, shapeB, shapeC);
}

// the render task that hangs the light set info on the windows (callback 0)
void LightSetInfo::Attach_Task(SlRenderContext& context, void*)
{
	if (SeWindowManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeWindowManager::ms_pSE_RTTI_SINGLETON->AddWindowCallback(context, 0, static_cast<SeBaseClass*>(this));
	}
}

// a folder shown in a window, its set flags kept
inline void LightSetInfo::EnableFolderForWindow(SeWindowNode* window, SeGraphNode* folder, FolderSetFlags* flags)
{
	if (folder == 0)
	{
		return;
	}
	const unsigned int bit = window->m_renderMask;
	if (flags != 0)
	{
		if ((flags->m_enabledWindows & bit) == bit)
		{
			return;
		}
		flags->m_enabledWindows |= bit;
		flags->m_disabledWindows &= ~bit;
	}
	folder->ModifyRenderMask(bit, 0, 1);
}

// a folder hidden from a window, its set flags kept
void LightSetInfo::DisableFolderForWindow(SeWindowNode* window, SeGraphNode* folder, FolderSetFlags* flags)
{
	if (folder == 0)
	{
		return;
	}
	const unsigned int bit = window->m_renderMask;
	if (flags != 0)
	{
		if ((flags->m_disabledWindows & bit) == bit)
		{
			return;
		}
		flags->m_disabledWindows |= bit;
		flags->m_enabledWindows &= ~bit;
	}
	folder->ModifyRenderMask(0, bit, 1);
}

// a window shows one light set: every other transition's folders are hidden from it (unless they
// are this pair's), then this pair's two folders are shown or hidden as asked
void LightSetInfo::SwitchSet(SeWindowNode* window, unsigned int index, LightSetData* pairs, bool showFrom, bool showTo)
{
	TrackTransitionPair* const pair = &pairs->m_pPairs[index];
	SeGraphNode* const folderB = pair->m_pToFolder;
	SeGraphNode* const folderA = pair->m_pFromFolder;
	for (unsigned int i = 0; i < pairs->m_count; ++i)
	{
		if (i == index)
		{
			continue;
		}
		TrackTransitionPair* const other = &pairs->m_pPairs[i];
		SeGraphNode* const otherA = other->m_pFromFolder;
		if (otherA != 0 && otherA != folderA && otherA != folderB)
		{
			DisableFolderForWindow(window, otherA, other->m_pFromFlags);
		}
		SeGraphNode* const otherB = other->m_pToFolder;
		if (otherB != 0 && otherB != folderA && otherB != folderB)
		{
			DisableFolderForWindow(window, otherB, other->m_pToFlags);
		}
	}
	if (showFrom)
	{
		EnableFolderForWindow(window, pair->m_pFromFolder, pair->m_pFromFlags);
	}
	else
	{
		DisableFolderForWindow(window, pair->m_pFromFolder, pair->m_pFromFlags);
	}
	if (showTo)
	{
		EnableFolderForWindow(window, pair->m_pToFolder, pair->m_pToFlags);
	}
	else
	{
		DisableFolderForWindow(window, pair->m_pToFolder, pair->m_pToFlags);
	}
}

// a pair with no light sets: the blend ends at -1, the two names empty, no blend items
TrackTransitionPair::TrackTransitionPair()
	: m_startMarker(-1.0f), m_endMarker(-1.0f), m_lap(0), m_pStartNode(0), m_pEndNode(0), m_pFromFolder(0),
	m_pToFolder(0), m_pFromFlags(0), m_pToFlags(0), m_startDistance(-1.0f), m_endDistance(-1.0f)
{
}

void BlendItem::ResetLightBlendVisible()
{
	const int kind = m_kind;
	if (kind == kKind_None)
	{
		return;
	}
	if (kind == 8)
	{
		if (m_pFrom.Get() != 0)
		{
			(m_pFrom.Get())->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
		}
		if (m_pTo.Get() != 0)
		{
			(m_pTo.Get())->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
		}
		return;
	}
	(m_pFrom.Get())->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
	(m_pTo.Get())->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
	(m_pShown.Get())->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	(static_cast<SeGraphNode*>(m_pShown.Get())->GetParent().Get())->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	(static_cast<SeGraphNode*>(m_pFrom.Get())->GetParent().Get())->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	(static_cast<SeGraphNode*>(m_pTo.Get())->GetParent().Get())->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
}

void BlendItem::Init(SeNodeBase* from, SeNodeBase* to, SeNodeBase* shown, int kind)
{
	m_pFrom = from;
	m_pTo = to;
	m_pShown = shown;
	m_kind = kind;
	if (kind == kKind_DirectionLight || kind == kKind_SpotLight)
	{
		{
			const SlSimdMath::SlMatrix4& matrix = *static_cast<SeInstanceNode*>(m_pFrom.Get())->GetWorldMatrix();
			const float m00 = matrix.row[0].X();
			const float m01 = matrix.row[0].Y();
			const float m02 = matrix.row[0].Z();
			const float m10 = matrix.row[1].X();
			const float m11 = matrix.row[1].Y();
			const float m12 = matrix.row[1].Z();
			const float m20 = matrix.row[2].X();
			const float m21 = matrix.row[2].Y();
			const float m22 = matrix.row[2].Z();
			float x;
			float y;
			float z;
			float w;
			const float trace = m00 + m11 + m22;
			if (trace > 0.0f)
			{
				const float root = sqrtf(trace + 1.0f);
				const float s = 0.5f / root;
				x = s * (m12 - m21);
				y = (m20 - m02) * s;
				z = (m01 - m10) * s;
				w = 0.5f * root;
			}
			else if (m11 < m00 && m22 < m00)
			{
				const float root = sqrtf(m00 + 1.0f - m11 - m22);
				const float s = 0.5f / root;
				x = root * 0.5f;
				y = s * (m10 + m01);
				z = (m02 + m20) * s;
				w = (m12 - m21) * s;
			}
			else if (m11 > m22)
			{
				const float root = sqrtf(m11 + 1.0f - m00 - m22);
				const float s = 0.5f / root;
				x = s * (m10 + m01);
				y = root * 0.5f;
				z = (m21 + m12) * s;
				w = (m20 - m02) * s;
			}
			else
			{
				const float root = sqrtf(m22 + 1.0f - m00 - m11);
				const float s = 0.5f / root;
				x = s * (m02 + m20);
				y = (m21 + m12) * s;
				z = root * 0.5f;
				w = (m01 - m10) * s;
			}
			SlSimdMath::SlVec(x, y, z, w).Store(m_fromRotation);
		}
		{
			const SlSimdMath::SlMatrix4& matrix = *static_cast<SeInstanceNode*>(m_pTo.Get())->GetWorldMatrix();
			const float m00 = matrix.row[0].X();
			const float m01 = matrix.row[0].Y();
			const float m02 = matrix.row[0].Z();
			const float m10 = matrix.row[1].X();
			const float m11 = matrix.row[1].Y();
			const float m12 = matrix.row[1].Z();
			const float m20 = matrix.row[2].X();
			const float m21 = matrix.row[2].Y();
			const float m22 = matrix.row[2].Z();
			float x;
			float y;
			float z;
			float w;
			const float trace = m00 + m11 + m22;
			if (trace > 0.0f)
			{
				const float root = sqrtf(trace + 1.0f);
				const float s = 0.5f / root;
				x = s * (m12 - m21);
				y = (m20 - m02) * s;
				z = (m01 - m10) * s;
				w = 0.5f * root;
			}
			else if (m11 < m00 && m22 < m00)
			{
				const float root = sqrtf(m00 + 1.0f - m11 - m22);
				const float s = 0.5f / root;
				x = root * 0.5f;
				y = s * (m10 + m01);
				z = (m02 + m20) * s;
				w = (m12 - m21) * s;
			}
			else if (m11 > m22)
			{
				const float root = sqrtf(m11 + 1.0f - m00 - m22);
				const float s = 0.5f / root;
				x = s * (m10 + m01);
				y = root * 0.5f;
				z = (m21 + m12) * s;
				w = (m20 - m02) * s;
			}
			else
			{
				const float root = sqrtf(m22 + 1.0f - m00 - m11);
				const float s = 0.5f / root;
				x = s * (m02 + m20);
				y = (m21 + m12) * s;
				z = root * 0.5f;
				w = (m01 - m10) * s;
			}
			SlSimdMath::SlVec(x, y, z, w).Store(m_toRotation);
		}
	}
	switch (m_kind)
	{
	case kKind_PointLight:
	case kKind_AmbientLight:
	case kKind_SpotLight:
	case kKind_DirectionLight:
	{
		SeInstanceLightNode* const out = static_cast<SeInstanceLightNode*>(shown);
		const SeInstanceLightNode* const source = static_cast<SeInstanceLightNode*>(from);
		out->m_innerAngle = source->m_innerAngle;
		out->m_outerAngle = !(out->m_outerAngle > out->m_innerAngle) ? out->m_innerAngle : out->m_outerAngle;
		out->m_outerAngle = source->m_outerAngle;
		out->m_innerAngle = !(out->m_innerAngle > out->m_outerAngle) ? out->m_innerAngle : out->m_outerAngle;
		out->m_range = source->m_range;
		out->m_falloff = !(out->m_falloff > out->m_range) ? out->m_range : out->m_falloff;
		out->m_falloff = source->m_falloff;
		out->m_range = !(out->m_range > out->m_falloff) ? out->m_range : out->m_falloff;
		out->m_attenuation = source->m_attenuation;
		out->m_intensity = source->m_intensity;
		break;
	}
	}
}

// the tone mapper: the shown node takes the window, the colour grading texture of the left set
// and the mix of the two sets' parameters, which it then hands to the renderer
void BlendItem::Blend_ToneMapper(SlRenderContext& context, float t, SeWindowNode* window)
{
	const SeToneMappingRefInstanceNode* const to = static_cast<const SeToneMappingRefInstanceNode*>(m_pTo.Get());
	SeToneMappingRefInstanceNode* const shown = static_cast<SeToneMappingRefInstanceNode*>(m_pShown.Get());
	const SeToneMappingRefInstanceNode* const from = static_cast<const SeToneMappingRefInstanceNode*>(m_pFrom.Get());
	SeToneMappingRefParams& params = shown->m_params;
	params.m_pWindow = window;
	params.m_colourGradingTexture = from->m_params.m_colourGradingTexture;
	params.m_middleGrey = from->m_params.m_middleGrey + t * (to->m_params.m_middleGrey - from->m_params.m_middleGrey);
	params.m_bloomScale = from->m_params.m_bloomScale + t * (to->m_params.m_bloomScale - from->m_params.m_bloomScale);
	params.m_bloomOffset = from->m_params.m_bloomOffset + t * (to->m_params.m_bloomOffset - from->m_params.m_bloomOffset);
	params.m_bloomThreshold = from->m_params.m_bloomThreshold + t * (to->m_params.m_bloomThreshold - from->m_params.m_bloomThreshold);
	params.m_bloomSettingA = from->m_params.m_bloomSettingA + t * (to->m_params.m_bloomSettingA - from->m_params.m_bloomSettingA);
	params.m_bloomSettingB = from->m_params.m_bloomSettingB + t * (to->m_params.m_bloomSettingB - from->m_params.m_bloomSettingB);
	params.m_adaptSpeed = from->m_params.m_adaptSpeed + t * (to->m_params.m_adaptSpeed - from->m_params.m_adaptSpeed);
	// Not from the original game, which mixed the two nodes' frame times: they are hidden and no longer render, so theirs
	// stay at the last frame they drew, while loading. The original's were all the same; here each frame has its own.
	params.m_adaptFrameTime = SeToneMappingRefInstanceNode::FrameAdaptTime(SeTickRate::g_renderFrameDt, params.m_adaptSpeed);
	LerpColour(from->m_params.m_colourGrading, to->m_params.m_colourGrading, params.m_colourGrading, t);
	LerpColour(from->m_params.m_filter, to->m_params.m_filter, params.m_filter, t);
	LerpColour(from->m_params.m_curve, to->m_params.m_curve, params.m_curve, t);
	LerpColour(from->m_params.m_toe, to->m_params.m_toe, params.m_toe, t);
	LerpColour(from->m_params.m_grade, to->m_params.m_grade, params.m_grade, t);
	LerpColour(from->m_params.m_colourBalance, to->m_params.m_colourBalance, params.m_colourBalance, t);
	LerpColour(from->m_params.m_colourOffset, to->m_params.m_colourOffset, params.m_colourOffset, t);
	// self test: the seconds of adaptation the frame's rate is
	const float rate = params.m_adaptFrameTime * params.m_adaptSpeed;
	if (rate >= 0.0f && rate < 1.0f && params.m_adaptSpeed > 0.0f)
	{
		SeTickRate::g_statAdaptMin = SeTickRate::g_statAdaptFrames == 0 || rate < SeTickRate::g_statAdaptMin ? rate : SeTickRate::g_statAdaptMin;
		SeTickRate::g_statAdaptMax = SeTickRate::g_statAdaptFrames == 0 || rate > SeTickRate::g_statAdaptMax ? rate : SeTickRate::g_statAdaptMax;
		SeTickRate::g_statAdaptSeconds -= logf(1.0f - rate) / params.m_adaptSpeed;
		++SeTickRate::g_statAdaptFrames;
	}
	shown->OnUpdateToneMapRefParams(context, &params);
}

// a light's world matrix (and, for the shadow light, the shadow manager's) set and its scene
// light's bounds updated
void BlendItem_SetLightMatrix(void*, SeInstanceLightNode* light, const SlSimdMath::SlMatrix4& matrix)
{
	SlSceneLight* const sceneLight = light->m_sceneLight.Get();
	if ((light->m_lightFlags & kLightFlag_CastShadows) != 0)
	{
		SlSimdMath::CopyMatrix(SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrix, matrix);
		SeShadowManager::ms_pSE_RTTI_SINGLETON->m_lightMatrixDirty = 1;
	}
	SlSimdMath::CopyMatrix(sceneLight->m_matrix, matrix);
	sceneLight->UpdateCullSphere();
}

void BlendItem::Blend_PointLight(SlRenderContext& context, float t)
{
	SeInstanceLightNode* const shown = static_cast<SeInstanceLightNode*>(m_pShown.Get());
	const SeInstanceLightNode* const to = static_cast<SeInstanceLightNode*>(m_pTo.Get());
	const SeInstanceLightNode* const from = static_cast<SeInstanceLightNode*>(m_pFrom.Get());
	LerpColour(from->m_colour, to->m_colour, shown->m_colour, t);
	SlSceneLight* const sceneLight = shown->m_sceneLight.Get();
	{
		using namespace SlSimdMath;
		SlMatrix4 matrix = sceneLight->m_matrix;
		const SlVec base = SlVec(from->m_world.row[3]);
		(SplatX(SlVec(_mm_load_ss(&t))) * (SlVec(to->m_world.row[3]) - base) + base).Store(matrix.row[3]);
		sceneLight->m_matrix = matrix;
	}
	sceneLight->UpdateCullSphere();
	shown->SetLightParams(context, static_cast<const SeLightData*>(shown));
}

void BlendItem::Blend_SpotLight(SlRenderContext& context, float t)
{
	const SeInstanceLightNode* const from = static_cast<SeInstanceLightNode*>(m_pFrom.Get());
	const SeInstanceLightNode* const to = static_cast<SeInstanceLightNode*>(m_pTo.Get());
	SeInstanceLightNode* const shown = static_cast<SeInstanceLightNode*>(m_pShown.Get());
	LerpColour(from->m_colour, to->m_colour, shown->m_colour, t);
	SlSimdMath::SlMatrix4R matrix;
	SlerpRows(this, t, matrix);
	{
		using namespace SlSimdMath;
		const SlVec base = SlVec(from->m_world.row[3]);
		(SplatX(SlVec(_mm_load_ss(&t))) * (SlVec(to->m_world.row[3]) - base) + base).Store(matrix.row[3]);
	}
	BlendItem_SetLightMatrix(&context, shown, matrix.AsMatrix4());
	shown->SetLightParams(context, static_cast<const SeLightData*>(shown));
}

void BlendItem::Blend_DirectionLight(SlRenderContext& context, float t)
{
	SeInstanceLightNode* const shown = static_cast<SeInstanceLightNode*>(m_pShown.Get());
	LerpColour(static_cast<SeInstanceLightNode*>(m_pFrom.Get())->m_colour, static_cast<SeInstanceLightNode*>(m_pTo.Get())->m_colour, shown->m_colour, t);
	SlSimdMath::SlMatrix4R matrix;
	SlerpRows(this, t, matrix);
	SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(matrix.row[3]);
	BlendItem_SetLightMatrix(&context, shown, matrix.AsMatrix4());
	shown->SetLightParams(context, static_cast<const SeLightData*>(shown));
}

// the shadow: the renderer's shadow settings with the window, the mixed filter scales, blend
// factor and bias
void SeInstanceShadowNode::SetBlend(SlRenderContext& renderContext, SeInstanceShadowNode* from, SeInstanceShadowNode* to, float t, SeWindowNode* window)
{
	SeShadowSettings params;
	if (params.m_pWindow != window)
	{
		params.m_pWindow = window;
	}
	params.m_fBlendFactor = t * (to->m_settings.m_fBlendFactor - from->m_settings.m_fBlendFactor) + from->m_settings.m_fBlendFactor;
	for (int i = 0; i < 4; ++i)
	{
		params.m_fFilterScale[i] = from->m_settings.m_fFilterScale[i] + t * (to->m_settings.m_fFilterScale[i] - from->m_settings.m_fFilterScale[i]);
	}
	params.m_fBiasOffset = from->m_settings.m_fBiasOffset + t * (to->m_settings.m_fBiasOffset - from->m_settings.m_fBiasOffset);
	params.m_fBiasScale = from->m_settings.m_fBiasScale + (to->m_settings.m_fBiasScale - from->m_settings.m_fBiasScale) * t;
	OnUpdateShadowParams(renderContext, &params);
}

// a transition pair's blend items let go of their nodes
void TrackTransitionPair::Flush()
{
	for (unsigned int i = 0; i < m_items.m_count; ++i)
	{
		BlendItem& item = m_items.m_pData[i];
		item.m_pFrom = static_cast<SeNodeBase*>(0);
		item.m_pTo = static_cast<SeNodeBase*>(0);
		item.m_pShown = static_cast<SeNodeBase*>(0);
	}
}

// a blend item's fog and shadow blends: the shown node blends between the two (BlendItem::Blend_Fog,
// Blend_Shadow).
void BlendItem::Blend_Fog(SlRenderContext& context, float t)
{
	static_cast<SeFogInstanceNode*>(m_pShown.Get())->SetBlend(context, static_cast<SeFogInstanceNode*>(m_pFrom.Get()), static_cast<SeFogInstanceNode*>(m_pTo.Get()), t);
}

void BlendItem::Blend_Shadow(SlRenderContext& context, float t, SeWindowNode* window)
{
	static_cast<SeInstanceShadowNode*>(m_pShown.Get())->SetBlend(context, static_cast<SeInstanceShadowNode*>(m_pFrom.Get()),
		static_cast<SeInstanceShadowNode*>(m_pTo.Get()), t, window);
}

// a blend item blends by its kind
void BlendItem::Blend(SlRenderContext& context, float t, SeWindowNode* window)
{
	switch (m_kind)
	{
	case kKind_PointLight:
		Blend_PointLight(context, t);
		break;
	case kKind_Fog:
		Blend_Fog(context, t);
		break;
	case kKind_ToneMapper:
		Blend_ToneMapper(context, t, window);
		break;
	case kKind_AmbientLight:
		Blend_AmbientLight(context, t);
		break;
	case kKind_SpotLight:
		Blend_SpotLight(context, t);
		break;
	case kKind_DirectionLight:
		Blend_DirectionLight(context, t);
		break;
	case kKind_Shadow:
		Blend_Shadow(context, t, window);
		break;
	default:
		break;
	}
}

BlendItem::~BlendItem()
{
}

// every blend item of the pair mixed by t
void TrackTransitionPair::Blend(SlRenderContext& context, SeWindowNode* window, float t)
{
	for (unsigned int i = 0; i < m_items.m_count; ++i)
	{
		m_items.m_pData[i].Blend(context, t, window);
	}
}

// every light set's folders shown to every window again (for each transition type with pairs),
// then every blend item reset
void LightSetInfo::ResetLightBlendVisible()
{
	if (SeWindowManager::GetDefaultWindow().Get() != 0)
	{
		for (int list = 0; list < 2; ++list)
		{
			LightSetData* const pairs = &m_transitions[list];
			if (pairs->m_count != 0 && pairs->m_pPairs != 0)
			{
				SwitchSet(SeWindowManager::GetDefaultWindow().Get(), 0, pairs, true, false);
			}
		}
	}
	for (int list = 0; list < 2; ++list)
	{
		const LightSetData* const pairs = &m_transitions[list];
		for (unsigned int i = 0; i < pairs->m_count; ++i)
		{
			TrackTransitionPair* const pair = pairs->m_pPairs != 0 ? &pairs->m_pPairs[i] : 0;
			if (pair == 0)
			{
				continue;
			}
			for (unsigned int item = 0; item < pair->m_items.m_count; ++item)
			{
				pair->m_items.m_pData[item].ResetLightBlendVisible();
			}
		}
	}
}

// the pair blending into a window, in each of the two window maps
void LightSetInfo::BlendWindow(SlRenderContext& context, SeWindowNode* window)
{
	m_lock.Lock();
	for (int map = 0; map < 2; ++map)
	{
		const LightSetWindowMap::const_iterator found = m_windows[map].find(window);
		if (found != m_windows[map].end() && found->second.m_pPair != 0)
		{
			// not in the original: the blend at the frame's time, moved on from the update's by its speed (clamped to
			// the transition)
			float blend = found->second.m_blend;
			if (found->second.m_rate != 0.0f)
			{
				float offset = SeTickRate::FrameOffsetSince(found->second.m_tick);
				offset = SeTickRate::ClampFrameOffset(offset);
				blend += found->second.m_rate * offset;
				blend = blend < 0.0f ? 0.0f : (blend > 1.0f ? 1.0f : blend);
				++SeTickRate::g_statLightSetFrames;
			}
			found->second.m_pPair->Blend(context, window, blend);
		}
	}
	m_lock.Unlock();
}

void LightSetInfo::OnSeCallback(SeCallback callback, void* data)
{
	if (static_cast<int>(callback) != 1)
	{
		return;
	}
	const SeWindowCallbackData* const entry = static_cast<const SeWindowCallbackData*>(data);
	BlendWindow(*entry->m_pContext, entry->m_pWindow);
}

// the blend items flushed; the names and the items' array go with the members
TrackTransitionPair::~TrackTransitionPair()
{
	Flush();
}

// a transition list emptied: the pairs and the light set table freed
void LightSetData::Flush()
{
	delete[] m_pPairs;
	m_pPairs = 0;
	if (m_pSets != 0)
	{
		delete[] m_pSets;
	}
	m_pSets = 0;
	m_count = 0;
	m_setCount = 0;
}

void LightSetInfo::FlushTransitions()
{
	for (int type = 0; type < 2; ++type)
	{
		m_lock.Lock();
		m_windows[type].clear();
		m_lock.Unlock();
		m_transitions[type].Flush();
	}
	m_ready = 0;
}

// a transition list made for a number of pairs (and twice as many light set table entries)
void LightSetData::SetCount(unsigned int count)
{
	Flush();
	m_count = count;
	m_pPairs = new TrackTransitionPair[count];
	m_pSets = new FolderSetFlags[count * 2];
	m_setCount = 0;
}

TrackTransitionPair::TrackTransitionPair(const TrackTransitionPair& other)
	: m_startMarker(other.m_startMarker), m_endMarker(other.m_endMarker), m_lap(other.m_lap),
	m_pStartNode(other.m_pStartNode), m_pEndNode(other.m_pEndNode), m_pFromFolder(other.m_pFromFolder),
	m_pToFolder(other.m_pToFolder), m_fromSet(other.m_fromSet), m_toSet(other.m_toSet),
	m_pFromFlags(other.m_pFromFlags), m_pToFlags(other.m_pToFlags), m_startDistance(other.m_startDistance),
	m_endDistance(other.m_endDistance), m_items(other.m_items)
{
}

// Not in the original: the window's current set, or 0xFFFFFFFE when it has none yet. The render thread looks the
// windows up while it blends (BlendWindow), so the update takes the lock too; the original's update did not, and
// could add a window under the render thread's search. It is not held while the folders switch.
unsigned int LightSetInfo::GetWindowSet(SeWindowNode* window, int type) const
{
	const SlMutexLock lock(m_lock);
	const LightSetWindowMap::const_iterator found = m_windows[type].find(window);
	return found != m_windows[type].end() ? found->second.m_set : 0xFFFFFFFE;
}

// ForceLightSet shows the set of a given id at once; the window's folders switch only when the set
// changes.
bool LightSetInfo::ForceLightSet(unsigned int id, SePtr<SeNodeBase>& windowPtr, int type, int, const char*)
{
	SeWindowNode* const window = static_cast<SeWindowNode*>(windowPtr.Get());
	LightSetData* const list = &m_transitions[type];
	if (list->m_setCount <= id - 1)
	{
		return false;
	}
	const unsigned int target = list->m_pSets[id - 1].m_nameHash;
	unsigned int foundFrom = 0xFFFFFFFF;
	unsigned int foundTo = 0xFFFFFFFF;
	for (unsigned int i = 0; i < list->m_count; ++i)
	{
		TrackTransitionPair* const pair = &list->m_pPairs[i];
		if (pair->m_toSet.GetHash() == target)
		{
			foundTo = i;
			break;
		}
		if (pair->m_fromSet.GetHash() == target)
		{
			foundFrom = i;
			break;
		}
	}
	unsigned int index;
	unsigned int set;
	bool showFrom = false;
	bool showTo = false;
	if (foundFrom == 0xFFFFFFFF)
	{
		if (foundTo == 0xFFFFFFFF)
		{
			return false;
		}
		index = foundTo;
		showTo = true;
		set = list->m_pPairs[index].m_toSet.GetHash();
	}
	else
	{
		index = foundFrom;
		showFrom = true;
		set = list->m_pPairs[index].m_fromSet.GetHash();
	}
	unsigned int current = GetWindowSet(window, type);
	if (current != set)
	{
		SwitchSet(window, index, list, showFrom, showTo);
		current = set;
	}
	const SlMutexLock lock(m_lock);  // not in the original (GetWindowSet)
	TrackTransitionPairInfo& value = m_windows[type][window];
	value.m_pPair = 0;
	value.m_blend = 0.0f;
	value.m_set = current;
	value.m_rate = 0.0f;  // not in the original
	return true;
}

// UpdateLightSetAnims picks the window's light set from the racer's track distance
// (inside a transition: the pair blended by how far through it, the nearer set shown; before
// the first: the first pair's first set; past one: its second set). The window's folders
// switch only when the set changes.
void LightSetInfo::UpdateLightSetAnims(float distance, SePtr<SeNodeBase>& windowPtr, int type, int, const char*)
{
	SeWindowNode* const window = static_cast<SeWindowNode*>(windowPtr.Get());
	LightSetData* const list = &m_transitions[type];
	unsigned int current = GetWindowSet(window, type);
	if (list->m_count == 0)
	{
		return;
	}
	if (0.0f > distance)
	{
		distance = 0.0f;
	}
	unsigned int inside = 0xFFFFFFFF;
	unsigned int before = 0xFFFFFFFF;
	if (!FindTransitionAt(list, distance, &inside, &before))
	{
		return;
	}
	TrackTransitionPair* pair;
	float blend;
	unsigned int set;
	unsigned int index;
	bool showFrom;
	bool showTo;
	if (inside == 0xFFFFFFFF)
	{
		if (before == 0xFFFFFFFF)
		{
			pair = list->m_pPairs;
			blend = 0.0f;
			set = pair->m_fromSet.GetHash();
			index = 0;
			showFrom = true;
			showTo = false;
		}
		else
		{
			blend = 1.0f;
			pair = &list->m_pPairs[before];
			set = pair->m_toSet.GetHash();
			index = before;
			showFrom = false;
			showTo = true;
		}
	}
	else
	{
		pair = &list->m_pPairs[inside];
		const float along = distance - pair->m_startDistance;
		const float length = pair->m_endDistance - pair->m_startDistance;
		blend = along / length;
		set = pair->m_fromSet.GetHash();
		showFrom = true;
		showTo = false;
		if (blend > 0.5f)
		{
			set = pair->m_toSet.GetHash();
			showFrom = false;
			showTo = true;
		}
		index = inside;
	}
	if (set != current)
	{
		SwitchSet(window, index, list, showFrom, showTo);
		current = set;
	}
	const SlMutexLock lock(m_lock);  // not in the original (GetWindowSet)
	TrackTransitionPairInfo& value = m_windows[type][window];
	// Not in the original: inside a transition the blend is linear in the racer's track distance; its speed through
	// the transition, from the distance moved since the last update (none across a jump of over 8 m, a new pair, or
	// a gap of over a 60 Hz tick), lets the frame draw the blend at its time from this update's tick (BlendWindow)
	float rate = 0.0f;
	const unsigned int ticks = SeTickRate::g_simTick - value.m_tick;
	if (inside != 0xFFFFFFFF && value.m_pPair == pair && ticks != 0 && ticks <= SeTickRate::TicksPerBaseTick())
	{
		const float moved = distance - value.m_distance;
		const float length = pair->m_endDistance - pair->m_startDistance;
		const float dt = static_cast<float>(ticks) / static_cast<float>(SeTickRate::g_rate);
		if (moved > -8.0f && moved < 8.0f && length > 0.0f && dt > 0.0f)
		{
			rate = moved / dt / length;
		}
	}
	value.m_distance = distance;
	value.m_tick = SeTickRate::g_simTick;
	value.m_rate = rate;
	value.m_pPair = pair;
	value.m_blend = blend;
	value.m_set = current;
}

void LightSetInfo::BuildBlendInfo(TrackTransitionPair* pair)
{
	char name[1024];
	sprintf(name, "%s_Blends", pair->m_fromSet.AsChar());
	// the type guessed, as for to and affected: the found instance is copied into an SePtr of another node type
	const SePtr<SeGraphNode> from = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(name);
	if (from.Get() == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", kLightSetFile, 1026);
		SlDebugPrintf(SlDebugLevel_Warning, "Failed to locate folder %s", name);
		return;
	}
	sprintf(name, "%s_Blends", pair->m_toSet.AsChar());
	const SePtr<SeGraphNode> to = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(name);
	if (to.Get() == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", kLightSetFile, 1034);
		SlDebugPrintf(SlDebugLevel_Warning, "Failed to locate folder %s", name);
		return;
	}
	bool added = false;
	for (SeGraphNode* node = from->m_pFirstChild; node != 0; node = node->m_pNextSibling)
	{
		if (node->IsA(SeInstanceFolderNode::m_SE_RTTI))
		{
			continue;
		}
		const char* const suffix = strchr(node->GetName(), '_');
		if (suffix == 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", kLightSetFile, 1106);
			SlDebugPrintf(SlDebugLevel_Error, "Failed to find _ in name %s", node->GetName());
			continue;
		}
		// the node of the other folder whose name ends with the suffix
		SeNodeBase* other = 0;
		const size_t suffixLength = strlen(suffix);
		for (SeGraphNode* child = to.Get()->m_pFirstChild; child != 0; child = child->m_pNextSibling)
		{
			const char* const childName = child->GetName();
			const size_t length = strlen(childName);
			if (suffixLength <= length && strcmp(childName + (length - suffixLength), suffix) == 0)
			{
				other = child;
				break;
			}
		}
		if (other == 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", kLightSetFile, 1100);
			SlDebugPrintf(SlDebugLevel_Error, "Failed to find matching blend object for %s", node->GetName());
			continue;
		}
		sprintf(name, "Default%s", suffix);
		unsigned int hash = kFnvOffsetBasis;
		for (const char* c = name; *c != '\0'; ++c)
		{
			hash = hash * kFnvPrime ^ static_cast<int>(*c);
		}
		// the type guessed: the returned pointer is copied into an SePtr of another node type
		const SePtr<SeGraphNode> affected = SeApp::ms_pSingleton->FindNodeByUid(hash, 1, 1);
		if (affected.Get() == 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", kLightSetFile, 1089);
			SlDebugPrintf(SlDebugLevel_Error, "Failed to find affected object called %s, edited from %s and %s", name, node->GetName(), other->GetName());
			continue;
		}
		const int kind = BlendItem::GetType(node, other, affected.Get());
		if (kind == BlendItem::kKind_None)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", kLightSetFile, 1081);
			SlDebugPrintf(SlDebugLevel_Error, "Type did not match %s, %s and %s", name, node->GetName(), other->GetName());
			continue;
		}
		BlendItem blank;
		pair->m_items.Add(blank);
		pair->m_items[pair->m_items.GetSize() - 1].Init(node, other, affected.Get(), kind);
		added = true;
	}
	if (!added)
	{
		BlendItem blank;
		pair->m_items.Add(blank);
		pair->m_items.GetItemPtr(pair->m_items.GetSize() - 1)->Init(from.Get(), to.Get(), 0, 8);
	}
}

// the transitions of both types ("fogging", then "lighting") from the track's navigation markers (0x60 bytes each:
// type, 0x27 start / 0x28 end, node uid, distance): the markers whose node (found by uid through the tagged node
// manager) has the type's word in its lower-cased name are counted and listed; with as many ends as starts, each
// start is paired with the end whose name starts the same way (up to the '_'), the pair taking both distances, the
// lap of the start's name, the two nodes, the light set names (the parts after the last '_') and their folders (the
// folder manager by short name). The pairs are then ordered by lap and distance, each light set name is entered once
// in the type's light set table (the pair keeps its entries as its folder flags) and every pair gets its blend items.
// The first time, the info is also queued to add itself as a window callback (the render task on the window manager).
void LightSetInfo::InitLightSetAnims()
{
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation != 0)
	{
		const char* const words[2] = { "fogging", "lighting" };
		for (unsigned int type = 0; type < 2; ++type)
		{
			LightSetData* const list = &m_transitions[type];
			unsigned int starts = 0;
			unsigned int ends = 0;
			for (unsigned int i = 0; i < navigation->m_markerCount; ++i)
			{
				const Siff::NavData::NavTrackMarker* const marker = &navigation->m_pMarkers[i];
				if (marker->m_type == Siff::NavData::NavTrackMarker::eType_LightSetStart)
				{
					const SeNodeBase* const node = SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstance(marker->m_nodeUid).Get();
					if (node != 0)
					{
						SlStringT<char> name(node->GetName());
						name.SetToLower();
						if (name.FindFirst(words[type]) != -1)
						{
							++starts;
						}
					}
				}
				if (marker->m_type == Siff::NavData::NavTrackMarker::eType_LightSetEnd)
				{
					const SeNodeBase* const node = SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstance(marker->m_nodeUid).Get();
					if (node != 0)
					{
						SlStringT<char> name(node->GetName());
						name.SetToLower();
						if (name.FindFirst(words[type]) != -1)
						{
							++ends;
						}
					}
				}
			}
			list->SetCount(starts);
			if (starts == 0)
			{
				continue;
			}
			LightSet* const startList = static_cast<LightSet*>(_alloca(starts * sizeof(LightSet)));
			LightSet* const endList = static_cast<LightSet*>(_alloca(ends * sizeof(LightSet)));
			unsigned int nStarts = 0;
			unsigned int nEnds = 0;
			const unsigned int markers = navigation->m_markerCount;
			for (unsigned int i = 0; i < markers; ++i)
			{
				const Siff::NavData::NavTrackMarker* const marker = &navigation->m_pMarkers[i];
				SeNodeBase* const node = SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstance(marker->m_nodeUid).Get();
				if (node == 0)
				{
					continue;
				}
				SlStringT<char> name(node->GetName());
				name.SetToLower();
				if (name.FindFirst(words[type]) == -1)
				{
					continue;
				}
				LightSet entry = { marker->m_distance, marker->m_nodeUid, node };
				if (marker->m_type == Siff::NavData::NavTrackMarker::eType_LightSetStart)
				{
					startList[nStarts++] = entry;
				}
				else if (marker->m_type == Siff::NavData::NavTrackMarker::eType_LightSetEnd)
				{
					endList[nEnds++] = entry;
				}
			}
			unsigned int paired = 0;
			if (nStarts == nEnds)
			{
				TrackTransitionPair* slot = list->m_pPairs;
				for (unsigned int j = 0; j < nStarts; ++j)
				{
					const int k = FindLightSetEndMarker(&startList[j], endList, nStarts);
					if (k < 0)
					{
						continue;
					}
					// (the original put the distances in pair j, which is another one once a start has been skipped)
					slot->m_startMarker = startList[j].m_distance;
					slot->m_endMarker = endList[k].m_distance;
					SeNodeBase* const from = startList[j].m_pNode;
					SeNodeBase* const to = endList[k].m_pNode;
					if (from == 0 || to == 0)
					{
						continue;
					}
					slot->m_pStartNode = from;
					slot->m_pEndNode = to;
					slot->m_lap = GetLapFromName(from->GetName());
					{
						const char* const name = from->GetName();
						const int last = static_cast<int>(strlen(name)) - 1;
						if (last > 0)
						{
							const char* c = name + last;
							while (c >= name && *c != '_')
							{
								--c;
							}
							slot->m_fromSet = c + 1;
						}
					}
					{
						const char* const name = to->GetName();
						const int last = static_cast<int>(strlen(name)) - 1;
						if (last > 0)
						{
							const char* c = name + last;
							while (c >= name && *c != '_')
							{
								--c;
							}
							slot->m_toSet = c + 1;
						}
					}
					{
						const SePtr<SeGraphNode> folder = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstanceByShortName(slot->m_fromSet.AsChar());   // the type guessed (a converting copy)
						slot->m_pFromFolder = folder.Get();
					}
					{
						const SePtr<SeGraphNode> folder = SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstanceByShortName(slot->m_toSet.AsChar());   // the type guessed (a converting copy)
						slot->m_pToFolder = folder.Get();
					}
					++paired;
					++slot;
				}
			}
			if (paired < list->m_count)
			{
				list->m_count = paired;
			}
			const unsigned int count = list->m_count;
			for (unsigned int j = 0; j < count; ++j)
			{
				TrackTransitionPair* const first = &list->m_pPairs[j];
				for (unsigned int k = j; k < count; ++k)
				{
					TrackTransitionPair* const other = &list->m_pPairs[k];
					if (other->m_lap < first->m_lap)
					{
						std::swap(*first, *other);
					}
					if (other->m_lap == first->m_lap && other->m_endMarker < first->m_startMarker)
					{
						std::swap(*first, *other);
					}
				}
			}
			for (unsigned int j = 0; j < paired; ++j)
			{
				TrackTransitionPair* const pair = &list->m_pPairs[j];
				pair->m_pFromFlags = list->GetFolder(pair->m_fromSet.GetHash());
				pair->m_pToFlags = list->GetFolder(pair->m_toSet.GetHash());
				BuildBlendInfo(pair);
			}
		}
	}
	if (m_attached == 0)
	{
		m_attached = 1;
		SlRenderer::AddRenderTask(this, &LightSetInfo::Attach_Task, 0, 0);
	}
	m_ready = 1;
}

// for a racer with a viewport and a driver (its name goes along
// for the debug text), its viewport window takes the light sets for its track distance
// in both transition types (overridden by the debug distance when set), or, when the
// racer forces a light set, that set.
void LightSetInfo::Update(Racer* racer)
{
	if (m_ready == 0 || racer == 0 || racer->m_view == Racer::kNoView)
	{
		return;
	}
	SePtr<SeNodeBase> window(static_cast<SeNodeBase*>(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer).Get()));
	if (window.Get() == 0)
	{
		return;
	}
	const int viewportIndex = static_cast<int>(racer->m_view);
	float distance = racer->m_pRacerStats->GetCurrentTrackDistance(1);
	if (g_LightSetInfo_DebugDistance != 0.0f)
	{
		distance = g_LightSetInfo_DebugDistance;
	}
	const Driver* const driver = racer->m_pDriver;
	if (driver == 0)
	{
		return;
	}
	const char* const name = driver->m_modelPath.AsChar();
	const unsigned int forced = static_cast<unsigned int>(racer->m_triggeredLightSet);
	if (forced != 0)
	{
		ForceLightSet(forced, window, 1, viewportIndex, name);
		ForceLightSet(forced, window, 0, viewportIndex, name);
	}
	else
	{
		UpdateLightSetAnims(distance, window, 1, viewportIndex, name);
		UpdateLightSetAnims(distance, window, 0, viewportIndex, name);
	}
}

// the lists and window maps constructed (array constructors), the lock initialised, the lists cleared
LightSetInfo::LightSetInfo() : m_unknown4(0)
{
	for (int type = 0; type < 2; ++type)
	{
		m_transitions[type].Flush();
	}
	m_attached = 0;
	m_ready = 0;
}

// the transitions flushed; the lock, the window maps and the transition lists go with the members
LightSetInfo::~LightSetInfo()
{
	FlushTransitions();
}

TrackHandle2C::~TrackHandle2C()
{
	if (m_handle != 0)
	{
		m_handle = 0;
	}
}

TrackObject30::TrackObject30(TrackCreation&)
{
}
