// ResourceFiles.cpp: the classes the resource files (.cpu.spc) hold as they are: SlResourceDatabase_RegisterData uses each chunk's
// object where it was loaded and relocates the pointers in it, and a registered node class whose size differs
// from the size the file gives is refused (RttiSlRegisterHandler).
// Changing one of these sizes or member offsets breaks reading that data.

#include <stddef.h>

#include "Libraries/Navigation/Game/Source/NavPath.h"
#include "Libraries/Race/Source/CatchupRespot.h"
#include "Libraries/Race/Source/DriftZoneMarker.h"
#include "Libraries/Race/Source/DynamicObject.h"
#include "Libraries/Race/Source/GameEffectScreenPortal.h"
#include "Libraries/Race/Source/GameEffectScreenSplash.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/Race/Source/RacingGame/JumboMapInstance.h"
#include "Libraries/Race/Source/SurfaceWaveSwapNode.h"
#include "Libraries/Race/Source/TrafficManager.h"
#include "Libraries/Race/Source/WaveGen.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomTypes.h"
#include "Libraries/Water/Common/AfterburnerWaterShaderDefinition.h"
#include "Libraries/Water/Common/LavaShader1Definition.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"
#include "Libraries/Water/Common/Water13Node.h"
#include "Libraries/Water/Common/Water13Quad.h"
#include "Libraries/Water/Common/Water13Renderable.h"
#include "Libraries/Water/Common/Water13Simulation.h"
#include "Libraries/Water/Common/Water13SimulationProperties.h"
#include "Libraries/Water/Common/Water13SimulationQuad.h"
#include "Libraries/Water/Common/Water13SplashDefinition.h"
#include "Libraries/Water/Common/Water13SplashDefinitions.h"
#include "Libraries/Water/Common/WaterFloaterHandle.h"
#include "Libraries/Water/Common/WaterShader2Definition.h"
#include "Libraries/Water/Common/WaterShader4Definition.h"
#include "Libraries/Water/Common/WaterShaderUtils.h"
#include "Libraries/Water/Common/WaterSimulationBatch.h"
#include "Libraries/Water/Common/WaterTrailDefinition.h"
#include "Libraries/Water/Common/WaterWaveTypes.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "SeCore/Common/SeBaseClass.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeTArray.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SeGI/Common/SeGiDefinitionCameraVolume.h"
#include "SeGI/Common/SeGiDefinitionVolume.h"
#include "SeGI/Common/SeGINodes.h"
#include "SeGI/Common/SeGiTypes.h"
#include "SeParticle/Common/SeParticleAffector.h"
#include "SeParticle/Common/SeParticleAffector_Basic.h"
#include "SeParticle/Common/SeParticleAffector_Basic_Attributes.h"
#include "SeParticle/Common/SeParticleAffector_Collision.h"
#include "SeParticle/Common/SeParticleAffector_Turbulance.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeParticle/Common/SeParticleReference_Attributes.h"
#include "SeParticle/Common/SeParticleStyle.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "SeParticle/Common/SeParticleSystemDrawInfo.h"
#include "SePhysics/Common/SeCollisionNode.h"
#include "SePostFx/Common/SeFogParameters.h"
#include "SePostFx/Common/SeFogNode.h"
#include "SePostFx/Common/SeLensFlareNode.h"
#include "SePostFx/Common/SeToneMappingRefNode.h"
#include "SePostFx/Common/SeToneMappingRefNode_Attributes.h"
#include "SePostFx/Common/SeToneMappingRefParams.h"
#include "SePostFx/Common/SlLensFlareState.h"
#include "SeRender/Common/SeArea.h"
#include "SeRender/Common/SeCamera.h"
#include "SeRender/Common/SeDecal.h"
#include "SeRender/Common/SeDefinitionShadowNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeRender/Common/SeEntityShadow.h"
#include "SeRender/Common/SeInstanceAreaNode.h"
#include "SeRender/Common/SeLight.h"
#include "SeRender/Common/SeLightData.h"
#include "SeRender/Common/SeShadow.h"
#include "SeRender/Common/SeShadow_Attributes.h"
#include "SeRender/Common/SeSky.h"
#include "SeRender/Common/SeTexture.h"
#include "SeSceneGraph/Common/SeDefinitionFolderNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeLocator.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeUtils/Common/SeDefinitionTimelineNode.h"
#include "SeUtils/Common/SeRamp.h"
#include "SeUtils/Common/SeSpline.h"
#include "SeUtils/Common/SeTimeLineFlowControlEvents.h"
#include "SeUtils/Common/SeTimeLineNodes.h"
#include "SeUtils/Common/SeTimeLinePerformAction.h"
#include "SeUtils/Common/TimeLineEventMessage.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SeWorkspace/Common/SeProject_Attributes.h"
#include "SeWorkspace/Common/SeWorkspace.h"
#include "SeWorkspace/Common/SeWorkspace_Attributes.h"
#include "SlAnimation/Common/SlAnimation.h"
#include "SlAnimation/Common/SlAnimCompletion.h"
#include "SlCore/Common/SeWeakPtr.h"
#include "SlCore/Common/SlColourf.h"
#include "SlCore/Common/SlStringT.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "SlModel/Common/SlModel.h"
#include "SlModel/Common/SlModelResource.h"
#include "SlModel/Common/SlPvsData.h"
#include "SlModel/Common/SlPvsTypes.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleEmitterParams.h"
#include "SlParticle/Common/SlParticleSpawnFlags.h"
#include "SlParticle/Common/SlParticleStyleTypes.h"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlPhysics/Common/Shared/SlResourceMesh.h"
#include "SlPhysics/Common/SlBaseClass.h"
#include "SlPhysics/Common/SlCollisionListener.h"
#include "SlPhysics/Common/SlResourceCollision.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlMaterialMemberRef.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateTypes.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlShader.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexElement.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlDdsFile.h"
#include "SlRender/PcDx9/SlIndexStream_Platform.h"
#include "SlRender/PcDx9/SlMaterial2_Platform.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlRender/PcDx9/SlVertexStream_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlSceneManager/Common/SlSSAOSettings.h"
#include "SlSkeleton/Common/SlSkeleton.h"
#include "SlUtils/Common/SlRamp.h"

// Libraries/Navigation/Game/Source/NavPath.h
static_assert(sizeof(NavPathDefinitionNode) == 0xE0, "layout of NavPathDefinitionNode");
static_assert(sizeof(NavPathNodeDefinitionNode) == 0xD0, "layout of NavPathNodeDefinitionNode");

// Libraries/Race/Source/CatchupRespot.h
static_assert(sizeof(CatchupRespotDefinitionNode) == 0xD0, "layout of CatchupRespotDefinitionNode");
static_assert(sizeof(CatchupRespotInstanceNode) == 0x170, "layout of CatchupRespotInstanceNode");
static_assert(offsetof(CatchupRespotInstanceNode, m_lap) == 0x160, "layout of CatchupRespotInstanceNode");
static_assert(offsetof(CatchupRespotInstanceNode, m_driveMode) == 0x164, "layout of CatchupRespotInstanceNode");
static_assert(sizeof(DistanceRespotDefinitionNode) == 0xD0, "layout of DistanceRespotDefinitionNode");

// Libraries/Race/Source/DriftZoneMarker.h
static_assert(sizeof(DriftZoneDefinitionNode) == 0xD0, "layout of DriftZoneDefinitionNode");

// Libraries/Race/Source/DynamicObject.h
static_assert(sizeof(DynamicObjectDefinitionNode) == 0xD0, "layout of DynamicObjectDefinitionNode");
static_assert(sizeof(DynamicObjectInstanceNode) == 0x1D0, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_floater) == 0x160, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_floaterHandle) == 0x160, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_unknown164) == 0x164, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_unknown168) == 0x168, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_unknown16C) == 0x16C, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_unknown170) == 0x170, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_unknown174) == 0x174, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_unknown178) == 0x178, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_unknown17C) == 0x17C, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_controlType) == 0x180, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_pBrokenModel) == 0x184, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_pExtraNode) == 0x18C, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_controlState) == 0x194, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_controlTimer) == 0x198, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_triggerRadius) == 0x19C, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_releaseRadius) == 0x1A0, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_time1) == 0x1A4, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_time2) == 0x1A8, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_debugRadius) == 0x1AC, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_value2) == 0x1B0, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_waitTimer) == 0x1B4, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_waitTime) == 0x1B8, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_pSpline) == 0x1BC, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_hash) == 0x1C4, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_speed) == 0x1C8, "layout of DynamicObjectInstanceNode");
static_assert(offsetof(DynamicObjectInstanceNode, m_along) == 0x1CC, "layout of DynamicObjectInstanceNode");

// Libraries/Race/Source/GameEffectScreenPortal.h
static_assert(sizeof(ScreenPortalDefNode) == 0xCC, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_normalTextureNode) == 0x80, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_normalTexture) == 0x88, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_uNormalTextureNodeHash) == 0x8C, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fRefractionScale) == 0x90, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fUVStretch) == 0x94, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fRotationSpeed) == 0x98, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fCentreFadeAlphaMin) == 0x9C, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fCentreFadeAlphaMax) == 0xA0, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fCentreFadeDistMin) == 0xA4, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fCentreFadeDistMax) == 0xA8, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fVerticalFadeAlphaMin) == 0xAC, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fVerticalFadeAlphaMax) == 0xB0, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fVerticalFadeDistMin) == 0xB4, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_fVerticalFadeDistMax) == 0xB8, "layout of ScreenPortalDefNode");
static_assert(offsetof(ScreenPortalDefNode, m_tintColour) == 0xBC, "layout of ScreenPortalDefNode");

// Libraries/Race/Source/GameEffectScreenSplash.h
static_assert(sizeof(ScreenSplashDefNode) == 0x170, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_normalTextureNodes) == 0x80, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_colourTextureNodes) == 0x98, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_normalTextures) == 0xB0, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_colourTextures) == 0xBC, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_uNormalTextureNodeHash) == 0xC8, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_uColorTextureNodeHash) == 0xD4, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_iEffectType) == 0xE0, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fAnimTime) == 0xE4, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fRefractionScale) == 0xE8, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fScrollSpeed) == 0xEC, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fNormalTileScale) == 0xF0, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fUVStretch) == 0xF4, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fRefractionScale2) == 0xF8, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fScrollSpeed2) == 0xFC, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fNormalTileScale2) == 0x100, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fUVStretch2) == 0x104, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fRefractionScale3) == 0x108, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fScrollSpeed3) == 0x10C, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fNormalTileScale3) == 0x110, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fUVStretch3) == 0x114, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fCentreFadeAlphaMin) == 0x118, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fCentreFadeAlphaMax) == 0x11C, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fCentreFadeDistMin) == 0x120, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fCentreFadeDistMax) == 0x124, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fVerticalFadeAlphaMin) == 0x128, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fVerticalFadeAlphaMax) == 0x12C, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fVerticalFadeDistMin) == 0x130, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fVerticalFadeDistMax) == 0x134, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fRampUpStartFraction) == 0x138, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fRampUpEndFraction) == 0x13C, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fBasaltFadeEndFraction) == 0x140, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fLavaFadeEndFraction) == 0x144, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fMaxTexcoordStretch) == 0x148, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_fMaxTexcoordScroll) == 0x14C, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_lavaParams) == 0x150, "layout of ScreenSplashDefNode");
static_assert(offsetof(ScreenSplashDefNode, m_tintColour) == 0x160, "layout of ScreenSplashDefNode");

// Libraries/Race/Source/RacingGame/CameoObject.h
static_assert(sizeof(CameoObjectDefinitionNode) == 0xD0, "layout of CameoObjectDefinitionNode");
static_assert(sizeof(CameoObjectInstanceNode) == 0x220, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_splineState) == 0x160, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_initialBehaviour) == 0x180, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_animator) == 0x184, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_activateRadius) == 0x18C, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_deActivateRadius) == 0x190, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_pStateMachine) == 0x194, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_spline) == 0x19C, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_splineUid) == 0x1A4, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_gameState) == 0x1A8, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_animations) == 0x1AC, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_spawnTime) == 0x1C4, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_splineSpeed) == 0x1C8, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_audio) == 0x1CC, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_splineStartPos) == 0x1D4, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_cameoFlags) == 0x1D8, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_minSplineSpeed) == 0x1DC, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_dropMesh) == 0x1E0, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_dropMeshUid) == 0x1E8, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_unknown1EC) == 0x1EC, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_dropItems) == 0x1F0, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_dropDefinition) == 0x208, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_initialCameoFlags) == 0x210, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_debugSplinePos) == 0x214, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_pFader) == 0x218, "layout of CameoObjectInstanceNode");
static_assert(offsetof(CameoObjectInstanceNode, m_unknown21C) == 0x21C, "layout of CameoObjectInstanceNode");

// Libraries/Race/Source/RacingGame/JumboMapInstance.h
static_assert(sizeof(JumboMapDefinitionNode) == 0xD0, "layout of JumboMapDefinitionNode");

// Libraries/Race/Source/SurfaceWaveSwapNode.h
static_assert(sizeof(SurfaceWaveSwapDefinitionNode) == 0x80, "layout of SurfaceWaveSwapDefinitionNode");
static_assert(sizeof(SurfaceWaveSwapInstanceNode) == 0xA0, "layout of SurfaceWaveSwapInstanceNode");
static_assert(offsetof(SurfaceWaveSwapInstanceNode, m_waterInstance) == 0x80, "layout of SurfaceWaveSwapInstanceNode");
static_assert(offsetof(SurfaceWaveSwapInstanceNode, m_surfaceWaves) == 0x88, "layout of SurfaceWaveSwapInstanceNode");
static_assert(offsetof(SurfaceWaveSwapInstanceNode, m_uiWaterInstanceUid) == 0x90, "layout of SurfaceWaveSwapInstanceNode");
static_assert(offsetof(SurfaceWaveSwapInstanceNode, m_uiWaveDefinitionUid) == 0x94, "layout of SurfaceWaveSwapInstanceNode");
static_assert(offsetof(SurfaceWaveSwapInstanceNode, m_fBlendTime) == 0x98, "layout of SurfaceWaveSwapInstanceNode");
static_assert(offsetof(SurfaceWaveSwapInstanceNode, m_unknown9C) == 0x9C, "layout of SurfaceWaveSwapInstanceNode");

// Libraries/Race/Source/TrafficManager.h
static_assert(sizeof(TrafficManagerDefinitionNode) == 0x80, "layout of TrafficManagerDefinitionNode");
static_assert(sizeof(TrafficManagerInstanceNode) == 0xAC, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_spline) == 0x80, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_splineHash) == 0x88, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_speed) == 0x8C, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_roadWidth) == 0x90, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_maxTraffic) == 0x94, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_setUp) == 0x98, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_pTrafficCars) == 0x9C, "layout of TrafficManagerInstanceNode");
static_assert(offsetof(TrafficManagerInstanceNode, m_pPhantoms) == 0xA4, "layout of TrafficManagerInstanceNode");

// Libraries/Race/Source/WaveGen.h
static_assert(sizeof(TidalWaveGenDefinitionNode) == 0xD0, "layout of TidalWaveGenDefinitionNode");
static_assert(sizeof(TidalWaveGenInstanceNode) == 0x190, "layout of TidalWaveGenInstanceNode");
static_assert(offsetof(TidalWaveGenInstanceNode, m_definition) == 0x160, "layout of TidalWaveGenInstanceNode");
static_assert(offsetof(TidalWaveGenInstanceNode, m_frequency) == 0x188, "layout of TidalWaveGenInstanceNode");
static_assert(offsetof(TidalWaveGenInstanceNode, m_clock) == 0x18C, "layout of TidalWaveGenInstanceNode");
static_assert(sizeof(WaveGenDefinitionNode) == 0xD0, "layout of WaveGenDefinitionNode");
static_assert(sizeof(WaveGenInstanceNode) == 0x190, "layout of WaveGenInstanceNode");
static_assert(offsetof(WaveGenInstanceNode, m_definition) == 0x160, "layout of WaveGenInstanceNode");
static_assert(offsetof(WaveGenInstanceNode, m_frequency) == 0x17C, "layout of WaveGenInstanceNode");
static_assert(offsetof(WaveGenInstanceNode, m_clock) == 0x180, "layout of WaveGenInstanceNode");

// Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h
static_assert(sizeof(CameraShakeParamsDef) == 0x80, "layout of CameraShakeParamsDef");
static_assert(sizeof(CameraShakeParamsInstance) == 0xD0, "layout of CameraShakeParamsInstance");
static_assert(offsetof(CameraShakeParamsInstance, m_params) == 0x80, "layout of CameraShakeParamsInstance");
static_assert(offsetof(CameraShakeParamsInstance, m_unknownC8) == 0xC8, "layout of CameraShakeParamsInstance");
static_assert(offsetof(CameraShakeParamsInstance, m_unknownCC) == 0xCC, "layout of CameraShakeParamsInstance");
static_assert(sizeof(TriggerPhantomCollisionListener) == 0x10, "layout of TriggerPhantomCollisionListener");
static_assert(offsetof(TriggerPhantomCollisionListener, m_pObject) == 0x8, "layout of TriggerPhantomCollisionListener");
static_assert(sizeof(TriggerPhantomDefinitionNode) == 0xF0, "layout of TriggerPhantomDefinitionNode");
static_assert(offsetof(TriggerPhantomDefinitionNode, m_widthRadius) == 0xD0, "layout of TriggerPhantomDefinitionNode");
static_assert(offsetof(TriggerPhantomDefinitionNode, m_height) == 0xD4, "layout of TriggerPhantomDefinitionNode");
static_assert(offsetof(TriggerPhantomDefinitionNode, m_depth) == 0xD8, "layout of TriggerPhantomDefinitionNode");
static_assert(offsetof(TriggerPhantomDefinitionNode, m_shape) == 0xDC, "layout of TriggerPhantomDefinitionNode");
static_assert(offsetof(TriggerPhantomDefinitionNode, m_sendChildMessages) == 0xE0, "layout of TriggerPhantomDefinitionNode");
static_assert(sizeof(TriggerPhantomInstanceNode) == 0x380, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_messageHashes) == 0x160, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_lapEnabled) == 0x180, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_pPhantom) == 0x190, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_triggeredRacers) == 0x198, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_allowedRacers) == 0x19C, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_pCameo) == 0x1A0, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_unknown1A4) == 0x1A4, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_attached) == 0x2CC, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_attachedBits) == 0x2CC, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_pShape) == 0x2D0, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_kind) == 0x2D8, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_racerHitMask) == 0x2DC, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_previousRacerHitMask) == 0x2E0, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_listener) == 0x2E4, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_links) == 0x2F4, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_linkUids) == 0x334, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_leaderCondition) == 0x354, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_numActivations) == 0x358, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_flags) == 0x35C, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_pTracker) == 0x360, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_predictionFound) == 0x368, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_predictionTime) == 0x36C, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_pPrediction) == 0x370, "layout of TriggerPhantomInstanceNode");
static_assert(offsetof(TriggerPhantomInstanceNode, m_pPredictionTarget) == 0x378, "layout of TriggerPhantomInstanceNode");

// Libraries/TriggerPhantom/Common/Source/TriggerPhantomTypes.h
static_assert(sizeof(TriggerPhantomAttachedFlags) == 0x4, "layout of TriggerPhantomAttachedFlags");

// Libraries/Water/Common/AfterburnerWaterShaderDefinition.h
static_assert(sizeof(AfterburnerWaterShaderDefinitionNode) == 0x1C0, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_sparkleColour) == 0x80, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_shallowColour) == 0x90, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_deepColour) == 0xA0, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_fresnel) == 0xB0, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_refraction) == 0xC0, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_uiCubeEnv) == 0xD0, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_uiFoamTexture) == 0xD4, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_uiNormal) == 0xD8, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_uiFoamMapping) == 0xDC, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_flowSpeed) == 0xE0, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_foamUScale) == 0xE4, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_foamVScale) == 0xE8, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_foamSpeed) == 0xEC, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_foamBrightness) == 0xF0, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_normalUSpeed) == 0xF4, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_normalVSpeed) == 0xF8, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_normalUScale) == 0xFC, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_normalVScale) == 0x100, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_normalZScale) == 0x104, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_sparkleNormalScale) == 0x108, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_sparklePower) == 0x10C, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_pMaterial) == 0x110, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_unknown114) == 0x114, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_pCubeEnv) == 0x120, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_pFoamTexture) == 0x128, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_pNormal) == 0x130, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_pFoamMapping) == 0x138, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_unknown140) == 0x140, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_unknown160) == 0x160, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_unknown180) == 0x180, "layout of AfterburnerWaterShaderDefinitionNode");
static_assert(offsetof(AfterburnerWaterShaderDefinitionNode, m_unknown1A0) == 0x1A0, "layout of AfterburnerWaterShaderDefinitionNode");

// Libraries/Water/Common/LavaShader1Definition.h
static_assert(sizeof(LavaShader1DefinitionNode) == 0x180, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_uiRocks) == 0x80, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_uiGradient) == 0x84, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_uiNormal) == 0x88, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_uiFlowMap) == 0x8C, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_flowSpeed) == 0x90, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_normalScaleX) == 0x94, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_normalScaleY) == 0x98, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_velocityScale) == 0x9C, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_pMaterial) == 0xA0, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_unknownA4) == 0xA4, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_fogMul) == 0xA8, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_unknownAC) == 0xAC, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_specularParams) == 0xB0, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_colourMul) == 0xC0, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_trailParams) == 0xD0, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_pRocks) == 0xE0, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_pGradient) == 0xE8, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_pNormal) == 0xF0, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_pFlowMap) == 0xF8, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_unknown100) == 0x100, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_unknown120) == 0x120, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_unknown140) == 0x140, "layout of LavaShader1DefinitionNode");
static_assert(offsetof(LavaShader1DefinitionNode, m_unknown160) == 0x160, "layout of LavaShader1DefinitionNode");

// Libraries/Water/Common/ShaderDefinitionBase.h
static_assert(sizeof(ShaderDefinitionBaseNode) == 0x80, "layout of ShaderDefinitionBaseNode");

// Libraries/Water/Common/Water13Node.h
static_assert(sizeof(Water13DefNode) == 0xF0, "layout of Water13DefNode");
static_assert(offsetof(Water13DefNode, m_simulationHash) == 0xD0, "layout of Water13DefNode");
static_assert(offsetof(Water13DefNode, m_renderableHash) == 0xD4, "layout of Water13DefNode");
static_assert(offsetof(Water13DefNode, m_simulation) == 0xD8, "layout of Water13DefNode");
static_assert(offsetof(Water13DefNode, m_unknownDC) == 0xDC, "layout of Water13DefNode");
static_assert(offsetof(Water13DefNode, m_renderable) == 0xE0, "layout of Water13DefNode");
static_assert(sizeof(Water13InstanceNode) == 0x220, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_sceneEntity) == 0x160, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_unknown164) == 0x164, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_properties) == 0x170, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_waves) == 0x1C0, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_shader) == 0x1C8, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_wavesUid) == 0x1D0, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_shaderUid) == 0x1D4, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_flags) == 0x1D8, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_unknown1DC) == 0x1DC, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_string1E0) == 0x1E0, "layout of Water13InstanceNode");
static_assert(offsetof(Water13InstanceNode, m_string200) == 0x200, "layout of Water13InstanceNode");

// Libraries/Water/Common/Water13Quad.h
static_assert(sizeof(Water13GridCell) == 0x50, "layout of Water13GridCell");
static_assert(offsetof(Water13GridCell, m_centre) == 0x0, "layout of Water13GridCell");
static_assert(offsetof(Water13GridCell, m_normal) == 0x10, "layout of Water13GridCell");
static_assert(offsetof(Water13GridCell, m_axis) == 0x20, "layout of Water13GridCell");
static_assert(offsetof(Water13GridCell, m_position) == 0x30, "layout of Water13GridCell");
static_assert(offsetof(Water13GridCell, m_lighting) == 0x40, "layout of Water13GridCell");
static_assert(sizeof(Water13QuadPatch) == 0x70, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_corners) == 0x0, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_neighbours) == 0x8, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_bounds) == 0x10, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_axisU) == 0x20, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_axisV) == 0x30, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_quadData) == 0x40, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_cornerDepth) == 0x50, "layout of Water13QuadPatch");
static_assert(offsetof(Water13QuadPatch, m_unknown60) == 0x60, "layout of Water13QuadPatch");

// Libraries/Water/Common/Water13Renderable.h
static_assert(sizeof(Water13Renderable) == 0x88, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_version) == 0xC, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_bounds) == 0x10, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_fillTop) == 0x30, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_fillInvSlope) == 0x40, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_cellCount) == 0x50, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_quadCount) == 0x54, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_pCells) == 0x58, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_pPatches) == 0x5C, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_debugFlags) == 0x60, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_pSplash) == 0x64, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_shader) == 0x68, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_batch) == 0x70, "layout of Water13Renderable");
static_assert(offsetof(Water13Renderable, m_sortDepth) == 0x84, "layout of Water13Renderable");

// Libraries/Water/Common/Water13Simulation.h
static_assert(sizeof(Water13Simulation) == 0xB0, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_version) == 0xC, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_matrix) == 0x10, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_inverseMatrix) == 0x50, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_cellCount) == 0x90, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_quadCount) == 0x94, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_pCells) == 0x98, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_pQuads) == 0x9C, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_pQuadTree) == 0xA0, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_pProperties) == 0xA4, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_pSplashes) == 0xA8, "layout of Water13Simulation");
static_assert(offsetof(Water13Simulation, m_maxFillValue) == 0xAC, "layout of Water13Simulation");

// Libraries/Water/Common/Water13SimulationProperties.h
static_assert(sizeof(Water13SimulationProperties) == 0x50, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_physicsVelocityX) == 0x0, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_physicsVelocityZ) == 0x4, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_unknown8) == 0x8, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_level) == 0x10, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_fillSlope) == 0x14, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_target) == 0x18, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_fillRate) == 0x1C, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_fillDelay) == 0x20, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_drainRate) == 0x24, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_drainDelay) == 0x28, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_fullOffset) == 0x2C, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_fillScale) == 0x30, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_time) == 0x34, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_flags) == 0x38, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_maxFillValue) == 0x3C, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_renderable) == 0x40, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_unknown44) == 0x44, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_placedStage) == 0x48, "layout of Water13SimulationProperties");
static_assert(offsetof(Water13SimulationProperties, m_debugFlags) == 0x4C, "layout of Water13SimulationProperties");

// Libraries/Water/Common/Water13SimulationQuad.h
static_assert(sizeof(Water13SimulationQuad) == 0x90, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_edges) == 0x0, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_heightPlanes) == 0x40, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_plane) == 0x60, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_corners) == 0x70, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_mask) == 0x80, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_surfaceType) == 0x84, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_unknown88) == 0x88, "layout of Water13SimulationQuad");
static_assert(offsetof(Water13SimulationQuad, m_flowScale) == 0x8C, "layout of Water13SimulationQuad");
static_assert(sizeof(Water13SimulationQuadNode) == 0x30, "layout of Water13SimulationQuadNode");
static_assert(offsetof(Water13SimulationQuadNode, m_min) == 0x0, "layout of Water13SimulationQuadNode");
static_assert(offsetof(Water13SimulationQuadNode, m_max) == 0x10, "layout of Water13SimulationQuadNode");
static_assert(offsetof(Water13SimulationQuadNode, m_quad) == 0x20, "layout of Water13SimulationQuadNode");
static_assert(offsetof(Water13SimulationQuadNode, m_children) == 0x24, "layout of Water13SimulationQuadNode");

// Libraries/Water/Common/Water13SplashDefinition.h
static_assert(sizeof(Water13CircularSplash::Definition) == 0x1C, "layout of Water13CircularSplash::Definition");
static_assert(offsetof(Water13CircularSplash::Definition, m_amplitude) == 0x0, "layout of Water13CircularSplash::Definition");
static_assert(offsetof(Water13CircularSplash::Definition, m_phase) == 0x4, "layout of Water13CircularSplash::Definition");
static_assert(offsetof(Water13CircularSplash::Definition, m_length) == 0x8, "layout of Water13CircularSplash::Definition");
static_assert(offsetof(Water13CircularSplash::Definition, m_speed) == 0xC, "layout of Water13CircularSplash::Definition");
static_assert(offsetof(Water13CircularSplash::Definition, m_width) == 0x10, "layout of Water13CircularSplash::Definition");
static_assert(offsetof(Water13CircularSplash::Definition, m_range) == 0x14, "layout of Water13CircularSplash::Definition");
static_assert(offsetof(Water13CircularSplash::Definition, m_damping) == 0x18, "layout of Water13CircularSplash::Definition");
static_assert(sizeof(Water13TidalWave::Definition) == 0x28, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_amplitude) == 0x0, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_leadingWidth) == 0x4, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_trailingWidth) == 0x8, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_leadingPow) == 0xC, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_trailingPow) == 0x10, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_speed) == 0x14, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_attackTime) == 0x18, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_sustainTime) == 0x1C, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_decayTime) == 0x20, "layout of Water13TidalWave::Definition");
static_assert(offsetof(Water13TidalWave::Definition, m_direction) == 0x24, "layout of Water13TidalWave::Definition");

// Libraries/Water/Common/Water13SplashDefinitions.h
static_assert(sizeof(Water13SurfaceWavesDefNode) == 0x150, "layout of Water13SurfaceWavesDefNode");
static_assert(offsetof(Water13SurfaceWavesDefNode, m_sources) == 0x80, "layout of Water13SurfaceWavesDefNode");
static_assert(offsetof(Water13SurfaceWavesDefNode, m_waves) == 0xE0, "layout of Water13SurfaceWavesDefNode");
static_assert(offsetof(Water13SurfaceWavesDefNode, m_unknown13C) == 0x13C, "layout of Water13SurfaceWavesDefNode");
static_assert(offsetof(Water13SurfaceWavesDefNode, m_version) == 0x140, "layout of Water13SurfaceWavesDefNode");
static_assert(offsetof(Water13SurfaceWavesDefNode, m_unknown144) == 0x144, "layout of Water13SurfaceWavesDefNode");

// Libraries/Water/Common/WaterFloaterHandle.h
static_assert(sizeof(WaterFloaterHandle) == 0x4, "layout of WaterFloaterHandle");
static_assert(offsetof(WaterFloaterHandle, m_pData) == 0x0, "layout of WaterFloaterHandle");

// Libraries/Water/Common/WaterShader2Definition.h
static_assert(sizeof(WaterShader2DefinitionNode) == 0x1E0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_shallowColour) == 0x80, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_deepColour) == 0x90, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_foamColour) == 0xA0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_fresnel) == 0xB0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_refraction) == 0xC0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_normalUVScale) == 0xD0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_normalUVSpeed) == 0xE0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_foamUVScale) == 0xF0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_foamUVSpeed) == 0x100, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_normalZScale) == 0x110, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_uiFoamMap) == 0x120, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_uiCubeEnv) == 0x124, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_uiNormal) == 0x128, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_uiFoam) == 0x12C, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_pMaterial) == 0x130, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_pad134) == 0x134, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_pFoamMap) == 0x140, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_pCubeEnv) == 0x148, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_pNormal) == 0x150, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_pFoam) == 0x158, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_unknown160) == 0x160, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_unknown180) == 0x180, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_unknown1A0) == 0x1A0, "layout of WaterShader2DefinitionNode");
static_assert(offsetof(WaterShader2DefinitionNode, m_unknown1C0) == 0x1C0, "layout of WaterShader2DefinitionNode");

// Libraries/Water/Common/WaterShader4Definition.h
static_assert(sizeof(WaterShader4DefinitionNode) == 0x1C0, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_uiCubeEnv) == 0x80, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_uiDepthFog) == 0x84, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_uiNormal) == 0x88, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_uiFlowMap) == 0x8C, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_fFlowSpeed) == 0x90, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_fUScaling) == 0x94, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_fVScaling) == 0x98, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_fNormalUVScale) == 0x9C, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_fWhiteWaterUVScale) == 0xA0, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_fNormalZScale) == 0xA4, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_pMaterial) == 0xA8, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_vWhiteWaterColour) == 0xB0, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_vSparkleColour) == 0xC0, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_vFresnel) == 0xD0, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_vRefraction) == 0xE0, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_vVelocityParams) == 0xF0, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_vWhiteWaterParams) == 0x100, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_vSparkleParams) == 0x110, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_pCubeEnv) == 0x120, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_pDepthFog) == 0x128, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_pNormal) == 0x130, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_pFlowMap) == 0x138, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_unknown140) == 0x140, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_unknown160) == 0x160, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_unknown180) == 0x180, "layout of WaterShader4DefinitionNode");
static_assert(offsetof(WaterShader4DefinitionNode, m_unknown1A0) == 0x1A0, "layout of WaterShader4DefinitionNode");

// Libraries/Water/Common/WaterShaderUtils.h
static_assert(sizeof(WaterShaderTextureName) == 0x20, "layout of WaterShaderTextureName");
static_assert(offsetof(WaterShaderTextureName, m_name) == 0x0, "layout of WaterShaderTextureName");

// Libraries/Water/Common/WaterSimulationBatch.h
static_assert(sizeof(WaterSimulationBatch) == 0x14, "layout of WaterSimulationBatch");
static_assert(offsetof(WaterSimulationBatch, m_pData) == 0x0, "layout of WaterSimulationBatch");
static_assert(offsetof(WaterSimulationBatch, m_vertexCount) == 0x4, "layout of WaterSimulationBatch");
static_assert(offsetof(WaterSimulationBatch, m_indexCount) == 0x8, "layout of WaterSimulationBatch");
static_assert(offsetof(WaterSimulationBatch, m_firstIndex) == 0xC, "layout of WaterSimulationBatch");
static_assert(offsetof(WaterSimulationBatch, m_firstVertex) == 0x10, "layout of WaterSimulationBatch");

// Libraries/Water/Common/WaterTrailDefinition.h
static_assert(sizeof(WaterTrailDefinitionNode) == 0x130, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_unknown80) == 0x80, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_uvScales) == 0x90, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_uvVelocity) == 0xA0, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_lifeSpan) == 0xB0, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_normalTexture) == 0xC0, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_diffuseTexture) == 0xC8, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_shadow) == 0xD0, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_lightScale) == 0xD4, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_unknownD8) == 0xD8, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_version) == 0xE0, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_normalTextureHash) == 0xE4, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_diffuseTextureHash) == 0xE8, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_debugFlags) == 0xEC, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_unknownF0) == 0xF0, "layout of WaterTrailDefinitionNode");
static_assert(offsetof(WaterTrailDefinitionNode, m_unknown110) == 0x110, "layout of WaterTrailDefinitionNode");

// Libraries/Water/Common/WaterWaveTypes.h
static_assert(sizeof(Water13SurfaceWaves::Definition) == 0x5C, "layout of Water13SurfaceWaves::Definition");
static_assert(sizeof(Water13WaveSet) == 0x5C, "layout of Water13WaveSet");
static_assert(offsetof(Water13WaveSet, m_amplitude) == 0x0, "layout of Water13WaveSet");
static_assert(offsetof(Water13WaveSet, m_directionCos) == 0x10, "layout of Water13WaveSet");
static_assert(offsetof(Water13WaveSet, m_directionSin) == 0x20, "layout of Water13WaveSet");
static_assert(offsetof(Water13WaveSet, m_frequency) == 0x30, "layout of Water13WaveSet");
static_assert(offsetof(Water13WaveSet, m_phaseSpeed) == 0x40, "layout of Water13WaveSet");
static_assert(offsetof(Water13WaveSet, m_steepnessMasks) == 0x50, "layout of Water13WaveSet");
static_assert(sizeof(Water13WaveSource) == 0x18, "layout of Water13WaveSource");
static_assert(offsetof(Water13WaveSource, m_wavelength) == 0x0, "layout of Water13WaveSource");
static_assert(offsetof(Water13WaveSource, m_direction) == 0x4, "layout of Water13WaveSource");
static_assert(offsetof(Water13WaveSource, m_amplitude) == 0x8, "layout of Water13WaveSource");
static_assert(offsetof(Water13WaveSource, m_speed) == 0xC, "layout of Water13WaveSource");
static_assert(offsetof(Water13WaveSource, m_steepness) == 0x10, "layout of Water13WaveSource");
static_assert(offsetof(Water13WaveSource, m_enabled) == 0x14, "layout of Water13WaveSource");

// Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h
static_assert(sizeof(WeaponPodCollisionListener) == 0x10, "layout of WeaponPodCollisionListener");
static_assert(offsetof(WeaponPodCollisionListener, m_pPod) == 0x8, "layout of WeaponPodCollisionListener");
static_assert(sizeof(WeaponPodDefinitionNode) == 0x100, "layout of WeaponPodDefinitionNode");
static_assert(offsetof(WeaponPodDefinitionNode, m_unknownD0) == 0xD0, "layout of WeaponPodDefinitionNode");
static_assert(offsetof(WeaponPodDefinitionNode, m_sendChildMessages) == 0xD4, "layout of WeaponPodDefinitionNode");
static_assert(offsetof(WeaponPodDefinitionNode, m_respawnTime) == 0xD8, "layout of WeaponPodDefinitionNode");
static_assert(offsetof(WeaponPodDefinitionNode, m_boxWidth) == 0xDC, "layout of WeaponPodDefinitionNode");
static_assert(offsetof(WeaponPodDefinitionNode, m_boxHeight) == 0xE0, "layout of WeaponPodDefinitionNode");
static_assert(offsetof(WeaponPodDefinitionNode, m_boxDepth) == 0xE4, "layout of WeaponPodDefinitionNode");
static_assert(offsetof(WeaponPodDefinitionNode, m_modelOffset) == 0xF0, "layout of WeaponPodDefinitionNode");
static_assert(sizeof(WeaponPodInstanceNode) == 0x380, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_podColourRed) == 0x160, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_podColourGreen) == 0x164, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_podColourBlue) == 0x168, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_unknown16C) == 0x16C, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_typeHash) == 0x170, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_superPod) == 0x174, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pPickupCallback) == 0x178, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_state) == 0x17C, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pPickedUpCallback) == 0x180, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_respawnDelay) == 0x184, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_lightColumn) == 0x188, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_halfSize) == 0x190, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_unknown1A0) == 0x1A0, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pBox) == 0x1E0, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_respawnTime) == 0x1E8, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_activateDelay) == 0x1EC, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_unknown1F0) == 0x1F0, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pPhantom) == 0x210, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_respawning) == 0x218, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_unknown21C) == 0x21C, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_listener) == 0x350, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pTracker) == 0x360, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pAttractRacer) == 0x368, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_navObjectType) == 0x370, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pickupMask) == 0x374, "layout of WeaponPodInstanceNode");
static_assert(offsetof(WeaponPodInstanceNode, m_pBehaviour) == 0x378, "layout of WeaponPodInstanceNode");

// SeAnimation/Common/SeAnimationNodes.h
static_assert(sizeof(SeDefinitionAnimatorNode) == 0xE0, "layout of SeDefinitionAnimatorNode");
static_assert(offsetof(SeDefinitionAnimatorNode, m_pSkeleton) == 0xD0, "layout of SeDefinitionAnimatorNode");
static_assert(sizeof(SeInstanceAnimatorNode) == 0x180, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_pStreams) == 0x160, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_pMatrices) == 0x168, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_pAnim) == 0x170, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_animCompletion) == 0x174, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_jointCount) == 0x178, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_channelCount) == 0x17A, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_cell) == 0x17C, "layout of SeInstanceAnimatorNode");
static_assert(offsetof(SeInstanceAnimatorNode, m_updateFlags) == 0x17E, "layout of SeInstanceAnimatorNode");

// SeAnimation/Common/SeAnimationStreamNode.h
static_assert(sizeof(SeDefinitionAnimationStreamNode) == 0x90, "layout of SeDefinitionAnimationStreamNode");
static_assert(offsetof(SeDefinitionAnimationStreamNode, m_animation) == 0x80, "layout of SeDefinitionAnimationStreamNode");
static_assert(offsetof(SeDefinitionAnimationStreamNode, m_unknown84) == 0x84, "layout of SeDefinitionAnimationStreamNode");
static_assert(offsetof(SeDefinitionAnimationStreamNode, m_playLooped) == 0x88, "layout of SeDefinitionAnimationStreamNode");
static_assert(offsetof(SeDefinitionAnimationStreamNode, m_autoPlay) == 0x8C, "layout of SeDefinitionAnimationStreamNode");
static_assert(sizeof(SeInstanceAnimationStreamNode) == 0xB0, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_playing) == 0x80, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_playLooped) == 0x84, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_autoPlay) == 0x88, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_reachedEnd) == 0x8C, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_loopCount) == 0x90, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_weight) == 0x94, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_blendTranslateMode) == 0x98, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_blendRotateMode) == 0x9C, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_blendScaleMode) == 0xA0, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_duration) == 0xA4, "layout of SeInstanceAnimationStreamNode");
static_assert(offsetof(SeInstanceAnimationStreamNode, m_unknownA8) == 0xA8, "layout of SeInstanceAnimationStreamNode");

// SeAnimation/Common/SeAnimatorLocator.h
static_assert(sizeof(SeDefinitionAnimatorLocatorNode) == 0xD0, "layout of SeDefinitionAnimatorLocatorNode");
static_assert(sizeof(SeInstanceAnimatorLocatorNode) == 0x170, "layout of SeInstanceAnimatorLocatorNode");
static_assert(offsetof(SeInstanceAnimatorLocatorNode, m_channel) == 0x160, "layout of SeInstanceAnimatorLocatorNode");
static_assert(offsetof(SeInstanceAnimatorLocatorNode, m_lastJoint) == 0x164, "layout of SeInstanceAnimatorLocatorNode");
static_assert(offsetof(SeInstanceAnimatorLocatorNode, m_pad168) == 0x168, "layout of SeInstanceAnimatorLocatorNode");
static_assert(offsetof(SeInstanceAnimatorLocatorNode, m_pad16C) == 0x16C, "layout of SeInstanceAnimatorLocatorNode");

// SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h
static_assert(sizeof(SeAudio_Wwise_Event_Volume_DefinitionNode) == 0x130, "layout of SeAudio_Wwise_Event_Volume_DefinitionNode");
static_assert(sizeof(SeAudio_Wwise_Event_Volume_InstanceNode) == 0x260, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_shape) == 0x190, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_minimumDistanceFromListener) == 0x194, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_radius) == 0x198, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_pad0) == 0x19C, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_halfBounds) == 0x1A0, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_endPoint1) == 0x1B0, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_endPoint2) == 0x1C0, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_inverseWorld) == 0x1D0, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_position) == 0x210, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_moved) == 0x250, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_followListener) == 0x254, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_pad2_0) == 0x258, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_Volume_InstanceNode, m_pad2_1) == 0x25C, "layout of SeAudio_Wwise_Event_Volume_InstanceNode");

// SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h
static_assert(sizeof(SeAudio_Wwise_Environment_DefinitionNode) == 0x100, "layout of SeAudio_Wwise_Environment_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Environment_DefinitionNode, m_environmentId) == 0xD0, "layout of SeAudio_Wwise_Environment_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Environment_DefinitionNode, m_envName) == 0xD4, "layout of SeAudio_Wwise_Environment_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Environment_DefinitionNode, m_volumeRtpc) == 0xF4, "layout of SeAudio_Wwise_Environment_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Environment_DefinitionNode, m_unknownF8) == 0xF8, "layout of SeAudio_Wwise_Environment_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Environment_DefinitionNode, m_unknownFC) == 0xFC, "layout of SeAudio_Wwise_Environment_DefinitionNode");
static_assert(sizeof(SeAudio_Wwise_Environment_InstanceNode) == 0x1D0, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_shape) == 0x160, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_fade) == 0x164, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_value) == 0x168, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_radius) == 0x16C, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_width) == 0x170, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_height) == 0x174, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_length) == 0x178, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_stopped) == 0x17C, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_pPatrons) == 0x180, "layout of SeAudio_Wwise_Environment_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Environment_InstanceNode, m_inverseMatrix) == 0x190, "layout of SeAudio_Wwise_Environment_InstanceNode");

// SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h
static_assert(sizeof(SeAudio_Wwise_Event_DefinitionNode) == 0x130, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_unknownD0) == 0xD0, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_eventName) == 0xD4, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_static) == 0xF4, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_triggered) == 0xF8, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_triggerType) == 0xFC, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_simultaneousPlay) == 0x100, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_gameEvent) == 0x104, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_playingId) == 0x108, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_unknown10C) == 0x10C, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_attenuationScale) == 0x110, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_environmental) == 0x114, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_areaSound) == 0x118, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_comboIndex) == 0x11C, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(offsetof(SeAudio_Wwise_Event_DefinitionNode, m_prevComboIndex) == 0x120, "layout of SeAudio_Wwise_Event_DefinitionNode");
static_assert(sizeof(SeAudio_Wwise_Event_InstanceNode) == 0x190, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_registered) == 0x160, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_gameObject) == 0x164, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_unknown168) == 0x168, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_pCallBack) == 0x16C, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_viewCulling) == 0x174, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_viewCullingThresh) == 0x178, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_pEnvironment) == 0x17C, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_attenuationOverride) == 0x184, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_attenuationSent) == 0x188, "layout of SeAudio_Wwise_Event_InstanceNode");
static_assert(offsetof(SeAudio_Wwise_Event_InstanceNode, m_unknown18C) == 0x18C, "layout of SeAudio_Wwise_Event_InstanceNode");

// SeCore/Common/Se_TDataArray.h
static_assert(sizeof(Se_TDataArray<SeGiLightingCell>) == 0x18, "layout of Se_TDataArray<SeGiLightingCell>");
static_assert(offsetof(Se_TDataArray<SeGiLightingCell>, m_count) == 0x0, "layout of Se_TDataArray<SeGiLightingCell>");
static_assert(offsetof(Se_TDataArray<SeGiLightingCell>, m_capacity) == 0x4, "layout of Se_TDataArray<SeGiLightingCell>");
static_assert(offsetof(Se_TDataArray<SeGiLightingCell>, m_flagsWord) == 0x8, "layout of Se_TDataArray<SeGiLightingCell>");
static_assert(offsetof(Se_TDataArray<SeGiLightingCell>, m_unknownC) == 0xC, "layout of Se_TDataArray<SeGiLightingCell>");
static_assert(offsetof(Se_TDataArray<SeGiLightingCell>, m_pData) == 0x10, "layout of Se_TDataArray<SeGiLightingCell>");
static_assert(offsetof(Se_TDataArray<SeGiLightingCell>, m_allocTag) == 0x14, "layout of Se_TDataArray<SeGiLightingCell>");
static_assert(sizeof(Se_TDataArray<SlSimdMath::SlMatrix4>) == 0x18, "layout of Se_TDataArray<SlSimdMath::SlMatrix4>");
static_assert(offsetof(Se_TDataArray<SlSimdMath::SlMatrix4>, m_count) == 0x0, "layout of Se_TDataArray<SlSimdMath::SlMatrix4>");
static_assert(offsetof(Se_TDataArray<SlSimdMath::SlMatrix4>, m_capacity) == 0x4, "layout of Se_TDataArray<SlSimdMath::SlMatrix4>");
static_assert(offsetof(Se_TDataArray<SlSimdMath::SlMatrix4>, m_flagsWord) == 0x8, "layout of Se_TDataArray<SlSimdMath::SlMatrix4>");
static_assert(offsetof(Se_TDataArray<SlSimdMath::SlMatrix4>, m_unknownC) == 0xC, "layout of Se_TDataArray<SlSimdMath::SlMatrix4>");
static_assert(offsetof(Se_TDataArray<SlSimdMath::SlMatrix4>, m_pData) == 0x10, "layout of Se_TDataArray<SlSimdMath::SlMatrix4>");
static_assert(offsetof(Se_TDataArray<SlSimdMath::SlMatrix4>, m_allocTag) == 0x14, "layout of Se_TDataArray<SlSimdMath::SlMatrix4>");

// SeCore/Common/SeBaseClass.h
static_assert(sizeof(SeBaseClass) == 0x4, "layout of SeBaseClass");
static_assert(sizeof(SeBaseClassEnsureVTableAtZeroOffset) == 0x4, "layout of SeBaseClassEnsureVTableAtZeroOffset");

// SeCore/Common/SeManagedNode.h
static_assert(sizeof(SeManagedNode) == 0x40, "layout of SeManagedNode");

// SeCore/Common/SeNodeBase.h
static_assert(sizeof(SeNodeBase) == 0x40, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_unknown4) == 0x4, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_fileClassSize) == 0x8, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_nodeFlags) == 0xC, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_nodeBits) == 0xC, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_editFlags) == 0x10, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_uid) == 0x14, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_refCount) == 0x18, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_pName) == 0x1C, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_pTag) == 0x24, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_pExtraData) == 0x2C, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_cacheIndex) == 0x34, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_pOwner) == 0x38, "layout of SeNodeBase");
static_assert(offsetof(SeNodeBase, m_unknown3C) == 0x3C, "layout of SeNodeBase");
static_assert(sizeof(SeNodeBaseBits) == 0x4, "layout of SeNodeBaseBits");

// SeCore/Common/SePtr.h
static_assert(sizeof(SePtr<SeAudio_Wwise_Event_InstanceNode>) == 0x8, "layout of SePtr<SeAudio_Wwise_Event_InstanceNode>");
static_assert(sizeof(SePtr<SeDefinitionNode>) == 0x8, "layout of SePtr<SeDefinitionNode>");
static_assert(sizeof(SePtr<SeDefinitionParticleStyleNode>) == 0x8, "layout of SePtr<SeDefinitionParticleStyleNode>");
static_assert(sizeof(SePtr<SeDefinitionTextureNode>) == 0x8, "layout of SePtr<SeDefinitionTextureNode>");
static_assert(sizeof(SePtr<SeGraphNode>) == 0x8, "layout of SePtr<SeGraphNode>");
static_assert(sizeof(SePtr<SeInstanceNode>) == 0x8, "layout of SePtr<SeInstanceNode>");
static_assert(sizeof(SePtr<SeInstanceSplineNode>) == 0x8, "layout of SePtr<SeInstanceSplineNode>");
static_assert(sizeof(SePtr<SeInstanceTimelineNode>) == 0x8, "layout of SePtr<SeInstanceTimelineNode>");
static_assert(sizeof(SePtr<SeInstanceTransformNode>) == 0x8, "layout of SePtr<SeInstanceTransformNode>");
static_assert(sizeof(SePtr<SeNodeBase>) == 0x8, "layout of SePtr<SeNodeBase>");
static_assert(sizeof(SePtr<ShaderDefinitionBaseNode>) == 0x8, "layout of SePtr<ShaderDefinitionBaseNode>");
static_assert(sizeof(SePtr<Water13SurfaceWavesDefNode>) == 0x8, "layout of SePtr<Water13SurfaceWavesDefNode>");
static_assert(sizeof(SePtr<WeaponPodDefinitionNode>) == 0x8, "layout of SePtr<WeaponPodDefinitionNode>");

// SeCore/Common/SeTArray.h
static_assert(sizeof(Se_TPointerArray<SeInstanceAnimationStreamNode>) == 0x18, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceAnimationStreamNode>, m_count) == 0x0, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceAnimationStreamNode>, m_capacity) == 0x4, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceAnimationStreamNode>, m_flags) == 0x8, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceAnimationStreamNode>, m_growStep) == 0x8, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceAnimationStreamNode>, m_unknownC) == 0xC, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceAnimationStreamNode>, m_ppItems) == 0x10, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceAnimationStreamNode>, m_allocTag) == 0x14, "layout of Se_TPointerArray<SeInstanceAnimationStreamNode>");
static_assert(sizeof(Se_TPointerArray<SeInstanceNode>) == 0x18, "layout of Se_TPointerArray<SeInstanceNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceNode>, m_count) == 0x0, "layout of Se_TPointerArray<SeInstanceNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceNode>, m_capacity) == 0x4, "layout of Se_TPointerArray<SeInstanceNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceNode>, m_flags) == 0x8, "layout of Se_TPointerArray<SeInstanceNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceNode>, m_growStep) == 0x8, "layout of Se_TPointerArray<SeInstanceNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceNode>, m_unknownC) == 0xC, "layout of Se_TPointerArray<SeInstanceNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceNode>, m_ppItems) == 0x10, "layout of Se_TPointerArray<SeInstanceNode>");
static_assert(offsetof(Se_TPointerArray<SeInstanceNode>, m_allocTag) == 0x14, "layout of Se_TPointerArray<SeInstanceNode>");

// SeCore/Common/SeTRefCountedPointerArray.h
static_assert(sizeof(Se_TRefCountPtrArray<SeNodeBase>) == 0xC, "layout of Se_TRefCountPtrArray<SeNodeBase>");
static_assert(offsetof(Se_TRefCountPtrArray<SeNodeBase>, m_count) == 0x0, "layout of Se_TRefCountPtrArray<SeNodeBase>");
static_assert(offsetof(Se_TRefCountPtrArray<SeNodeBase>, m_capacity) == 0x4, "layout of Se_TRefCountPtrArray<SeNodeBase>");
static_assert(offsetof(Se_TRefCountPtrArray<SeNodeBase>, m_items) == 0x8, "layout of Se_TRefCountPtrArray<SeNodeBase>");

// SeGI/Common/SeGiDefinitionCameraVolume.h
static_assert(sizeof(SeGiDefinitionCameraVolume) == 0xD0, "layout of SeGiDefinitionCameraVolume");

// SeGI/Common/SeGiDefinitionVolume.h
static_assert(sizeof(SeGiDefinitionVolume) == 0xD0, "layout of SeGiDefinitionVolume");

// SeGI/Common/SeGINodes.h
static_assert(sizeof(SeGiInstanceCameraVolume) == 0x230, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_width) == 0x160, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_height) == 0x164, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_depth) == 0x168, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_snappedWidth) == 0x16C, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_snappedHeight) == 0x170, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_snappedDepth) == 0x174, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_metersPerVoxel) == 0x178, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_voxelsX) == 0x17C, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_voxelsY) == 0x180, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_voxelsZ) == 0x184, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_lastVolumeCount) == 0x188, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_pad18C) == 0x18C, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_boundsMin) == 0x190, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_boundsMax) == 0x1A0, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_worldMin) == 0x1B0, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_worldMax) == 0x1C0, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_snappedPosition) == 0x1D0, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_giDuffuseColourMul) == 0x1E0, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_giSpecularColourMul) == 0x1F0, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_diffuseWeight) == 0x200, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_giDiffuseIntensityMul) == 0x204, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_giSpecularIntensityMul) == 0x208, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_giSpecularPowerMul) == 0x20C, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_textures) == 0x210, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_enableGILighing) == 0x228, "layout of SeGiInstanceCameraVolume");
static_assert(offsetof(SeGiInstanceCameraVolume, m_showGiOnly) == 0x22C, "layout of SeGiInstanceCameraVolume");
static_assert(sizeof(SeGiInstanceVolume) == 0x1D0, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_gridOrigin) == 0x160, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_boundsMin) == 0x170, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_boundsMax) == 0x180, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_width) == 0x190, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_height) == 0x194, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_depth) == 0x198, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_gridSpacing) == 0x19C, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_gridWidth) == 0x1A0, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_gridHeight) == 0x1A4, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_gridDepth) == 0x1A8, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_cellSize) == 0x1AC, "layout of SeGiInstanceVolume");
static_assert(offsetof(SeGiInstanceVolume, m_cells) == 0x1B0, "layout of SeGiInstanceVolume");

// SeGI/Common/SeGiTypes.h
static_assert(sizeof(SeGiLightingCell) == 0x30, "layout of SeGiLightingCell");
static_assert(offsetof(SeGiLightingCell, m_rows) == 0x0, "layout of SeGiLightingCell");

// SeParticle/Common/SeParticleAffector.h
static_assert(sizeof(SeDefinitionParticleAffectorNode) == 0x110, "layout of SeDefinitionParticleAffectorNode");
static_assert(offsetof(SeDefinitionParticleAffectorNode, m_tuning) == 0xD0, "layout of SeDefinitionParticleAffectorNode");
static_assert(offsetof(SeDefinitionParticleAffectorNode, m_pAffector) == 0xF0, "layout of SeDefinitionParticleAffectorNode");
static_assert(offsetof(SeDefinitionParticleAffectorNode, m_pSystem) == 0xF8, "layout of SeDefinitionParticleAffectorNode");
static_assert(offsetof(SeDefinitionParticleAffectorNode, m_styleBit) == 0x100, "layout of SeDefinitionParticleAffectorNode");
static_assert(offsetof(SeDefinitionParticleAffectorNode, m_pad104) == 0x104, "layout of SeDefinitionParticleAffectorNode");
static_assert(sizeof(SeInstanceParticleAffectorNode) == 0x180, "layout of SeInstanceParticleAffectorNode");
static_assert(offsetof(SeInstanceParticleAffectorNode, m_pAffector) == 0x160, "layout of SeInstanceParticleAffectorNode");
static_assert(offsetof(SeInstanceParticleAffectorNode, m_scale) == 0x168, "layout of SeInstanceParticleAffectorNode");
static_assert(offsetof(SeInstanceParticleAffectorNode, m_unknown16C) == 0x16C, "layout of SeInstanceParticleAffectorNode");
static_assert(offsetof(SeInstanceParticleAffectorNode, m_pSystem) == 0x170, "layout of SeInstanceParticleAffectorNode");
static_assert(offsetof(SeInstanceParticleAffectorNode, m_pad178) == 0x178, "layout of SeInstanceParticleAffectorNode");

// SeParticle/Common/SeParticleAffector_Basic.h
static_assert(sizeof(SeDefinitionParticleAffectorBasicNode) == 0x120, "layout of SeDefinitionParticleAffectorBasicNode");
static_assert(offsetof(SeDefinitionParticleAffectorBasicNode, m_forceMode) == 0x110, "layout of SeDefinitionParticleAffectorBasicNode");
static_assert(offsetof(SeDefinitionParticleAffectorBasicNode, m_pad114) == 0x114, "layout of SeDefinitionParticleAffectorBasicNode");

// SeParticle/Common/SeParticleAffector_Basic_Attributes.h
static_assert(sizeof(SeInstanceParticleAffectorBasicNode) == 0x180, "layout of SeInstanceParticleAffectorBasicNode");

// SeParticle/Common/SeParticleAffector_Collision.h
static_assert(sizeof(SeInstanceParticleAffectorTurbulanceNode) == 0x180, "layout of SeInstanceParticleAffectorTurbulanceNode");

// SeParticle/Common/SeParticleAffector_Turbulance.h
static_assert(sizeof(SeDefinitionParticleAffectorTurbulanceNode) == 0x150, "layout of SeDefinitionParticleAffectorTurbulanceNode");
static_assert(offsetof(SeDefinitionParticleAffectorTurbulanceNode, m_magnitude) == 0x110, "layout of SeDefinitionParticleAffectorTurbulanceNode");
static_assert(offsetof(SeDefinitionParticleAffectorTurbulanceNode, m_frequency) == 0x120, "layout of SeDefinitionParticleAffectorTurbulanceNode");
static_assert(offsetof(SeDefinitionParticleAffectorTurbulanceNode, m_speed) == 0x130, "layout of SeDefinitionParticleAffectorTurbulanceNode");
static_assert(offsetof(SeDefinitionParticleAffectorTurbulanceNode, m_offset) == 0x140, "layout of SeDefinitionParticleAffectorTurbulanceNode");

// SeParticle/Common/SeParticleEmitter.h
static_assert(sizeof(SeDefinitionParticleEmitterNode) == 0x1C0, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_timingParams) == 0xD0, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_spawnParams) == 0x100, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_iSpawnRateChannel) == 0x170, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_iSpawnSpeedChannel) == 0x174, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_pad178) == 0x178, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_pad17C) == 0x17C, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_pEmitter) == 0x180, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_style) == 0x188, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_pSystemNode) == 0x190, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_uStyleHash) == 0x198, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_styleName) == 0x19C, "layout of SeDefinitionParticleEmitterNode");
static_assert(offsetof(SeDefinitionParticleEmitterNode, m_pad1BC) == 0x1BC, "layout of SeDefinitionParticleEmitterNode");
static_assert(sizeof(SeInstanceParticleEmitterNode) == 0x210, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_scaleMul) == 0x160, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_colourMul) == 0x170, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_velocityMul) == 0x180, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_fLifeMul) == 0x190, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_fOffsetU) == 0x194, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_fOffsetV) == 0x198, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_pad19C) == 0x19C, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_iSpawnRateChannel) == 0x1A0, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_iSpawnSpeedChannel) == 0x1A4, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_pad1A8) == 0x1A8, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_pad1AC) == 0x1AC, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_pSystemNode) == 0x1B0, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_pEmitter) == 0x1B8, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_previousWorld) == 0x1C0, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_fSpawnRateModifier) == 0x200, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_iSpawnRateFlag) == 0x204, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_unknown208) == 0x208, "layout of SeInstanceParticleEmitterNode");
static_assert(offsetof(SeInstanceParticleEmitterNode, m_fNoiseOffset) == 0x20C, "layout of SeInstanceParticleEmitterNode");

// SeParticle/Common/SeParticleReference.h
static_assert(sizeof(SeInstanceParticleReferenceNode) == 0x1D0, "layout of SeInstanceParticleReferenceNode");
static_assert(offsetof(SeInstanceParticleReferenceNode, m_sceneTask) == 0x160, "layout of SeInstanceParticleReferenceNode");
static_assert(offsetof(SeInstanceParticleReferenceNode, m_flags) == 0x164, "layout of SeInstanceParticleReferenceNode");
static_assert(offsetof(SeInstanceParticleReferenceNode, m_pad168) == 0x168, "layout of SeInstanceParticleReferenceNode");
static_assert(offsetof(SeInstanceParticleReferenceNode, m_pad16C) == 0x16C, "layout of SeInstanceParticleReferenceNode");
static_assert(offsetof(SeInstanceParticleReferenceNode, m_relativeToSystem) == 0x170, "layout of SeInstanceParticleReferenceNode");
static_assert(offsetof(SeInstanceParticleReferenceNode, m_colourAdd) == 0x1B0, "layout of SeInstanceParticleReferenceNode");
static_assert(offsetof(SeInstanceParticleReferenceNode, m_colourMul) == 0x1C0, "layout of SeInstanceParticleReferenceNode");

// SeParticle/Common/SeParticleReference_Attributes.h
static_assert(sizeof(SeDefinitionParticleReferenceNode) == 0x100, "layout of SeDefinitionParticleReferenceNode");
static_assert(offsetof(SeDefinitionParticleReferenceNode, m_referenceSystemName) == 0xD0, "layout of SeDefinitionParticleReferenceNode");
static_assert(offsetof(SeDefinitionParticleReferenceNode, m_referenceSystem) == 0xF0, "layout of SeDefinitionParticleReferenceNode");
static_assert(offsetof(SeDefinitionParticleReferenceNode, m_hash) == 0xF8, "layout of SeDefinitionParticleReferenceNode");
static_assert(offsetof(SeDefinitionParticleReferenceNode, m_padFC) == 0xFC, "layout of SeDefinitionParticleReferenceNode");

// SeParticle/Common/SeParticleStyle.h
static_assert(sizeof(SeDefinitionParticleStyleNode) == 0x280, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_basics) == 0x80, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_params) == 0xD0, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_render) == 0x140, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_cameraOffset) == 0x1A0, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_maxParticlesPerContainer) == 0x1B0, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_affectorSets) == 0x1B4, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_uvRectAsTiles) == 0x1B8, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_uvRectAsTilesDim) == 0x1BC, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_pStyle) == 0x1C0, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_texture) == 0x1C8, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_spawnEventEmitter) == 0x1F4, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_colourRamp) == 0x220, "layout of SeDefinitionParticleStyleNode");
static_assert(offsetof(SeDefinitionParticleStyleNode, m_scaleRamp) == 0x24C, "layout of SeDefinitionParticleStyleNode");

// SeParticle/Common/SeParticleSystem.h
static_assert(sizeof(SeInstanceParticleSystemNode) == 0x1B0, "layout of SeInstanceParticleSystemNode");
static_assert(offsetof(SeInstanceParticleSystemNode, m_pSystem) == 0x160, "layout of SeInstanceParticleSystemNode");
static_assert(offsetof(SeInstanceParticleSystemNode, m_sceneTask) == 0x168, "layout of SeInstanceParticleSystemNode");
static_assert(offsetof(SeInstanceParticleSystemNode, m_layer) == 0x16C, "layout of SeInstanceParticleSystemNode");
static_assert(offsetof(SeInstanceParticleSystemNode, m_colourAdd) == 0x170, "layout of SeInstanceParticleSystemNode");
static_assert(offsetof(SeInstanceParticleSystemNode, m_colourMul) == 0x180, "layout of SeInstanceParticleSystemNode");
static_assert(offsetof(SeInstanceParticleSystemNode, m_drawInfos) == 0x190, "layout of SeInstanceParticleSystemNode");

// SeParticle/Common/SeParticleSystem_Attributes.h
static_assert(sizeof(SeDefinitionParticleSystemNode) == 0xE0, "layout of SeDefinitionParticleSystemNode");
static_assert(offsetof(SeDefinitionParticleSystemNode, m_flags) == 0xD0, "layout of SeDefinitionParticleSystemNode");
static_assert(offsetof(SeDefinitionParticleSystemNode, m_pSystem) == 0xD4, "layout of SeDefinitionParticleSystemNode");
static_assert(offsetof(SeDefinitionParticleSystemNode, m_maxClipSize) == 0xDC, "layout of SeDefinitionParticleSystemNode");

// SeParticle/Common/SeParticleSystemDrawInfo.h
static_assert(sizeof(SeParticleDrawInfoArray) == 0x14, "layout of SeParticleDrawInfoArray");
static_assert(offsetof(SeParticleDrawInfoArray, m_pItems) == 0x0, "layout of SeParticleDrawInfoArray");
static_assert(offsetof(SeParticleDrawInfoArray, m_count) == 0x8, "layout of SeParticleDrawInfoArray");
static_assert(offsetof(SeParticleDrawInfoArray, m_capacity) == 0xC, "layout of SeParticleDrawInfoArray");
static_assert(offsetof(SeParticleDrawInfoArray, m_growBy) == 0x10, "layout of SeParticleDrawInfoArray");

// SePhysics/Common/SeCollisionNode.h
static_assert(sizeof(SeDefinitionCollisionNode) == 0xE0, "layout of SeDefinitionCollisionNode");
static_assert(offsetof(SeDefinitionCollisionNode, m_pResource) == 0xD0, "layout of SeDefinitionCollisionNode");
static_assert(sizeof(SeInstanceCollisionNode) == 0x170, "layout of SeInstanceCollisionNode");
static_assert(offsetof(SeInstanceCollisionNode, m_pBody) == 0x160, "layout of SeInstanceCollisionNode");
static_assert(offsetof(SeInstanceCollisionNode, m_collisionCount) == 0x164, "layout of SeInstanceCollisionNode");
static_assert(offsetof(SeInstanceCollisionNode, m_active) == 0x168, "layout of SeInstanceCollisionNode");
static_assert(offsetof(SeInstanceCollisionNode, m_isDynamic) == 0x16C, "layout of SeInstanceCollisionNode");

// SePostFx/Common/SeFogParameters.h
static_assert(sizeof(SeFogParameters) == 0x30, "layout of SeFogParameters");
static_assert(offsetof(SeFogParameters, m_colour) == 0x0, "layout of SeFogParameters");
static_assert(offsetof(SeFogParameters, m_intensity) == 0x10, "layout of SeFogParameters");
static_assert(offsetof(SeFogParameters, m_enabled) == 0x14, "layout of SeFogParameters");
static_assert(offsetof(SeFogParameters, m_near) == 0x18, "layout of SeFogParameters");
static_assert(offsetof(SeFogParameters, m_far) == 0x1C, "layout of SeFogParameters");
static_assert(offsetof(SeFogParameters, m_density) == 0x20, "layout of SeFogParameters");
static_assert(offsetof(SeFogParameters, m_groundFog) == 0x24, "layout of SeFogParameters");

// SePostFx/Common/SeFogNode.h
static_assert(sizeof(SeFogDefinitionNode) == 0x80, "layout of SeFogDefinitionNode");
static_assert(sizeof(SeFogInstanceNode) == 0xB0, "layout of SeFogInstanceNode");
static_assert(offsetof(SeFogInstanceNode, m_params) == 0x80, "layout of SeFogInstanceNode");

// SePostFx/Common/SeLensFlareNode.h
static_assert(sizeof(SeDefinitionLensFlareNode) == 0x690, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_state) == 0xD0, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_textureName) == 0x600, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_texture) == 0x620, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_textureHash) == 0x628, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_occluderMaxPixels) == 0x62C, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_lastVisibleSamples) == 0x630, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_occluderSize) == 0x634, "layout of SeDefinitionLensFlareNode");
static_assert(offsetof(SeDefinitionLensFlareNode, m_unknown638) == 0x638, "layout of SeDefinitionLensFlareNode");

// SePostFx/Common/SeToneMappingRefNode.h
static_assert(sizeof(SeToneMappingRefDefinitionNode) == 0x80, "layout of SeToneMappingRefDefinitionNode");

// SePostFx/Common/SeToneMappingRefNode_Attributes.h
static_assert(sizeof(SeToneMappingRefInstanceNode) == 0x1C8, "layout of SeToneMappingRefInstanceNode");
static_assert(offsetof(SeToneMappingRefInstanceNode, m_params) == 0x80, "layout of SeToneMappingRefInstanceNode");
static_assert(offsetof(SeToneMappingRefInstanceNode, m_textureName) == 0x1A8, "layout of SeToneMappingRefInstanceNode");

// SePostFx/Common/SeToneMappingRefParams.h
static_assert(sizeof(SeToneMappingRefParams) == 0x128, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_middleGrey) == 0x0, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_bloomScale) == 0x4, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_bloomOffset) == 0x8, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_bloomThreshold) == 0xC, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_bloomSettingA) == 0x10, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_bloomSettingB) == 0x14, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_pWindow) == 0x18, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_adaptFrameTime) == 0x20, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_adaptSpeed) == 0x24, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_motionBlurEnabled) == 0x28, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_motionBlurGameUpdate) == 0x2C, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_curve) == 0x30, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_toe) == 0x40, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_filter) == 0x50, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_grade) == 0x60, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_colourBalance) == 0x70, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_colourOffset) == 0x80, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_colourGrading) == 0x90, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_colourGradingTexture) == 0xA0, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_colourGradingResource) == 0xA8, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_guard) == 0xAC, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_unknownB4) == 0xB4, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_motionBlur) == 0xB8, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_motionBlurScale) == 0xC8, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_ssaoFlags) == 0xD4, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_ssao) == 0xD8, "layout of SeToneMappingRefParams");
static_assert(offsetof(SeToneMappingRefParams, m_ssaoSwitches) == 0x118, "layout of SeToneMappingRefParams");

// SePostFx/Common/SlLensFlareState.h
static_assert(sizeof(SlLensFlareElement) == 0x50, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_uvs) == 0x0, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_u) == 0x0, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_v) == 0x4, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_uSize) == 0x8, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_vSize) == 0xC, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_colour) == 0x10, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_pos) == 0x20, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_scaleMinX) == 0x24, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_scaleMaxX) == 0x28, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_scaleMinY) == 0x2C, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_scaleMaxY) == 0x30, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_alphaMin) == 0x34, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_alphaMax) == 0x38, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_aspectRatio) == 0x3C, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_flags) == 0x40, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_glintScale) == 0x44, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_glintOffset) == 0x48, "layout of SlLensFlareElement");
static_assert(offsetof(SlLensFlareElement, m_debugFill4C) == 0x4C, "layout of SlLensFlareElement");
static_assert(sizeof(SlLensFlareState) == 0x530, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_elements) == 0x0, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_colourMul) == 0x500, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_textureHash) == 0x510, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_brightnessMul) == 0x514, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_stretchAspect) == 0x518, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_aspectRatio) == 0x51C, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_maxLightBrightness) == 0x520, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_scaleMul) == 0x524, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_debugFill528) == 0x528, "layout of SlLensFlareState");
static_assert(offsetof(SlLensFlareState, m_debugFill52C) == 0x52C, "layout of SlLensFlareState");

// SeRender/Common/SeArea.h
static_assert(sizeof(SeDefinitionAreaNode) == 0xE0, "layout of SeDefinitionAreaNode");

// SeRender/Common/SeCamera.h
static_assert(sizeof(SeCameraPlane) == 0x10, "layout of SeCameraPlane");
static_assert(offsetof(SeCameraPlane, m_plane) == 0x0, "layout of SeCameraPlane");
static_assert(sizeof(SeDefinitionCameraNode) == 0xF0, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_fov) == 0xD0, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_aspect) == 0xD4, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_nearPlane) == 0xD8, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_farPlane) == 0xDC, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_width) == 0xE0, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_height) == 0xE4, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_flags) == 0xE8, "layout of SeDefinitionCameraNode");
static_assert(offsetof(SeDefinitionCameraNode, m_padEC) == 0xEC, "layout of SeDefinitionCameraNode");
static_assert(sizeof(SeInstanceCameraNode) == 0x2A0, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_View) == 0x160, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_Projection) == 0x1A0, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_View_Projection) == 0x1E0, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_fov) == 0x220, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_aspect) == 0x224, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_nearPlane) == 0x228, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_farPlane) == 0x22C, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_width) == 0x230, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_height) == 0x234, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_cameraFlags) == 0x238, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_pad23C) == 0x23C, "layout of SeInstanceCameraNode");
static_assert(offsetof(SeInstanceCameraNode, m_frustumPlanes) == 0x240, "layout of SeInstanceCameraNode");
static_assert(sizeof(SeInstanceCameraNode::Flags) == 0x4, "layout of SeInstanceCameraNode::Flags");
static_assert(offsetof(SeInstanceCameraNode::Flags, m_bSeInstanceCameraNodeFlags) == 0x0, "layout of SeInstanceCameraNode::Flags");

// SeRender/Common/SeDecal.h
static_assert(sizeof(SeInstanceEntityDecalsNode) == 0x180, "layout of SeInstanceEntityDecalsNode");

// SeRender/Common/SeDefinitionShadowNode.h
static_assert(sizeof(SeDefinitionShadowNode) == 0xD0, "layout of SeDefinitionShadowNode");

// SeRender/Common/SeEntity.h
static_assert(sizeof(SeDefinitionEntityNode) == 0xE0, "layout of SeDefinitionEntityNode");
static_assert(offsetof(SeDefinitionEntityNode, m_model) == 0xD0, "layout of SeDefinitionEntityNode");
static_assert(sizeof(SeInstanceEntityNode) == 0x180, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_pSceneEntity) == 0x160, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_unknown164) == 0x164, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_unknown168) == 0x168, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_unknown16C) == 0x16C, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_entityFlags) == 0x170, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_sortLayer) == 0x174, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_drawMask) == 0x178, "layout of SeInstanceEntityNode");
static_assert(offsetof(SeInstanceEntityNode, m_pad17C) == 0x17C, "layout of SeInstanceEntityNode");
static_assert(sizeof(SeInstanceEntityNode::Flags) == 0x4, "layout of SeInstanceEntityNode::Flags");
static_assert(offsetof(SeInstanceEntityNode::Flags, m_SeInstanceEntityNodeFlagsStorage) == 0x0, "layout of SeInstanceEntityNode::Flags");

// SeRender/Common/SeEntityShadow.h
static_assert(sizeof(SeDefinitionEntityShadowNode) == 0xE0, "layout of SeDefinitionEntityShadowNode");
static_assert(sizeof(SeInstanceEntityShadowNode) == 0x180, "layout of SeInstanceEntityShadowNode");

// SeRender/Common/SeInstanceAreaNode.h
static_assert(sizeof(SeInstanceAreaNode) == 0x180, "layout of SeInstanceAreaNode");

// SeRender/Common/SeLight.h
static_assert(sizeof(SeDefinitionLightNode) == 0x100, "layout of SeDefinitionLightNode");
static_assert(offsetof(SeDefinitionLightNode, m_lightFlags) == 0xD0, "layout of SeDefinitionLightNode");
static_assert(sizeof(SeInstanceLightNode) == 0x1A0, "layout of SeInstanceLightNode");
static_assert(offsetof(SeInstanceLightNode, m_lightFlags) == 0x160, "layout of SeInstanceLightNode");
static_assert(offsetof(SeInstanceLightNode, m_sceneLight) == 0x190, "layout of SeInstanceLightNode");
static_assert(offsetof(SeInstanceLightNode, m_unknown194) == 0x194, "layout of SeInstanceLightNode");
static_assert(offsetof(SeInstanceLightNode, m_library) == 0x198, "layout of SeInstanceLightNode");
static_assert(offsetof(SeInstanceLightNode, m_group) == 0x19C, "layout of SeInstanceLightNode");

// SeRender/Common/SeLightData.h
static_assert(sizeof(SeLightData) == 0x30, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_lightFlags) == 0x0, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_intensity) == 0x4, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_range) == 0x8, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_falloff) == 0xC, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_colour) == 0x10, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_innerAngle) == 0x20, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_outerAngle) == 0x24, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_libraryType) == 0x28, "layout of SeLightData");
static_assert(offsetof(SeLightData, m_attenuation) == 0x2C, "layout of SeLightData");

// SeRender/Common/SeShadow.h
static_assert(sizeof(SeInstanceShadowNode) == 0x200, "layout of SeInstanceShadowNode");
static_assert(offsetof(SeInstanceShadowNode, m_settings) == 0x160, "layout of SeInstanceShadowNode");

// SeRender/Common/SeShadow_Attributes.h
static_assert(sizeof(SeShadowSettings) == 0xA0, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_uCascadeDimensions) == 0x0, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fManualSplitDistance) == 0x10, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fFilterScale) == 0x20, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_bAutoSplitDistances) == 0x30, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_iNumSplits) == 0x34, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fAutoSplitLambda) == 0x38, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fAutoSplitMaxDist) == 0x3C, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fLightDist) == 0x40, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fBlendFactor) == 0x44, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fBiasOffset) == 0x48, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fBiasScale) == 0x4C, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_pWindow) == 0x50, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_unknown54) == 0x54, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fSoftness) == 0x58, "layout of SeShadowSettings");
static_assert(offsetof(SeShadowSettings, m_fLightMatrix) == 0x60, "layout of SeShadowSettings");

// SeRender/Common/SeSky.h
static_assert(sizeof(SeDefinitionSkyNode) == 0xE0, "layout of SeDefinitionSkyNode");
static_assert(sizeof(SeInstanceSkyNode) == 0x180, "layout of SeInstanceSkyNode");

// SeRender/Common/SeTexture.h
static_assert(sizeof(SeDefinitionTextureNode) == 0x90, "layout of SeDefinitionTextureNode");
static_assert(offsetof(SeDefinitionTextureNode, m_texture) == 0x80, "layout of SeDefinitionTextureNode");
static_assert(offsetof(SeDefinitionTextureNode, m_unknown84) == 0x84, "layout of SeDefinitionTextureNode");
static_assert(offsetof(SeDefinitionTextureNode, m_pad88) == 0x88, "layout of SeDefinitionTextureNode");
static_assert(offsetof(SeDefinitionTextureNode, m_pad8C) == 0x8C, "layout of SeDefinitionTextureNode");

// SeSceneGraph/Common/SeDefinitionFolderNode.h
static_assert(sizeof(SeDefinitionFolderNode) == 0xD0, "layout of SeDefinitionFolderNode");

// SeSceneGraph/Common/SeDefinitionNode.h
static_assert(sizeof(SeDefinitionNode) == 0x80, "layout of SeDefinitionNode");
static_assert(offsetof(SeDefinitionNode, m_instances) == 0x68, "layout of SeDefinitionNode");

// SeSceneGraph/Common/SeGraphNode.h
static_assert(sizeof(SeGraphNode) == 0x68, "layout of SeGraphNode");
static_assert(offsetof(SeGraphNode, m_pParent) == 0x40, "layout of SeGraphNode");
static_assert(offsetof(SeGraphNode, m_pFirstChild) == 0x48, "layout of SeGraphNode");
static_assert(offsetof(SeGraphNode, m_pPrevSibling) == 0x50, "layout of SeGraphNode");
static_assert(offsetof(SeGraphNode, m_pNextSibling) == 0x58, "layout of SeGraphNode");
static_assert(offsetof(SeGraphNode, m_pInitialParent) == 0x60, "layout of SeGraphNode");

// SeSceneGraph/Common/SeInstanceFolderNode.h
static_assert(sizeof(SeInstanceFolderNode) == 0x160, "layout of SeInstanceFolderNode");

// SeSceneGraph/Common/SeInstanceNode.h
static_assert(sizeof(SeInstanceNode) == 0x80, "layout of SeInstanceNode");
static_assert(offsetof(SeInstanceNode, m_pDefinition) == 0x68, "layout of SeInstanceNode");
static_assert(offsetof(SeInstanceNode, m_speed) == 0x70, "layout of SeInstanceNode");
static_assert(offsetof(SeInstanceNode, m_time) == 0x74, "layout of SeInstanceNode");
static_assert(offsetof(SeInstanceNode, m_sgFlags) == 0x78, "layout of SeInstanceNode");
static_assert(offsetof(SeInstanceNode, m_graphFlags) == 0x7C, "layout of SeInstanceNode");

// SeSceneGraph/Common/SeLocator.h
static_assert(sizeof(SeDefinitionLocatorNode) == 0xD0, "layout of SeDefinitionLocatorNode");
static_assert(sizeof(SeInstanceLocatorNode) == 0x160, "layout of SeInstanceLocatorNode");

// SeSceneGraph/Common/SeTransform.h
static_assert(sizeof(SeDefinitionTransformNode) == 0xD0, "layout of SeDefinitionTransformNode");
static_assert(offsetof(SeDefinitionTransformNode, m_matrix) == 0x80, "layout of SeDefinitionTransformNode");
static_assert(offsetof(SeDefinitionTransformNode, m_inheritTransforms) == 0xC0, "layout of SeDefinitionTransformNode");
static_assert(offsetof(SeDefinitionTransformNode, m_transformFlags) == 0xC4, "layout of SeDefinitionTransformNode");
static_assert(sizeof(SeInstanceTransformNode) == 0x160, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_initialMatrix) == 0x80, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_local) == 0xC0, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_world) == 0x100, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_pPreviousWorld) == 0x140, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_unknown144) == 0x144, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_unknown148) == 0x148, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_unknown14C) == 0x14C, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_transformFlags) == 0x150, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_flags) == 0x154, "layout of SeInstanceTransformNode");
static_assert(offsetof(SeInstanceTransformNode, m_pAnimator) == 0x158, "layout of SeInstanceTransformNode");

// SeUtils/Common/SeDefinitionTimelineNode.h
static_assert(sizeof(SeDefinitionTimelineNode) == 0x80, "layout of SeDefinitionTimelineNode");

// SeUtils/Common/SeRamp.h
static_assert(sizeof(SeDefinitionRampNodeVector4) == 0xD0, "layout of SeDefinitionRampNodeVector4");
static_assert(offsetof(SeDefinitionRampNodeVector4, m_ramp) == 0x80, "layout of SeDefinitionRampNodeVector4");

// SeUtils/Common/SeSpline.h
static_assert(sizeof(SeDefinitionSplineNode) == 0xE0, "layout of SeDefinitionSplineNode");
static_assert(offsetof(SeDefinitionSplineNode, m_splineFlags) == 0xD0, "layout of SeDefinitionSplineNode");
static_assert(sizeof(SeInstanceSplineNode) == 0x190, "layout of SeInstanceSplineNode");
static_assert(offsetof(SeInstanceSplineNode, m_frames) == 0x160, "layout of SeInstanceSplineNode");
static_assert(offsetof(SeInstanceSplineNode, m_unknown178) == 0x178, "layout of SeInstanceSplineNode");
static_assert(offsetof(SeInstanceSplineNode, m_splineFlags) == 0x180, "layout of SeInstanceSplineNode");
static_assert(offsetof(SeInstanceSplineNode, m_debugColour) == 0x184, "layout of SeInstanceSplineNode");

// SeUtils/Common/SeTimeLineFlowControlEvents.h
static_assert(sizeof(SeDefinitionTimeLineFlowControlEvent) == 0x98, "layout of SeDefinitionTimeLineFlowControlEvent");
static_assert(offsetof(SeDefinitionTimeLineFlowControlEvent, m_autoLoopCountReset) == 0x90, "layout of SeDefinitionTimeLineFlowControlEvent");
static_assert(offsetof(SeDefinitionTimeLineFlowControlEvent, m_loopCount) == 0x94, "layout of SeDefinitionTimeLineFlowControlEvent");
static_assert(sizeof(SeInstanceTimeLineFlowControlEvent) == 0xA4, "layout of SeInstanceTimeLineFlowControlEvent");
static_assert(offsetof(SeInstanceTimeLineFlowControlEvent, m_loops) == 0xA0, "layout of SeInstanceTimeLineFlowControlEvent");

// SeUtils/Common/SeTimeLineNodes.h
static_assert(sizeof(SeDefinitionTimeLineEventBaseNode) == 0x90, "layout of SeDefinitionTimeLineEventBaseNode");
static_assert(offsetof(SeDefinitionTimeLineEventBaseNode, m_activation) == 0x80, "layout of SeDefinitionTimeLineEventBaseNode");
static_assert(offsetof(SeDefinitionTimeLineEventBaseNode, m_duration) == 0x84, "layout of SeDefinitionTimeLineEventBaseNode");
static_assert(offsetof(SeDefinitionTimeLineEventBaseNode, m_unknown88) == 0x88, "layout of SeDefinitionTimeLineEventBaseNode");
static_assert(sizeof(SeDefinitionTimeLineEventNode) == 0xD0, "layout of SeDefinitionTimeLineEventNode");
static_assert(offsetof(SeDefinitionTimeLineEventNode, m_startMessage) == 0x90, "layout of SeDefinitionTimeLineEventNode");
static_assert(offsetof(SeDefinitionTimeLineEventNode, m_endMessage) == 0xB0, "layout of SeDefinitionTimeLineEventNode");
static_assert(sizeof(SeInstanceTimeLineEventNode) == 0xC0, "layout of SeInstanceTimeLineEventNode");
static_assert(offsetof(SeInstanceTimeLineEventNode, m_startNode) == 0xA0, "layout of SeInstanceTimeLineEventNode");
static_assert(offsetof(SeInstanceTimeLineEventNode, m_startUid) == 0xA8, "layout of SeInstanceTimeLineEventNode");
static_assert(offsetof(SeInstanceTimeLineEventNode, m_endUid) == 0xAC, "layout of SeInstanceTimeLineEventNode");
static_assert(offsetof(SeInstanceTimeLineEventNode, m_endNode) == 0xB0, "layout of SeInstanceTimeLineEventNode");
static_assert(offsetof(SeInstanceTimeLineEventNode, m_unknownB8) == 0xB8, "layout of SeInstanceTimeLineEventNode");
static_assert(offsetof(SeInstanceTimeLineEventNode, m_unknownBC) == 0xBC, "layout of SeInstanceTimeLineEventNode");
static_assert(sizeof(SeInstanceTimeLineEventNodeBase) == 0xA0, "layout of SeInstanceTimeLineEventNodeBase");
static_assert(offsetof(SeInstanceTimeLineEventNodeBase, m_fired) == 0x80, "layout of SeInstanceTimeLineEventNodeBase");
static_assert(offsetof(SeInstanceTimeLineEventNodeBase, m_activation) == 0x84, "layout of SeInstanceTimeLineEventNodeBase");
static_assert(offsetof(SeInstanceTimeLineEventNodeBase, m_duration) == 0x88, "layout of SeInstanceTimeLineEventNodeBase");
static_assert(offsetof(SeInstanceTimeLineEventNodeBase, m_end) == 0x8C, "layout of SeInstanceTimeLineEventNodeBase");
static_assert(offsetof(SeInstanceTimeLineEventNodeBase, m_timeline) == 0x90, "layout of SeInstanceTimeLineEventNodeBase");
static_assert(offsetof(SeInstanceTimeLineEventNodeBase, m_unknown98) == 0x98, "layout of SeInstanceTimeLineEventNodeBase");
static_assert(sizeof(SeInstanceTimelineNode) == 0x90, "layout of SeInstanceTimelineNode");
static_assert(offsetof(SeInstanceTimelineNode, m_endTime) == 0x80, "layout of SeInstanceTimelineNode");
static_assert(offsetof(SeInstanceTimelineNode, m_length) == 0x84, "layout of SeInstanceTimelineNode");
static_assert(offsetof(SeInstanceTimelineNode, m_hideAtEnd) == 0x88, "layout of SeInstanceTimelineNode");
static_assert(offsetof(SeInstanceTimelineNode, m_unknown8C) == 0x8C, "layout of SeInstanceTimelineNode");

// SeUtils/Common/SeTimeLinePerformAction.h
static_assert(sizeof(SeDefinitionTimeLinePerformAction) == 0x90, "layout of SeDefinitionTimeLinePerformAction");
static_assert(sizeof(SeInstanceTimeLinePerformAction) == 0x110, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_startAction) == 0xA0, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_startRecipient) == 0xA4, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_startUid) == 0xAC, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_endAction) == 0xB0, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_endUid) == 0xB4, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_endRecipient) == 0xB8, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_updateAction) == 0xC0, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_bitIndex) == 0xC4, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_unknownC8) == 0xC8, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_unknownCC) == 0xCC, "layout of SeInstanceTimeLinePerformAction");
static_assert(offsetof(SeInstanceTimeLinePerformAction, m_lastRecipientWorld) == 0xD0, "layout of SeInstanceTimeLinePerformAction");

// SeUtils/Common/TimeLineEventMessage.h
static_assert(sizeof(TimeLineEventMessage) == 0x20, "layout of TimeLineEventMessage");
static_assert(offsetof(TimeLineEventMessage, m_destination) == 0x0, "layout of TimeLineEventMessage");
static_assert(offsetof(TimeLineEventMessage, m_message) == 0x4, "layout of TimeLineEventMessage");
static_assert(offsetof(TimeLineEventMessage, m_value) == 0x8, "layout of TimeLineEventMessage");
static_assert(offsetof(TimeLineEventMessage, m_destinationUid) == 0xC, "layout of TimeLineEventMessage");
static_assert(offsetof(TimeLineEventMessage, m_destinationNode) == 0x10, "layout of TimeLineEventMessage");
static_assert(offsetof(TimeLineEventMessage, m_unknown18) == 0x18, "layout of TimeLineEventMessage");

// SeWorkspace/Common/SeProject.h
static_assert(sizeof(SeProject) == 0xC0, "layout of SeProject");
static_assert(offsetof(SeProject, m_files) == 0x80, "layout of SeProject");
static_assert(offsetof(SeProject, m_unknown8C) == 0x8C, "layout of SeProject");
static_assert(offsetof(SeProject, m_definitions) == 0x90, "layout of SeProject");
static_assert(offsetof(SeProject, m_unknown9C) == 0x9C, "layout of SeProject");
static_assert(offsetof(SeProject, m_instances) == 0xA0, "layout of SeProject");
static_assert(offsetof(SeProject, m_unknownAC) == 0xAC, "layout of SeProject");
static_assert(offsetof(SeProject, m_masterProject) == 0xB0, "layout of SeProject");
static_assert(offsetof(SeProject, m_projectFlags) == 0xB4, "layout of SeProject");
static_assert(offsetof(SeProject, m_unknownB8) == 0xB8, "layout of SeProject");

// SeWorkspace/Common/SeProject_Attributes.h
static_assert(sizeof(SeProjectEnd) == 0x80, "layout of SeProjectEnd");

// SeWorkspace/Common/SeWorkspace.h
static_assert(sizeof(SeWorkspace) == 0x90, "layout of SeWorkspace");
static_assert(offsetof(SeWorkspace, m_nodes) == 0x80, "layout of SeWorkspace");
static_assert(offsetof(SeWorkspace, m_unknown8C) == 0x8C, "layout of SeWorkspace");

// SeWorkspace/Common/SeWorkspace_Attributes.h
static_assert(sizeof(SeWorkspaceEnd) == 0x80, "layout of SeWorkspaceEnd");

// SlAnimation/Common/SlAnimation.h
static_assert(sizeof(SlAnimDataSumo) == 0x40, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_magic) == 0x0, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_tablesSize) == 0x4, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_dataSize) == 0x8, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_length) == 0xC, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_frameRate) == 0x10, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_jointCount) == 0x14, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_userFloatCount) == 0x16, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_frameCount) == 0x18, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_blockCount) == 0x1A, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_constRotationCount) == 0x1C, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_constTranslationCount) == 0x1E, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_constScaleCount) == 0x20, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_constFloatCount) == 0x22, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_rotationCount) == 0x24, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_translationCount) == 0x26, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_scaleCount) == 0x28, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_floatCount) == 0x2A, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_types) == 0x2C, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_constValues) == 0x30, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_indices) == 0x38, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_blocks) == 0x3A, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_keyframeOffset) == 0x3C, "layout of SlAnimDataSumo");
static_assert(offsetof(SlAnimDataSumo, m_formats) == 0x3E, "layout of SlAnimDataSumo");
static_assert(sizeof(SlAnimDataSumoBlock) == 0x10, "layout of SlAnimDataSumoBlock");
static_assert(offsetof(SlAnimDataSumoBlock, m_firstFrame) == 0x0, "layout of SlAnimDataSumoBlock");
static_assert(offsetof(SlAnimDataSumoBlock, m_lastFrame) == 0x4, "layout of SlAnimDataSumoBlock");
static_assert(offsetof(SlAnimDataSumoBlock, m_unknown8) == 0x8, "layout of SlAnimDataSumoBlock");
static_assert(offsetof(SlAnimDataSumoBlock, m_dataOffset) == 0xC, "layout of SlAnimDataSumoBlock");
static_assert(sizeof(SlAnimSelfRelative16) == 0x2, "layout of SlAnimSelfRelative16");
static_assert(offsetof(SlAnimSelfRelative16, m_offset) == 0x0, "layout of SlAnimSelfRelative16");
static_assert(sizeof(SlAnimation) == 0x20, "layout of SlAnimation");
static_assert(offsetof(SlAnimation, m_nameHash) == 0x0, "layout of SlAnimation");
static_assert(offsetof(SlAnimation, m_pName) == 0x4, "layout of SlAnimation");
static_assert(offsetof(SlAnimation, m_refCount) == 0x8, "layout of SlAnimation");
static_assert(offsetof(SlAnimation, m_pHeader) == 0xC, "layout of SlAnimation");
static_assert(offsetof(SlAnimation, m_pSkeleton) == 0x10, "layout of SlAnimation");
static_assert(offsetof(SlAnimation, m_unknown14) == 0x14, "layout of SlAnimation");

// SlAnimation/Common/SlAnimCompletion.h
static_assert(sizeof(SlAnimCompletion) == 0x4, "layout of SlAnimCompletion");
static_assert(offsetof(SlAnimCompletion, m_state) == 0x0, "layout of SlAnimCompletion");

// SlCore/Common/SeWeakPtr.h
static_assert(sizeof(SeWeakPtr<NavRacingLineTracker>) == 0x8, "layout of SeWeakPtr<NavRacingLineTracker>");
static_assert(sizeof(SeWeakPtr<PickupBehaviour>) == 0x8, "layout of SeWeakPtr<PickupBehaviour>");
static_assert(sizeof(SeWeakPtr<Racer>) == 0x8, "layout of SeWeakPtr<Racer>");
static_assert(sizeof(SeWeakPtr<SeAnimatorStreamArray>) == 0x8, "layout of SeWeakPtr<SeAnimatorStreamArray>");
static_assert(sizeof(SeWeakPtr<SeAudio_WwisePairArray<SeAudio_Wwise_EnvironmentPatron>>) == 0x8, "layout of SeWeakPtr<SeAudio_WwisePairArray<SeAudio_Wwise_EnvironmentPatron>>");
static_assert(sizeof(SeWeakPtr<SeAudio_Wwise_Environment_Object>) == 0x8, "layout of SeWeakPtr<SeAudio_Wwise_Environment_Object>");
static_assert(sizeof(SeWeakPtr<SeDefinitionNode>) == 0x8, "layout of SeWeakPtr<SeDefinitionNode>");
static_assert(sizeof(SeWeakPtr<SeExtraData>) == 0x8, "layout of SeWeakPtr<SeExtraData>");
static_assert(sizeof(SeWeakPtr<SeGraphNode>) == 0x8, "layout of SeWeakPtr<SeGraphNode>");
static_assert(sizeof(SeWeakPtr<SeParticleSystemDrawInfo>) == 0x8, "layout of SeWeakPtr<SeParticleSystemDrawInfo>");
static_assert(sizeof(SeWeakPtr<SeWindowNode>) == 0x8, "layout of SeWeakPtr<SeWindowNode>");
static_assert(sizeof(SeWeakPtr<SlAudio_WwiseCallBackObject>) == 0x8, "layout of SeWeakPtr<SlAudio_WwiseCallBackObject>");
static_assert(sizeof(SeWeakPtr<SlCollShape>) == 0x8, "layout of SeWeakPtr<SlCollShape>");
static_assert(sizeof(SeWeakPtr<SlCollShapeBox>) == 0x8, "layout of SeWeakPtr<SlCollShapeBox>");
static_assert(sizeof(SeWeakPtr<SlCollisionPhantom>) == 0x8, "layout of SeWeakPtr<SlCollisionPhantom>");
static_assert(sizeof(SeWeakPtr<SlDefinitionParticleAffector>) == 0x8, "layout of SeWeakPtr<SlDefinitionParticleAffector>");
static_assert(sizeof(SeWeakPtr<SlDefinitionParticleEmitter>) == 0x8, "layout of SeWeakPtr<SlDefinitionParticleEmitter>");
static_assert(sizeof(SeWeakPtr<SlDefinitionParticleSystem>) == 0x8, "layout of SeWeakPtr<SlDefinitionParticleSystem>");
static_assert(sizeof(SeWeakPtr<SlInstanceParticleAffector>) == 0x8, "layout of SeWeakPtr<SlInstanceParticleAffector>");
static_assert(sizeof(SeWeakPtr<SlInstanceParticleEmitter>) == 0x8, "layout of SeWeakPtr<SlInstanceParticleEmitter>");
static_assert(sizeof(SeWeakPtr<SlInstanceParticleSystem>) == 0x8, "layout of SeWeakPtr<SlInstanceParticleSystem>");
static_assert(sizeof(SeWeakPtr<SlParticleStyle>) == 0x8, "layout of SeWeakPtr<SlParticleStyle>");
static_assert(sizeof(SeWeakPtr<SlResourceCollision>) == 0x8, "layout of SeWeakPtr<SlResourceCollision>");
static_assert(sizeof(SeWeakPtr<SlSimdMath::SlMatrix4>) == 0x8, "layout of SeWeakPtr<SlSimdMath::SlMatrix4>");
static_assert(sizeof(SeWeakPtr<SlSimdMath::SlSimdFloat>) == 0x8, "layout of SeWeakPtr<SlSimdMath::SlSimdFloat>");
static_assert(sizeof(SeWeakPtr<SlSimdMath::SlVector4>) == 0x8, "layout of SeWeakPtr<SlSimdMath::SlVector4>");
static_assert(sizeof(SeWeakPtr<SlTexture>) == 0x8, "layout of SeWeakPtr<SlTexture>");
static_assert(sizeof(SeWeakPtr<StateMachine>) == 0x8, "layout of SeWeakPtr<StateMachine>");
static_assert(sizeof(SeWeakPtr<Traffic>) == 0x8, "layout of SeWeakPtr<Traffic>");
static_assert(sizeof(SeWeakPtr<TriggerPhantomDefinitionNode*>) == 0x8, "layout of SeWeakPtr<TriggerPhantomDefinitionNode*>");
static_assert(sizeof(SeWeakPtr<TriggerPhantomInstanceNode>) == 0x8, "layout of SeWeakPtr<TriggerPhantomInstanceNode>");
static_assert(sizeof(SeWeakPtr<WeaponPodInstanceNode>) == 0x8, "layout of SeWeakPtr<WeaponPodInstanceNode>");
static_assert(sizeof(SeWeakPtr<char>) == 0x8, "layout of SeWeakPtr<char>");
static_assert(sizeof(SeWeakPtr<unsigned char>) == 0x8, "layout of SeWeakPtr<unsigned char>");

// SlCore/Common/SlColourf.h
static_assert(sizeof(SlColourf<0,1,2,3>) == 0x10, "layout of SlColourf<0,1,2,3>");

// SlCore/Common/SlStringT.h
static_assert(sizeof(SlStringT<char>) == 0x20, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_pData) == 0x0, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_pBytes) == 0x0, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_unknown4) == 0x4, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_uHash) == 0x8, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_uLength) == 0xC, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_uCapacity) == 0x10, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_bNotOwned) == 0x14, "layout of SlStringT<char>");
static_assert(offsetof(SlStringT<char>, m_uSpare) == 0x18, "layout of SlStringT<char>");

// SlMaths/Common/SlMatrix4.h
static_assert(sizeof(SlSimdMath::SlMatrix4) == 0x40, "layout of SlSimdMath::SlMatrix4");
static_assert(offsetof(SlSimdMath::SlMatrix4, row) == 0x0, "layout of SlSimdMath::SlMatrix4");

// SlMaths/Common/SlSimd.h
static_assert(sizeof(SlSimdMath::SlMatrix4A) == 0x40, "layout of SlSimdMath::SlMatrix4A");
static_assert(offsetof(SlSimdMath::SlMatrix4A, r0) == 0x0, "layout of SlSimdMath::SlMatrix4A");
static_assert(offsetof(SlSimdMath::SlMatrix4A, r1) == 0x10, "layout of SlSimdMath::SlMatrix4A");
static_assert(offsetof(SlSimdMath::SlMatrix4A, r2) == 0x20, "layout of SlSimdMath::SlMatrix4A");
static_assert(offsetof(SlSimdMath::SlMatrix4A, r3) == 0x30, "layout of SlSimdMath::SlMatrix4A");

// SlMaths/Common/SlSimdFloat.h
static_assert(sizeof(SlSimdMath::SlSimdFloat) == 0x10, "layout of SlSimdMath::SlSimdFloat");
static_assert(offsetof(SlSimdMath::SlSimdFloat, m_value) == 0x0, "layout of SlSimdMath::SlSimdFloat");
static_assert(offsetof(SlSimdMath::SlSimdFloat, x) == 0x0, "layout of SlSimdMath::SlSimdFloat");
static_assert(offsetof(SlSimdMath::SlSimdFloat, y) == 0x4, "layout of SlSimdMath::SlSimdFloat");
static_assert(offsetof(SlSimdMath::SlSimdFloat, z) == 0x8, "layout of SlSimdMath::SlSimdFloat");
static_assert(offsetof(SlSimdMath::SlSimdFloat, w) == 0xC, "layout of SlSimdMath::SlSimdFloat");

// SlModel/Common/SlModel.h
static_assert(sizeof(SlMeshCullNode) == 0x2C, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_centre) == 0x0, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_extent) == 0xC, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_startIndex) == 0x18, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_indexCount) == 0x1C, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_minVertex) == 0x20, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_numVertices) == 0x24, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_left) == 0x28, "layout of SlMeshCullNode");
static_assert(offsetof(SlMeshCullNode, m_right) == 0x2A, "layout of SlMeshCullNode");
static_assert(sizeof(SlMeshCullTree) == 0x38, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_unknown0) == 0x0, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_instanced) == 0x2, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_unknown4) == 0x4, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_firstVertex) == 0x8, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_baseIndex) == 0xC, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_drawWhole) == 0x10, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pNodes) == 0x14, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pDeclaration) == 0x18, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pStream0) == 0x1C, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pFrameStream) == 0x20, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pStream2) == 0x24, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pIndexStream) == 0x28, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pSkinWeights) == 0x2C, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pSkinIndices) == 0x30, "layout of SlMeshCullTree");
static_assert(offsetof(SlMeshCullTree, m_pMorphData) == 0x34, "layout of SlMeshCullTree");
static_assert(sizeof(SlModel) == 0x60, "layout of SlModel");
static_assert(offsetof(SlModel, m_pResource) == 0xC, "layout of SlModel");
static_assert(offsetof(SlModel, m_centre) == 0x10, "layout of SlModel");
static_assert(offsetof(SlModel, m_boxCentre) == 0x20, "layout of SlModel");
static_assert(offsetof(SlModel, m_boxExtent) == 0x30, "layout of SlModel");
static_assert(offsetof(SlModel, m_materialCount) == 0x40, "layout of SlModel");
static_assert(offsetof(SlModel, m_pMaterials) == 0x44, "layout of SlModel");
static_assert(offsetof(SlModel, m_pBones) == 0x48, "layout of SlModel");
static_assert(offsetof(SlModel, m_pBoneFloats) == 0x4C, "layout of SlModel");
static_assert(offsetof(SlModel, m_frame) == 0x50, "layout of SlModel");
static_assert(offsetof(SlModel, m_workAreaSize) == 0x54, "layout of SlModel");
static_assert(offsetof(SlModel, m_pWorkArea) == 0x58, "layout of SlModel");
static_assert(offsetof(SlModel, m_platform) == 0x5C, "layout of SlModel");
static_assert(sizeof(SlModel_Platform) == 0x4, "layout of SlModel_Platform");
static_assert(offsetof(SlModel_Platform, m_pModel) == 0x0, "layout of SlModel_Platform");
static_assert(sizeof(SlMorphData) == 0xC, "layout of SlMorphData");
static_assert(offsetof(SlMorphData, m_numTargets) == 0x0, "layout of SlMorphData");
static_assert(offsetof(SlMorphData, m_componentCounts) == 0x4, "layout of SlMorphData");
static_assert(offsetof(SlMorphData, m_tables) == 0x8, "layout of SlMorphData");

// SlModel/Common/SlModelResource.h
static_assert(sizeof(SlModelCullSphere) == 0x30, "layout of SlModelCullSphere");
static_assert(offsetof(SlModelCullSphere, m_sphere) == 0x0, "layout of SlModelCullSphere");
static_assert(offsetof(SlModelCullSphere, m_boxCentre) == 0x10, "layout of SlModelCullSphere");
static_assert(offsetof(SlModelCullSphere, m_boxExtent) == 0x20, "layout of SlModelCullSphere");
static_assert(sizeof(SlModelResource) == 0x60, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_pSkeleton) == 0xC, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_passFlags) == 0x10, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_boneCount) == 0x14, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_pBindMatrices) == 0x18, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_userFloatCount) == 0x1C, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_pBindFloats) == 0x20, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_meshCount) == 0x24, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_pMeshes) == 0x28, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_pCommands) == 0x2C, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_cullSphereCount) == 0x30, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_pCullSpheres) == 0x34, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_centreBone) == 0x38, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_boundsBone) == 0x3C, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_rootBone) == 0x40, "layout of SlModelResource");
static_assert(offsetof(SlModelResource, m_platform) == 0x44, "layout of SlModelResource");
static_assert(sizeof(SlModelResource_Platform) == 0x1C, "layout of SlModelResource_Platform");
static_assert(offsetof(SlModelResource_Platform, m_pResource) == 0x0, "layout of SlModelResource_Platform");
static_assert(offsetof(SlModelResource_Platform, m_numVertexStreams) == 0x4, "layout of SlModelResource_Platform");
static_assert(offsetof(SlModelResource_Platform, m_pVertexStreams) == 0x8, "layout of SlModelResource_Platform");
static_assert(offsetof(SlModelResource_Platform, m_numDeclarations) == 0xC, "layout of SlModelResource_Platform");
static_assert(offsetof(SlModelResource_Platform, m_pDeclarations) == 0x10, "layout of SlModelResource_Platform");
static_assert(offsetof(SlModelResource_Platform, m_pIndexStream) == 0x14, "layout of SlModelResource_Platform");
static_assert(offsetof(SlModelResource_Platform, m_pIndexStream2) == 0x18, "layout of SlModelResource_Platform");

// SlModel/Common/SlPvsData.h
static_assert(sizeof(SlPvsData) == 0x2C, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_nameHash) == 0x0, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_pName) == 0x4, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_refCount) == 0x8, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_pTree) == 0xC, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_volumeCount) == 0x10, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_pVolumeTransforms) == 0x14, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_visibilityOff) == 0x18, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_objectCount) == 0x1C, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_pObjectTransforms) == 0x20, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_wordsPerVolume) == 0x24, "layout of SlPvsData");
static_assert(offsetof(SlPvsData, m_pVisibilityBits) == 0x28, "layout of SlPvsData");

// SlModel/Common/SlPvsTypes.h
static_assert(sizeof(SlPvsTreeNode) == 0xC, "layout of SlPvsTreeNode");
static_assert(offsetof(SlPvsTreeNode, m_split) == 0x0, "layout of SlPvsTreeNode");
static_assert(offsetof(SlPvsTreeNode, m_low) == 0x4, "layout of SlPvsTreeNode");
static_assert(offsetof(SlPvsTreeNode, m_high) == 0x6, "layout of SlPvsTreeNode");
static_assert(offsetof(SlPvsTreeNode, m_pVolumes) == 0x8, "layout of SlPvsTreeNode");

// SlParticle/Common/SlInterlockedS32.h
static_assert(sizeof(SlInterlockedS32) == 0x4, "layout of SlInterlockedS32");
static_assert(offsetof(SlInterlockedS32, m_value) == 0x0, "layout of SlInterlockedS32");

// SlParticle/Common/SlParticleAffectorClasses.h
static_assert(sizeof(SlParticleAffectorTuning) == 0x20, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_strength) == 0x0, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_noiseAmplitude) == 0x4, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_noiseSpeed) == 0x8, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_falloff) == 0xC, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_falloffExponent) == 0x10, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_range) == 0x14, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_unknown18) == 0x18, "layout of SlParticleAffectorTuning");
static_assert(offsetof(SlParticleAffectorTuning, m_pad1C) == 0x1C, "layout of SlParticleAffectorTuning");

// SlParticle/Common/SlParticleEmitterParams.h
static_assert(sizeof(SlParticleEmitterSpawnParams) == 0x70, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_positionAngle) == 0x0, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_positionAngleRandom) == 0x10, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_velocitySpin) == 0x20, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_velocitySpinRandom) == 0x30, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_shape) == 0x40, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_flags) == 0x44, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_flagBits) == 0x44, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_radiusA) == 0x48, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_radiusB) == 0x4C, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_radialStart) == 0x50, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_radialSize) == 0x54, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_polarStart) == 0x58, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_polarSize) == 0x5C, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_emitterVelocityMul) == 0x60, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_offsetU) == 0x64, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_offsetV) == 0x68, "layout of SlParticleEmitterSpawnParams");
static_assert(offsetof(SlParticleEmitterSpawnParams, m_debugFill) == 0x6C, "layout of SlParticleEmitterSpawnParams");
static_assert(sizeof(SlParticleEmitterTimingParams) == 0x30, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_uiFlags) == 0x0, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fSpawnRate) == 0x4, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fSpawnDuration) == 0x8, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fSpawnDurationRandom) == 0xC, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_iNumSpawns) == 0x10, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fSpawnDelay) == 0x14, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fSpawnDelayRandom) == 0x18, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fInitialDelay) == 0x1C, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fInitialDelayRandom) == 0x20, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fPPM) == 0x24, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fSpawnRateNoiseAdd) == 0x28, "layout of SlParticleEmitterTimingParams");
static_assert(offsetof(SlParticleEmitterTimingParams, m_fSpawnRateNoiseSpeed) == 0x2C, "layout of SlParticleEmitterTimingParams");

// SlParticle/Common/SlParticleSpawnFlags.h
static_assert(sizeof(SlParticleSpawnFlagBits) == 0x4, "layout of SlParticleSpawnFlagBits");

// SlParticle/Common/SlParticleStyleTypes.h
static_assert(sizeof(SeParticleNodeRef) == 0x2C, "layout of SeParticleNodeRef");
static_assert(offsetof(SeParticleNodeRef, m_node) == 0x0, "layout of SeParticleNodeRef");
static_assert(offsetof(SeParticleNodeRef, m_hash) == 0x8, "layout of SeParticleNodeRef");
static_assert(offsetof(SeParticleNodeRef, m_name) == 0xC, "layout of SeParticleNodeRef");
static_assert(sizeof(SeParticleStyleUserData) == 0x60, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_texture) == 0x0, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_userDataFlags) == 0x8, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_userData) == 0x8, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_velStretchMax) == 0xC, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_colourAdd) == 0x10, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_colourMul) == 0x20, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_screenRGBScX) == 0x30, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_screenRGBScY) == 0x34, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_softParticlesOffset) == 0x38, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_softParticlesMultiply) == 0x3C, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_clipNearStart) == 0x40, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_clipNearDist) == 0x44, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_clipFarStart) == 0x48, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_clipFarDist) == 0x4C, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_particleRefractionMul) == 0x50, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_lightAmbientMul) == 0x54, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_lightMul) == 0x58, "layout of SeParticleStyleUserData");
static_assert(offsetof(SeParticleStyleUserData, m_maxClipSize) == 0x5C, "layout of SeParticleStyleUserData");
static_assert(sizeof(SlParticleStyleBasics) == 0x50, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_scale) == 0x0, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_scaleRandom) == 0x10, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_colour) == 0x20, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_colourRandom) == 0x30, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_lifetime) == 0x40, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_lifetimeRandom) == 0x44, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_lockFlags) == 0x48, "layout of SlParticleStyleBasics");
static_assert(offsetof(SlParticleStyleBasics, m_pad4C) == 0x4C, "layout of SlParticleStyleBasics");
static_assert(sizeof(SlParticleStyleParams) == 0x70, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_uvTilesRect) == 0x0, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_uvMode) == 0x10, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_tileAnimStart) == 0x14, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_tileAnimDuration) == 0x18, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaMode) == 0x1C, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaFadeStart) == 0x20, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaFadeDuration) == 0x24, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaFadeValA) == 0x28, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaFadeValB) == 0x2C, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleMode) == 0x30, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleFadeStart) == 0x34, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleFadeDuration) == 0x38, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleFadeValA) == 0x3C, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleFadeValB) == 0x40, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_acceleration) == 0x44, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scalePerSecond) == 0x48, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_flags) == 0x4C, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaNoiseBase) == 0x50, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaNoiseRange) == 0x54, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_alphaNoiseSpeed) == 0x58, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleNoiseBase) == 0x5C, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleNoiseRange) == 0x60, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_scaleNoiseSpeed) == 0x64, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_rotOffsetX) == 0x68, "layout of SlParticleStyleParams");
static_assert(offsetof(SlParticleStyleParams, m_rotOffsetY) == 0x6C, "layout of SlParticleStyleParams");

// SlPhysics/Common/Camera/SlCameraPerlinNoise.h
static_assert(sizeof(SlCameraShakePerlinNoiseDef) == 0x18, "layout of SlCameraShakePerlinNoiseDef");
static_assert(offsetof(SlCameraShakePerlinNoiseDef, m_fYawScale) == 0x0, "layout of SlCameraShakePerlinNoiseDef");
static_assert(offsetof(SlCameraShakePerlinNoiseDef, m_fPitchScale) == 0x4, "layout of SlCameraShakePerlinNoiseDef");
static_assert(offsetof(SlCameraShakePerlinNoiseDef, m_fRollScale) == 0x8, "layout of SlCameraShakePerlinNoiseDef");
static_assert(offsetof(SlCameraShakePerlinNoiseDef, m_fPerlinPersistence) == 0xC, "layout of SlCameraShakePerlinNoiseDef");
static_assert(offsetof(SlCameraShakePerlinNoiseDef, m_uPerlinOctaves) == 0x10, "layout of SlCameraShakePerlinNoiseDef");
static_assert(offsetof(SlCameraShakePerlinNoiseDef, m_fSmooth) == 0x14, "layout of SlCameraShakePerlinNoiseDef");

// SlPhysics/Common/Camera/SlCameraSaveLoad.h
static_assert(sizeof(SlCameraComponentImpactDef) == 0x48, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_bEnabled) == 0x0, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fImpactStiffnessIn) == 0x4, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fImpactDampingIn) == 0x8, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fImpactStiffnessOut) == 0xC, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fImpactDampingOut) == 0x10, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fImpactMaxSpringSpeed) == 0x14, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fImpactMinSpringSpeed) == 0x18, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_shakePerlin) == 0x1C, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fShakeDecayRate) == 0x34, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fShakeFadeOnDuration) == 0x38, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fShakeRate) == 0x3C, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fImpactMaxAngle) == 0x40, "layout of SlCameraComponentImpactDef");
static_assert(offsetof(SlCameraComponentImpactDef, m_fShakeSpeedDiffForMax) == 0x44, "layout of SlCameraComponentImpactDef");

// SlPhysics/Common/Shared/SlResourceMesh.h
static_assert(sizeof(SlResourceMesh) == 0x10, "layout of SlResourceMesh");
static_assert(offsetof(SlResourceMesh, m_materialCount) == 0x0, "layout of SlResourceMesh");
static_assert(offsetof(SlResourceMesh, m_ppMaterials) == 0x4, "layout of SlResourceMesh");
static_assert(offsetof(SlResourceMesh, m_sectionCount) == 0x8, "layout of SlResourceMesh");
static_assert(offsetof(SlResourceMesh, m_ppSections) == 0xC, "layout of SlResourceMesh");
static_assert(sizeof(SlResourceMeshCell) == 0x10, "layout of SlResourceMeshCell");
static_assert(offsetof(SlResourceMeshCell, m_count) == 0x0, "layout of SlResourceMeshCell");
static_assert(offsetof(SlResourceMeshCell, m_x) == 0x0, "layout of SlResourceMeshCell");
static_assert(offsetof(SlResourceMeshCell, m_y) == 0x4, "layout of SlResourceMeshCell");
static_assert(offsetof(SlResourceMeshCell, m_z) == 0x8, "layout of SlResourceMeshCell");
static_assert(offsetof(SlResourceMeshCell, m_w) == 0xC, "layout of SlResourceMeshCell");
static_assert(sizeof(SlResourceMeshCompactNode) == 0x24, "layout of SlResourceMeshCompactNode");
static_assert(offsetof(SlResourceMeshCompactNode, m_bounds) == 0x0, "layout of SlResourceMeshCompactNode");
static_assert(offsetof(SlResourceMeshCompactNode, m_left) == 0x18, "layout of SlResourceMeshCompactNode");
static_assert(offsetof(SlResourceMeshCompactNode, m_right) == 0x1A, "layout of SlResourceMeshCompactNode");
static_assert(offsetof(SlResourceMeshCompactNode, m_leaf) == 0x1C, "layout of SlResourceMeshCompactNode");
static_assert(offsetof(SlResourceMeshCompactNode, m_mask) == 0x20, "layout of SlResourceMeshCompactNode");
static_assert(sizeof(SlCollisionResourceLeafNode) == 0xC, "layout of SlCollisionResourceLeafNode");
static_assert(offsetof(SlCollisionResourceLeafNode, m_triangleCount) == 0x0, "layout of SlCollisionResourceLeafNode");
static_assert(offsetof(SlCollisionResourceLeafNode, m_pStrips) == 0x4, "layout of SlCollisionResourceLeafNode");
static_assert(offsetof(SlCollisionResourceLeafNode, m_pTriangle) == 0x4, "layout of SlCollisionResourceLeafNode");
static_assert(offsetof(SlCollisionResourceLeafNode, m_leafData) == 0x8, "layout of SlCollisionResourceLeafNode");
static_assert(sizeof(SlCollisionMaterial) == 0x10, "layout of SlCollisionMaterial");
static_assert(offsetof(SlCollisionMaterial, m_collisionMaterial) == 0x0, "layout of SlCollisionMaterial");
static_assert(offsetof(SlCollisionMaterial, m_surfaceType) == 0x4, "layout of SlCollisionMaterial");
static_assert(offsetof(SlCollisionMaterial, m_unknown8) == 0x8, "layout of SlCollisionMaterial");
static_assert(offsetof(SlCollisionMaterial, m_pName) == 0xC, "layout of SlCollisionMaterial");
static_assert(sizeof(SlResourceMeshNode) == 0x30, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_centre) == 0x0, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_half) == 0x10, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_left) == 0x20, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_right) == 0x24, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_leaf) == 0x28, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_mask) == 0x2C, "layout of SlResourceMeshNode");
static_assert(sizeof(SlResourceMeshSection) == 0x18, "layout of SlResourceMeshSection");
static_assert(offsetof(SlResourceMeshSection, m_kind) == 0x0, "layout of SlResourceMeshSection");
static_assert(offsetof(SlResourceMeshSection, _unknown4) == 0x4, "layout of SlResourceMeshSection");
static_assert(offsetof(SlResourceMeshSection, m_nodeCount) == 0x8, "layout of SlResourceMeshSection");
static_assert(offsetof(SlResourceMeshSection, m_pNodes) == 0xC, "layout of SlResourceMeshSection");
static_assert(offsetof(SlResourceMeshSection, m_pCompactNodes) == 0xC, "layout of SlResourceMeshSection");
static_assert(offsetof(SlResourceMeshSection, _unknown10) == 0x10, "layout of SlResourceMeshSection");
static_assert(offsetof(SlResourceMeshSection, m_pLeaves) == 0x14, "layout of SlResourceMeshSection");
static_assert(sizeof(SlResourceMeshStrips) == 0x8, "layout of SlResourceMeshStrips");
static_assert(offsetof(SlResourceMeshStrips, m_pCells) == 0x0, "layout of SlResourceMeshStrips");
static_assert(offsetof(SlResourceMeshStrips, m_pWords) == 0x0, "layout of SlResourceMeshStrips");
static_assert(offsetof(SlResourceMeshStrips, m_pMaterials) == 0x4, "layout of SlResourceMeshStrips");
static_assert(sizeof(SlResourceMeshDataSingleTriangleFloat) == 0x28, "layout of SlResourceMeshDataSingleTriangleFloat");
static_assert(offsetof(SlResourceMeshDataSingleTriangleFloat, m_vertices) == 0x0, "layout of SlResourceMeshDataSingleTriangleFloat");
static_assert(offsetof(SlResourceMeshDataSingleTriangleFloat, m_material) == 0x24, "layout of SlResourceMeshDataSingleTriangleFloat");
static_assert(sizeof(SlResourceMeshWord) == 0x4, "layout of SlResourceMeshWord");
static_assert(offsetof(SlResourceMeshWord, m_count) == 0x0, "layout of SlResourceMeshWord");
static_assert(offsetof(SlResourceMeshWord, m_value) == 0x0, "layout of SlResourceMeshWord");

// SlPhysics/Common/SlBaseClass.h
static_assert(sizeof(SlBaseClass) == 0x4, "layout of SlBaseClass");
static_assert(sizeof(SlEnsureVTableAtZeroOffset) == 0x4, "layout of SlEnsureVTableAtZeroOffset");

// SlPhysics/Common/SlCollisionListener.h
static_assert(sizeof(SlCollisionListener) == 0x8, "layout of SlCollisionListener");
static_assert(offsetof(SlCollisionListener, m_unknown4) == 0x4, "layout of SlCollisionListener");

// SlPhysics/Common/SlResourceCollision.h
static_assert(sizeof(SlCollisionBoxDesc) == 0xC, "layout of SlCollisionBoxDesc");
static_assert(offsetof(SlCollisionBoxDesc, m_halfExtents) == 0x0, "layout of SlCollisionBoxDesc");
static_assert(sizeof(SlCollisionCylinderDesc) == 0x8, "layout of SlCollisionCylinderDesc");
static_assert(offsetof(SlCollisionCylinderDesc, m_halfHeight) == 0x0, "layout of SlCollisionCylinderDesc");
static_assert(offsetof(SlCollisionCylinderDesc, m_radius) == 0x4, "layout of SlCollisionCylinderDesc");
static_assert(sizeof(SlCollisionGroupDesc) == 0x10, "layout of SlCollisionGroupDesc");
static_assert(offsetof(SlCollisionGroupDesc, m_count) == 0x0, "layout of SlCollisionGroupDesc");
static_assert(offsetof(SlCollisionGroupDesc, m_pTransforms) == 0x4, "layout of SlCollisionGroupDesc");
static_assert(offsetof(SlCollisionGroupDesc, m_pTypes) == 0x8, "layout of SlCollisionGroupDesc");
static_assert(offsetof(SlCollisionGroupDesc, m_pShapes) == 0xC, "layout of SlCollisionGroupDesc");
static_assert(sizeof(SlCollisionSphereDesc) == 0x4, "layout of SlCollisionSphereDesc");
static_assert(offsetof(SlCollisionSphereDesc, m_radius) == 0x0, "layout of SlCollisionSphereDesc");
static_assert(sizeof(SlResourceCollision) == 0x20, "layout of SlResourceCollision");
static_assert(offsetof(SlResourceCollision, m_header) == 0x0, "layout of SlResourceCollision");
static_assert(offsetof(SlResourceCollision, m_pName) == 0x14, "layout of SlResourceCollision");
static_assert(offsetof(SlResourceCollision, m_shapeType) == 0x18, "layout of SlResourceCollision");
static_assert(offsetof(SlResourceCollision, m_pShapeData) == 0x1C, "layout of SlResourceCollision");

// SlRender/Common/SlConstantBuffer.h
static_assert(sizeof(SlConstantBuffer) == 0x30, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_desc) == 0xC, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_slot) == 0x14, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_size) == 0x18, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_locked) == 0x1C, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_pData) == 0x20, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_platform) == 0x24, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_register) == 0x28, "layout of SlConstantBuffer");
static_assert(offsetof(SlConstantBuffer, m_pRegisters) == 0x2C, "layout of SlConstantBuffer");
static_assert(sizeof(SlConstantBufferDesc) == 0x20, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_pMembers) == 0x0, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_pNames) == 0x4, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_pRegisters) == 0x8, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_pNameHashes) == 0xC, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_count) == 0x10, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_dataSize) == 0x12, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_unknown14) == 0x14, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_unknown18) == 0x18, "layout of SlConstantBufferDesc");
static_assert(offsetof(SlConstantBufferDesc, m_unknown1C) == 0x1C, "layout of SlConstantBufferDesc");
static_assert(sizeof(SlConstantBufferDescChunk) == 0x40, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_nameHash) == 0x0, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_pName) == 0x4, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_refCount) == 0x8, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_unknownC) == 0xC, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_descCount) == 0xD, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_pMembers) == 0x10, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_unknown14) == 0x14, "layout of SlConstantBufferDescChunk");
static_assert(offsetof(SlConstantBufferDescChunk, m_descs) == 0x20, "layout of SlConstantBufferDescChunk");
static_assert(sizeof(SlConstantBufferDescRef) == 0x8, "layout of SlConstantBufferDescRef");
static_assert(offsetof(SlConstantBufferDescRef, m_chunk) == 0x0, "layout of SlConstantBufferDescRef");
static_assert(offsetof(SlConstantBufferDescRef, m_pDesc) == 0x4, "layout of SlConstantBufferDescRef");
static_assert(sizeof(SlConstantBuffer_Platform) == 0x4, "layout of SlConstantBuffer_Platform");
static_assert(offsetof(SlConstantBuffer_Platform, m_pBuffer) == 0x0, "layout of SlConstantBuffer_Platform");
static_assert(sizeof(SlConstantRegisterRange) == 0xC, "layout of SlConstantRegisterRange");
static_assert(offsetof(SlConstantRegisterRange, m_offset) == 0x0, "layout of SlConstantRegisterRange");
static_assert(offsetof(SlConstantRegisterRange, m_register) == 0x4, "layout of SlConstantRegisterRange");
static_assert(offsetof(SlConstantRegisterRange, m_count) == 0x8, "layout of SlConstantRegisterRange");
static_assert(sizeof(SlConstantRegisterTable) == 0x10, "layout of SlConstantRegisterTable");
static_assert(offsetof(SlConstantRegisterTable, m_count) == 0x0, "layout of SlConstantRegisterTable");
static_assert(offsetof(SlConstantRegisterTable, m_ranges) == 0x4, "layout of SlConstantRegisterTable");

// SlRender/Common/SlIndexStream.h
static_assert(sizeof(SlIndexStream) == 0x2C, "layout of SlIndexStream");
static_assert(offsetof(SlIndexStream, m_indexCount) == 0xC, "layout of SlIndexStream");
static_assert(offsetof(SlIndexStream, m_indexSize) == 0x10, "layout of SlIndexStream");
static_assert(offsetof(SlIndexStream, m_platform) == 0x14, "layout of SlIndexStream");

// SlRender/Common/SlMaterial2.h
static_assert(sizeof(SlMaterial2) == 0x78, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_shader) == 0xC, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_binding) == 0x10, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_stateCount) == 0x14, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_pStates) == 0x18, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_ppPassStates) == 0x1C, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_samplerCount) == 0x20, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_pSamplerArray) == 0x24, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_stageMask) == 0x28, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_samplers) == 0x2C, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_bufferCount) == 0x4C, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_pBuffers) == 0x50, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_pConstantBuffers) == 0x54, "layout of SlMaterial2");
static_assert(offsetof(SlMaterial2, m_platform) == 0x74, "layout of SlMaterial2");

// SlRender/Common/SlMaterialMemberRef.h
static_assert(sizeof(SlShaderConstantDesc) == 0x20, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_pStructDesc) == 0x0, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_nameOffset) == 0x4, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_nameHash) == 0x8, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_offset) == 0xC, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_size) == 0x10, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_columns) == 0x12, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_pad13) == 0x13, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_componentSize) == 0x14, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_arraySize) == 0x16, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_arrayStride) == 0x18, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_unknown1A) == 0x1A, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_type) == 0x1E, "layout of SlShaderConstantDesc");
static_assert(offsetof(SlShaderConstantDesc, m_class) == 0x1F, "layout of SlShaderConstantDesc");

// SlRender/Common/SlRenderState.h
static_assert(sizeof(SlRenderState) == 0x30, "layout of SlRenderState");
static_assert(offsetof(SlRenderState, m_values) == 0x0, "layout of SlRenderState");
static_assert(offsetof(SlRenderState, m_blend) == 0x0, "layout of SlRenderState");
static_assert(offsetof(SlRenderState, m_bits) == 0x0, "layout of SlRenderState");
static_assert(offsetof(SlRenderState, m_masks) == 0x10, "layout of SlRenderState");
static_assert(offsetof(SlRenderState, m_values2) == 0x20, "layout of SlRenderState");
static_assert(offsetof(SlRenderState, m_bits2) == 0x20, "layout of SlRenderState");

// SlRender/Common/SlRenderStateTypes.h
static_assert(sizeof(SlRenderStateBits) == 0x10, "layout of SlRenderStateBits");
static_assert(sizeof(SlRenderStateBlendBits) == 0x4, "layout of SlRenderStateBlendBits");

// SlRender/Common/SlSampler.h
static_assert(sizeof(SlSampler) == 0x28, "layout of SlSampler");
static_assert(offsetof(SlSampler, m_texture) == 0xC, "layout of SlSampler");
static_assert(offsetof(SlSampler, m_stage) == 0x10, "layout of SlSampler");
static_assert(offsetof(SlSampler, m_state) == 0x14, "layout of SlSampler");
static_assert(offsetof(SlSampler, m_pOwner) == 0x1C, "layout of SlSampler");
static_assert(offsetof(SlSampler, m_unknown20) == 0x20, "layout of SlSampler");

// SlRender/Common/SlShader.h
static_assert(sizeof(SlShader) == 0x24, "layout of SlShader");
static_assert(offsetof(SlShader, m_nameHash) == 0x0, "layout of SlShader");
static_assert(offsetof(SlShader, m_pName) == 0x4, "layout of SlShader");
static_assert(offsetof(SlShader, m_refCount) == 0x8, "layout of SlShader");
static_assert(offsetof(SlShader, m_entryCount) == 0xC, "layout of SlShader");
static_assert(offsetof(SlShader, m_pEntries) == 0x10, "layout of SlShader");
static_assert(offsetof(SlShader, m_vertexProgramCount) == 0x14, "layout of SlShader");
static_assert(offsetof(SlShader, m_pVertexPrograms) == 0x18, "layout of SlShader");
static_assert(offsetof(SlShader, m_pixelProgramCount) == 0x1C, "layout of SlShader");
static_assert(offsetof(SlShader, m_pPixelPrograms) == 0x20, "layout of SlShader");
static_assert(sizeof(SlShaderEntry) == 0x10, "layout of SlShaderEntry");
static_assert(offsetof(SlShaderEntry, m_pName) == 0x0, "layout of SlShaderEntry");
static_assert(offsetof(SlShaderEntry, m_nameHash) == 0x4, "layout of SlShaderEntry");
static_assert(offsetof(SlShaderEntry, m_passCount) == 0x8, "layout of SlShaderEntry");
static_assert(offsetof(SlShaderEntry, m_pPasses) == 0xC, "layout of SlShaderEntry");
static_assert(sizeof(SlShaderPass) == 0x10, "layout of SlShaderPass");
static_assert(offsetof(SlShaderPass, m_pName) == 0x0, "layout of SlShaderPass");
static_assert(offsetof(SlShaderPass, m_nameHash) == 0x4, "layout of SlShaderPass");
static_assert(offsetof(SlShaderPass, m_vertexProgram) == 0x8, "layout of SlShaderPass");
static_assert(offsetof(SlShaderPass, m_pixelProgram) == 0xC, "layout of SlShaderPass");
static_assert(sizeof(SlShaderProgram) == 0x24, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_sourceSize) == 0x0, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_unknown4) == 0x4, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_codeSize) == 0x8, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_pCode) == 0xC, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_constantSlots) == 0x10, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_unknown14) == 0x14, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_pProgram) == 0x1C, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_pVertexShader) == 0x20, "layout of SlShaderProgram");
static_assert(offsetof(SlShaderProgram, m_pPixelShader) == 0x20, "layout of SlShaderProgram");

// SlRender/Common/SlTexture.h
static_assert(sizeof(SlTexture) == 0x44, "layout of SlTexture");
static_assert(offsetof(SlTexture, m_width) == 0xC, "layout of SlTexture");
static_assert(offsetof(SlTexture, m_height) == 0x10, "layout of SlTexture");
static_assert(offsetof(SlTexture, m_depth) == 0x14, "layout of SlTexture");
static_assert(offsetof(SlTexture, m_format) == 0x18, "layout of SlTexture");
static_assert(offsetof(SlTexture, m_arraySize) == 0x1C, "layout of SlTexture");
static_assert(offsetof(SlTexture, m_cubeMap) == 0x20, "layout of SlTexture");
static_assert(offsetof(SlTexture, m_platform) == 0x24, "layout of SlTexture");

// SlRender/Common/SlVertexDeclaration.h
static_assert(sizeof(SlVertexDeclaration) == 0x1C, "layout of SlVertexDeclaration");
static_assert(offsetof(SlVertexDeclaration, m_numElements) == 0xC, "layout of SlVertexDeclaration");
static_assert(offsetof(SlVertexDeclaration, m_pElements) == 0x10, "layout of SlVertexDeclaration");
static_assert(offsetof(SlVertexDeclaration, m_platform) == 0x14, "layout of SlVertexDeclaration");

// SlRender/Common/SlVertexAttribute.h
static_assert(sizeof(SlVertexAttribute) == 0x8, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_stream) == 0x0, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_pad1) == 0x1, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_offset) == 0x2, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_type) == 0x4, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_count) == 0x5, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_usageAndIndex) == 0x6, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_usage) == 0x6, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_usageIndex) == 0x7, "layout of SlVertexAttribute");
static_assert(offsetof(SlVertexAttribute, m_words) == 0x0, "layout of SlVertexAttribute");

// SlRender/Common/SlVertexStream.h
static_assert(sizeof(SlVertexStream) == 0x2C, "layout of SlVertexStream");
static_assert(offsetof(SlVertexStream, m_vertexCount) == 0xC, "layout of SlVertexStream");
static_assert(offsetof(SlVertexStream, m_stride) == 0x10, "layout of SlVertexStream");
static_assert(offsetof(SlVertexStream, m_platform) == 0x14, "layout of SlVertexStream");

// SlRender/PcDx9/SlDdsFile.h
static_assert(sizeof(SlDdsFile) == 0x20, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_magic) == 0x0, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_size) == 0x4, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_flags) == 0x8, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_height) == 0xC, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_width) == 0x10, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_pitchOrLinearSize) == 0x14, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_depth) == 0x18, "layout of SlDdsFile");
static_assert(offsetof(SlDdsFile, m_mipMapCount) == 0x1C, "layout of SlDdsFile");

// SlRender/PcDx9/SlIndexStream_Platform.h
static_assert(sizeof(SlIndexStream_Platform) == 0x18, "layout of SlIndexStream_Platform");
static_assert(offsetof(SlIndexStream_Platform, m_pOwner) == 0x0, "layout of SlIndexStream_Platform");
static_assert(offsetof(SlIndexStream_Platform, m_pIndexBuffer) == 0x4, "layout of SlIndexStream_Platform");
static_assert(offsetof(SlIndexStream_Platform, m_lockFlags) == 0x8, "layout of SlIndexStream_Platform");
static_assert(offsetof(SlIndexStream_Platform, m_pInitialData) == 0xC, "layout of SlIndexStream_Platform");
static_assert(offsetof(SlIndexStream_Platform, m_usage) == 0x10, "layout of SlIndexStream_Platform");
static_assert(offsetof(SlIndexStream_Platform, m_pool) == 0x14, "layout of SlIndexStream_Platform");

// SlRender/PcDx9/SlMaterial2_Platform.h
static_assert(sizeof(SlMaterial2_Platform) == 0x4, "layout of SlMaterial2_Platform");
static_assert(offsetof(SlMaterial2_Platform, m_pMaterial) == 0x0, "layout of SlMaterial2_Platform");

// SlRender/PcDx9/SlTexture_Platform.h
static_assert(sizeof(SlTexture_Platform) == 0x20, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pOwner) == 0x0, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pTexture) == 0x4, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_p2D) == 0x4, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pVolume) == 0x4, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pCube) == 0x4, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pSurface) == 0x8, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pSurfaceC) == 0xC, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pLockCopy) == 0xC, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pool) == 0x10, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_usage) == 0x14, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_imageSize) == 0x18, "layout of SlTexture_Platform");
static_assert(offsetof(SlTexture_Platform, m_pImage) == 0x1C, "layout of SlTexture_Platform");

// SlRender/PcDx9/SlVertexDeclaration_Platform.h
static_assert(sizeof(SlVertexDeclaration_Platform) == 0x8, "layout of SlVertexDeclaration_Platform");
static_assert(offsetof(SlVertexDeclaration_Platform, m_pOwner) == 0x0, "layout of SlVertexDeclaration_Platform");
static_assert(offsetof(SlVertexDeclaration_Platform, m_pDeclaration) == 0x4, "layout of SlVertexDeclaration_Platform");

// SlRender/PcDx9/SlVertexStream_Platform.h
static_assert(sizeof(SlVertexStream_Platform) == 0x18, "layout of SlVertexStream_Platform");
static_assert(offsetof(SlVertexStream_Platform, m_pOwner) == 0x0, "layout of SlVertexStream_Platform");
static_assert(offsetof(SlVertexStream_Platform, m_pVertexBuffer) == 0x4, "layout of SlVertexStream_Platform");
static_assert(offsetof(SlVertexStream_Platform, m_lockFlags) == 0x8, "layout of SlVertexStream_Platform");
static_assert(offsetof(SlVertexStream_Platform, m_pInitialData) == 0xC, "layout of SlVertexStream_Platform");
static_assert(offsetof(SlVertexStream_Platform, m_usage) == 0x10, "layout of SlVertexStream_Platform");
static_assert(offsetof(SlVertexStream_Platform, m_pool) == 0x14, "layout of SlVertexStream_Platform");

// SlResourceDatabase/Common/SlResourceDatabase.h
static_assert(sizeof(SlResourceHeader) == 0xC, "layout of SlResourceHeader");
static_assert(offsetof(SlResourceHeader, m_nameHash) == 0x0, "layout of SlResourceHeader");
static_assert(offsetof(SlResourceHeader, m_pName) == 0x4, "layout of SlResourceHeader");
static_assert(offsetof(SlResourceHeader, m_refCount) == 0x8, "layout of SlResourceHeader");

// SlSceneManager/Common/SlResPtr.h
static_assert(sizeof(SlResPtr<SlAnimation>) == 0x4, "layout of SlResPtr<SlAnimation>");
static_assert(sizeof(SlResPtr<SlConstantBufferDescChunk>) == 0x4, "layout of SlResPtr<SlConstantBufferDescChunk>");
static_assert(sizeof(SlResPtr<SlLight>) == 0x4, "layout of SlResPtr<SlLight>");
static_assert(sizeof(SlResPtr<SlMaterial2>) == 0x4, "layout of SlResPtr<SlMaterial2>");
static_assert(sizeof(SlResPtr<SlMaterialBinding>) == 0x4, "layout of SlResPtr<SlMaterialBinding>");
static_assert(sizeof(SlResPtr<SlModel>) == 0x4, "layout of SlResPtr<SlModel>");
static_assert(sizeof(SlResPtr<SlModelResource>) == 0x4, "layout of SlResPtr<SlModelResource>");
static_assert(sizeof(SlResPtr<SlShader>) == 0x4, "layout of SlResPtr<SlShader>");
static_assert(sizeof(SlResPtr<SlSkeleton>) == 0x4, "layout of SlResPtr<SlSkeleton>");
static_assert(sizeof(SlResPtr<SlTexture>) == 0x4, "layout of SlResPtr<SlTexture>");
static_assert(sizeof(SlResPtr<Water13Renderable>) == 0x4, "layout of SlResPtr<Water13Renderable>");
static_assert(sizeof(SlResPtr<Water13Simulation>) == 0x4, "layout of SlResPtr<Water13Simulation>");

// SlSceneManager/Common/SlSamplerState.h
static_assert(sizeof(SlSamplerStateBits) == 0x4, "layout of SlSamplerStateBits");
static_assert(sizeof(SlSamplerStateBlock) == 0x8, "layout of SlSamplerStateBlock");
static_assert(offsetof(SlSamplerStateBlock, m_values) == 0x0, "layout of SlSamplerStateBlock");
static_assert(offsetof(SlSamplerStateBlock, m_bits) == 0x0, "layout of SlSamplerStateBlock");

// SlSceneManager/Common/SlSceneRef.h
static_assert(sizeof(SlSceneRef<SeSceneManagerTask>) == 0x4, "layout of SlSceneRef<SeSceneManagerTask>");
static_assert(sizeof(SlSceneRef<SlSceneLight>) == 0x4, "layout of SlSceneRef<SlSceneLight>");
static_assert(sizeof(SlSceneRef<SlSceneModel>) == 0x4, "layout of SlSceneRef<SlSceneModel>");
static_assert(sizeof(SlSceneRef<Water13SceneObject>) == 0x4, "layout of SlSceneRef<Water13SceneObject>");

// SlSceneManager/Common/SlSSAOSettings.h
static_assert(sizeof(SlSSAOSettings) == 0x40, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_radius1) == 0x0, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_falloffMul1) == 0x4, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_radius2) == 0x8, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_falloffMul2) == 0xC, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_nearDistance) == 0x10, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_farDistance) == 0x14, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_unknown18) == 0x18, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_range) == 0x20, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_unknown24) == 0x24, "layout of SlSSAOSettings");
static_assert(offsetof(SlSSAOSettings, m_tintColour) == 0x30, "layout of SlSSAOSettings");

// SlSkeleton/Common/SlSkeleton.h
static_assert(sizeof(SlSelfRelative<SlSkeletonJointTransform>) == 0x4, "layout of SlSelfRelative<SlSkeletonJointTransform>");
static_assert(offsetof(SlSelfRelative<SlSkeletonJointTransform>, m_offset) == 0x0, "layout of SlSelfRelative<SlSkeletonJointTransform>");
static_assert(sizeof(SlSelfRelative<SlSkeletonOrderEntry>) == 0x4, "layout of SlSelfRelative<SlSkeletonOrderEntry>");
static_assert(offsetof(SlSelfRelative<SlSkeletonOrderEntry>, m_offset) == 0x0, "layout of SlSelfRelative<SlSkeletonOrderEntry>");
static_assert(sizeof(SlSelfRelative<float>) == 0x4, "layout of SlSelfRelative<float>");
static_assert(offsetof(SlSelfRelative<float>, m_offset) == 0x0, "layout of SlSelfRelative<float>");
static_assert(sizeof(SlSelfRelative<unsigned short>) == 0x4, "layout of SlSelfRelative<unsigned short>");
static_assert(offsetof(SlSelfRelative<unsigned short>, m_offset) == 0x0, "layout of SlSelfRelative<unsigned short>");
static_assert(sizeof(SlSkeleton) == 0x30, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_nameHash) == 0x0, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pName) == 0x4, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_refCount) == 0x8, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pHeader) == 0xC, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pJointNames) == 0x10, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pJointNameHashes) == 0x14, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pChannelNodeNames) == 0x18, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pChannelAttributeNames) == 0x1C, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pBindMatrices) == 0x20, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_pBindFloats) == 0x24, "layout of SlSkeleton");
static_assert(offsetof(SlSkeleton, m_unknown28) == 0x28, "layout of SlSkeleton");
static_assert(sizeof(SlSkeletonData) == 0x24, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_magic) == 0x0, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_dataSize) == 0x4, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_jointCount) == 0x8, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_channelCount) == 0xA, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_orderJointCount) == 0xC, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_orderChannelCount) == 0x10, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_parents) == 0x14, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_order) == 0x18, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_baseTransforms) == 0x1C, "layout of SlSkeletonData");
static_assert(offsetof(SlSkeletonData, m_baseUserData) == 0x20, "layout of SlSkeletonData");

// SlUtils/Common/SlRamp.h
static_assert(sizeof(SlRampAlignedArray<SlSimdMath::SlSimdFloat>) == 0x20, "layout of SlRampAlignedArray<SlSimdMath::SlSimdFloat>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlSimdFloat>, m_pData) == 0x0, "layout of SlRampAlignedArray<SlSimdMath::SlSimdFloat>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlSimdFloat>, m_size) == 0x8, "layout of SlRampAlignedArray<SlSimdMath::SlSimdFloat>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlSimdFloat>, m_capacity) == 0xC, "layout of SlRampAlignedArray<SlSimdMath::SlSimdFloat>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlSimdFloat>, m_alignment) == 0x10, "layout of SlRampAlignedArray<SlSimdMath::SlSimdFloat>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlSimdFloat>, m_pad14) == 0x14, "layout of SlRampAlignedArray<SlSimdMath::SlSimdFloat>");
static_assert(sizeof(SlRampAlignedArray<SlSimdMath::SlVector4>) == 0x20, "layout of SlRampAlignedArray<SlSimdMath::SlVector4>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlVector4>, m_pData) == 0x0, "layout of SlRampAlignedArray<SlSimdMath::SlVector4>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlVector4>, m_size) == 0x8, "layout of SlRampAlignedArray<SlSimdMath::SlVector4>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlVector4>, m_capacity) == 0xC, "layout of SlRampAlignedArray<SlSimdMath::SlVector4>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlVector4>, m_alignment) == 0x10, "layout of SlRampAlignedArray<SlSimdMath::SlVector4>");
static_assert(offsetof(SlRampAlignedArray<SlSimdMath::SlVector4>, m_pad14) == 0x14, "layout of SlRampAlignedArray<SlSimdMath::SlVector4>");
static_assert(sizeof(SlRampVector4) == 0x50, "layout of SlRampVector4");
static_assert(offsetof(SlRampVector4, m_positions) == 0x0, "layout of SlRampVector4");
static_assert(offsetof(SlRampVector4, m_values) == 0x20, "layout of SlRampVector4");
static_assert(offsetof(SlRampVector4, m_pLookup) == 0x40, "layout of SlRampVector4");
static_assert(offsetof(SlRampVector4, m_lookupDirty) == 0x48, "layout of SlRampVector4");
static_assert(offsetof(SlRampVector4, m_count) == 0x4C, "layout of SlRampVector4");
