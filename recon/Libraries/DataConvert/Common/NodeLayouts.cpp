// The layouts of the scene nodes in the resource files: the class of each resource type and the classes these have as members.
#include "ResourceLayouts.h"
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
#include "Libraries/Water/Common/Water13SplashDefinition.h"
#include "Libraries/Water/Common/Water13SplashDefinitions.h"
#include "Libraries/Water/Common/WaterFloaterHandle.h"
#include "Libraries/Water/Common/WaterShader2Definition.h"
#include "Libraries/Water/Common/WaterShader4Definition.h"
#include "Libraries/Water/Common/WaterShaderUtils.h"
#include "Libraries/Water/Common/WaterTrailDefinition.h"
#include "Libraries/Water/Common/WaterWaveTypes.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeCore/Common/SeManagedNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeGI/Common/SeGINodes.h"
#include "SeGI/Common/SeGiDefinitionCameraVolume.h"
#include "SeGI/Common/SeGiDefinitionVolume.h"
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
#include "SeParticle/Common/SeParticleSystemDrawInfo.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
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
#include "SlAnimation/Common/SlAnimCompletion.h"
#include "SlAnimation/Common/SlAnimation.h"
#include "SlCore/Common/SlColourf.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleEmitterParams.h"
#include "SlParticle/Common/SlParticleSpawnFlags.h"
#include "SlParticle/Common/SlParticleStyleTypes.h"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlPhysics/Common/SlCollisionListener.h"
#include "SlRender/Common/SlRenderStateTypes.h"
#include "SlSceneManager/Common/SlSSAOSettings.h"
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlUtils/Common/SlRamp.h"
#include "SlUtils/Common/SlRamp.h"

// no pointers: the same in both builds
typedef SlColourf<0, 1, 2, 3> SlColourfRgba;
DC_PLAIN_CLASS(SlColourfRgba)
DC_PLAIN_CLASS(SeNodeBaseBits)
DC_PLAIN_CLASS(SlInterlockedS32)
DC_PLAIN_CLASS(Water13CircularSplash::Definition)
DC_PLAIN_CLASS(Water13WaveSet)
DC_PLAIN_CLASS(Water13SurfaceWaves::Definition)
DC_PLAIN_CLASS(Water13TidalWave::Definition)
DC_PLAIN_CLASS(SlCameraShakePerlinNoiseDef)
DC_PLAIN_CLASS(SlCameraComponentImpactDef)
DC_PLAIN_CLASS(TriggerPhantomAttachedFlags)
DC_PLAIN_CLASS(Water13WaveSource)
DC_PLAIN_CLASS(SlAnimCompletion)
DC_PLAIN_CLASS(SeGiLightingCell)
DC_PLAIN_CLASS(SlParticleAffectorTuning)
DC_PLAIN_CLASS(SlParticleSpawnFlagBits)
DC_PLAIN_CLASS(SlParticleEmitterSpawnParams)
DC_PLAIN_CLASS(SlParticleEmitterTimingParams)
DC_PLAIN_CLASS(SlParticleStyleBasics)
DC_PLAIN_CLASS(SlParticleStyleParams)
DC_PLAIN_CLASS(SeFogParameters)
DC_PLAIN_CLASS(SlLensFlareElement)
DC_PLAIN_CLASS(SlLensFlareState)
DC_PLAIN_CLASS(SlSSAOSettings)
DC_PLAIN_CLASS(SeCameraPlane)
DC_PLAIN_CLASS(SeInstanceCameraNode::Flags)
DC_PLAIN_CLASS(SeInstanceEntityNode::Flags)
DC_PLAIN_CLASS(SlAnimSelfRelative16)
DC_PLAIN_CLASS(SlAnimDataSumoBlock)
DC_PLAIN_CLASS(SlRenderStateBits)
DC_PLAIN_CLASS(SlRenderStateBlendBits)
DC_PLAIN_CLASS(SlSamplerStateBits)
DC_PLAIN_CLASS(SlSamplerStateBlock)

// SeCore/Common/SeNodeBase.h
DC_BEGIN(SeNodeBase)
	DC_IN(SeBaseClass)
	DC_FIELD(m_unknown4, 0x4)
	DC_CLASS_SIZE(m_fileClassSize, 0x8)
	DC_FIELD(m_nodeFlags, 0xC)
	DC_FIELD(m_editFlags, 0x10)
	DC_FIELD(m_uid, 0x14)
	DC_FIELD(m_refCount, 0x18)
	DC_FIELD(m_pName, 0x1C)
	DC_FIELD(m_pTag, 0x24)
	DC_FIELD(m_pExtraData, 0x2C)
	DC_FIELD(m_cacheIndex, 0x34)
	DC_FIELD(m_pOwner, 0x38)
	DC_FIELD(m_unknown3C, 0x3C)
DC_END(0x40)

// SeCore/Common/SeManagedNode.h
DC_BEGIN(SeManagedNode)
	DC_IN(SeNodeBase)
DC_END(0x40)

// SeSceneGraph/Common/SeGraphNode.h
DC_BEGIN(SeGraphNode)
	DC_IN(SeManagedNode)
	DC_FIELD(m_pParent, 0x40)
	DC_FIELD(m_pFirstChild, 0x48)
	DC_FIELD(m_pPrevSibling, 0x50)
	DC_FIELD(m_pNextSibling, 0x58)
	DC_FIELD(m_pInitialParent, 0x60)
DC_END(0x68)

// SeSceneGraph/Common/SeDefinitionNode.h
DC_BEGIN(SeDefinitionNode)
	DC_IN(SeGraphNode)
	DC_FIELD(m_instances, 0x68)
DC_END(0x80)

// SeSceneGraph/Common/SeTransform.h
DC_BEGIN(SeDefinitionTransformNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_matrix, 0x80)
	DC_FIELD(m_inheritTransforms, 0xC0)
	DC_FIELD(m_transformFlags, 0xC4)
DC_END(0xD0)

// SeRender/Common/SeEntity.h
DC_BEGIN(SeDefinitionEntityNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_model, 0xD0)
DC_END(0xE0)

// Libraries/Navigation/Game/Source/NavPath.h
DC_BEGIN(NavPathDefinitionNode)
	DC_IN(SeDefinitionEntityNode)
DC_END(0xE0)

// SeSceneGraph/Common/SeLocator.h
DC_BEGIN(SeDefinitionLocatorNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// Libraries/Navigation/Game/Source/NavPath.h
DC_BEGIN(NavPathNodeDefinitionNode)
	DC_IN(SeDefinitionLocatorNode)
DC_END(0xD0)

// Libraries/Race/Source/CatchupRespot.h
DC_BEGIN(CatchupRespotDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// SeSceneGraph/Common/SeInstanceNode.h
DC_BEGIN(SeInstanceNode)
	DC_IN(SeGraphNode)
	DC_FIELD(m_pDefinition, 0x68)
	DC_FIELD(m_speed, 0x70)
	DC_FIELD(m_time, 0x74)
	DC_FIELD(m_sgFlags, 0x78)
	DC_FIELD(m_graphFlags, 0x7C)
DC_END(0x80)

// SeSceneGraph/Common/SeTransform.h
DC_BEGIN(SeInstanceTransformNode)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_initialMatrix, 0x80)
	DC_FIELD(m_local, 0xC0)
	DC_FIELD(m_world, 0x100)
	DC_FIELD(m_pPreviousWorld, 0x140)
	DC_FIELD(m_unknown144, 0x144)
	DC_FIELD(m_unknown148, 0x148)
	DC_FIELD(m_unknown14C, 0x14C)
	DC_FIELD(m_transformFlags, 0x150)
	DC_FIELD(m_flags, 0x154)
	DC_FIELD(m_pAnimator, 0x158)
DC_END(0x160)

// Libraries/Race/Source/CatchupRespot.h
DC_BEGIN(CatchupRespotInstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_lap, 0x160)
	DC_FIELD(m_driveMode, 0x164)
DC_END(0x170)

DC_BEGIN(DistanceRespotDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// Libraries/Race/Source/DriftZoneMarker.h
DC_BEGIN(DriftZoneDefinitionNode)
	DC_IN(SeDefinitionLocatorNode)
DC_END(0xD0)

// Libraries/Race/Source/DynamicObject.h
DC_BEGIN(DynamicObjectDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// Libraries/Water/Common/WaterFloaterHandle.h
DC_BEGIN(WaterFloaterHandle)
	DC_FIELD(m_pData, 0x0)
DC_END(0x4)

// Libraries/Race/Source/DynamicObject.h
DC_BEGIN(DynamicObjectInstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_floaterHandle, 0x160)
	DC_FIELD(m_unknown164, 0x164)
	DC_FIELD(m_unknown168, 0x168)
	DC_FIELD(m_unknown16C, 0x16C)
	DC_FIELD(m_unknown170, 0x170)
	DC_FIELD(m_unknown174, 0x174)
	DC_FIELD(m_unknown178, 0x178)
	DC_FIELD(m_unknown17C, 0x17C)
	DC_FIELD(m_controlType, 0x180)
	DC_FIELD(m_pBrokenModel, 0x184)
	DC_FIELD(m_pExtraNode, 0x18C)
	DC_FIELD(m_controlState, 0x194)
	DC_FIELD(m_controlTimer, 0x198)
	DC_FIELD(m_triggerRadius, 0x19C)
	DC_FIELD(m_releaseRadius, 0x1A0)
	DC_FIELD(m_time1, 0x1A4)
	DC_FIELD(m_time2, 0x1A8)
	DC_FIELD(m_debugRadius, 0x1AC)
	DC_FIELD(m_value2, 0x1B0)
	DC_FIELD(m_waitTimer, 0x1B4)
	DC_FIELD(m_waitTime, 0x1B8)
	DC_FIELD(m_pSpline, 0x1BC)
	DC_FIELD(m_hash, 0x1C4)
	DC_FIELD(m_speed, 0x1C8)
	DC_FIELD(m_along, 0x1CC)
DC_END(0x1D0)

// Libraries/Race/Source/GameEffectScreenPortal.h
DC_BEGIN(ScreenPortalDefNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_normalTextureNode, 0x80)
	DC_FIELD(m_normalTexture, 0x88)
	DC_FIELD(m_uNormalTextureNodeHash, 0x8C)
	DC_FIELD(m_fRefractionScale, 0x90)
	DC_FIELD(m_fUVStretch, 0x94)
	DC_FIELD(m_fRotationSpeed, 0x98)
	DC_FIELD(m_fCentreFadeAlphaMin, 0x9C)
	DC_FIELD(m_fCentreFadeAlphaMax, 0xA0)
	DC_FIELD(m_fCentreFadeDistMin, 0xA4)
	DC_FIELD(m_fCentreFadeDistMax, 0xA8)
	DC_FIELD(m_fVerticalFadeAlphaMin, 0xAC)
	DC_FIELD(m_fVerticalFadeAlphaMax, 0xB0)
	DC_FIELD(m_fVerticalFadeDistMin, 0xB4)
	DC_FIELD(m_fVerticalFadeDistMax, 0xB8)
	DC_FIELD(m_tintColour, 0xBC)
DC_END(0xCC)

// Libraries/Race/Source/GameEffectScreenSplash.h
DC_BEGIN(ScreenSplashDefNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_normalTextureNodes, 0x80)
	DC_FIELD(m_colourTextureNodes, 0x98)
	DC_FIELD(m_normalTextures, 0xB0)
	DC_FIELD(m_colourTextures, 0xBC)
	DC_FIELD(m_uNormalTextureNodeHash, 0xC8)
	DC_FIELD(m_uColorTextureNodeHash, 0xD4)
	DC_FIELD(m_iEffectType, 0xE0)
	DC_FIELD(m_fAnimTime, 0xE4)
	DC_FIELD(m_fRefractionScale, 0xE8)
	DC_FIELD(m_fScrollSpeed, 0xEC)
	DC_FIELD(m_fNormalTileScale, 0xF0)
	DC_FIELD(m_fUVStretch, 0xF4)
	DC_FIELD(m_fRefractionScale2, 0xF8)
	DC_FIELD(m_fScrollSpeed2, 0xFC)
	DC_FIELD(m_fNormalTileScale2, 0x100)
	DC_FIELD(m_fUVStretch2, 0x104)
	DC_FIELD(m_fRefractionScale3, 0x108)
	DC_FIELD(m_fScrollSpeed3, 0x10C)
	DC_FIELD(m_fNormalTileScale3, 0x110)
	DC_FIELD(m_fUVStretch3, 0x114)
	DC_FIELD(m_fCentreFadeAlphaMin, 0x118)
	DC_FIELD(m_fCentreFadeAlphaMax, 0x11C)
	DC_FIELD(m_fCentreFadeDistMin, 0x120)
	DC_FIELD(m_fCentreFadeDistMax, 0x124)
	DC_FIELD(m_fVerticalFadeAlphaMin, 0x128)
	DC_FIELD(m_fVerticalFadeAlphaMax, 0x12C)
	DC_FIELD(m_fVerticalFadeDistMin, 0x130)
	DC_FIELD(m_fVerticalFadeDistMax, 0x134)
	DC_FIELD(m_fRampUpStartFraction, 0x138)
	DC_FIELD(m_fRampUpEndFraction, 0x13C)
	DC_FIELD(m_fBasaltFadeEndFraction, 0x140)
	DC_FIELD(m_fLavaFadeEndFraction, 0x144)
	DC_FIELD(m_fMaxTexcoordStretch, 0x148)
	DC_FIELD(m_fMaxTexcoordScroll, 0x14C)
	DC_FIELD(m_lavaParams, 0x150)
	DC_FIELD(m_tintColour, 0x160)
DC_END(0x170)

// Libraries/Race/Source/RacingGame/CameoObject.h
DC_BEGIN(CameoObjectDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

DC_BEGIN(CameoObjectInstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_splineState, 0x160)
	DC_FIELD(m_initialBehaviour, 0x180)
	DC_FIELD(m_animator, 0x184)
	DC_FIELD(m_activateRadius, 0x18C)
	DC_FIELD(m_deActivateRadius, 0x190)
	DC_FIELD(m_pStateMachine, 0x194)
	DC_FIELD(m_spline, 0x19C)
	DC_FIELD(m_splineUid, 0x1A4)
	DC_FIELD(m_gameState, 0x1A8)
	DC_FIELD(m_animations, 0x1AC)
	DC_FIELD(m_spawnTime, 0x1C4)
	DC_FIELD(m_splineSpeed, 0x1C8)
	DC_FIELD(m_audio, 0x1CC)
	DC_FIELD(m_splineStartPos, 0x1D4)
	DC_FIELD(m_cameoFlags, 0x1D8)
	DC_FIELD(m_minSplineSpeed, 0x1DC)
	DC_FIELD(m_dropMesh, 0x1E0)
	DC_FIELD(m_dropMeshUid, 0x1E8)
	DC_FIELD(m_unknown1EC, 0x1EC)
	DC_FIELD(m_dropItems, 0x1F0)
	DC_FIELD(m_dropDefinition, 0x208)
	DC_FIELD(m_initialCameoFlags, 0x210)
	DC_FIELD(m_debugSplinePos, 0x214)
	DC_FIELD(m_pFader, 0x218)
	DC_FIELD(m_unknown21C, 0x21C)
DC_END(0x220)

// Libraries/Race/Source/RacingGame/JumboMapInstance.h
DC_BEGIN(JumboMapDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// Libraries/Race/Source/SurfaceWaveSwapNode.h
DC_BEGIN(SurfaceWaveSwapDefinitionNode)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

DC_BEGIN(SurfaceWaveSwapInstanceNode)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_waterInstance, 0x80)
	DC_FIELD(m_surfaceWaves, 0x88)
	DC_FIELD(m_uiWaterInstanceUid, 0x90)
	DC_FIELD(m_uiWaveDefinitionUid, 0x94)
	DC_FIELD(m_fBlendTime, 0x98)
	DC_FIELD(m_unknown9C, 0x9C)
DC_END(0xA0)

// Libraries/Race/Source/TrafficManager.h
DC_BEGIN(TrafficManagerDefinitionNode)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

DC_BEGIN(TrafficManagerInstanceNode)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_spline, 0x80)
	DC_FIELD(m_splineHash, 0x88)
	DC_FIELD(m_speed, 0x8C)
	DC_FIELD(m_roadWidth, 0x90)
	DC_FIELD(m_maxTraffic, 0x94)
	DC_FIELD(m_setUp, 0x98)
	DC_FIELD(m_pTrafficCars, 0x9C)
	DC_FIELD(m_pPhantoms, 0xA4)
DC_END(0xAC)

// Libraries/Race/Source/WaveGen.h
DC_BEGIN(TidalWaveGenDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

DC_BEGIN(TidalWaveGenInstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_definition, 0x160)
	DC_FIELD(m_frequency, 0x188)
	DC_FIELD(m_clock, 0x18C)
DC_END(0x190)

DC_BEGIN(WaveGenDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

DC_BEGIN(WaveGenInstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_definition, 0x160)
	DC_FIELD(m_frequency, 0x17C)
	DC_FIELD(m_clock, 0x180)
DC_END(0x190)

// Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h
DC_BEGIN(CameraShakeParamsDef)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

DC_BEGIN(CameraShakeParamsInstance)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_params, 0x80)
	DC_FIELD(m_unknownC8, 0xC8)
	DC_FIELD(m_unknownCC, 0xCC)
DC_END(0xD0)

// SlPhysics/Common/SlCollisionListener.h
DC_BEGIN(SlCollisionListener)
	DC_IN(SlBaseClass)
	DC_FIELD(m_unknown4, 0x4)
DC_END(0x8)

// Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h
DC_BEGIN(TriggerPhantomCollisionListener)
	DC_IN(SlCollisionListener)
	DC_FIELD(m_pObject, 0x8)
DC_END(0x10)

DC_BEGIN(TriggerPhantomDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_widthRadius, 0xD0)
	DC_FIELD(m_height, 0xD4)
	DC_FIELD(m_depth, 0xD8)
	DC_FIELD(m_shape, 0xDC)
	DC_FIELD(m_sendChildMessages, 0xE0)
DC_END(0xF0)

DC_BEGIN(TriggerPhantomInstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_messageHashes, 0x160)
	DC_FIELD(m_lapEnabled, 0x180)
	DC_FIELD(m_pPhantom, 0x190)
	DC_FIELD(m_triggeredRacers, 0x198)
	DC_FIELD(m_allowedRacers, 0x19C)
	DC_NUMBER(m_pCameo, 0x1A0)   // not written by the files' maker
	DC_FIELD(m_unknown1A4, 0x1A4)
	DC_FIELD(m_attached, 0x2CC)
	DC_FIELD(m_pShape, 0x2D0)
	DC_FIELD(m_kind, 0x2D8)
	DC_FIELD(m_racerHitMask, 0x2DC)
	DC_FIELD(m_previousRacerHitMask, 0x2E0)
	DC_FIELD(m_listener, 0x2E4)
	DC_FIELD(m_links, 0x2F4)
	DC_FIELD(m_linkUids, 0x334)
	DC_FIELD(m_leaderCondition, 0x354)
	DC_FIELD(m_numActivations, 0x358)
	DC_FIELD(m_flags, 0x35C)
	DC_FIELD(m_pTracker, 0x360)
	DC_FIELD(m_predictionFound, 0x368)
	DC_FIELD(m_predictionTime, 0x36C)
	DC_FIELD(m_pPrediction, 0x370)
	DC_FIELD(m_pPredictionTarget, 0x378)
DC_END(0x380)

// Libraries/Water/Common/ShaderDefinitionBase.h
DC_BEGIN(ShaderDefinitionBaseNode)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

// Libraries/Water/Common/WaterShaderUtils.h
DC_BEGIN(WaterShaderTextureName)
	DC_FIELD(m_name, 0x0)
DC_END(0x20)

// Libraries/Water/Common/AfterburnerWaterShaderDefinition.h
DC_BEGIN(AfterburnerWaterShaderDefinitionNode)
	DC_IN(ShaderDefinitionBaseNode)
	DC_FIELD(m_sparkleColour, 0x80)
	DC_FIELD(m_shallowColour, 0x90)
	DC_FIELD(m_deepColour, 0xA0)
	DC_FIELD(m_fresnel, 0xB0)
	DC_FIELD(m_refraction, 0xC0)
	DC_FIELD(m_uiCubeEnv, 0xD0)
	DC_FIELD(m_uiFoamTexture, 0xD4)
	DC_FIELD(m_uiNormal, 0xD8)
	DC_FIELD(m_uiFoamMapping, 0xDC)
	DC_FIELD(m_flowSpeed, 0xE0)
	DC_FIELD(m_foamUScale, 0xE4)
	DC_FIELD(m_foamVScale, 0xE8)
	DC_FIELD(m_foamSpeed, 0xEC)
	DC_FIELD(m_foamBrightness, 0xF0)
	DC_FIELD(m_normalUSpeed, 0xF4)
	DC_FIELD(m_normalVSpeed, 0xF8)
	DC_FIELD(m_normalUScale, 0xFC)
	DC_FIELD(m_normalVScale, 0x100)
	DC_FIELD(m_normalZScale, 0x104)
	DC_FIELD(m_sparkleNormalScale, 0x108)
	DC_FIELD(m_sparklePower, 0x10C)
	DC_FIELD(m_pMaterial, 0x110)
	DC_FIELD(m_unknown114, 0x114)
	DC_FIELD(m_pCubeEnv, 0x120)
	DC_FIELD(m_pFoamTexture, 0x128)
	DC_FIELD(m_pNormal, 0x130)
	DC_FIELD(m_pFoamMapping, 0x138)
	DC_FIELD(m_unknown140, 0x140)
	DC_FIELD(m_unknown160, 0x160)
	DC_FIELD(m_unknown180, 0x180)
	DC_FIELD(m_unknown1A0, 0x1A0)
DC_END(0x1C0)

// Libraries/Water/Common/LavaShader1Definition.h
DC_BEGIN(LavaShader1DefinitionNode)
	DC_IN(ShaderDefinitionBaseNode)
	DC_FIELD(m_uiRocks, 0x80)
	DC_FIELD(m_uiGradient, 0x84)
	DC_FIELD(m_uiNormal, 0x88)
	DC_FIELD(m_uiFlowMap, 0x8C)
	DC_FIELD(m_flowSpeed, 0x90)
	DC_FIELD(m_normalScaleX, 0x94)
	DC_FIELD(m_normalScaleY, 0x98)
	DC_FIELD(m_velocityScale, 0x9C)
	DC_FIELD(m_pMaterial, 0xA0)
	DC_FIELD(m_unknownA4, 0xA4)
	DC_FIELD(m_fogMul, 0xA8)
	DC_FIELD(m_unknownAC, 0xAC)
	DC_FIELD(m_specularParams, 0xB0)
	DC_FIELD(m_colourMul, 0xC0)
	DC_FIELD(m_trailParams, 0xD0)
	DC_FIELD(m_pRocks, 0xE0)
	DC_FIELD(m_pGradient, 0xE8)
	DC_FIELD(m_pNormal, 0xF0)
	DC_FIELD(m_pFlowMap, 0xF8)
	DC_FIELD(m_unknown100, 0x100)
	DC_FIELD(m_unknown120, 0x120)
	DC_FIELD(m_unknown140, 0x140)
	DC_FIELD(m_unknown160, 0x160)
DC_END(0x180)

// Libraries/Water/Common/Water13Node.h
DC_BEGIN(Water13DefNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_simulationHash, 0xD0)
	DC_FIELD(m_renderableHash, 0xD4)
	DC_FIELD(m_simulation, 0xD8)
	DC_FIELD(m_unknownDC, 0xDC)
	DC_FIELD(m_renderable, 0xE0)
DC_END(0xF0)

DC_BEGIN(Water13InstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_sceneEntity, 0x160)
	DC_FIELD(m_unknown164, 0x164)
	DC_FIELD(m_properties, 0x170)
	DC_FIELD(m_waves, 0x1C0)
	DC_FIELD(m_shader, 0x1C8)
	DC_FIELD(m_wavesUid, 0x1D0)
	DC_FIELD(m_shaderUid, 0x1D4)
	DC_FIELD(m_flags, 0x1D8)
	DC_FIELD(m_unknown1DC, 0x1DC)
	DC_FIELD(m_string1E0, 0x1E0)
	DC_FIELD(m_string200, 0x200)
DC_END(0x220)

// Libraries/Water/Common/Water13SplashDefinitions.h
DC_BEGIN(Water13SurfaceWavesDefNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_sources, 0x80)
	DC_FIELD(m_waves, 0xE0)
	DC_FIELD(m_unknown13C, 0x13C)
	DC_FIELD(m_version, 0x140)
	DC_FIELD(m_unknown144, 0x144)
DC_END(0x150)

// Libraries/Water/Common/WaterShader2Definition.h
DC_BEGIN(WaterShader2DefinitionNode)
	DC_IN(ShaderDefinitionBaseNode)
	DC_FIELD(m_shallowColour, 0x80)
	DC_FIELD(m_deepColour, 0x90)
	DC_FIELD(m_foamColour, 0xA0)
	DC_FIELD(m_fresnel, 0xB0)
	DC_FIELD(m_refraction, 0xC0)
	DC_FIELD(m_normalUVScale, 0xD0)
	DC_FIELD(m_normalUVSpeed, 0xE0)
	DC_FIELD(m_foamUVScale, 0xF0)
	DC_FIELD(m_foamUVSpeed, 0x100)
	DC_FIELD(m_normalZScale, 0x110)
	DC_FIELD(m_uiFoamMap, 0x120)
	DC_FIELD(m_uiCubeEnv, 0x124)
	DC_FIELD(m_uiNormal, 0x128)
	DC_FIELD(m_uiFoam, 0x12C)
	DC_FIELD(m_pMaterial, 0x130)
	DC_FIELD(m_pad134, 0x134)
	DC_FIELD(m_pFoamMap, 0x140)
	DC_FIELD(m_pCubeEnv, 0x148)
	DC_FIELD(m_pNormal, 0x150)
	DC_FIELD(m_pFoam, 0x158)
	DC_FIELD(m_unknown160, 0x160)
	DC_FIELD(m_unknown180, 0x180)
	DC_FIELD(m_unknown1A0, 0x1A0)
	DC_FIELD(m_unknown1C0, 0x1C0)
DC_END(0x1E0)

// Libraries/Water/Common/WaterShader4Definition.h
DC_BEGIN(WaterShader4DefinitionNode)
	DC_IN(ShaderDefinitionBaseNode)
	DC_FIELD(m_uiCubeEnv, 0x80)
	DC_FIELD(m_uiDepthFog, 0x84)
	DC_FIELD(m_uiNormal, 0x88)
	DC_FIELD(m_uiFlowMap, 0x8C)
	DC_FIELD(m_fFlowSpeed, 0x90)
	DC_FIELD(m_fUScaling, 0x94)
	DC_FIELD(m_fVScaling, 0x98)
	DC_FIELD(m_fNormalUVScale, 0x9C)
	DC_FIELD(m_fWhiteWaterUVScale, 0xA0)
	DC_FIELD(m_fNormalZScale, 0xA4)
	DC_FIELD(m_pMaterial, 0xA8)
	DC_FIELD(m_vWhiteWaterColour, 0xB0)
	DC_FIELD(m_vSparkleColour, 0xC0)
	DC_FIELD(m_vFresnel, 0xD0)
	DC_FIELD(m_vRefraction, 0xE0)
	DC_FIELD(m_vVelocityParams, 0xF0)
	DC_FIELD(m_vWhiteWaterParams, 0x100)
	DC_FIELD(m_vSparkleParams, 0x110)
	DC_FIELD(m_pCubeEnv, 0x120)
	DC_FIELD(m_pDepthFog, 0x128)
	DC_FIELD(m_pNormal, 0x130)
	DC_FIELD(m_pFlowMap, 0x138)
	DC_FIELD(m_unknown140, 0x140)
	DC_FIELD(m_unknown160, 0x160)
	DC_FIELD(m_unknown180, 0x180)
	DC_FIELD(m_unknown1A0, 0x1A0)
DC_END(0x1C0)

// Libraries/Water/Common/WaterTrailDefinition.h
DC_BEGIN(WaterTrailDefinitionNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_unknown80, 0x80)
	DC_FIELD(m_uvScales, 0x90)
	DC_FIELD(m_uvVelocity, 0xA0)
	DC_FIELD(m_lifeSpan, 0xB0)
	DC_FIELD(m_normalTexture, 0xC0)
	DC_FIELD(m_diffuseTexture, 0xC8)
	DC_FIELD(m_shadow, 0xD0)
	DC_FIELD(m_lightScale, 0xD4)
	DC_FIELD(m_unknownD8, 0xD8)
	DC_FIELD(m_version, 0xE0)
	DC_FIELD(m_normalTextureHash, 0xE4)
	DC_FIELD(m_diffuseTextureHash, 0xE8)
	DC_FIELD(m_debugFlags, 0xEC)
	DC_FIELD(m_unknownF0, 0xF0)
	DC_FIELD(m_unknown110, 0x110)
DC_END(0x130)

// Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h
DC_BEGIN(WeaponPodCollisionListener)
	DC_IN(SlCollisionListener)
	DC_FIELD(m_pPod, 0x8)
DC_END(0x10)

DC_BEGIN(WeaponPodDefinitionNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_unknownD0, 0xD0)
	DC_FIELD(m_sendChildMessages, 0xD4)
	DC_FIELD(m_respawnTime, 0xD8)
	DC_FIELD(m_boxWidth, 0xDC)
	DC_FIELD(m_boxHeight, 0xE0)
	DC_FIELD(m_boxDepth, 0xE4)
	DC_FIELD(m_modelOffset, 0xF0)
DC_END(0x100)

DC_BEGIN(WeaponPodInstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_podColourRed, 0x160)
	DC_FIELD(m_podColourGreen, 0x164)
	DC_FIELD(m_podColourBlue, 0x168)
	DC_FIELD(m_unknown16C, 0x16C)
	DC_FIELD(m_typeHash, 0x170)
	DC_FIELD(m_superPod, 0x174)
	DC_FIELD(m_pPickupCallback, 0x178)
	DC_FIELD(m_state, 0x17C)
	DC_FIELD(m_pPickedUpCallback, 0x180)
	DC_FIELD(m_respawnDelay, 0x184)
	DC_FIELD(m_lightColumn, 0x188)
	DC_FIELD(m_halfSize, 0x190)
	DC_FIELD(m_unknown1A0, 0x1A0)
	DC_FIELD(m_pBox, 0x1E0)
	DC_FIELD(m_respawnTime, 0x1E8)
	DC_FIELD(m_activateDelay, 0x1EC)
	DC_FIELD(m_unknown1F0, 0x1F0)
	DC_FIELD(m_pPhantom, 0x210)
	DC_FIELD(m_respawning, 0x218)
	DC_FIELD(m_unknown21C, 0x21C)
	DC_FIELD(m_listener, 0x350)
	DC_FIELD(m_pTracker, 0x360)
	DC_FIELD(m_pAttractRacer, 0x368)
	DC_FIELD(m_navObjectType, 0x370)
	DC_FIELD(m_pickupMask, 0x374)
	DC_FIELD(m_pBehaviour, 0x378)
DC_END(0x380)

// SeAnimation/Common/SeAnimationNodes.h
DC_BEGIN(SeDefinitionAnimatorNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_pSkeleton, 0xD0)
DC_END(0xE0)

DC_BEGIN(SeInstanceAnimatorNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_pStreams, 0x160)
	DC_FIELD(m_pMatrices, 0x168)
	DC_FIELD(m_pAnim, 0x170)
	DC_FIELD(m_animCompletion, 0x174)
	DC_FIELD(m_jointCount, 0x178)
	DC_FIELD(m_channelCount, 0x17A)
	DC_FIELD(m_cell, 0x17C)
	DC_FIELD(m_updateFlags, 0x17E)
DC_END(0x180)

// SeAnimation/Common/SeAnimationStreamNode.h
DC_BEGIN(SeDefinitionAnimationStreamNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_animation, 0x80)
	DC_FIELD(m_unknown84, 0x84)
	DC_FIELD(m_playLooped, 0x88)
	DC_FIELD(m_autoPlay, 0x8C)
DC_END(0x90)

DC_BEGIN(SeInstanceAnimationStreamNode)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_playing, 0x80)
	DC_FIELD(m_playLooped, 0x84)
	DC_FIELD(m_autoPlay, 0x88)
	DC_FIELD(m_reachedEnd, 0x8C)
	DC_FIELD(m_loopCount, 0x90)
	DC_FIELD(m_weight, 0x94)
	DC_FIELD(m_blendTranslateMode, 0x98)
	DC_FIELD(m_blendRotateMode, 0x9C)
	DC_FIELD(m_blendScaleMode, 0xA0)
	DC_FIELD(m_duration, 0xA4)
	DC_FIELD(m_unknownA8, 0xA8)
DC_END(0xB0)

// SeAnimation/Common/SeAnimatorLocator.h
DC_BEGIN(SeDefinitionAnimatorLocatorNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

DC_BEGIN(SeInstanceAnimatorLocatorNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_channel, 0x160)
	DC_FIELD(m_lastJoint, 0x164)
	DC_FIELD(m_pad168, 0x168)
	DC_FIELD(m_pad16C, 0x16C)
DC_END(0x170)

// SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h
DC_BEGIN(SeAudio_Wwise_Event_DefinitionNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_unknownD0, 0xD0)
	DC_FIELD(m_eventName, 0xD4)
	DC_FIELD(m_static, 0xF4)
	DC_FIELD(m_triggered, 0xF8)
	DC_FIELD(m_triggerType, 0xFC)
	DC_FIELD(m_simultaneousPlay, 0x100)
	DC_FIELD(m_gameEvent, 0x104)
	DC_FIELD(m_playingId, 0x108)
	DC_FIELD(m_unknown10C, 0x10C)
	DC_FIELD(m_attenuationScale, 0x110)
	DC_FIELD(m_environmental, 0x114)
	DC_FIELD(m_areaSound, 0x118)
	DC_FIELD(m_comboIndex, 0x11C)
	DC_FIELD(m_prevComboIndex, 0x120)
DC_END(0x130)

// SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h
DC_BEGIN(SeAudio_Wwise_Event_Volume_DefinitionNode)
	DC_IN(SeAudio_Wwise_Event_DefinitionNode)
DC_END(0x130)

// SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h
DC_BEGIN(SeAudio_Wwise_Event_InstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_registered, 0x160)
	DC_FIELD(m_gameObject, 0x164)
	DC_FIELD(m_unknown168, 0x168)
	DC_FIELD(m_pCallBack, 0x16C)
	DC_FIELD(m_viewCulling, 0x174)
	DC_FIELD(m_viewCullingThresh, 0x178)
	DC_FIELD(m_pEnvironment, 0x17C)
	DC_FIELD(m_attenuationOverride, 0x184)
	DC_FIELD(m_attenuationSent, 0x188)
	DC_FIELD(m_unknown18C, 0x18C)
DC_END(0x190)

// SeAudio_Wwise/Common/SeAudio_Wwise_Attributes.h
DC_BEGIN(SeAudio_Wwise_Event_Volume_InstanceNode)
	DC_IN(SeAudio_Wwise_Event_InstanceNode)
	DC_FIELD(m_shape, 0x190)
	DC_FIELD(m_minimumDistanceFromListener, 0x194)
	DC_FIELD(m_radius, 0x198)
	DC_FIELD(m_pad0, 0x19C)
	DC_FIELD(m_halfBounds, 0x1A0)
	DC_FIELD(m_endPoint1, 0x1B0)
	DC_FIELD(m_endPoint2, 0x1C0)
	DC_FIELD(m_inverseWorld, 0x1D0)
	DC_FIELD(m_position, 0x210)
	DC_FIELD(m_moved, 0x250)
	DC_FIELD(m_followListener, 0x254)
	DC_FIELD(m_pad2_0, 0x258)
	DC_FIELD(m_pad2_1, 0x25C)
DC_END(0x260)

// SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h
DC_BEGIN(SeAudio_Wwise_Environment_DefinitionNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_environmentId, 0xD0)
	DC_FIELD(m_envName, 0xD4)
	DC_FIELD(m_volumeRtpc, 0xF4)
	DC_FIELD(m_unknownF8, 0xF8)
	DC_FIELD(m_unknownFC, 0xFC)
DC_END(0x100)

DC_BEGIN(SeAudio_Wwise_Environment_InstanceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_shape, 0x160)
	DC_FIELD(m_fade, 0x164)
	DC_FIELD(m_value, 0x168)
	DC_FIELD(m_radius, 0x16C)
	DC_FIELD(m_width, 0x170)
	DC_FIELD(m_height, 0x174)
	DC_FIELD(m_length, 0x178)
	DC_FIELD(m_stopped, 0x17C)
	DC_FIELD(m_pPatrons, 0x180)
	DC_FIELD(m_inverseMatrix, 0x190)
DC_END(0x1D0)

// SeGI/Common/SeGiDefinitionCameraVolume.h
DC_BEGIN(SeGiDefinitionCameraVolume)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// SeGI/Common/SeGiDefinitionVolume.h
DC_BEGIN(SeGiDefinitionVolume)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// SeGI/Common/SeGINodes.h
DC_BEGIN(SeGiInstanceCameraVolume)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_width, 0x160)
	DC_FIELD(m_height, 0x164)
	DC_FIELD(m_depth, 0x168)
	DC_FIELD(m_snappedWidth, 0x16C)
	DC_FIELD(m_snappedHeight, 0x170)
	DC_FIELD(m_snappedDepth, 0x174)
	DC_FIELD(m_metersPerVoxel, 0x178)
	DC_FIELD(m_voxelsX, 0x17C)
	DC_FIELD(m_voxelsY, 0x180)
	DC_FIELD(m_voxelsZ, 0x184)
	DC_FIELD(m_lastVolumeCount, 0x188)
	DC_FIELD(m_pad18C, 0x18C)
	DC_FIELD(m_boundsMin, 0x190)
	DC_FIELD(m_boundsMax, 0x1A0)
	DC_FIELD(m_worldMin, 0x1B0)
	DC_FIELD(m_worldMax, 0x1C0)
	DC_FIELD(m_snappedPosition, 0x1D0)
	DC_FIELD(m_giDuffuseColourMul, 0x1E0)
	DC_FIELD(m_giSpecularColourMul, 0x1F0)
	DC_FIELD(m_diffuseWeight, 0x200)
	DC_FIELD(m_giDiffuseIntensityMul, 0x204)
	DC_FIELD(m_giSpecularIntensityMul, 0x208)
	DC_FIELD(m_giSpecularPowerMul, 0x20C)
	DC_FIELD(m_textures, 0x210)
	DC_FIELD(m_enableGILighing, 0x228)
	DC_FIELD(m_showGiOnly, 0x22C)
DC_END(0x230)

DC_BEGIN(SeGiInstanceVolume)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_gridOrigin, 0x160)
	DC_FIELD(m_boundsMin, 0x170)
	DC_FIELD(m_boundsMax, 0x180)
	DC_FIELD(m_width, 0x190)
	DC_FIELD(m_height, 0x194)
	DC_FIELD(m_depth, 0x198)
	DC_FIELD(m_gridSpacing, 0x19C)
	DC_FIELD(m_gridWidth, 0x1A0)
	DC_FIELD(m_gridHeight, 0x1A4)
	DC_FIELD(m_gridDepth, 0x1A8)
	DC_FIELD(m_cellSize, 0x1AC)
	DC_FIELD(m_cells, 0x1B0)
DC_END(0x1D0)

// SeParticle/Common/SeParticleAffector.h
DC_BEGIN(SeDefinitionParticleAffectorNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_tuning, 0xD0)
	DC_FIELD(m_pAffector, 0xF0)
	DC_FIELD(m_pSystem, 0xF8)
	DC_FIELD(m_styleBit, 0x100)
	DC_FIELD(m_pad104, 0x104)
DC_END(0x110)

DC_BEGIN(SeInstanceParticleAffectorNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_pAffector, 0x160)
	DC_FIELD(m_scale, 0x168)
	DC_FIELD(m_unknown16C, 0x16C)
	DC_FIELD(m_pSystem, 0x170)
	DC_FIELD(m_pad178, 0x178)
DC_END(0x180)

// SeParticle/Common/SeParticleAffector_Basic.h
DC_BEGIN(SeDefinitionParticleAffectorBasicNode)
	DC_IN(SeDefinitionParticleAffectorNode)
	DC_FIELD(m_forceMode, 0x110)
	DC_FIELD(m_pad114, 0x114)
DC_END(0x120)

// SeParticle/Common/SeParticleAffector_Basic_Attributes.h
DC_BEGIN(SeInstanceParticleAffectorBasicNode)
	DC_IN(SeInstanceParticleAffectorNode)
DC_END(0x180)

// SeParticle/Common/SeParticleAffector_Collision.h
DC_BEGIN(SeInstanceParticleAffectorTurbulanceNode)
	DC_IN(SeInstanceParticleAffectorNode)
DC_END(0x180)

// SeParticle/Common/SeParticleAffector_Turbulance.h
DC_BEGIN(SeDefinitionParticleAffectorTurbulanceNode)
	DC_IN(SeDefinitionParticleAffectorNode)
	DC_FIELD(m_magnitude, 0x110)
	DC_FIELD(m_frequency, 0x120)
	DC_FIELD(m_speed, 0x130)
	DC_FIELD(m_offset, 0x140)
DC_END(0x150)

// SeParticle/Common/SeParticleEmitter.h
DC_BEGIN(SeDefinitionParticleEmitterNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_timingParams, 0xD0)
	DC_FIELD(m_spawnParams, 0x100)
	DC_FIELD(m_iSpawnRateChannel, 0x170)
	DC_FIELD(m_iSpawnSpeedChannel, 0x174)
	DC_FIELD(m_pad178, 0x178)
	DC_FIELD(m_pad17C, 0x17C)
	DC_FIELD(m_pEmitter, 0x180)
	DC_FIELD(m_style, 0x188)
	DC_FIELD(m_pSystemNode, 0x190)
	DC_FIELD(m_uStyleHash, 0x198)
	DC_FIELD(m_styleName, 0x19C)
	DC_FIELD(m_pad1BC, 0x1BC)
DC_END(0x1C0)

DC_BEGIN(SeInstanceParticleEmitterNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_scaleMul, 0x160)
	DC_FIELD(m_colourMul, 0x170)
	DC_FIELD(m_velocityMul, 0x180)
	DC_FIELD(m_fLifeMul, 0x190)
	DC_FIELD(m_fOffsetU, 0x194)
	DC_FIELD(m_fOffsetV, 0x198)
	DC_FIELD(m_pad19C, 0x19C)
	DC_FIELD(m_iSpawnRateChannel, 0x1A0)
	DC_FIELD(m_iSpawnSpeedChannel, 0x1A4)
	DC_FIELD(m_pad1A8, 0x1A8)
	DC_FIELD(m_pad1AC, 0x1AC)
	DC_FIELD(m_pSystemNode, 0x1B0)
	DC_FIELD(m_pEmitter, 0x1B8)
	DC_FIELD(m_previousWorld, 0x1C0)
	DC_FIELD(m_fSpawnRateModifier, 0x200)
	DC_FIELD(m_iSpawnRateFlag, 0x204)
	DC_FIELD(m_unknown208, 0x208)
	DC_FIELD(m_fNoiseOffset, 0x20C)
DC_END(0x210)

// SeParticle/Common/SeParticleReference.h
DC_BEGIN(SeInstanceParticleReferenceNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_sceneTask, 0x160)
	DC_FIELD(m_flags, 0x164)
	DC_FIELD(m_pad168, 0x168)
	DC_FIELD(m_pad16C, 0x16C)
	DC_FIELD(m_relativeToSystem, 0x170)
	DC_FIELD(m_colourAdd, 0x1B0)
	DC_FIELD(m_colourMul, 0x1C0)
DC_END(0x1D0)

// SeParticle/Common/SeParticleReference_Attributes.h
DC_BEGIN(SeDefinitionParticleReferenceNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_referenceSystemName, 0xD0)
	DC_FIELD(m_referenceSystem, 0xF0)
	DC_FIELD(m_hash, 0xF8)
	DC_FIELD(m_padFC, 0xFC)
DC_END(0x100)

// SlParticle/Common/SlParticleStyleTypes.h
DC_BEGIN(SeParticleNodeRef)
	DC_FIELD(m_node, 0x0)
	DC_FIELD(m_hash, 0x8)
	DC_FIELD(m_name, 0xC)
DC_END(0x2C)

DC_BEGIN(SeParticleStyleUserData)
	DC_FIELD(m_texture, 0x0)
	DC_FIELD(m_userDataFlags, 0x8)
	DC_FIELD(m_velStretchMax, 0xC)
	DC_FIELD(m_colourAdd, 0x10)
	DC_FIELD(m_colourMul, 0x20)
	DC_FIELD(m_screenRGBScX, 0x30)
	DC_FIELD(m_screenRGBScY, 0x34)
	DC_FIELD(m_softParticlesOffset, 0x38)
	DC_FIELD(m_softParticlesMultiply, 0x3C)
	DC_FIELD(m_clipNearStart, 0x40)
	DC_FIELD(m_clipNearDist, 0x44)
	DC_FIELD(m_clipFarStart, 0x48)
	DC_FIELD(m_clipFarDist, 0x4C)
	DC_FIELD(m_particleRefractionMul, 0x50)
	DC_FIELD(m_lightAmbientMul, 0x54)
	DC_FIELD(m_lightMul, 0x58)
	DC_FIELD(m_maxClipSize, 0x5C)
DC_END(0x60)

// SeParticle/Common/SeParticleStyle.h
DC_BEGIN(SeDefinitionParticleStyleNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_basics, 0x80)
	DC_FIELD(m_params, 0xD0)
	DC_FIELD(m_render, 0x140)
	DC_FIELD(m_cameraOffset, 0x1A0)
	DC_FIELD(m_maxParticlesPerContainer, 0x1B0)
	DC_FIELD(m_affectorSets, 0x1B4)
	DC_FIELD(m_uvRectAsTiles, 0x1B8)
	DC_FIELD(m_uvRectAsTilesDim, 0x1BC)
	DC_FIELD(m_pStyle, 0x1C0)
	DC_FIELD(m_texture, 0x1C8)
	DC_FIELD(m_spawnEventEmitter, 0x1F4)
	DC_FIELD(m_colourRamp, 0x220)
	DC_FIELD(m_scaleRamp, 0x24C)
DC_END(0x280)

// SeParticle/Common/SeParticleSystemDrawInfo.h
DC_BEGIN(SeParticleDrawInfoArray)
	DC_FIELD(m_pItems, 0x0)
	DC_FIELD(m_count, 0x8)
	DC_FIELD(m_capacity, 0xC)
	DC_FIELD(m_growBy, 0x10)
DC_END(0x14)

// SeParticle/Common/SeParticleSystem.h
DC_BEGIN(SeInstanceParticleSystemNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_pSystem, 0x160)
	DC_FIELD(m_sceneTask, 0x168)
	DC_FIELD(m_layer, 0x16C)
	DC_FIELD(m_colourAdd, 0x170)
	DC_FIELD(m_colourMul, 0x180)
	DC_FIELD(m_drawInfos, 0x190)
DC_END(0x1B0)

// SeParticle/Common/SeParticleSystem_Attributes.h
DC_BEGIN(SeDefinitionParticleSystemNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_flags, 0xD0)
	DC_FIELD(m_pSystem, 0xD4)
	DC_FIELD(m_maxClipSize, 0xDC)
DC_END(0xE0)

// SePhysics/Common/SeCollisionNode.h
DC_BEGIN(SeDefinitionCollisionNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_pResource, 0xD0)
DC_END(0xE0)

DC_BEGIN(SeInstanceCollisionNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_pBody, 0x160)
	DC_FIELD(m_collisionCount, 0x164)
	DC_FIELD(m_active, 0x168)
	DC_FIELD(m_isDynamic, 0x16C)
DC_END(0x170)

// SePostFx/Common/SeFogNode.h
DC_BEGIN(SeFogDefinitionNode)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

DC_BEGIN(SeFogInstanceNode)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_params, 0x80)
DC_END(0xB0)

// SePostFx/Common/SeLensFlareNode.h
DC_BEGIN(SeDefinitionLensFlareNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_state, 0xD0)
	DC_FIELD(m_textureName, 0x600)
	DC_FIELD(m_texture, 0x620)
	DC_FIELD(m_textureHash, 0x628)
	DC_FIELD(m_occluderMaxPixels, 0x62C)
	DC_FIELD(m_lastVisibleSamples, 0x630)
	DC_FIELD(m_occluderSize, 0x634)
	DC_FIELD(m_unknown638, 0x638)
DC_END(0x690)

// SePostFx/Common/SeToneMappingRefNode.h
DC_BEGIN(SeToneMappingRefDefinitionNode)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

// SePostFx/Common/SeToneMappingRefParams.h
DC_BEGIN(SeToneMappingRefParams)
	DC_FIELD(m_middleGrey, 0x0)
	DC_FIELD(m_bloomScale, 0x4)
	DC_FIELD(m_bloomOffset, 0x8)
	DC_FIELD(m_bloomThreshold, 0xC)
	DC_FIELD(m_bloomSettingA, 0x10)
	DC_FIELD(m_bloomSettingB, 0x14)
	DC_FIELD(m_pWindow, 0x18)
	DC_FIELD(m_adaptFrameTime, 0x20)
	DC_FIELD(m_adaptSpeed, 0x24)
	DC_FIELD(m_motionBlurEnabled, 0x28)
	DC_FIELD(m_motionBlurGameUpdate, 0x2C)
	DC_FIELD(m_curve, 0x30)
	DC_FIELD(m_toe, 0x40)
	DC_FIELD(m_filter, 0x50)
	DC_FIELD(m_grade, 0x60)
	DC_FIELD(m_colourBalance, 0x70)
	DC_FIELD(m_colourOffset, 0x80)
	DC_FIELD(m_colourGrading, 0x90)
	DC_FIELD(m_colourGradingTexture, 0xA0)
	DC_FIELD(m_colourGradingResource, 0xA8)
	DC_FIELD(m_guard, 0xAC)
	DC_FIELD(m_unknownB4, 0xB4)
	DC_FIELD(m_motionBlur, 0xB8)
	DC_FIELD(m_motionBlurScale, 0xC8)
	DC_FIELD(m_ssaoFlags, 0xD4)
	DC_FIELD(m_ssao, 0xD8)
	DC_FIELD(m_ssaoSwitches, 0x118)
DC_END(0x128)

// SePostFx/Common/SeToneMappingRefNode_Attributes.h
DC_BEGIN(SeToneMappingRefInstanceNode)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_params, 0x80)
	DC_FIELD(m_textureName, 0x1A8)
DC_END(0x1C8)

// SeRender/Common/SeArea.h
DC_BEGIN(SeDefinitionAreaNode)
	DC_IN(SeDefinitionEntityNode)
DC_END(0xE0)

// SeRender/Common/SeCamera.h
DC_BEGIN(SeDefinitionCameraNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_fov, 0xD0)
	DC_FIELD(m_aspect, 0xD4)
	DC_FIELD(m_nearPlane, 0xD8)
	DC_FIELD(m_farPlane, 0xDC)
	DC_FIELD(m_width, 0xE0)
	DC_FIELD(m_height, 0xE4)
	DC_FIELD(m_flags, 0xE8)
	DC_FIELD(m_padEC, 0xEC)
DC_END(0xF0)

DC_BEGIN(SeInstanceCameraNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_View, 0x160)
	DC_FIELD(m_Projection, 0x1A0)
	DC_FIELD(m_View_Projection, 0x1E0)
	DC_FIELD(m_fov, 0x220)
	DC_FIELD(m_aspect, 0x224)
	DC_FIELD(m_nearPlane, 0x228)
	DC_FIELD(m_farPlane, 0x22C)
	DC_FIELD(m_width, 0x230)
	DC_FIELD(m_height, 0x234)
	DC_FIELD(m_cameraFlags, 0x238)
	DC_FIELD(m_tallerView, 0x23C)
	DC_FIELD(m_frustumPlanes, 0x240)
DC_END(0x2A0)

// SeRender/Common/SeEntity.h
DC_BEGIN(SeInstanceEntityNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_pSceneEntity, 0x160)
	DC_FIELD(m_unknown164, 0x164)
	DC_FIELD(m_unknown168, 0x168)
	DC_FIELD(m_unknown16C, 0x16C)
	DC_FIELD(m_entityFlags, 0x170)
	DC_FIELD(m_sortLayer, 0x174)
	DC_FIELD(m_drawMask, 0x178)
	DC_FIELD(m_pad17C, 0x17C)
DC_END(0x180)

// SeRender/Common/SeDecal.h
DC_BEGIN(SeInstanceEntityDecalsNode)
	DC_IN(SeInstanceEntityNode)
DC_END(0x180)

// SeRender/Common/SeDefinitionShadowNode.h
DC_BEGIN(SeDefinitionShadowNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// SeRender/Common/SeEntityShadow.h
DC_BEGIN(SeDefinitionEntityShadowNode)
	DC_IN(SeDefinitionEntityNode)
DC_END(0xE0)

DC_BEGIN(SeInstanceEntityShadowNode)
	DC_IN(SeInstanceEntityNode)
DC_END(0x180)

// SeRender/Common/SeInstanceAreaNode.h
DC_BEGIN(SeInstanceAreaNode)
	DC_IN(SeInstanceEntityNode)
DC_END(0x180)

// SeRender/Common/SeLightData.h
DC_BEGIN(SeLightData)
	DC_FIELD(m_lightFlags, 0x0)
	DC_FIELD(m_intensity, 0x4)
	DC_FIELD(m_range, 0x8)
	DC_FIELD(m_falloff, 0xC)
	DC_FIELD(m_colour, 0x10)
	DC_FIELD(m_innerAngle, 0x20)
	DC_FIELD(m_outerAngle, 0x24)
	DC_FIELD(m_libraryType, 0x28)
	DC_FIELD(m_attenuation, 0x2C)
DC_END(0x30)

// SeRender/Common/SeLight.h
DC_BEGIN(SeDefinitionLightNode)
	DC_IN(SeDefinitionTransformNode)
	DC_SECOND_BASE(SeLightData, 0xD0, m_lightFlags)
DC_END(0x100)

DC_BEGIN(SeInstanceLightNode)
	DC_IN(SeInstanceTransformNode)
	DC_SECOND_BASE(SeLightData, 0x160, m_lightFlags)
	DC_FIELD(m_sceneLight, 0x190)
	DC_FIELD(m_unknown194, 0x194)
	DC_FIELD(m_library, 0x198)
	DC_FIELD(m_group, 0x19C)
DC_END(0x1A0)

// SeRender/Common/SeShadow_Attributes.h
DC_BEGIN(SeShadowSettings)
	DC_FIELD(m_uCascadeDimensions, 0x0)
	DC_FIELD(m_fManualSplitDistance, 0x10)
	DC_FIELD(m_fFilterScale, 0x20)
	DC_FIELD(m_bAutoSplitDistances, 0x30)
	DC_FIELD(m_iNumSplits, 0x34)
	DC_FIELD(m_fAutoSplitLambda, 0x38)
	DC_FIELD(m_fAutoSplitMaxDist, 0x3C)
	DC_FIELD(m_fLightDist, 0x40)
	DC_FIELD(m_fBlendFactor, 0x44)
	DC_FIELD(m_fBiasOffset, 0x48)
	DC_FIELD(m_fBiasScale, 0x4C)
	DC_FIELD(m_pWindow, 0x50)
	DC_FIELD(m_unknown54, 0x54)
	DC_FIELD(m_fSoftness, 0x58)
	DC_FIELD(m_fLightMatrix, 0x60)
DC_END(0xA0)

// SeRender/Common/SeShadow.h
DC_BEGIN(SeInstanceShadowNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_settings, 0x160)
DC_END(0x200)

// SeRender/Common/SeSky.h
DC_BEGIN(SeDefinitionSkyNode)
	DC_IN(SeDefinitionEntityNode)
DC_END(0xE0)

DC_BEGIN(SeInstanceSkyNode)
	DC_IN(SeInstanceEntityNode)
DC_END(0x180)

// SeRender/Common/SeTexture.h
DC_BEGIN(SeDefinitionTextureNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_texture, 0x80)
	DC_FIELD(m_unknown84, 0x84)
	DC_FIELD(m_pad88, 0x88)
	DC_FIELD(m_pad8C, 0x8C)
DC_END(0x90)

// SeSceneGraph/Common/SeDefinitionFolderNode.h
DC_BEGIN(SeDefinitionFolderNode)
	DC_IN(SeDefinitionTransformNode)
DC_END(0xD0)

// SeSceneGraph/Common/SeInstanceFolderNode.h
DC_BEGIN(SeInstanceFolderNode)
	DC_IN(SeInstanceTransformNode)
DC_END(0x160)

// SeSceneGraph/Common/SeLocator.h
DC_BEGIN(SeInstanceLocatorNode)
	DC_IN(SeInstanceTransformNode)
DC_END(0x160)

// SeUtils/Common/SeDefinitionTimelineNode.h
DC_BEGIN(SeDefinitionTimelineNode)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

// SlUtils/Common/SlRamp.h
DC_BEGIN(SlRampVector4)
	DC_FIELD(m_positions, 0x0)
	DC_FIELD(m_values, 0x20)
	DC_FIELD(m_pLookup, 0x40)
	DC_FIELD(m_lookupDirty, 0x48)
	DC_FIELD(m_count, 0x4C)
DC_END(0x50)

// SeUtils/Common/SeRamp.h
DC_BEGIN(SeDefinitionRampNodeVector4)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_ramp, 0x80)
DC_END(0xD0)

// SeUtils/Common/SeSpline.h
DC_BEGIN(SeDefinitionSplineNode)
	DC_IN(SeDefinitionTransformNode)
	DC_FIELD(m_splineFlags, 0xD0)
DC_END(0xE0)

DC_BEGIN(SeInstanceSplineNode)
	DC_IN(SeInstanceTransformNode)
	DC_FIELD(m_frames, 0x160)
	DC_FIELD(m_unknown178, 0x178)
	DC_FIELD(m_splineFlags, 0x180)
	DC_FIELD(m_debugColour, 0x184)
DC_END(0x190)

// SeUtils/Common/SeTimeLineNodes.h
DC_BEGIN(SeDefinitionTimeLineEventBaseNode)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_activation, 0x80)
	DC_FIELD(m_duration, 0x84)
	DC_FIELD(m_unknown88, 0x88)
DC_END(0x90)

// SeUtils/Common/SeTimeLineFlowControlEvents.h
DC_BEGIN(SeDefinitionTimeLineFlowControlEvent)
	DC_IN(SeDefinitionTimeLineEventBaseNode)
	DC_FIELD(m_autoLoopCountReset, 0x90)
	DC_FIELD(m_loopCount, 0x94)
DC_END(0x98)

// SeUtils/Common/SeTimeLineNodes.h
DC_BEGIN(SeInstanceTimeLineEventNodeBase)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_fired, 0x80)
	DC_FIELD(m_activation, 0x84)
	DC_FIELD(m_duration, 0x88)
	DC_FIELD(m_end, 0x8C)
	DC_FIELD(m_timeline, 0x90)
	DC_FIELD(m_unknown98, 0x98)
DC_END(0xA0)

// SeUtils/Common/SeTimeLineFlowControlEvents.h
DC_BEGIN(SeInstanceTimeLineFlowControlEvent)
	DC_IN(SeInstanceTimeLineEventNodeBase)
	DC_FIELD(m_loops, 0xA0)
DC_END(0xA4)

// SeUtils/Common/TimeLineEventMessage.h
DC_BEGIN(TimeLineEventMessage)
	DC_FIELD(m_destination, 0x0)
	DC_FIELD(m_message, 0x4)
	DC_FIELD(m_value, 0x8)
	DC_FIELD(m_destinationUid, 0xC)
	DC_FIELD(m_destinationNode, 0x10)
	DC_FIELD(m_unknown18, 0x18)
DC_END(0x20)

// SeUtils/Common/SeTimeLineNodes.h
DC_BEGIN(SeDefinitionTimeLineEventNode)
	DC_IN(SeDefinitionTimeLineEventBaseNode)
	DC_FIELD(m_startMessage, 0x90)
	DC_FIELD(m_endMessage, 0xB0)
DC_END(0xD0)

DC_BEGIN(SeInstanceTimeLineEventNode)
	DC_IN(SeInstanceTimeLineEventNodeBase)
	DC_FIELD(m_startNode, 0xA0)
	DC_FIELD(m_startUid, 0xA8)
	DC_FIELD(m_endUid, 0xAC)
	DC_FIELD(m_endNode, 0xB0)
	DC_FIELD(m_unknownB8, 0xB8)
	DC_FIELD(m_unknownBC, 0xBC)
DC_END(0xC0)

DC_BEGIN(SeInstanceTimelineNode)
	DC_IN(SeInstanceNode)
	DC_FIELD(m_endTime, 0x80)
	DC_FIELD(m_length, 0x84)
	DC_FIELD(m_hideAtEnd, 0x88)
	DC_FIELD(m_unknown8C, 0x8C)
DC_END(0x90)

// SeUtils/Common/SeTimeLinePerformAction.h
DC_BEGIN(SeDefinitionTimeLinePerformAction)
	DC_IN(SeDefinitionTimeLineEventBaseNode)
DC_END(0x90)

DC_BEGIN(SeInstanceTimeLinePerformAction)
	DC_IN(SeInstanceTimeLineEventNodeBase)
	DC_FIELD(m_startAction, 0xA0)
	DC_FIELD(m_startRecipient, 0xA4)
	DC_FIELD(m_startUid, 0xAC)
	DC_FIELD(m_endAction, 0xB0)
	DC_FIELD(m_endUid, 0xB4)
	DC_FIELD(m_endRecipient, 0xB8)
	DC_FIELD(m_updateAction, 0xC0)
	DC_FIELD(m_bitIndex, 0xC4)
	DC_FIELD(m_unknownC8, 0xC8)
	DC_FIELD(m_unknownCC, 0xCC)
	DC_FIELD(m_lastRecipientWorld, 0xD0)
DC_END(0x110)

// SeWorkspace/Common/SeProject.h
DC_BEGIN(SeProject)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_files, 0x80)
	DC_FIELD(m_unknown8C, 0x8C)
	DC_FIELD(m_definitions, 0x90)
	DC_FIELD(m_unknown9C, 0x9C)
	DC_FIELD(m_instances, 0xA0)
	DC_FIELD(m_unknownAC, 0xAC)
	DC_FIELD(m_masterProject, 0xB0)
	DC_FIELD(m_projectFlags, 0xB4)
	DC_FIELD(m_unknownB8, 0xB8)
DC_END(0xC0)

// SeWorkspace/Common/SeProject_Attributes.h
DC_BEGIN(SeProjectEnd)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

// SeWorkspace/Common/SeWorkspace.h
DC_BEGIN(SeWorkspace)
	DC_IN(SeDefinitionNode)
	DC_FIELD(m_nodes, 0x80)
	DC_FIELD(m_unknown8C, 0x8C)
DC_END(0x90)

// SeWorkspace/Common/SeWorkspace_Attributes.h
DC_BEGIN(SeWorkspaceEnd)
	DC_IN(SeDefinitionNode)
DC_END(0x80)

namespace
{
	const DataConvert::ResourceType kTypes[] =
	{
		{ "WeaponPodDefinitionNode", &DataConvert::LayoutOf<WeaponPodDefinitionNode>::kLayout },
		{ "SeDefinitionAnimationStreamNode", &DataConvert::LayoutOf<SeDefinitionAnimationStreamNode>::kLayout },
		{ "SeInstanceEntityNode", &DataConvert::LayoutOf<SeInstanceEntityNode>::kLayout },
		{ "SeInstanceAnimationStreamNode", &DataConvert::LayoutOf<SeInstanceAnimationStreamNode>::kLayout },
		{ "SeInstanceAnimatorNode", &DataConvert::LayoutOf<SeInstanceAnimatorNode>::kLayout },
		{ "SeDefinitionLocatorNode", &DataConvert::LayoutOf<SeDefinitionLocatorNode>::kLayout },
		{ "SeInstanceLightNode", &DataConvert::LayoutOf<SeInstanceLightNode>::kLayout },
		{ "SeDefinitionEntityNode", &DataConvert::LayoutOf<SeDefinitionEntityNode>::kLayout },
		{ "SeInstanceLocatorNode", &DataConvert::LayoutOf<SeInstanceLocatorNode>::kLayout },
		{ "SeInstanceFolderNode", &DataConvert::LayoutOf<SeInstanceFolderNode>::kLayout },
		{ "SeInstanceParticleEmitterNode", &DataConvert::LayoutOf<SeInstanceParticleEmitterNode>::kLayout },
		{ "SeDefinitionFolderNode", &DataConvert::LayoutOf<SeDefinitionFolderNode>::kLayout },
		{ "TriggerPhantomInstanceNode", &DataConvert::LayoutOf<TriggerPhantomInstanceNode>::kLayout },
		{ "SeInstanceTimeLineEventNode", &DataConvert::LayoutOf<SeInstanceTimeLineEventNode>::kLayout },
		{ "SeInstanceCollisionNode", &DataConvert::LayoutOf<SeInstanceCollisionNode>::kLayout },
		{ "WeaponPodInstanceNode", &DataConvert::LayoutOf<WeaponPodInstanceNode>::kLayout },
		{ "SeAudio_Wwise_Event_InstanceNode", &DataConvert::LayoutOf<SeAudio_Wwise_Event_InstanceNode>::kLayout },
		{ "SeDefinitionTextureNode", &DataConvert::LayoutOf<SeDefinitionTextureNode>::kLayout },
		{ "SeInstanceTimelineNode", &DataConvert::LayoutOf<SeInstanceTimelineNode>::kLayout },
		{ "SeDefinitionParticleEmitterNode", &DataConvert::LayoutOf<SeDefinitionParticleEmitterNode>::kLayout },
		{ "SeDefinitionParticleStyleNode", &DataConvert::LayoutOf<SeDefinitionParticleStyleNode>::kLayout },
		{ "SeDefinitionAnimatorNode", &DataConvert::LayoutOf<SeDefinitionAnimatorNode>::kLayout },
		{ "TriggerPhantomDefinitionNode", &DataConvert::LayoutOf<TriggerPhantomDefinitionNode>::kLayout },
		{ "SeInstanceParticleSystemNode", &DataConvert::LayoutOf<SeInstanceParticleSystemNode>::kLayout },
		{ "SeInstanceParticleReferenceNode", &DataConvert::LayoutOf<SeInstanceParticleReferenceNode>::kLayout },
		{ "SeDefinitionTimeLineEventNode", &DataConvert::LayoutOf<SeDefinitionTimeLineEventNode>::kLayout },
		{ "CameoObjectInstanceNode", &DataConvert::LayoutOf<CameoObjectInstanceNode>::kLayout },
		{ "SeInstanceParticleAffectorBasicNode", &DataConvert::LayoutOf<SeInstanceParticleAffectorBasicNode>::kLayout },
		{ "SeDefinitionParticleSystemNode", &DataConvert::LayoutOf<SeDefinitionParticleSystemNode>::kLayout },
		{ "SeDefinitionTimelineNode", &DataConvert::LayoutOf<SeDefinitionTimelineNode>::kLayout },
		{ "SeProject", &DataConvert::LayoutOf<SeProject>::kLayout },
		{ "SeProjectEnd", &DataConvert::LayoutOf<SeProjectEnd>::kLayout },
		{ "SeDefinitionLightNode", &DataConvert::LayoutOf<SeDefinitionLightNode>::kLayout },
		{ "CameoObjectDefinitionNode", &DataConvert::LayoutOf<CameoObjectDefinitionNode>::kLayout },
		{ "SeDefinitionCollisionNode", &DataConvert::LayoutOf<SeDefinitionCollisionNode>::kLayout },
		{ "SeDefinitionSplineNode", &DataConvert::LayoutOf<SeDefinitionSplineNode>::kLayout },
		{ "DynamicObjectInstanceNode", &DataConvert::LayoutOf<DynamicObjectInstanceNode>::kLayout },
		{ "SeDefinitionParticleAffectorBasicNode", &DataConvert::LayoutOf<SeDefinitionParticleAffectorBasicNode>::kLayout },
		{ "SeAudio_Wwise_Event_DefinitionNode", &DataConvert::LayoutOf<SeAudio_Wwise_Event_DefinitionNode>::kLayout },
		{ "SeDefinitionCameraNode", &DataConvert::LayoutOf<SeDefinitionCameraNode>::kLayout },
		{ "SeInstanceTimeLinePerformAction", &DataConvert::LayoutOf<SeInstanceTimeLinePerformAction>::kLayout },
		{ "DynamicObjectDefinitionNode", &DataConvert::LayoutOf<DynamicObjectDefinitionNode>::kLayout },
		{ "SeInstanceCameraNode", &DataConvert::LayoutOf<SeInstanceCameraNode>::kLayout },
		{ "SeDefinitionTimeLinePerformAction", &DataConvert::LayoutOf<SeDefinitionTimeLinePerformAction>::kLayout },
		{ "SeDefinitionEntityShadowNode", &DataConvert::LayoutOf<SeDefinitionEntityShadowNode>::kLayout },
		{ "SeInstanceEntityShadowNode", &DataConvert::LayoutOf<SeInstanceEntityShadowNode>::kLayout },
		{ "SeAudio_Wwise_Event_Volume_InstanceNode", &DataConvert::LayoutOf<SeAudio_Wwise_Event_Volume_InstanceNode>::kLayout },
		{ "SeDefinitionTimeLineFlowControlEvent", &DataConvert::LayoutOf<SeDefinitionTimeLineFlowControlEvent>::kLayout },
		{ "SeInstanceSplineNode", &DataConvert::LayoutOf<SeInstanceSplineNode>::kLayout },
		{ "SeInstanceTimeLineFlowControlEvent", &DataConvert::LayoutOf<SeInstanceTimeLineFlowControlEvent>::kLayout },
		{ "SeDefinitionParticleReferenceNode", &DataConvert::LayoutOf<SeDefinitionParticleReferenceNode>::kLayout },
		{ "SeInstanceParticleAffectorTurbulanceNode", &DataConvert::LayoutOf<SeInstanceParticleAffectorTurbulanceNode>::kLayout },
		{ "WaveGenInstanceNode", &DataConvert::LayoutOf<WaveGenInstanceNode>::kLayout },
		{ "SeInstanceEntityDecalsNode", &DataConvert::LayoutOf<SeInstanceEntityDecalsNode>::kLayout },
		{ "SeAudio_Wwise_Environment_InstanceNode", &DataConvert::LayoutOf<SeAudio_Wwise_Environment_InstanceNode>::kLayout },
		{ "SeInstanceAreaNode", &DataConvert::LayoutOf<SeInstanceAreaNode>::kLayout },
		{ "Water13DefNode", &DataConvert::LayoutOf<Water13DefNode>::kLayout },
		{ "SeInstanceSkyNode", &DataConvert::LayoutOf<SeInstanceSkyNode>::kLayout },
		{ "Water13SurfaceWavesDefNode", &DataConvert::LayoutOf<Water13SurfaceWavesDefNode>::kLayout },
		{ "SeAudio_Wwise_Event_Volume_DefinitionNode", &DataConvert::LayoutOf<SeAudio_Wwise_Event_Volume_DefinitionNode>::kLayout },
		{ "SeDefinitionSkyNode", &DataConvert::LayoutOf<SeDefinitionSkyNode>::kLayout },
		{ "Water13InstanceNode", &DataConvert::LayoutOf<Water13InstanceNode>::kLayout },
		{ "SeFogInstanceNode", &DataConvert::LayoutOf<SeFogInstanceNode>::kLayout },
		{ "SeToneMappingRefDefinitionNode", &DataConvert::LayoutOf<SeToneMappingRefDefinitionNode>::kLayout },
		{ "SeGiDefinitionCameraVolume", &DataConvert::LayoutOf<SeGiDefinitionCameraVolume>::kLayout },
		{ "SeGiDefinitionVolume", &DataConvert::LayoutOf<SeGiDefinitionVolume>::kLayout },
		{ "SeDefinitionShadowNode", &DataConvert::LayoutOf<SeDefinitionShadowNode>::kLayout },
		{ "SeToneMappingRefInstanceNode", &DataConvert::LayoutOf<SeToneMappingRefInstanceNode>::kLayout },
		{ "SeInstanceShadowNode", &DataConvert::LayoutOf<SeInstanceShadowNode>::kLayout },
		{ "SeWorkspace", &DataConvert::LayoutOf<SeWorkspace>::kLayout },
		{ "SeWorkspaceEnd", &DataConvert::LayoutOf<SeWorkspaceEnd>::kLayout },
		{ "CatchupRespotInstanceNode", &DataConvert::LayoutOf<CatchupRespotInstanceNode>::kLayout },
		{ "SeFogDefinitionNode", &DataConvert::LayoutOf<SeFogDefinitionNode>::kLayout },
		{ "SeGiInstanceVolume", &DataConvert::LayoutOf<SeGiInstanceVolume>::kLayout },
		{ "SeGiInstanceCameraVolume", &DataConvert::LayoutOf<SeGiInstanceCameraVolume>::kLayout },
		{ "SeDefinitionParticleAffectorTurbulanceNode", &DataConvert::LayoutOf<SeDefinitionParticleAffectorTurbulanceNode>::kLayout },
		{ "WaveGenDefinitionNode", &DataConvert::LayoutOf<WaveGenDefinitionNode>::kLayout },
		{ "WaterShader4DefinitionNode", &DataConvert::LayoutOf<WaterShader4DefinitionNode>::kLayout },
		{ "SeDefinitionRampNodeVector4", &DataConvert::LayoutOf<SeDefinitionRampNodeVector4>::kLayout },
		{ "SeAudio_Wwise_Environment_DefinitionNode", &DataConvert::LayoutOf<SeAudio_Wwise_Environment_DefinitionNode>::kLayout },
		{ "SeDefinitionAreaNode", &DataConvert::LayoutOf<SeDefinitionAreaNode>::kLayout },
		{ "CatchupRespotDefinitionNode", &DataConvert::LayoutOf<CatchupRespotDefinitionNode>::kLayout },
		{ "SeDefinitionLensFlareNode", &DataConvert::LayoutOf<SeDefinitionLensFlareNode>::kLayout },
		{ "SeDefinitionAnimatorLocatorNode", &DataConvert::LayoutOf<SeDefinitionAnimatorLocatorNode>::kLayout },
		{ "SeInstanceAnimatorLocatorNode", &DataConvert::LayoutOf<SeInstanceAnimatorLocatorNode>::kLayout },
		{ "CameraShakeParamsInstance", &DataConvert::LayoutOf<CameraShakeParamsInstance>::kLayout },
		{ "WaterShader2DefinitionNode", &DataConvert::LayoutOf<WaterShader2DefinitionNode>::kLayout },
		{ "SeDefinitionTimeLineEventBaseNode", &DataConvert::LayoutOf<SeDefinitionTimeLineEventBaseNode>::kLayout },
		{ "CameraShakeParamsDef", &DataConvert::LayoutOf<CameraShakeParamsDef>::kLayout },
		{ "TidalWaveGenDefinitionNode", &DataConvert::LayoutOf<TidalWaveGenDefinitionNode>::kLayout },
		{ "ScreenPortalDefNode", &DataConvert::LayoutOf<ScreenPortalDefNode>::kLayout },
		{ "DriftZoneDefinitionNode", &DataConvert::LayoutOf<DriftZoneDefinitionNode>::kLayout },
		{ "ScreenSplashDefNode", &DataConvert::LayoutOf<ScreenSplashDefNode>::kLayout },
		{ "NavPathDefinitionNode", &DataConvert::LayoutOf<NavPathDefinitionNode>::kLayout },
		{ "TrafficManagerDefinitionNode", &DataConvert::LayoutOf<TrafficManagerDefinitionNode>::kLayout },
		{ "TrafficManagerInstanceNode", &DataConvert::LayoutOf<TrafficManagerInstanceNode>::kLayout },
		{ "SurfaceWaveSwapDefinitionNode", &DataConvert::LayoutOf<SurfaceWaveSwapDefinitionNode>::kLayout },
		{ "NavPathNodeDefinitionNode", &DataConvert::LayoutOf<NavPathNodeDefinitionNode>::kLayout },
		{ "LavaShader1DefinitionNode", &DataConvert::LayoutOf<LavaShader1DefinitionNode>::kLayout },
		{ "AfterburnerWaterShaderDefinitionNode", &DataConvert::LayoutOf<AfterburnerWaterShaderDefinitionNode>::kLayout },
		{ "TidalWaveGenInstanceNode", &DataConvert::LayoutOf<TidalWaveGenInstanceNode>::kLayout },
		{ "SurfaceWaveSwapInstanceNode", &DataConvert::LayoutOf<SurfaceWaveSwapInstanceNode>::kLayout },
		{ "DistanceRespotDefinitionNode", &DataConvert::LayoutOf<DistanceRespotDefinitionNode>::kLayout },
		{ "WaterTrailDefinitionNode", &DataConvert::LayoutOf<WaterTrailDefinitionNode>::kLayout },
		{ "JumboMapDefinitionNode", &DataConvert::LayoutOf<JumboMapDefinitionNode>::kLayout },
	};
}

const DataConvert::ResourceType* DataConvert::GetNodeTypes(unsigned int* count)
{
	*count = sizeof(kTypes) / sizeof(kTypes[0]);
	return kTypes;
}
