#include "SlMemory/Common/SlMemory.h"
#include "GameDatabase.h"
#include "SlPhysics/Common/SlXML.h"

#include "Libraries/Race/Source/MiniMapSetup.h"
#include <stdio.h>

#include "MiniMapSetupRecord.h"   // the stand-in for the MiniMap::MiniMapSetup struct (see the note above)
#include "Libraries/Race/Source/WeaponFx.h"

MiniMap::MiniMapSetup::Camera::Camera()
{
	m_targetX = 0.0f;
	m_targetY = 0.0f;
	m_followRacerPos = 1;
	m_followRacerRot = 0;
	m_targetZ = 20.0f;
	m_followRacerRotPlanar = 0;
	m_orthographic = 0;
	m_positionX = 0.0f;
	m_positionY = 100.0f;
	m_positionZ = -75.0f;
	m_fov = 90.0f;
	m_nearPlane = 1.0f;
	m_farPlane = 1000.0f;
	m_orthoSize = 500.0f;
}

// MiniMap::MiniMapSetup::Serialise
void MiniMapSetupRecord::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "MiniMap", flags, 1);
	SlXML::AccessGap(group, "ScreenPosition", flags);
	SlXML::AccessF32(group, "ViewportOffsetX", &m_viewportOffsetX, flags, -1000.0f, 1000.0f, 1.0f);
	SlXML::AccessF32(group, "ViewportOffsetY", &m_viewportOffsetY, flags, -1000.0f, 1000.0f, 1.0f);
	SlXML::AccessF32(group, "MapScale", &m_mapScale, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessGap(group, "Radius", flags);
	SlXML::AccessF32(group, "TrackRadiusMin", &m_trackRadiusMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "TrackRadiusMax", &m_trackRadiusMax, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "BackgroundRadiusMin", &m_backgroundRadiusMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "BackgroundRadiusMax", &m_backgroundRadiusMax, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "Background", flags);
	SlXML::AccessF32(group, "BackgroundOpacity", &m_backgroundOpacity, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "RacingLines", flags);
	SlXML::AccessBool(group, "ShowAllRacingLines", &m_showAllRacingLines, flags);
	SlXML::AccessF32(group, "InactiveRacingLineAlpha", &m_inactiveRacingLineAlpha, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "RacingLineFadeSpeed", &m_racingLineFadeSpeed, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "TrackEdges", flags);
	SlXML::AccessF32(group, "TrackEdgeOutlineL", &m_trackEdgeOutlineL, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "TrackEdgeOutlineR", &m_trackEdgeOutlineR, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "TrackEdgeOpacityL", &m_trackEdgeOpacityL, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "TrackEdgeOpacityR", &m_trackEdgeOpacityR, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "MapIcons", flags);
	SlXML::AccessF32(group, "IconClipRadius", &m_iconClipRadius, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "IconFadeInSpeed", &m_iconFadeInSpeed, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "IconFadeOutSpeed", &m_iconFadeOutSpeed, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "IconScale", &m_iconScale, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "EnemyIconOpacity", &m_enemyIconOpacity, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "MapBorder", flags);
	SlXML::AccessBool(group, "ShowBorder", &m_showBorder, flags);
	SlXML::AccessF32(group, "BorderRadius", &m_borderRadius, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "BorderWidth", &m_borderWidth, flags, 0.0f, 0.1f, 0.001f);
	SlXML::AccessU32(group, "BorderNumSegments", &m_borderNumSegments, flags, 4, 0x200);
	SlXML::AccessGap(group, "MapMarkers", flags);
	SlXML::AccessBool(group, "ShowStartFinishLine", &m_showStartFinishLine, flags);
	SlXML::AccessBool(group, "ShowTransformGates", &m_showTransformGates, flags);
	SlXML::AccessGap(group, "TheseOptionsRequireQuitToMainMenu", flags);
	SlXML::AccessU32(group, "ViewportSize", &m_viewportSize, flags, 1, 0x400);
	SlXML::AccessBool(group, "UseFixedTrackWidth", &m_useFixedTrackWidth, flags);
	SlXML::AccessBool(group, "AlignTrackUpToYAxis", &m_alignTrackUpToYAxis, flags);
	SlXML::AccessF32(group, "TrackWidth", &m_trackWidth, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessGap(group, "Camera", flags);
	SlXML::AccessF32(group, "CameraTargetX", &m_camera.m_targetX, flags, -2000.0f, 2000.0f, 1.0f);
	SlXML::AccessF32(group, "CameraTargetY", &m_camera.m_targetY, flags, -2000.0f, 2000.0f, 1.0f);
	SlXML::AccessF32(group, "CameraTargetZ", &m_camera.m_targetZ, flags, -2000.0f, 2000.0f, 1.0f);
	SlXML::AccessF32(group, "CameraPositionX", &m_camera.m_positionX, flags, -2000.0f, 2000.0f, 1.0f);
	SlXML::AccessF32(group, "CameraPositionY", &m_camera.m_positionY, flags, -2000.0f, 2000.0f, 1.0f);
	SlXML::AccessF32(group, "CameraPositionZ", &m_camera.m_positionZ, flags, -2000.0f, 2000.0f, 1.0f);
	SlXML::AccessF32(group, "CameraFOV", &m_camera.m_fov, flags, 0.0f, 180.0f, 1.0f);
	SlXML::AccessF32(group, "CameraNearPlane", &m_camera.m_nearPlane, flags, 0.0f, 10000.0f, 0.01f);
	SlXML::AccessF32(group, "CameraFarPlane", &m_camera.m_farPlane, flags, 0.0f, 10000.0f, 0.01f);
	SlXML::AccessBool(group, "CameraFollowRacerPos", &m_camera.m_followRacerPos, flags);
	SlXML::AccessBool(group, "CameraFollowRacerRot", &m_camera.m_followRacerRot, flags);
	SlXML::AccessBool(group, "CameraFollowRacerRotPlanar", &m_camera.m_followRacerRotPlanar, flags);
	SlXML::AccessBool(group, "CameraOrthographic", &m_camera.m_orthographic, flags);
	SlXML::AccessF32(group, "CameraOrthoSize", &m_camera.m_orthoSize, flags, 0.0f, 2000.0f, 1.0f);
	const unsigned int numTracks = GameDatabase::m_uNumTracks;
	if (numTracks == 0)
	{
		return;
	}
	SlXMLAttribute* const overrides = SlXML::AccessAttribute(group, "TrackOverrides", flags, 0);
	for (unsigned int i = 0; i < numTracks; ++i)
	{
		TrackInfo* const track = GameDatabase::GetTrackFromIndex(i);
		if (track == 0 || !track->m_availableInFrontEnd || track->m_arena != 0)
		{
			continue;
		}
		char name[256];
		sprintf_s(name, 0x100, "%s", track->m_pDisplayName);
		for (char* c = name; *c != 0; ++c)
		{
			if ((*c < 'A' || *c > 'z') && (*c < '0' || *c > '9') && *c != '-' && *c != '_' && *c != '.')
			{
				*c = '_';
			}
		}
		SlXMLAttribute* const trackGroup = SlXML::AccessAttribute(overrides, name, flags, 0);
		SlXML::AccessGap(trackGroup, "CameraOverrides", flags);
		SlXML::AccessF32(trackGroup, "Roll", &track->m_miniMapRoll, flags, -2000.0f, 2000.0f, 1.0f);
		SlXML::AccessF32(trackGroup, "Zoom", &track->m_miniMapZoom, flags, -2000.0f, 2000.0f, 1.0f);
		SlXML::AccessF32(trackGroup, "Tilt", &track->m_miniMapTilt, flags, -2000.0f, 2000.0f, 1.0f);
	}
}

MiniMapSetupRecord::MiniMapSetupRecord()
{
	m_viewportSize = 0x100;
	m_viewportOffsetX = -30.0f;
	m_viewportOffsetY = 30.0f;
	m_unknownC = 0.0f;
	m_mapScale = 0.825f;
	m_trackRadiusMin = 0.95f;
	m_trackRadiusMax = 0.98f;
	m_backgroundOpacity = 0.1f;
	m_backgroundRadiusMin = 0.97f;
	m_backgroundRadiusMax = 1.0f;
	m_useFixedTrackWidth = 1;
	m_alignTrackUpToYAxis = 1;
	m_trackWidth = 45.0f;
	m_showAllRacingLines = 0;
	m_inactiveRacingLineAlpha = 0.3f;
	m_racingLineFadeSpeed = 1.0f;
	m_showBorder = 1;
	m_borderRadius = 0.98f;
	m_borderWidth = 0.03f;
	m_borderNumSegments = 0x40;
	m_showStartFinishLine = 1;
	m_showTransformGates = 1;
	m_iconScale = 0.5f;
	m_iconOffsetX = 0.025f;
	m_iconOffsetY = 0.044444446f;
	m_iconClipRadius = 0.8f;
	m_iconFadeInSpeed = 2.0f;
	m_iconFadeOutSpeed = 2.0f;
	m_enemyIconOpacity = 0.9f;
	m_trackEdgeOutlineL = 0.4f;
	m_trackEdgeOutlineR = 0.6f;
	m_trackEdgeOpacityL = 0.3f;
	m_trackEdgeOpacityR = 0.7f;
}
