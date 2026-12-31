#pragma once
#include "SeCore/Common/SePtr.h"
#include "EffectPoolEntry.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlPrimitive.h"
#include "Libraries/Race/Source/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"
#include <list>

class SeInstanceCameraNode;

class ASNInstanceScreenFadeNode;
class GameEffectParticleSystem;
class Racer;
class ScreenPortalSgNode;
class ScreenSplashSgNode;
class SeInstanceTransformNode;
class SeNodeBase;
namespace WeaponFx { class WeaponFxDatabase; }

class GameEffectsManager
{
public:
	void DestroyList(std::list<GameEffect*>& effects);  // 0x006EB8B0
	void CleanUpResources_Task(SlRenderContext&, void* declaration);  // 0x006EB4F0 (a render task: thiscall, this unused)
	GameEffect* GetEffectAt(unsigned int index);  // 0x006EB640
	SlResPtr<SlVertexDeclaration> GetVertexDeclaration() const;  // 0x006665F0 inline (Libraries/Race/Source/RacingGame/GameEffectsManager.inl)
	SePtr<SeNodeBase> GetVapourTrailDefinition() const;  // 0x007D9670 inline (Libraries/Race/Source/RacingGame/GameEffectsManager.inl)
	bool AddToPool(GenHashTable_GameEffectHashes hash, GameEffect* effect);  // 0x006EAAA0
	GameEffect* GetFreeFromPool(GenHashTable_GameEffectHashes type);  // 0x006EAAE0
	void ResetScreenSplashes();  // 0x006EAC90
	void TriggerScreenSplash(Racer* racer, bool force, bool big);  // 0x006EACC0
	void ResetScreenPortalEffects();  // 0x006EAD20
	void SetScreenPortalValue(Racer* racer, float value);  // 0x006EAD50
	void CreateScreenSplashes(unsigned int viewports);  // 0x006EB050
	void CreateScreenPortalEffect(unsigned int viewports);  // 0x006EB1F0
	void CreateScreenFade();  // 0x006EB380
	void DeleteGameEffect(GameEffect*);  // 0x006EB520
	void RemoveGameEffect(GameEffect* effect);  // 0x006EB590
	void OnPostIntegrate(float dt);  // 0x006EB5D0
	void OnPostUpdate();  // 0x006EB610
	GameEffectsManager();  // 0x006EB6E0
	void ProcessLimboList(float dt);  // 0x006EB920
	void CreateRenderResources_Task(SlRenderContext& context, void*);  // 0x006EB9B0
	void Cleanup();  // 0x006EBAC0
	void AddGameEffect(GameEffect* effect);  // 0x006EBEE0
	GameEffectParticleSystem* InstanceParticleSystem(const char* name, GenHashTable_GameEffectHashes hash);  // 0x006EBF30
	void CreatePoolEntry(GenHashTable_GameEffectHashes hash);  // 0x006EC050
	~GameEffectsManager();  // 0x006EC760
	void Update(float dt);  // 0x006EC8D0
	void AddEffectToPoolByName(const char* name, GenHashTable_GameEffectHashes hash, unsigned int count);  // 0x006ECA20
	void CreateEffectsPool();  // 0x006ECEE0
	void CreateEffects();  // 0x006ED850
	void CreateEffectsFromDatabase(const WeaponFx::WeaponFxDatabase& database);  // 0x006EDBB0

	int m_effectsCreated; // +0x0
	std::list<GameEffect*> m_effects; // +0x4
	std::list<GameEffect*> m_limbo; // +0x10
	SePtr<ScreenSplashSgNode> m_screenSplashes[5]; // +0x1C
	unsigned int m_screenSplashCount; // +0x44
	SePtr<ScreenPortalSgNode> m_screenPortals[5]; // +0x48
	unsigned int m_screenPortalCount; // +0x70
	SePtr<ASNInstanceScreenFadeNode> m_screenFades[4]; // +0x74
	EffectPoolEntry m_pool[1024]; // +0x94
	SlResPtr<SlVertexDeclaration> m_vertexDeclaration; // +0x2094
	SePtr<SeNodeBase> m_vapourTrailDefinition; // +0x2098
	SePtr<SeInstanceTransformNode> m_effectsNode; // +0x20A0
};

int FindViewPortCam(const SeInstanceCameraNode* camera);  // 0x006EAB70
bool IsMultiViewPort();  // 0x006EAD80
