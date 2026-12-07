#pragma once
// Hand-written. How a scenic camera group plays (RaceHandler::StartScenicCameras stores it in
// m_CameraRequest.m_type; RaceHandler::UpdateScenicCameras switches on m_CurrentCamera.m_type when a
// camera's animation ends): Sequence plays the cameras once in order, Loop starts again after the last,
// Single stops after one, Random picks another camera at random. None (StartScenicCamera's mode 0)
// keeps the current one. TrackIntroCameras play as Loop, GridCameras as Single.
// Known: the values and what UpdateScenicCameras does with them. Assumed: the names.
enum eCameraGroupType
{
	eCameraGroupType_None = 0,
	eCameraGroupType_Sequence = 1,
	eCameraGroupType_Loop = 2,
	eCameraGroupType_Single = 3,
	eCameraGroupType_Random = 4,
};
