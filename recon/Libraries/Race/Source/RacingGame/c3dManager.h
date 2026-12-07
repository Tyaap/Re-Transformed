#pragma once
#include "Libraries/Race/Source/Frontend/c3dManagerAssetInfo.h"
#include <vector>
#include "SeCore/Common/SePtr.h"
#include "c3dManagerNavigation.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"

class MayaCamera;
class ResourceList;
class SeAudio_Wwise_Event_DefinitionNode;
class SeGraphNode;
class SeInstanceAnimationStreamNode;
class SeInstanceAnimatorNode;
class SeInstanceCameraNode;
class SeNodeBase;
class SlRenderContext;
class TrackInfo;

class c3dManager
{
public:
    // the island asset table (gAssetInfo): its size; as an asset index, no asset (Guessed: the names)
    enum
    {
        kNumAssets = 0x3E,
        kNoAsset = kNumAssets
    };

    void AttachAsset(const char *locator, unsigned int asset);
    void SetLighting(unsigned int asset);
    struct ObjectAnimation { ObjectAnimation() : m_pStream(0) {} SeInstanceAnimationStreamNode *m_pStream; };
    SeInstanceAnimationStreamNode * FindAnimation(SePtr<SeInstanceAnimatorNode > &animator, const char *name);
    void SetupAnimation(ObjectAnimation &held, SePtr<SeInstanceAnimatorNode > &animator, const char *name, bool loop, bool once, bool play);  // 0x007419A0
    void PlayObjectAnimationOnNode(ObjectAnimation &held, const char *animatorName, const char *name, bool loop, bool once);  // 0x00742CE0
    void PlayObjectAnimationOnNode(ObjectAnimation &held, const SeGraphNode *node, const char *animatorName, const char *name, bool loop, bool once);  // 0x00742E10
    void PlayObjectAnimationOnDerivedNode(ObjectAnimation &held, const char *nodeName, const char *name, bool loop, bool once);  // 0x007446C0
    void OnSetMaterial(SlRenderContext &context, void *data);
    void UnloadFrontendAssets();
    void OnSetTexture(SlRenderContext &context, void *data);
    void OnMapMaterialSlots(SlRenderContext &context, void *data);
    void ShowTitleScreenIslands(bool);  // 0x007415B0
    unsigned int GetAssetByDisplayName(const char*);  // 0x007415C0
    unsigned int GetAssetByLocation(unsigned int);  // 0x00741620
    ::c3dManagerAssetInfo GetAssetInfo(unsigned int);  // 0x00741650
    static unsigned int GetMaterialSlot(unsigned int);  // 0x00741690
    void ResetAudio();  // 0x007416A0
    void StopAllAudioAndDontRestart();  // 0x007416B0
    void RestartAllAudioFromStopDontRestart();  // 0x007416C0
    // FindAnimation(SePtr<SeInstanceAnimatorNode>&, const char*);  // 0x007416D0 [scored]
    bool IsCameraAnimating();  // 0x00741740 [callgraph3]
    bool IsNavigating();  // 0x00741760
    void DetachAsset(unsigned int);  // 0x00741780
    SeGraphNode * GetAssetRootNode(unsigned int);  // 0x007417B0
    static void StopAllAudio();  // 0x007417D0
    void RestartIslandAudio(bool);  // 0x00741820
    // SetupAnimation(c3dManager::ObjectAnimation&, SePtr<SeInstanceAnimatorNode>&, const char*, bool, bool, bool);  // 0x007419A0
    void ResetAssets();  // 0x00741A70
    void LoadFrontendAssets(ResourceList*);  // 0x00741B80
    // UnloadFrontendAssets();  // 0x00741CC0
    void AttachIslands();  // 0x00742110 [scored]
    void DisableIslandCamera(bool);  // 0x00742280 [callgraph3]
    void UpdateNavigationAnimation();  // 0x007422D0
    void UpdateIslandAudio();  // 0x00742410
    void AttachIslandAudio();  // 0x007426D0
    void SetStaticCamera();  // 0x00742890
    void UnlockJoin(unsigned int, bool);  // 0x007429A0
    void ShowIslandJoins(bool);  // 0x00742AD0
    SeGraphNode * FindSceneNode(const char*);  // 0x00742BE0
    // PlayObjectAnimationOnNode(c3dManager::ObjectAnimation&, const char*, const char*, bool, bool);  // 0x00742CE0
    // PlayObjectAnimationOnNode(c3dManager::ObjectAnimation&, const SeGraphNode*, const char*, const char*, bool, bool);  // 0x00742E10
    void AttachAssetsForNavigation(unsigned int, unsigned int);  // 0x00742EF0
    void PlayNavigationAnimation(bool);  // 0x00743090
    void AttachAsset(unsigned int, unsigned int, const char*);  // 0x007430D0
    // AttachAsset(const char*, c3dManager::Assets);  // 0x00743240
    void SetNodeRotation(const char*, float);  // 0x007433B0
    void RotateNode(const char*, float);  // 0x00743740
    // SetLighting(c3dManager::Assets);  // 0x00743BC0 [callgraph2]
    void ResetLighting(unsigned int);  // 0x00743C70
    bool IsDOFEnabled() const;  // 0x00743C90
    void EnableDOF();  // 0x00743CE0 [callgraph2]
    void DisableDOF();  // 0x00743D60
    void PlayCameraAnimation(const char*, const char*, const char*, const char*, bool, bool);  // 0x00743EB0
    void UnloadAllResources();  // 0x007444D0
    // PlayObjectAnimationOnDerivedNode(c3dManager::ObjectAnimation&, const char*, const char*, bool, bool);  // 0x007446C0
    // OnMapMaterialSlots(SlRenderContext&, void*);  // 0x00744950
    void PlayNavigationZoomAnimation(bool);  // 0x00744A20
    // OnSetMaterial(SlRenderContext&, void*);  // 0x00744A50
    // OnSetTexture(SlRenderContext&, void*);  // 0x00744A90
    void PlayCameraAnimationLooped(const char*, const char*, const char*, const char*);  // 0x00744BE0
    void PlayCameraAnimation(const char*, const char*, const char*, const char*, bool);  // 0x00744C00
    void GetUnlockIslands();  // 0x00744C30 [callers2]
    void EnableIslandCamera(bool);  // 0x00744F00
    void UpdateIslandCamera();  // 0x00744FE0
    void AttachFrontendAssets();  // 0x007450F0
    void SetAssetMaterial(int, unsigned int, unsigned int);  // 0x007455C0
    void SetAssetTexture(int, unsigned int, unsigned int, unsigned int);  // 0x00745870
    ~c3dManager();  // 0x00745B90
    void Update();  // 0x00745D20
    void SetActiveCamera(const char*, const char*, const char*);  // 0x00745D50 [callgraph2]
    bool AreFrontendAssetsLoading();  // 0x00745DA0 [callgraph2]
    void PlayFrontEndShotCamera();  // 0x00745E90
    c3dManager();  // 0x00745EE0

    MayaCamera * m_pCamera; // +0x0
    SePtr<SeNodeBase > m_loadedNodes[100]; // +0x4
    char m_unknown324[0x4];
    unsigned int m_loadedNodeCount; // +0x328
    SeInstanceAnimationStreamNode * m_pCameraStream; // +0x32C
    unsigned char m_frontEndAssetsLoaded; // +0x330
    ::std::map<const char *, unsigned int> m_loadedResources; // +0x334
    unsigned char m_islandCameraOn; // +0x344
    unsigned int m_island; // +0x348
    unsigned int m_nextIsland; // +0x34C
    ::std::vector<TrackInfo * > m_islands; // +0x350
    SePtr<SeGraphNode > m_islandLocators[3][9]; // +0x360
    SePtr<SeGraphNode > m_pNavigatorFrom; // +0x438
    SePtr<SeGraphNode > m_pNavigatorTo; // +0x440
    unsigned int m_navigationFrom; // +0x448
    unsigned int m_navigationTo; // +0x44C
    ::c3dManager::ObjectAnimation m_navigationAnimation; // +0x450
    union { ::c3dManagerNavigation m_navigation; unsigned short m_navigationState; }; // +0x454
    unsigned int m_assetInView; // +0x458
    int m_audioState; // +0x45C
    int m_audioFrames; // +0x460
    SePtr<SeAudio_Wwise_Event_DefinitionNode > m_pAudioDefinition; // +0x464
    SePtr<SeInstanceCameraNode > m_pBaseCamera; // +0x46C
};
