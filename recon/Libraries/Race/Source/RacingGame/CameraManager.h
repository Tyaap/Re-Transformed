#pragma once
#include "SeCore/Common/SePtr.h"

class CameraBase;
class MayaCamera;
class Racer;
class SeInstanceCameraNode;
class SeInstanceSceneNode;
class SeInstanceTransformNode;
class SeToneMappingRefInstanceNode;
class SeWindowNode;

class CameraManager
{
public:
	~CameraManager();  // 0x006C94A0
	void DisableViewport(unsigned int view);
	SePtr<SeWindowNode> GetViewportWindow(unsigned int viewport) const;  // 0x00651D10
	int IsRunning();  // 0x006C7840
	int IsAttachedToViewport(CameraBase* camera);  // 0x006C7850
	void InternalUpdate(float dt);  // 0x006C78A0
	void UpdatePostProcessNodes();  // 0x006C7910
	Racer* GetRacerForViewport(const SeWindowNode* window);  // 0x006C7CA0
	void EnableViewport(unsigned int view);  // 0x006C7DF0
	int IsAttachedToViewport(const SeInstanceCameraNode* camera);  // 0x006C7E50
	void OnPostIntegrate(float dt);  // 0x006C7EA0
	void Update(float dt);  // 0x006C7EE0
	CameraManager();  // 0x006C7F10
	SePtr<SeWindowNode> GetViewportForRacer(const Racer* racer);  // 0x006C8100
	void SetMayaCameraForViewport(int view, SeInstanceCameraNode* camera, float fov, SeInstanceTransformNode* target, unsigned int flags);  // 0x006C8200
	void ResetViewportToDefaultCamera(int view);  // 0x006C8290
	void SetDefaultGameCameraForViewport(int view, CameraBase* camera);  // 0x006C83A0
	void SetFullscreenCameraToGameCamera(int view);  // 0x006C8440
	void CreatePostProcessNodes(int create);  // 0x006C8500
	void CreateViewports(int numViews, unsigned int secondScreen);  // 0x006C8730
	void RestoreDefaultWindow();  // 0x006C8F10
	void SetupDefaultWindowAsOverlayScreen();  // 0x006C9120
	bool IsSceneMemberOfWindow(SePtr<SeWindowNode> window, SePtr<SeInstanceSceneNode> scene);  // 0x006C8150
	void SetFullScreen();  // 0x006C9320
	void SetGameViewports();  // 0x006C93F0
	void ResetViewports();  // 0x006C9820

	// not in the original: <splitscreen>, two players' views: 0 one above the other, 1 side by side
	static unsigned int ms_splitScreen;

	int m_numViewsInUse; // +0x0
	unsigned int m_secondScreen; // +0x4
	int m_isFullScreen; // +0x8
	SeInstanceCameraNode* m_pDefaultCamera; // +0xC
	SePtr<SeWindowNode> m_viewportWindows[6]; // +0x10
	CameraBase* m_gameCameras[6]; // +0x40
	MayaCamera* m_mayaCameras[6]; // +0x58
	SeToneMappingRefInstanceNode* m_toneMapping[5]; // +0x70
	char m_unknown84[0x4];
	unsigned int m_renderList; // +0x88
	SePtr<SeInstanceSceneNode> m_renderScene; // +0x8C
	unsigned int m_savedWindowFlags; // +0x94
	unsigned int m_running; // +0x98
};
