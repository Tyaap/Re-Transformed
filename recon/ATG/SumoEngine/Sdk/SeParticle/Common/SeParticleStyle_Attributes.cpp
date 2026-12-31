#include "SeParticleStyle.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticleEmitter.h"
#include "SeUtils/Common/SeRamp.h"
#include "SeRender/Common/SeTexture.h"

class SeMenu;

// Created (OnCreate), then the particle style built from it
int SeDefinitionParticleStyleNode::OnCreatedObjectFromFile()
{
	OnCreate();
	ReflectAttributeChanges();
	return 1;
}

void SeDefinitionParticleStyleNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0051F9E0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType. Member names follow the attribute names.
void SeDefinitionParticleStyleNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_metaFileSerialise = 1;
	attributes->AddChild("MaxParticlesPerContainer", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_maxParticlesPerContainer, 1, -1, -1, 0);
	attributes->AddChild("Misc Params", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const lifetime = attributes->AddChild("Lifetime", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_basics.m_lifetime, 1, -1, -1, 0);
	lifetime->m_type.m_fMin = 0.0f;
	lifetime->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const lifetimeRandom = attributes->AddChild("Lifetime_Random", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_basics.m_lifetimeRandom, 1, -1, -1, 0);
	lifetimeRandom->m_type.m_fMin = 0.0f;
	lifetimeRandom->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("Acceleration", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_acceleration, 1, -1, -1, 0);
	attributes->AddChild("CameraOffset", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_cameraOffset, 1, -1, -1, 0);
	attributes->AddChild("Scale Params", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Scale", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_basics.m_scale, 1, -1, -1, 0);
	attributes->AddChild("Scale_Random", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_basics.m_scaleRandom, 1, -1, -1, 0);
	attributes->AddChild("LockScaleAxes", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, 0, -1, 0);
	attributes->AddChild("ScalePerSecond", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scalePerSecond, 1, -1, -1, 0);
	SeAttribute* const scaleMode = attributes->AddChild("Scale_Mode", SeDataType(0x505, 0, 0x7FFFFFFF), &m_params.m_scaleMode, 1, -1, -1, 0);
	scaleMode->AddEnumValue("NONE", 0);
	scaleMode->AddEnumValue("LINEAR IN", 1);
	scaleMode->AddEnumValue("LINEAR OUT", 2);
	scaleMode->AddEnumValue("SCURVE IN", 3);
	scaleMode->AddEnumValue("SCURVE OUT", 4);
	scaleMode->AddEnumValue("WAVE IN-OUT", 5);
	scaleMode->AddEnumValue("WAVE OUT-IN", 6);
	scaleMode->AddEnumValue("ZERO AB ZERO", 7);
	attributes->AddChild("Scale_Fade_As_Lifetime", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 2, -1, 0);
	attributes->AddChild("Scale_Fade_ValA", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scaleFadeValA, 1, -1, -1, 0);
	attributes->AddChild("Scale_Fade_ValB", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scaleFadeValB, 1, -1, -1, 0);
	attributes->AddChild("Scale_Fade_Start", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scaleFadeStart, 1, -1, -1, 0);
	attributes->AddChild("Scale_Fade_Duration", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scaleFadeDuration, 1, -1, -1, 0);
	attributes->AddChild("ScaleNoise", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 28, -1, 0);
	attributes->AddChild("ScaleNoiseBase", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scaleNoiseBase, 1, -1, -1, 0);
	attributes->AddChild("ScaleNoiseRange", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scaleNoiseRange, 1, -1, -1, 0);
	attributes->AddChild("ScaleNoiseSpeed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_scaleNoiseSpeed, 1, -1, -1, 0);
	SeAttribute* const scaleRamp = attributes->AddChild("ScaleRamp", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_scaleRamp.m_node, 1, -1, -1, 0);
	scaleRamp->AddPickerType(SeDefinitionRampNodeVector4::m_SE_RTTI.m_pName);
	attributes->AddChild("m_uiLocalRampScaleUID", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_scaleRamp.m_hash, 1, -1, -1, 0);
	attributes->AddChild("ScaleRampName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_scaleRamp.m_name, 1, -1, -1, 0);
	attributes->AddChild("Colour Params", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("As_HSV", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, 2, -1, 0);
	attributes->AddChild("Colour", SeDataType(0x110, 0, 0x7FFFFFFF), &m_basics.m_colour, 1, -1, -1, 0);
	attributes->AddChild("Colour_Random", SeDataType(0x110, 0, 0x7FFFFFFF), &m_basics.m_colourRandom, 1, -1, -1, 0);
	attributes->AddChild("LockColourChannels", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, 1, -1, 0);
	SeAttribute* const alphaMode = attributes->AddChild("Alpha_Mode", SeDataType(0x505, 0, 0x7FFFFFFF), &m_params.m_alphaMode, 1, -1, -1, 0);
	alphaMode->AddEnumValue("NONE", 0);
	alphaMode->AddEnumValue("LINEAR IN", 1);
	alphaMode->AddEnumValue("LINEAR OUT", 2);
	alphaMode->AddEnumValue("SCURVE IN", 3);
	alphaMode->AddEnumValue("SCURVE OUT", 4);
	alphaMode->AddEnumValue("WAVE IN-OUT", 5);
	alphaMode->AddEnumValue("WAVE OUT-IN", 6);
	alphaMode->AddEnumValue("ZERO AB ZERO", 7);
	attributes->AddChild("Alpha_Fade_As_Lifetime", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 1, -1, 0);
	attributes->AddChild("Alpha_Fade_ValA", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_alphaFadeValA, 1, -1, -1, 0);
	attributes->AddChild("Alpha_Fade_ValB", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_alphaFadeValB, 1, -1, -1, 0);
	attributes->AddChild("Alpha_Fade_Start", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_alphaFadeStart, 1, -1, -1, 0);
	SeAttribute* const alphaFadeDuration = attributes->AddChild("Alpha_Fade_Duration", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_alphaFadeDuration, 1, -1, -1, 0);
	alphaFadeDuration->m_type.m_fMin = 0.0f;
	alphaFadeDuration->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("AlphaNoise", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 27, -1, 0);
	SeAttribute* const alphaNoiseBase = attributes->AddChild("AlphaNoiseBase", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_alphaNoiseBase, 1, -1, -1, 0);
	alphaNoiseBase->m_type.m_fMin = 0.0f;
	alphaNoiseBase->m_type.m_fMax = 1.0f;
	SeAttribute* const alphaNoiseRange = attributes->AddChild("AlphaNoiseRange", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_alphaNoiseRange, 1, -1, -1, 0);
	alphaNoiseRange->m_type.m_fMin = 0.0f;
	alphaNoiseRange->m_type.m_fMax = 1.0f;
	attributes->AddChild("AlphaNoiseSpeed", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_alphaNoiseSpeed, 1, -1, -1, 0);
	SeAttribute* const colourRamp = attributes->AddChild("ColourRamp", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_colourRamp.m_node, 1, -1, -1, 0);
	colourRamp->AddPickerType(SeDefinitionRampNodeVector4::m_SE_RTTI.m_pName);
	attributes->AddChild("m_uiLocalRampColourUID", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_colourRamp.m_hash, 1, -1, -1, 0);
	attributes->AddChild("ColourRampName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_colourRamp.m_name, 1, -1, -1, 0);
	attributes->AddChild("Rotation Centre Offset", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("RotOffsetX", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_rotOffsetX, 1, -1, -1, 0);
	attributes->AddChild("RotOffsetY", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_rotOffsetY, 1, -1, -1, 0);
	attributes->AddChild("UV Params", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const uvMode = attributes->AddChild("UVMode", SeDataType(0x505, 0, 0x7FFFFFFF), &m_params.m_uvMode, 1, -1, -1, 0);
	uvMode->AddEnumValue("STATIC", 0);
	uvMode->AddEnumValue("RANDOM", 1);
	uvMode->AddEnumValue("PER FRAME RANDOM", 2);
	uvMode->AddEnumValue("LIFETIME", 3);
	uvMode->AddEnumValue("BOUNCE", 4);
	attributes->AddChild("UVTilesRect", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_params.m_uvTilesRect, 1, -1, -1, 0);
	attributes->AddChild("UVRectAsTiles", SeDataType(0x305, 0, 0x7FFFFFFF), &m_uvRectAsTiles, 1, -1, -1, 0);
	SeAttribute* const uvRectAsTilesDim = attributes->AddChild("UVRectAsTilesDim", SeDataType(kDataType_UInt, 0, 0x7FFFFFFF), &m_uvRectAsTilesDim, 1, -1, -1, 0);
	uvRectAsTilesDim->m_type.m_iMin = 1;
	uvRectAsTilesDim->m_type.m_iMax = 0x7FFFFFFF;
	SeAttribute* const numTilesX = attributes->AddChild("NumTilesX", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_params.m_flags, 8, 11, -1, 0);
	numTilesX->m_type.m_iMin = 1;
	numTilesX->m_type.m_iMax = 255;
	SeAttribute* const numTilesY = attributes->AddChild("NumTilesY", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_params.m_flags, 8, 19, -1, 0);
	numTilesY->m_type.m_iMin = 1;
	numTilesY->m_type.m_iMax = 255;
	attributes->AddChild("Tile_Anim_Time_As_Lifetime", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 0, -1, 0);
	attributes->AddChild("Tile_Anim_Start", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_tileAnimStart, 1, -1, -1, 0);
	attributes->AddChild("Tile_Anim_Duration", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_tileAnimDuration, 1, -1, -1, 0);
	SeAttribute* const tileAnimLoops = attributes->AddChild("Tile_Anim_Loops", SeDataType(0x10006, 0, 0x7FFFFFFF), &m_params.m_flags, 8, 3, -1, 0);
	tileAnimLoops->m_type.m_iMin = 1;
	tileAnimLoops->m_type.m_iMax = 255;
	attributes->AddChild("Render Params", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const texture = attributes->AddChild("Texture", SeDataType(0x10A16, 0, 0x7FFFFFFF), &m_texture.m_node, 1, -1, -1, 0);
	texture->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
	attributes->AddChild("m_localTextureUIDHash", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_texture.m_hash, 1, -1, -1, 0);
	attributes->AddChild("TextureName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_texture.m_name, 1, -1, -1, 0);
	attributes->AddChild("Colour_Add", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_render.m_colourAdd, 1, -1, -1, 0);
	attributes->AddChild("Colour_Mul", SeDataType(kDataType_Vector4, 0, 0x7FFFFFFF), &m_render.m_colourMul, 1, -1, -1, 0);
	attributes->AddChild("Lit & Shadow", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 23, -1, 0);
	attributes->AddChild("Pixel-Shadow", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 24, -1, 0);
	attributes->AddChild("LightAmbientMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_lightAmbientMul, 1, -1, -1, 0);
	attributes->AddChild("LightMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_lightMul, 1, -1, -1, 0);
	attributes->AddChild("Tonemapping Off", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 22, -1, 0);
	SeAttribute* const clipNearStart = attributes->AddChild("ClipNearStart", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_clipNearStart, 1, -1, -1, 0);
	clipNearStart->m_type.m_fMin = -3.4028235e+37f;
	clipNearStart->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const clipNearDist = attributes->AddChild("ClipNearDist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_clipNearDist, 1, -1, -1, 0);
	clipNearDist->m_type.m_fMin = 0.0001f;
	clipNearDist->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const clipNFarStart = attributes->AddChild("ClipNFarStart", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_clipFarStart, 1, -1, -1, 0);
	clipNFarStart->m_type.m_fMin = -3.4028235e+37f;
	clipNFarStart->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const clipFarDist = attributes->AddChild("ClipFarDist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_clipFarDist, 1, -1, -1, 0);
	clipFarDist->m_type.m_fMin = 0.0001f;
	clipFarDist->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("MaxClipSize", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_maxClipSize, 1, -1, -1, 0);
	attributes->AddChild("MaxClipSizeDisabed", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 25, -1, 0);
	SeAttribute* const faceMode = attributes->AddChild("FaceMode", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 4, 4, -1, 0);
	faceMode->AddEnumValue("CAMERA", 0);
	faceMode->AddEnumValue("VELOCITY", 1);
	faceMode->AddEnumValue("FLAT_XZ", 2);
	faceMode->AddEnumValue("LOCK_Y", 3);
	faceMode->AddEnumValue("PLANE_VEL", 4);
	SeAttribute* const backfaceCulling = attributes->AddChild("Backface_Culling", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 2, 20, -1, 0);
	backfaceCulling->AddEnumValue("NORMAL", 0);
	backfaceCulling->AddEnumValue("INVERTED", 1);
	backfaceCulling->AddEnumValue("OFF", 2);
	SeAttribute* const velStretchMax = attributes->AddChild("VelStretchMax", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_velStretchMax, 1, -1, -1, 0);
	velStretchMax->m_type.m_fMin = 1.0f;
	velStretchMax->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("DepthWrite", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 8, -1, 0);
	SeAttribute* const alphaRef = attributes->AddChild("AlphaRef", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 8, 9, -1, 0);
	alphaRef->m_type.m_iMin = 0;
	alphaRef->m_type.m_iMax = 255;
	SeAttribute* const softParticlesOffset = attributes->AddChild("SoftParticlesOffset", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_softParticlesOffset, 1, -1, -1, 0);
	softParticlesOffset->m_type.m_fMin = 0.0f;
	softParticlesOffset->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const softParticlesMultiply = attributes->AddChild("SoftParticlesMultiply", SeDataType(kDataType_Float, 0, 0x7FFFFFFF),
		&m_render.m_softParticlesMultiply, 1, -1, -1, 0);
	softParticlesMultiply->m_type.m_fMin = 0.01f;
	softParticlesMultiply->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const renderBlendOp = attributes->AddChild("Render_Blend_Op", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 4, 0, -1, 0);
	renderBlendOp->AddEnumValue("MOD", 0);
	renderBlendOp->AddEnumValue("ADD", 1);
	renderBlendOp->AddEnumValue("SUB", 2);
	renderBlendOp->AddEnumValue("MUL", 3);
	renderBlendOp->AddEnumValue("MOD_ALPHA_ADD", 4);
	renderBlendOp->AddEnumValue("SRC", 5);
	attributes->AddChild("SoftParticles", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 19, -1, 0);
	attributes->AddChild("ScreenRGB", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 17, -1, 0);
	SeAttribute* const materialMode = attributes->AddChild("MaterialMode", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 4, 26, -1, 0);
	materialMode->AddEnumValue("Plain", 0);
	materialMode->AddEnumValue("ScreenRGB", 1);
	materialMode->AddEnumValue("SoftParticles", 2);
	materialMode->AddEnumValue("Refraction", 3);
	attributes->AddChild("ParticleRefractionMul", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_particleRefractionMul, 1, -1, -1, 0);
	attributes->AddChild("ScreenRGBAspect", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 18, -1, 0);
	SeAttribute* const screenRGBScX = attributes->AddChild("ScreenRGB_ScX", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_screenRGBScX, 1, -1, -1, 0);
	screenRGBScX->m_type.m_fMin = 0.0f;
	screenRGBScX->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const screenRGBScY = attributes->AddChild("ScreenRGB_ScY", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_render.m_screenRGBScY, 1, -1, -1, 0);
	screenRGBScY->m_type.m_fMin = 0.0f;
	screenRGBScY->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("Affector Params", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Affector_Set_0", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 0, -1, 0);
	attributes->AddChild("Affector_Set_1", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 1, -1, 0);
	attributes->AddChild("Affector_Set_2", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 2, -1, 0);
	attributes->AddChild("Affector_Set_3", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 3, -1, 0);
	attributes->AddChild("SpawnEvent Params", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const spawnEventEmitter = attributes->AddChild("SpawnEventEmitter", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_spawnEventEmitter.m_node, 1, -1, -1, 0);
	spawnEventEmitter->AddPickerType(SeDefinitionParticleEmitterNode::m_SE_RTTI.m_pName);
	attributes->AddChild("m_localSpawnEventEmitterUIDHash", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_spawnEventEmitter.m_hash, 1, -1, -1, 0);
	attributes->AddChild("SpawnEventEmitterName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_spawnEventEmitter.m_name, 1, -1, -1, 0);
	attributes->AddChild("AffectorSets", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_affectorSets, 1, -1, -1, 0);
	attributes->AddChild("StyleFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, -1, -1, 0);
	attributes->AddChild("UpdateFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_params.m_flags, 1, -1, -1, 0);
	attributes->AddChild("UserDataFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, -1, -1, 0);
}
