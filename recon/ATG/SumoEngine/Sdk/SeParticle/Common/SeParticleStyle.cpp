// A particle style node (the editor's definition of a style) owns the library style (SlParticleStyle) and
// fills it from its own settings: the basic block and the parameter block are copied, the render settings
// are pointed at, and the nodes it names (texture, spawn event emitter, colour and scale ramps) are found by
// name hash after a load and handed to the style as the pieces it uses. In the editing tools the node also
// keeps the names of the nodes it uses up to date and checks the texture node's class.
// Guessed: the names of the helper blocks (see
// SlParticleStyleTypes.h) and which manager (SeUtilsManager) is (the ramps are found through it).
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeApp.h"
#include "SeParticle/Common/SeParticleEmitter.h"
#include "SeParticle/Common/SeParticleStyle.h"
#include "SeUtils/Common/SeRamp.h"
#include "SeRender/Common/SeTexture.h"
#include "SeParticleManager.h"
#include "SeUtils/Common/SeUtilsManager.h"
#include "SlParticle/Common/SlParticleStyle.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlTexture.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>
#include <xmmintrin.h>
#include "SlParticle/Common/SlParticleAllocator.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeRender/Common/SeTextureManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlCore/Common/SlDebug.h"
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "SeCore/Common/SePtr.h"

extern const SlSimdMath::SlVector4 g_SlVector4_Zero(0.0f, 0.0f, 0.0f, 0.0f);                     // 0x00AA26E0
extern const SlSimdMath::SlVector4 g_SlVector4_One(1.0f, 1.0f, 1.0f, 1.0f);                      // 0x00AA26F0
extern const SlSimdMath::SlVector4 g_SlVector4_OneXYZ(1.0f, 1.0f, 1.0f, 0.0f);                   // 0x00AA2700 Name Guessed

namespace
{
	const unsigned int kStyleAlignment = 0x10;

	// SeParticleStyleRenderParams::m_userDataFlags: the material mode (4 bits from bit 26) decides
	// which of the screen-colour and soft particle bits the tools leave set
	const unsigned int kUserData_MaterialModeShift = 26;
	const unsigned int kUserData_MaterialModeMask = 0xF;
	const unsigned int kUserData_ScreenRGB = 1u << 17;
	const unsigned int kUserData_SoftParticles = 1u << 19;
}

SlParticleStyleBasics& SlParticleStyleBasics::operator=(const SlParticleStyleBasics& other)
{
	m_scale = other.m_scale;
	m_scaleRandom = other.m_scaleRandom;
	m_colour = other.m_colour;
	m_colourRandom = other.m_colourRandom;
	m_lifetime = other.m_lifetime;
	m_lifetimeRandom = other.m_lifetimeRandom;
	m_lockScaleAxes = other.m_lockScaleAxes;
	m_lockColourChannels = other.m_lockColourChannels;
	m_asHsv = other.m_asHsv;
	m_reservedLockBits = other.m_reservedLockBits;
	m_lockFlags = other.m_lockFlags;
	m_unknown4C = other.m_unknown4C;
	return *this;
}

SlParticleStyleParams& SlParticleStyleParams::operator=(const SlParticleStyleParams& other)
{
	m_uvTilesRect = other.m_uvTilesRect;
	m_uvMode = other.m_uvMode;
	m_tileAnimStart = other.m_tileAnimStart;
	m_tileAnimDuration = other.m_tileAnimDuration;
	m_alphaMode = other.m_alphaMode;
	m_alphaFadeStart = other.m_alphaFadeStart;
	m_alphaFadeDuration = other.m_alphaFadeDuration;
	m_alphaFadeValA = other.m_alphaFadeValA;
	m_alphaFadeValB = other.m_alphaFadeValB;
	m_scaleMode = other.m_scaleMode;
	m_scaleFadeStart = other.m_scaleFadeStart;
	m_scaleFadeDuration = other.m_scaleFadeDuration;
	m_scaleFadeValA = other.m_scaleFadeValA;
	m_scaleFadeValB = other.m_scaleFadeValB;
	m_acceleration = other.m_acceleration;
	m_scalePerSecond = other.m_scalePerSecond;
	m_tileAnimTimeAsLifetime = other.m_tileAnimTimeAsLifetime;
	m_alphaFadeAsLifetime = other.m_alphaFadeAsLifetime;
	m_scaleFadeAsLifetime = other.m_scaleFadeAsLifetime;
	m_numTileAnimLoops = other.m_numTileAnimLoops;
	m_numTilesX = other.m_numTilesX;
	m_numTilesY = other.m_numTilesY;
	m_alphaNoise = other.m_alphaNoise;
	m_scaleNoise = other.m_scaleNoise;
	m_unknownBit29 = other.m_unknownBit29;
	m_flags = other.m_flags;
	m_alphaNoiseBase = other.m_alphaNoiseBase;
	m_alphaNoiseRange = other.m_alphaNoiseRange;
	m_alphaNoiseSpeed = other.m_alphaNoiseSpeed;
	m_scaleNoiseBase = other.m_scaleNoiseBase;
	m_scaleNoiseRange = other.m_scaleNoiseRange;
	m_scaleNoiseSpeed = other.m_scaleNoiseSpeed;
	m_rotOffsetX = other.m_rotOffsetX;
	m_rotOffsetY = other.m_rotOffsetY;
	return *this;
}

// (the four names are destroyed with their members, last first)
SeDefinitionParticleStyleNode::~SeDefinitionParticleStyleNode()
{
}

SE_RTTI* SeDefinitionParticleStyleNode::GetSE_RTTI() const  // 0x00523400
{
	return &SeDefinitionParticleStyleNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionParticleStyleNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionParticleStyleNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionParticleStyleNode::GetManager() const  // 0x00523410
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionParticleStyleNode::GetManagerListVisible()  // 0x00523430
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionParticleStyleNode::GetMetaFileSerialise() const  // 0x00523440
{
	return m_SE_RTTI.m_metaFileSerialise;
}

// the library style is made with the particle allocator and given the render settings
int SeDefinitionParticleStyleNode::OnCreate()
{
	void* const memory = g_SlParticleAllocator.m_pAllocLow(sizeof(SlParticleStyle), kStyleAlignment);
	m_pStyle = new (memory) SlParticleStyle();
	if (m_pStyle == 0)
	{
		return 0;
	}
	m_pStyle->m_pRenderParams = &m_render;
	return 1;
}

SeOnGameResult SeDefinitionParticleStyleNode::OnGameStart(unsigned int restart)
{
	if (restart == 0)
	{
		SeNodeBase::AddToResolveList(static_cast<SeNodeBase*>(this));
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

// 0x005295A0 folded into SeDefinitionParticleAffectorNode::Instance on PC (vtable slot 74; the class's own override)
SePtr<SeInstanceNode > SeDefinitionParticleStyleNode::Instance(const char*, SeInstanceNode*, unsigned int)
{
	SePtr<SeInstanceNode > none;
	return none;
}

// The game stops: nodes the editor does not own are let go (with the texture, the resource too).
SeOnGameResult SeDefinitionParticleStyleNode::OnGameStop(unsigned int type)
{
	if (type == 0)
	{
		if (m_texture.m_node.Get() != 0 && SeApp::ms_pSingleton->IsEditorOwnedNode(m_texture.m_node.Get()) == 0)
		{
			m_texture.m_node = 0;
			m_render.m_texture = 0;
		}
		if (m_scaleRamp.m_node.Get() != 0 && SeApp::ms_pSingleton->IsEditorOwnedNode(m_scaleRamp.m_node.Get()) == 0)
		{
			m_scaleRamp.m_node = 0;
		}
		if (m_colourRamp.m_node.Get() != 0 && SeApp::ms_pSingleton->IsEditorOwnedNode(m_colourRamp.m_node.Get()) == 0)
		{
			m_colourRamp.m_node = 0;
		}
	}
	SeOnGameResult result;
	result.m_flags = SeOnGameResult::Ok;
	return result;
}

// no texture yet; the colour unchanged; near and far clipping off; every multiplier one
SeParticleStyleRenderParams::SeParticleStyleRenderParams()
{
	m_texture = 0;
	m_userDataFlags = 0;
	m_velStretchMax = 1000.0f;
	m_colourAdd = g_SlVector4_Zero;
	m_colourMul = g_SlVector4_One;
	m_screenRGBScX = 1.0f;
	m_screenRGBScY = 1.0f;
	m_softParticlesOffset = 0.0f;
	m_softParticlesMultiply = 1.0f;
	m_clipNearStart = 0.0f;
	m_clipNearDist = 0.001f;
	m_clipFarStart = 0.0f;
	m_clipFarDist = 0.001f;
	m_particleRefractionMul = 1.0f;
	m_lightAmbientMul = 1.0f;
	m_lightMul = 1.0f;
	m_maxClipSize = 1.0f;
}

void SeParticleNodeRef::Set(SeDefinitionNode* node)
{
	m_node = node;
	if (node == 0)
	{
		m_name.Empty();
		m_hash = 0;
		return;
	}
	m_name = node->GetName();
	m_hash = FnvHashString(node->GetName());
}

// out of the project: let go of the texture resource and the nodes the style uses (their names stay)
void SeDefinitionParticleStyleNode::OnRemoveFromProject()
{
	m_render.m_texture = 0;
	m_texture.m_node = 0;
	m_spawnEventEmitter.m_node = 0;
	m_colourRamp.m_node = 0;
	m_scaleRamp.m_node = 0;
}

int SeDefinitionParticleStyleNode::OnScheduledForDeletion()
{
	m_texture.m_node = 0;
	m_render.m_texture = 0;
	m_colourRamp.m_node = 0;
	m_scaleRamp.m_node = 0;
	m_spawnEventEmitter.m_node = 0;
	m_texture.m_name.Clear();
	m_colourRamp.m_name.Clear();
	m_scaleRamp.m_name.Clear();
	m_spawnEventEmitter.m_name.Clear();
	return SeDefinitionNode::OnScheduledForDeletion();
}

void SeDefinitionParticleStyleNode::OnDelete()
{
	m_texture.m_name.Clear();
	m_colourRamp.m_name.Clear();
	m_scaleRamp.m_name.Clear();
	m_spawnEventEmitter.m_name.Clear();
	m_texture.m_node = 0;
	m_render.m_texture = 0;
	m_colourRamp.m_node = 0;
	m_scaleRamp.m_node = 0;
	m_spawnEventEmitter.m_node = 0;
	if (m_pStyle != 0)
	{
		m_pStyle->m_pRenderParams = 0;
		m_pStyle->~SlParticleStyle();
		if (m_pStyle != 0)
		{
			g_SlParticleAllocator.m_pFree(m_pStyle);
		}
		m_pStyle = 0;
	}
	SeDefinitionNode::OnDelete();
}

// 256 particles per container, every affector set, the whole texture; no style, texture or
// other nodes yet (the render settings and the four node references dropped once more after
// they are built)
SeDefinitionParticleStyleNode::SeDefinitionParticleStyleNode()
	: m_cameraOffset(g_SlVector4_Zero),
	m_maxParticlesPerContainer(0x100),
	m_affectorSets(0xFFFFFFFF),
	m_uvRectAsTiles(0),
	m_uvRectAsTilesDim(1)
{
	m_render.m_texture = 0;
	m_render.m_userDataFlags &= 0xFFFFFF00;
	m_texture.Reset();
	m_spawnEventEmitter.Reset();
	m_colourRamp.Reset();
	m_scaleRamp.Reset();
}

// The node's settings are handed to its library style: the two blocks copied, the camera offset,
// the particle limit (256 unless 1..0xFFFFF), the affector sets, the tile rectangle divided into
// tiles; then the death emitter of the spawn event emitter node and the two ramps. In the tools
// the texture node's texture and the nodes' names are taken over as well, and the screen colour
// and soft particle bits follow the material mode.
void SeDefinitionParticleStyleNode::UpdateStyle()
{
	if (m_pStyle == 0)
	{
		return;
	}
	static_cast<SlParticleStyleBasics&>(*m_pStyle) = m_basics;
	m_pStyle->m_params = m_params;
	m_pStyle->m_cameraOffset = m_cameraOffset;
	if (static_cast<unsigned int>(m_maxParticlesPerContainer - 1) <= 0xFFFFE)
	{
		m_pStyle->m_count = m_maxParticlesPerContainer;
	}
	else
	{
		m_pStyle->m_count = 0x100;
	}
	m_pStyle->m_affectorMask = m_affectorSets;
	if (m_uvRectAsTiles != 0)
	{
		const float tiles = static_cast<float>(static_cast<unsigned int>(m_uvRectAsTilesDim));
		SlSimdMath::SlVec(_mm_div_ps(SlSimdMath::SlVec(m_params.m_uvTilesRect).m, _mm_set1_ps(tiles))).Store(m_pStyle->m_params.m_uvTilesRect);
	}

	if (m_spawnEventEmitter.m_node != 0 && m_spawnEventEmitter.m_node->IsA(SeDefinitionParticleEmitterNode::m_SE_RTTI) != 0)
	{
		m_spawnEventEmitter.Set(m_spawnEventEmitter.m_node);
		m_pStyle->m_pDeathEmitter = static_cast<SeDefinitionParticleEmitterNode*>(m_spawnEventEmitter.m_node.Get())->m_pEmitter;
	}

	// The empty function called here is left out; its name is unknown.
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0 && m_texture.m_node != 0)
	{
		if (m_texture.m_node->DerivesFrom(SeDefinitionTextureNode::m_SE_RTTI) == 0)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeParticleStyle.cpp", 0xF1);
			SlDebugPrintf(SlDebugLevel_Warning, "SeDefinitionParticleStyleNode: Set Texture Node was not a SeDefinitionTextureNode");
			m_texture.Reset();
		}
		else
		{
			m_render.m_texture = static_cast<SeDefinitionTextureNode*>(m_texture.m_node.Get())->GetTexture().Get();
			if (m_render.m_texture != 0)
			{
				m_texture.m_name = m_render.m_texture->m_pName;
				const char* const name = m_render.m_texture->m_pName;
				if (name != 0)
				{
					m_texture.m_hash = HashName(name, kFnvOffsetBasis);
				}
				else
				{
					m_texture.m_hash = m_render.m_texture->m_nameHash;
				}
			}
		}
	}

	if (m_colourRamp.m_node != 0 && m_colourRamp.m_node->IsA(SeDefinitionRampNodeVector4::m_SE_RTTI) != 0)
	{
		m_pStyle->m_pColourRamp = &static_cast<SeDefinitionRampNodeVector4*>(m_colourRamp.m_node.Get())->m_ramp;
		if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
		{
			m_colourRamp.Set(m_colourRamp.m_node);
		}
	}
	if (m_scaleRamp.m_node != 0 && m_scaleRamp.m_node->IsA(SeDefinitionRampNodeVector4::m_SE_RTTI) != 0)
	{
		m_pStyle->m_pScaleRamp = &static_cast<SeDefinitionRampNodeVector4*>(m_scaleRamp.m_node.Get())->m_ramp;
		if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
		{
			m_scaleRamp.Set(m_scaleRamp.m_node);
		}
	}

	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		const unsigned int flags = m_render.m_userDataFlags;
		switch ((flags >> kUserData_MaterialModeShift) & kUserData_MaterialModeMask)
		{
		case SlParticleMaterialMode_Plain:
		case SlParticleMaterialMode_Refraction:
			m_render.m_userDataFlags = flags & ~(kUserData_ScreenRGB | kUserData_SoftParticles);
			break;
		case SlParticleMaterialMode_ScreenRGB:
			m_render.m_userDataFlags = (flags & ~kUserData_SoftParticles) | kUserData_ScreenRGB;
			break;
		case SlParticleMaterialMode_SoftParticles:
			m_render.m_userDataFlags = (flags & ~kUserData_ScreenRGB) | kUserData_SoftParticles;
			break;
		}
	}
}

// After a load: the names get their hashes, and every node still missing is looked up by hash
// (the spawn event emitter with the particle manager, the texture node with the texture manager
// or, failing that, the texture itself in the resource database, the ramps with the ramp
// manager). Answers whether all of them were found. In the tools the names are refreshed from
// the nodes found.
int SeDefinitionParticleStyleNode::ResolveTextureNames()
{
	int resolved = 1;
	m_texture.UpdateHash();
	m_spawnEventEmitter.UpdateHash();
	m_colourRamp.UpdateHash();
	m_scaleRamp.UpdateHash();

	if (m_spawnEventEmitter.m_hash != 0 && m_spawnEventEmitter.m_node == 0)
	{
		SeParticleManager* const manager = SeParticleManager::ms_pSE_RTTI_SINGLETON;
		m_spawnEventEmitter.m_node = manager->FindDefinition(m_spawnEventEmitter.m_hash).Get();
		resolved = m_spawnEventEmitter.m_node != 0;
	}

	if (m_texture.m_hash != 0 && m_render.m_texture == 0)
	{
		SeManagerBase* const manager = SeTextureManager::ms_pSE_RTTI_SINGLETON;
		const SePtr<SeDefinitionTextureNode > textureNode = manager->FindDefinition(m_texture.m_hash);
		if (textureNode != 0)
		{
			m_texture.m_node = textureNode.Get();
			m_render.m_texture = textureNode->GetTexture().Get();
		}
		else
		{
			m_render.m_texture = SlResourceDatabase::FindResourceByHash<SlTexture>(m_texture.m_hash, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1).Get();
		}
		resolved &= m_render.m_texture != 0;
	}

	if (m_colourRamp.m_hash != 0 && m_colourRamp.m_node == 0)
	{
		SeManagerBase* const manager = SeUtilsManager::ms_pSE_RTTI_SINGLETON;
		m_colourRamp.m_node = manager->FindDefinition(m_colourRamp.m_hash).Get();
		resolved &= m_colourRamp.m_node != 0;
	}
	if (m_scaleRamp.m_hash != 0 && m_scaleRamp.m_node == 0)
	{
		SeManagerBase* const manager = SeUtilsManager::ms_pSE_RTTI_SINGLETON;
		m_scaleRamp.m_node = manager->FindDefinition(m_scaleRamp.m_hash).Get();
		resolved &= m_scaleRamp.m_node != 0;
	}

	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		if (m_texture.m_node != 0)
		{
			m_texture.m_name = m_texture.m_node->GetName();
		}
		if (m_spawnEventEmitter.m_node != 0)
		{
			m_spawnEventEmitter.m_name = m_spawnEventEmitter.m_node->GetName();
		}
		if (m_colourRamp.m_node != 0)
		{
			m_colourRamp.m_name = m_colourRamp.m_node->GetName();
		}
		if (m_scaleRamp.m_node != 0)
		{
			m_scaleRamp.m_name = m_scaleRamp.m_node->GetName();
		}
	}
	return resolved;
}

// A particle style definition resolves its texture names to hashes and hands its settings to its style
// object after a load and whenever it joins a graph.
int SeDefinitionParticleStyleNode::OnPostLoadResolve()
{
	int result = SeGraphNode::OnPostLoadResolve();
	result &= ResolveTextureNames();
	UpdateStyle();
	return result;
}

void SeDefinitionParticleStyleNode::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	UpdateStyle();
}
