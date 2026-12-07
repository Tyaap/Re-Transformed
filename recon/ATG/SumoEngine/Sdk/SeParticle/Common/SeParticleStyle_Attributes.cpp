#include "SeParticle/Common/SeParticleStyle.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeUtils/Common/SeRamp.h"
#include "SeRender/Common/SeTexture.h"

class SeMenu;

// Created (OnCreate), then the particle style built from it
int SeDefinitionParticleStyleNode::OnCreatedObjectFromFile()
{
	OnCreate();
	UpdateStyle();
	return 1;
}

void SeDefinitionParticleStyleNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0051F9E0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}
// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Member names follow the attribute names.

void SeDefinitionParticleStyleNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_metaFileSerialise = 1;
	attributes->AddChild("MaxParticlesPerContainer", SeDataType(5, 0, 0x7FFFFFFF), &m_maxParticlesPerContainer, 1, -1, -1, 0);
	attributes->AddChild("Misc Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child3 = attributes->AddChild("Lifetime", SeDataType(7, 0, 0x7FFFFFFF), &m_basics.m_lifetime, 1, -1, -1, 0);
	child3->m_type.m_fMin = 0.0f;
	child3->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child4 = attributes->AddChild("Lifetime_Random", SeDataType(7, 0, 0x7FFFFFFF), &m_basics.m_lifetimeRandom, 1, -1, -1, 0);
	child4->m_type.m_fMin = 0.0f;
	child4->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("Acceleration", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_acceleration, 1, -1, -1, 0);
	attributes->AddChild("CameraOffset", SeDataType(16, 0, 0x7FFFFFFF), &m_cameraOffset, 1, -1, -1, 0);
	attributes->AddChild("Scale Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Scale", SeDataType(16, 0, 0x7FFFFFFF), &m_basics.m_scale, 1, -1, -1, 0);
	attributes->AddChild("Scale_Random", SeDataType(16, 0, 0x7FFFFFFF), &m_basics.m_scaleRandom, 1, -1, -1, 0);
	attributes->AddChild("LockScaleAxes", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, 0, -1, 0);
	attributes->AddChild("ScalePerSecond", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scalePerSecond, 1, -1, -1, 0);
	SeAttribute* const child12 = attributes->AddChild("Scale_Mode", SeDataType(1285, 0, 0x7FFFFFFF), &m_params.m_scaleMode, 1, -1, -1, 0);
	child12->AddEnumValue("NONE", 0);
	child12->AddEnumValue("LINEAR IN", 1);
	child12->AddEnumValue("LINEAR OUT", 2);
	child12->AddEnumValue("SCURVE IN", 3);
	child12->AddEnumValue("SCURVE OUT", 4);
	child12->AddEnumValue("WAVE IN-OUT", 5);
	child12->AddEnumValue("WAVE OUT-IN", 6);
	child12->AddEnumValue("ZERO AB ZERO", 7);
	attributes->AddChild("Scale_Fade_As_Lifetime", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 2, -1, 0);
	attributes->AddChild("Scale_Fade_ValA", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scaleFadeValA, 1, -1, -1, 0);
	attributes->AddChild("Scale_Fade_ValB", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scaleFadeValB, 1, -1, -1, 0);
	attributes->AddChild("Scale_Fade_Start", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scaleFadeStart, 1, -1, -1, 0);
	attributes->AddChild("Scale_Fade_Duration", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scaleFadeDuration, 1, -1, -1, 0);
	attributes->AddChild("ScaleNoise", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 28, -1, 0);
	attributes->AddChild("ScaleNoiseBase", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scaleNoiseBase, 1, -1, -1, 0);
	attributes->AddChild("ScaleNoiseRange", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scaleNoiseRange, 1, -1, -1, 0);
	attributes->AddChild("ScaleNoiseSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_scaleNoiseSpeed, 1, -1, -1, 0);
	SeAttribute* const child22 = attributes->AddChild("ScaleRamp", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_scaleRamp.m_node, 1, -1, -1, 0);
	child22->AddPickerType(SeDefinitionRampNodeVector4::m_SE_RTTI.m_pName);
	attributes->AddChild("m_uiLocalRampScaleUID", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_scaleRamp.m_hash, 1, -1, -1, 0);
	attributes->AddChild("ScaleRampName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_scaleRamp.m_name, 1, -1, -1, 0);
	attributes->AddChild("Colour Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("As_HSV", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, 2, -1, 0);
	attributes->AddChild("Colour", SeDataType(272, 0, 0x7FFFFFFF), &m_basics.m_colour, 1, -1, -1, 0);
	attributes->AddChild("Colour_Random", SeDataType(272, 0, 0x7FFFFFFF), &m_basics.m_colourRandom, 1, -1, -1, 0);
	attributes->AddChild("LockColourChannels", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, 1, -1, 0);
	SeAttribute* const child30 = attributes->AddChild("Alpha_Mode", SeDataType(1285, 0, 0x7FFFFFFF), &m_params.m_alphaMode, 1, -1, -1, 0);
	child30->AddEnumValue("NONE", 0);
	child30->AddEnumValue("LINEAR IN", 1);
	child30->AddEnumValue("LINEAR OUT", 2);
	child30->AddEnumValue("SCURVE IN", 3);
	child30->AddEnumValue("SCURVE OUT", 4);
	child30->AddEnumValue("WAVE IN-OUT", 5);
	child30->AddEnumValue("WAVE OUT-IN", 6);
	child30->AddEnumValue("ZERO AB ZERO", 7);
	attributes->AddChild("Alpha_Fade_As_Lifetime", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 1, -1, 0);
	attributes->AddChild("Alpha_Fade_ValA", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_alphaFadeValA, 1, -1, -1, 0);
	attributes->AddChild("Alpha_Fade_ValB", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_alphaFadeValB, 1, -1, -1, 0);
	attributes->AddChild("Alpha_Fade_Start", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_alphaFadeStart, 1, -1, -1, 0);
	SeAttribute* const child35 = attributes->AddChild("Alpha_Fade_Duration", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_alphaFadeDuration, 1, -1, -1, 0);
	child35->m_type.m_fMin = 0.0f;
	child35->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("AlphaNoise", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 27, -1, 0);
	SeAttribute* const child37 = attributes->AddChild("AlphaNoiseBase", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_alphaNoiseBase, 1, -1, -1, 0);
	child37->m_type.m_fMin = 0.0f;
	child37->m_type.m_fMax = 1.0f;
	SeAttribute* const child38 = attributes->AddChild("AlphaNoiseRange", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_alphaNoiseRange, 1, -1, -1, 0);
	child38->m_type.m_fMin = 0.0f;
	child38->m_type.m_fMax = 1.0f;
	attributes->AddChild("AlphaNoiseSpeed", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_alphaNoiseSpeed, 1, -1, -1, 0);
	SeAttribute* const child40 = attributes->AddChild("ColourRamp", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_colourRamp.m_node, 1, -1, -1, 0);
	child40->AddPickerType(SeDefinitionRampNodeVector4::m_SE_RTTI.m_pName);
	attributes->AddChild("m_uiLocalRampColourUID", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_colourRamp.m_hash, 1, -1, -1, 0);
	attributes->AddChild("ColourRampName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_colourRamp.m_name, 1, -1, -1, 0);
	attributes->AddChild("Rotation Centre Offset", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("RotOffsetX", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_rotOffsetX, 1, -1, -1, 0);
	attributes->AddChild("RotOffsetY", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_rotOffsetY, 1, -1, -1, 0);
	attributes->AddChild("UV Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child47 = attributes->AddChild("UVMode", SeDataType(1285, 0, 0x7FFFFFFF), &m_params.m_uvMode, 1, -1, -1, 0);
	child47->AddEnumValue("STATIC", 0);
	child47->AddEnumValue("RANDOM", 1);
	child47->AddEnumValue("PER FRAME RANDOM", 2);
	child47->AddEnumValue("LIFETIME", 3);
	child47->AddEnumValue("BOUNCE", 4);
	attributes->AddChild("UVTilesRect", SeDataType(16, 0, 0x7FFFFFFF), &m_params.m_uvTilesRect, 1, -1, -1, 0);
	attributes->AddChild("UVRectAsTiles", SeDataType(773, 0, 0x7FFFFFFF), &m_uvRectAsTiles, 1, -1, -1, 0);
	SeAttribute* const child50 = attributes->AddChild("UVRectAsTilesDim", SeDataType(5, 0, 0x7FFFFFFF), &m_uvRectAsTilesDim, 1, -1, -1, 0);
	child50->m_type.m_iMin = 1;
	child50->m_type.m_iMax = 0x7FFFFFFF;
	SeAttribute* const child51 = attributes->AddChild("NumTilesX", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_params.m_flags, 8, 11, -1, 0);
	child51->m_type.m_iMin = 1;
	child51->m_type.m_iMax = 255;
	SeAttribute* const child52 = attributes->AddChild("NumTilesY", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_params.m_flags, 8, 19, -1, 0);
	child52->m_type.m_iMin = 1;
	child52->m_type.m_iMax = 255;
	attributes->AddChild("Tile_Anim_Time_As_Lifetime", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_flags, 1, 0, -1, 0);
	attributes->AddChild("Tile_Anim_Start", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_tileAnimStart, 1, -1, -1, 0);
	attributes->AddChild("Tile_Anim_Duration", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_tileAnimDuration, 1, -1, -1, 0);
	SeAttribute* const child56 = attributes->AddChild("Tile_Anim_Loops", SeDataType(0x10006, 0, 0x7FFFFFFF), &m_params.m_flags, 8, 3, -1, 0);
	child56->m_type.m_iMin = 1;
	child56->m_type.m_iMax = 255;
	attributes->AddChild("Render Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child58 = attributes->AddChild("Texture", SeDataType(0x10A16, 0, 0x7FFFFFFF), &m_texture.m_node, 1, -1, -1, 0);
	child58->AddPickerType(SeDefinitionTextureNode::m_SE_RTTI.m_pName);
	attributes->AddChild("m_localTextureUIDHash", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_texture.m_hash, 1, -1, -1, 0);
	attributes->AddChild("TextureName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_texture.m_name, 1, -1, -1, 0);
	attributes->AddChild("Colour_Add", SeDataType(16, 0, 0x7FFFFFFF), &m_render.m_colourAdd, 1, -1, -1, 0);
	attributes->AddChild("Colour_Mul", SeDataType(16, 0, 0x7FFFFFFF), &m_render.m_colourMul, 1, -1, -1, 0);
	attributes->AddChild("Lit & Shadow", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 23, -1, 0);
	attributes->AddChild("Pixel-Shadow", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 24, -1, 0);
	attributes->AddChild("LightAmbientMul", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_lightAmbientMul, 1, -1, -1, 0);
	attributes->AddChild("LightMul", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_lightMul, 1, -1, -1, 0);
	attributes->AddChild("Tonemapping Off", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 22, -1, 0);
	SeAttribute* const child68 = attributes->AddChild("ClipNearStart", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_clipNearStart, 1, -1, -1, 0);
	child68->m_type.m_fMin = -3.4028235e+37f;
	child68->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child69 = attributes->AddChild("ClipNearDist", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_clipNearDist, 1, -1, -1, 0);
	child69->m_type.m_fMin = 0.0001f;
	child69->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child70 = attributes->AddChild("ClipNFarStart", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_clipFarStart, 1, -1, -1, 0);
	child70->m_type.m_fMin = -3.4028235e+37f;
	child70->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child71 = attributes->AddChild("ClipFarDist", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_clipFarDist, 1, -1, -1, 0);
	child71->m_type.m_fMin = 0.0001f;
	child71->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("MaxClipSize", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_maxClipSize, 1, -1, -1, 0);
	attributes->AddChild("MaxClipSizeDisabed", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 25, -1, 0);
	SeAttribute* const child74 = attributes->AddChild("FaceMode", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 4, 4, -1, 0);
	child74->AddEnumValue("CAMERA", 0);
	child74->AddEnumValue("VELOCITY", 1);
	child74->AddEnumValue("FLAT_XZ", 2);
	child74->AddEnumValue("LOCK_Y", 3);
	child74->AddEnumValue("PLANE_VEL", 4);
	SeAttribute* const child75 = attributes->AddChild("Backface_Culling", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 2, 20, -1, 0);
	child75->AddEnumValue("NORMAL", 0);
	child75->AddEnumValue("INVERTED", 1);
	child75->AddEnumValue("OFF", 2);
	SeAttribute* const child76 = attributes->AddChild("VelStretchMax", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_velStretchMax, 1, -1, -1, 0);
	child76->m_type.m_fMin = 1.0f;
	child76->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("DepthWrite", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 8, -1, 0);
	SeAttribute* const child78 = attributes->AddChild("AlphaRef", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 8, 9, -1, 0);
	child78->m_type.m_iMin = 0;
	child78->m_type.m_iMax = 255;
	SeAttribute* const child79 = attributes->AddChild("SoftParticlesOffset", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_softParticlesOffset, 1, -1, -1, 0);
	child79->m_type.m_fMin = 0.0f;
	child79->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child80 = attributes->AddChild("SoftParticlesMultiply", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_softParticlesMultiply, 1, -1, -1, 0);
	child80->m_type.m_fMin = 0.01f;
	child80->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child81 = attributes->AddChild("Render_Blend_Op", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 4, 0, -1, 0);
	child81->AddEnumValue("MOD", 0);
	child81->AddEnumValue("ADD", 1);
	child81->AddEnumValue("SUB", 2);
	child81->AddEnumValue("MUL", 3);
	child81->AddEnumValue("MOD_ALPHA_ADD", 4);
	child81->AddEnumValue("SRC", 5);
	attributes->AddChild("SoftParticles", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 19, -1, 0);
	attributes->AddChild("ScreenRGB", SeDataType(0x50305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 17, -1, 0);
	SeAttribute* const child84 = attributes->AddChild("MaterialMode", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 4, 26, -1, 0);
	child84->AddEnumValue("Plain", 0);
	child84->AddEnumValue("ScreenRGB", 1);
	child84->AddEnumValue("SoftParticles", 2);
	child84->AddEnumValue("Refraction", 3);
	attributes->AddChild("ParticleRefractionMul", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_particleRefractionMul, 1, -1, -1, 0);
	attributes->AddChild("ScreenRGBAspect", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, 18, -1, 0);
	SeAttribute* const child87 = attributes->AddChild("ScreenRGB_ScX", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_screenRGBScX, 1, -1, -1, 0);
	child87->m_type.m_fMin = 0.0f;
	child87->m_type.m_fMax = 3.4028235e+37f;
	SeAttribute* const child88 = attributes->AddChild("ScreenRGB_ScY", SeDataType(7, 0, 0x7FFFFFFF), &m_render.m_screenRGBScY, 1, -1, -1, 0);
	child88->m_type.m_fMin = 0.0f;
	child88->m_type.m_fMax = 3.4028235e+37f;
	attributes->AddChild("Affector Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Affector_Set_0", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 0, -1, 0);
	attributes->AddChild("Affector_Set_1", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 1, -1, 0);
	attributes->AddChild("Affector_Set_2", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 2, -1, 0);
	attributes->AddChild("Affector_Set_3", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_affectorSets, 1, 3, -1, 0);
	attributes->AddChild("SpawnEvent Params", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const child95 = attributes->AddChild("SpawnEventEmitter", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_spawnEventEmitter.m_node, 1, -1, -1, 0);
	child95->AddPickerType(SeDefinitionParticleEmitterNode::m_SE_RTTI.m_pName);
	attributes->AddChild("m_localSpawnEventEmitterUIDHash", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_spawnEventEmitter.m_hash, 1, -1, -1, 0);
	attributes->AddChild("SpawnEventEmitterName", SeDataType(0x4000B, 0, 0x7FFFFFFF), &m_spawnEventEmitter.m_name, 1, -1, -1, 0);
	attributes->AddChild("AffectorSets", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_affectorSets, 1, -1, -1, 0);
	attributes->AddChild("StyleFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_basics.m_lockFlags, 1, -1, -1, 0);
	attributes->AddChild("UpdateFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_params.m_flags, 1, -1, -1, 0);
	attributes->AddChild("UserDataFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_render.m_userDataFlags, 1, -1, -1, 0);
}
