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
    ~CameraManager();
    void DisableViewport(unsigned int view);  // in line on the PC (no copy)
    SePtr<SeWindowNode > GetViewportWindow(unsigned int) const;  // 0x00651D10
    int IsRunning();  // 0x006C7840
    int IsAttachedToViewport(CameraBase*);  // 0x006C7850
    void InternalUpdate(float);  // 0x006C78A0
    void UpdatePostProcessNodes();  // 0x006C7910 [scored]
    Racer * GetRacerForViewport(const SeWindowNode*);  // 0x006C7CA0
    void ShowViewportCamera(unsigned int);  // 0x006C7DF0
    int IsAttachedToViewport(const SeInstanceCameraNode*);  // 0x006C7E50
    void OnPostIntegrate(float);  // 0x006C7EA0 [file-fp]
    void Update(float);  // 0x006C7EE0 [file-fp]
    CameraManager();  // 0x006C7F10
    SePtr<SeWindowNode > GetViewportForRacer(const Racer*);  // 0x006C8100 [scored]
    void SetMayaCameraForViewport(int, SeInstanceCameraNode*, float, SeInstanceTransformNode*, unsigned int);  // 0x006C8200
    void ResetViewportToDefaultCamera(int);  // 0x006C8290
    void SetDefaultGameCameraForViewport(int, CameraBase*);  // 0x006C83A0
    void SetFullscreenCameraToGameCamera(int);  // 0x006C8440 [callgraph2]
    void CreatePostProcessNodes(int);  // 0x006C8500
    void CreateViewports(int, unsigned int);  // 0x006C8730
    void SetPostProcessFullScreen();  // 0x006C8F10
    void SetPostProcessViewports();  // 0x006C9120
    void SetFullScreen();  // 0x006C9320
    void SetGameViewports();  // 0x006C93F0
    // ~CameraManager();  // 0x006C94A0
    void ResetViewports();  // 0x006C9820

    int m_numViewsInUse; // +0x0
    unsigned int m_secondScreen; // +0x4
    int m_isFullScreen; // +0x8
    SeInstanceCameraNode * m_pDefaultCamera; // +0xC
    SePtr<SeWindowNode > m_viewportWindows[6]; // +0x10
    CameraBase * m_gameCameras[6]; // +0x40
    MayaCamera * m_mayaCameras[6]; // +0x58
    SeToneMappingRefInstanceNode * m_toneMapping[5]; // +0x70
    char m_unknown84[0x4];
    unsigned int m_renderList; // +0x88
    SePtr<SeInstanceSceneNode > m_renderScene; // +0x8C
    unsigned int m_savedWindowFlags; // +0x94
    unsigned int m_postProcessViewports; // +0x98
};
