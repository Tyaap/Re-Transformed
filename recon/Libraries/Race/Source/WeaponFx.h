#pragma once

// The WeaponFx constants (Libraries/Race, WeaponFxDatabase): hashes of the effect entity
// names, asset types and trigger contexts. They are namespace-scope statics in a header, so every
// source file that includes it (473 files) gets its own copy and its own dynamic
// initializer, one per constant. Names from the original's symbols.
// The short names (seven characters or fewer: FxRootId, FxInvalidId, AssetType_Model, AssetType_Locator,
// Context_Common, Context_Main, FxAnimInvalidId) are folded by the compiler into static data, emitted after the
// including file's own data (f882: VC10 test); the longer ones keep a dynamic initializer. Order and
// FxAnimInvalidId from the Wii U symbols (FxRootId__8WeaponFx .. FxAnimInvalidId__8WeaponFx).
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

namespace WeaponFx
{
	static const unsigned int FxRootId = SlStringIdHash<7>::Calc("(root)", kFnvOffsetBasis);
	static const unsigned int FxInvalidId = SlStringIdHash<7>::Calc("(none)", kFnvOffsetBasis);
	static const unsigned int FxVehicleEntityId = SlStringIdHash<10>::Calc("[vehicle]", kFnvOffsetBasis);
	static const unsigned int FxCharacterEntityId = SlStringIdHash<12>::Calc("[character]", kFnvOffsetBasis);

	static const unsigned int AssetType_Model = SlStringIdHash<6>::Calc("Model", kFnvOffsetBasis);
	static const unsigned int AssetType_ParticleSystem = SlStringIdHash<15>::Calc("ParticleSystem", kFnvOffsetBasis);
	static const unsigned int AssetType_PolyTrail = SlStringIdHash<10>::Calc("PolyTrail", kFnvOffsetBasis);
	static const unsigned int AssetType_Locator = SlStringIdHash<8>::Calc("Locator", kFnvOffsetBasis);
	static const unsigned int AssetType_Animation = SlStringIdHash<10>::Calc("Animation", kFnvOffsetBasis);
	static const unsigned int AssetType_AnimTrigger = SlStringIdHash<12>::Calc("AnimTrigger", kFnvOffsetBasis);

	static const unsigned int Context_Common = SlStringIdHash<7>::Calc("Common", kFnvOffsetBasis);
	static const unsigned int Context_Main = SlStringIdHash<5>::Calc("Main", kFnvOffsetBasis);
	static const unsigned int Context_OnAllocate = SlStringIdHash<11>::Calc("OnAllocate", kFnvOffsetBasis);
	static const unsigned int Context_OnLaunch = SlStringIdHash<9>::Calc("OnLaunch", kFnvOffsetBasis);
	static const unsigned int Context_OnReload = SlStringIdHash<9>::Calc("OnReload", kFnvOffsetBasis);
	static const unsigned int Context_OnImpact = SlStringIdHash<9>::Calc("OnImpact", kFnvOffsetBasis);
	static const unsigned int Context_OnSurfaceImpact = SlStringIdHash<16>::Calc("OnSurfaceImpact", kFnvOffsetBasis);
	static const unsigned int Context_OnExplosionStatus = SlStringIdHash<18>::Calc("OnExplosionStatus", kFnvOffsetBasis);
	static const unsigned int Context_OnExpire = SlStringIdHash<9>::Calc("OnExpire", kFnvOffsetBasis);

	static const unsigned int FxAnimInvalidId = SlStringIdHash<7>::Calc("(none)", kFnvOffsetBasis);
}
