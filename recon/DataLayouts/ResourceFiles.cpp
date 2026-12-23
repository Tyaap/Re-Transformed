// ResourceFiles.cpp: the classes the resource files (.cpu.spc) hold as they are: SlResourceDatabase_RegisterData uses each chunk's
// object where it was loaded and relocates the pointers in it, and a registered node class whose size differs
// from the size the file gives is refused (RttiSlRegisterHandler).
// Changing one of these sizes or member offsets breaks reading that data. The classes the 64-bit build converts are checked where
// their layouts are (recon/Libraries/DataConvert/Common/NodeLayouts.cpp, ModelLayouts.cpp, ResourceLayouts.cpp); those here have no
// pointers and are the same in both builds.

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
#include "SePostFx/Common/SeFogInstanceParams.h"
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

// Libraries/TriggerPhantom/Common/Source/TriggerPhantomTypes.h
static_assert(sizeof(TriggerPhantomAttachedFlags) == 0x4, "layout of TriggerPhantomAttachedFlags");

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

// SeCore/Common/SeNodeBase.h
static_assert(sizeof(SeNodeBaseBits) == 0x4, "layout of SeNodeBaseBits");

// SeGI/Common/SeGiTypes.h
static_assert(sizeof(SeGiLightingCell) == 0x30, "layout of SeGiLightingCell");
static_assert(offsetof(SeGiLightingCell, m_rows) == 0x0, "layout of SeGiLightingCell");

// SePostFx/Common/SeFogInstanceParams.h
static_assert(sizeof(SeFogInstanceParams) == 0x30, "layout of SeFogInstanceParams");
static_assert(offsetof(SeFogInstanceParams, m_colour) == 0x0, "layout of SeFogInstanceParams");
static_assert(offsetof(SeFogInstanceParams, m_intensity) == 0x10, "layout of SeFogInstanceParams");
static_assert(offsetof(SeFogInstanceParams, m_enabled) == 0x14, "layout of SeFogInstanceParams");
static_assert(offsetof(SeFogInstanceParams, m_near) == 0x18, "layout of SeFogInstanceParams");
static_assert(offsetof(SeFogInstanceParams, m_far) == 0x1C, "layout of SeFogInstanceParams");
static_assert(offsetof(SeFogInstanceParams, m_density) == 0x20, "layout of SeFogInstanceParams");
static_assert(offsetof(SeFogInstanceParams, m_groundFog) == 0x24, "layout of SeFogInstanceParams");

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

// SeRender/Common/SeCamera.h
static_assert(sizeof(SeCameraPlane) == 0x10, "layout of SeCameraPlane");
static_assert(offsetof(SeCameraPlane, m_plane) == 0x0, "layout of SeCameraPlane");
static_assert(sizeof(SeInstanceCameraNode::Flags) == 0x4, "layout of SeInstanceCameraNode::Flags");
static_assert(offsetof(SeInstanceCameraNode::Flags, m_bSeInstanceCameraNodeFlags) == 0x0, "layout of SeInstanceCameraNode::Flags");

// SeRender/Common/SeEntity.h
static_assert(sizeof(SeInstanceEntityNode::Flags) == 0x4, "layout of SeInstanceEntityNode::Flags");
static_assert(offsetof(SeInstanceEntityNode::Flags, m_SeInstanceEntityNodeFlagsStorage) == 0x0, "layout of SeInstanceEntityNode::Flags");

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

// SlAnimation/Common/SlAnimCompletion.h
static_assert(sizeof(SlAnimCompletion) == 0x4, "layout of SlAnimCompletion");
static_assert(offsetof(SlAnimCompletion, m_state) == 0x0, "layout of SlAnimCompletion");

// SlCore/Common/SlColourf.h
static_assert(sizeof(SlColourf<0,1,2,3>) == 0x10, "layout of SlColourf<0,1,2,3>");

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
static_assert(sizeof(SlMorphData) == 0xC, "layout of SlMorphData");
static_assert(offsetof(SlMorphData, m_numTargets) == 0x0, "layout of SlMorphData");
static_assert(offsetof(SlMorphData, m_componentCounts) == 0x4, "layout of SlMorphData");
static_assert(offsetof(SlMorphData, m_tables) == 0x8, "layout of SlMorphData");

// SlModel/Common/SlModelResource.h
static_assert(sizeof(SlModelCullSphere) == 0x30, "layout of SlModelCullSphere");
static_assert(offsetof(SlModelCullSphere, m_sphere) == 0x0, "layout of SlModelCullSphere");
static_assert(offsetof(SlModelCullSphere, m_boxCentre) == 0x10, "layout of SlModelCullSphere");
static_assert(offsetof(SlModelCullSphere, m_boxExtent) == 0x20, "layout of SlModelCullSphere");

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
static_assert(sizeof(SlCameraPerlinNoise) == 0x18, "layout of SlCameraPerlinNoise");
static_assert(offsetof(SlCameraPerlinNoise, m_fYawScale) == 0x0, "layout of SlCameraPerlinNoise");
static_assert(offsetof(SlCameraPerlinNoise, m_fPitchScale) == 0x4, "layout of SlCameraPerlinNoise");
static_assert(offsetof(SlCameraPerlinNoise, m_fRollScale) == 0x8, "layout of SlCameraPerlinNoise");
static_assert(offsetof(SlCameraPerlinNoise, m_fPerlinPersistence) == 0xC, "layout of SlCameraPerlinNoise");
static_assert(offsetof(SlCameraPerlinNoise, m_uPerlinOctaves) == 0x10, "layout of SlCameraPerlinNoise");
static_assert(offsetof(SlCameraPerlinNoise, m_fSmooth) == 0x14, "layout of SlCameraPerlinNoise");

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
static_assert(sizeof(SlResourceMeshNode) == 0x30, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_centre) == 0x0, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_half) == 0x10, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_left) == 0x20, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_right) == 0x24, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_leaf) == 0x28, "layout of SlResourceMeshNode");
static_assert(offsetof(SlResourceMeshNode, m_mask) == 0x2C, "layout of SlResourceMeshNode");
static_assert(sizeof(SlResourceMeshTriangle) == 0x28, "layout of SlResourceMeshTriangle");
static_assert(offsetof(SlResourceMeshTriangle, m_vertices) == 0x0, "layout of SlResourceMeshTriangle");
static_assert(offsetof(SlResourceMeshTriangle, m_material) == 0x24, "layout of SlResourceMeshTriangle");
static_assert(sizeof(SlResourceMeshWord) == 0x4, "layout of SlResourceMeshWord");
static_assert(offsetof(SlResourceMeshWord, m_count) == 0x0, "layout of SlResourceMeshWord");
static_assert(offsetof(SlResourceMeshWord, m_value) == 0x0, "layout of SlResourceMeshWord");

// SlRender/Common/SlConstantBuffer.h
static_assert(sizeof(SlConstantRegisterRange) == 0xC, "layout of SlConstantRegisterRange");
static_assert(offsetof(SlConstantRegisterRange, m_offset) == 0x0, "layout of SlConstantRegisterRange");
static_assert(offsetof(SlConstantRegisterRange, m_register) == 0x4, "layout of SlConstantRegisterRange");
static_assert(offsetof(SlConstantRegisterRange, m_count) == 0x8, "layout of SlConstantRegisterRange");
static_assert(sizeof(SlConstantRegisterTable) == 0x10, "layout of SlConstantRegisterTable");
static_assert(offsetof(SlConstantRegisterTable, m_count) == 0x0, "layout of SlConstantRegisterTable");
static_assert(offsetof(SlConstantRegisterTable, m_ranges) == 0x4, "layout of SlConstantRegisterTable");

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

// SlRender/Common/SlVertexElement.h
static_assert(sizeof(SlVertexElement) == 0x8, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_stream) == 0x0, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_pad1) == 0x1, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_offset) == 0x2, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_type) == 0x4, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_count) == 0x5, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_usageAndIndex) == 0x6, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_usage) == 0x6, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_usageIndex) == 0x7, "layout of SlVertexElement");
static_assert(offsetof(SlVertexElement, m_words) == 0x0, "layout of SlVertexElement");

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

// SlSceneManager/Common/SlSamplerState.h
static_assert(sizeof(SlSamplerStateBits) == 0x4, "layout of SlSamplerStateBits");
static_assert(sizeof(SlSamplerWords) == 0x8, "layout of SlSamplerWords");
static_assert(offsetof(SlSamplerWords, m_values) == 0x0, "layout of SlSamplerWords");
static_assert(offsetof(SlSamplerWords, m_bits) == 0x0, "layout of SlSamplerWords");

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

