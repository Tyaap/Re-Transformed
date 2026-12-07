// The weapon effect database (classes in Libraries/Race/Source/RacingGame/WeaponFxClasses.h): WeaponFX.dat is a
// spreadsheet file; every worksheet becomes a definition group keyed by its name's hash, every
// column of a worksheet one asset of the definition of the column's context. The standard library
// bodies (std::map / std::vector of the classes, MSVC 2010) are instantiated here, as in the
// original object. GetDefinitionGroupForRacer / GetFirstAssetHashInContext look up the group a
// racer's RacerInfo names for a definition type (RC vehicle, all-star, warp, pursuit).
#include "Libraries/Race/Source/WeaponFxDatabase.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "ResourceList.h"
#include "SlMemory/Common/SlMemory.h"
#include "VehicleAudioTweaks.h"
#include "WeaponFx.h"
#include "Libraries/Race/Source/RacingGame/WeaponFxClasses.h"
#include <new>
#include <stdlib.h>
#include "SlCore/Common/SlDebug.h"

template class std::map<unsigned int, WeaponFx::FxAssetRef>;
template class std::map<unsigned int, WeaponFx::FxDefinitionGroup>;
template class std::vector<WeaponFx::FxAsset>;
template class std::vector<WeaponFx::FxDefinition>;

// The resource name (a static string of this file) and the database.
SlStringT<char> g_WeaponFx_resourceName("GameData\\WeaponFX.dat");          // 0x00C4CCAC

void WeaponFx::WeaponFxDatabase::SetupSpreadsheets(ResourceList& resources)
{
	ExcelDataHeader* const data = static_cast<ExcelDataHeader*>(resources.GetResourceData(g_WeaponFx_resourceName));
	if (data != 0)
	{
		InitHashes();
		m_base = data;
		FixupData();
	}
}

// Assets.
void WeaponFx::FxAsset::Create(Column* column, FxAssetRefMap& assets)
{
	m_column = column->m_name;
	m_context = column->GetInt("Context", 0);
	m_type = column->GetInt("Type", 0);
	m_parent = column->GetString("Parent", "");
	m_name = column->GetString("Name", "");
	m_texture = reinterpret_cast<const char*>(column->GetInt("Texture", reinterpret_cast<int>("(none)")));
	m_loopingAnim = column->GetInt("LoopingAnim", 0) != 0;
	m_poolSize = column->GetInt("PoolSize", -1);
	m_parent.Remove(' ');
	m_name.Remove(' ');
	m_texture.Remove(' ');

	// count the use of the asset name (unless it is "(none)")
	if (m_name.GetHash() != FxInvalidId)
	{
		const unsigned int hash = m_name.GetHash();
		FxAssetRef ref;
		ref.m_name = m_name;
		ref.m_type = m_type;
		ref.m_useCount = 0;
		++assets.insert(FxAssetRefMap::value_type(hash, ref)).first->second.m_useCount;
	}
}

void WeaponFx::FxDefinition::Create(unsigned int context, Worksheet* worksheet, FxAssetRefMap& assets)
{
	m_context = context;
	const unsigned int columnCount = worksheet->m_columnCount;

	// count the asset columns of this context by type
	unsigned int models = 0;
	unsigned int particleSystems = 0;
	unsigned int polyTrails = 0;
	unsigned int locators = 0;
	unsigned int animations = 0;
	unsigned int animTriggers = 0;
	for (unsigned int i = 0; i < columnCount; ++i)
	{
		Column* const column = worksheet->GetColumnByIndex(i);
		if (column == 0 || static_cast<unsigned int>(column->GetInt("Context", 0)) != m_context)
		{
			continue;
		}
		const unsigned int type = column->GetInt("Type", 0);
		if (type == AssetType_Model)
		{
			++models;
		}
		else if (type == AssetType_ParticleSystem)
		{
			++particleSystems;
		}
		else if (type == AssetType_PolyTrail)
		{
			++polyTrails;
		}
		else if (type == AssetType_Locator)
		{
			++locators;
		}
		else if (type == AssetType_Animation)
		{
			++animations;
		}
		else if (type == AssetType_AnimTrigger)
		{
			++animTriggers;
		}
	}
	const unsigned int total = particleSystems + models + animTriggers + animations + locators + polyTrails;
	if (total == 0)
	{
		return;
	}

	// then read them; every asset but an anim trigger must name its asset
	m_assets.resize(total);
	unsigned int next = 0;
	for (unsigned int i = 0; i < columnCount; ++i)
	{
		Column* const column = worksheet->GetColumnByIndex(i);
		if (column == 0 || static_cast<unsigned int>(column->GetInt("Context", 0)) != m_context)
		{
			continue;
		}
		const unsigned int type = column->GetInt("Type", 0);
		if (type == AssetType_Model || type == AssetType_ParticleSystem || type == AssetType_PolyTrail ||
			type == AssetType_Locator || type == AssetType_Animation)
		{
			const SlStringT<char> name(column->GetString("Name", ""));
			if (name == "(none)" || name == "")
			{
				SlDebugPrintfNoLevel("WARNING : Invalid column \"%s\" in worksheet \"%s\" in WeaponFx.xls - an asset name must always be provided in row \"Name\" [Exception: AnimTriggers]. The column will be ignored.\n",
					column->m_name, worksheet->m_name);
				continue;
			}
		}
		else if (type != AssetType_AnimTrigger)
		{
			continue;
		}
		m_assets[next].Create(column, assets);
		++next;
	}
}

// Definition groups.
const WeaponFx::FxDefinition* WeaponFx::FxDefinitionGroup::GetDefinition(unsigned int context) const
{
	const unsigned int count = static_cast<unsigned int>(m_definitions.size());
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_definitions[i].m_context == context)
		{
			return &m_definitions[i];
		}
	}
	return 0;
}

void WeaponFx::FxDefinitionGroup::Create(Worksheet* worksheet, FxAssetRefMap& assets)
{
	m_name = worksheet->m_name;
	m_definitions.reserve(9);
	const unsigned int columnCount = worksheet->m_columnCount;
	for (unsigned int i = 0; i < columnCount; ++i)
	{
		Column* const column = worksheet->GetColumnByIndex(i);
		if (column == 0)
		{
			continue;
		}
		const unsigned int context = column->GetInt("Context", 0);
		if (context != Context_Common && context != Context_Main && context != Context_OnAllocate &&
			context != Context_OnLaunch && context != Context_OnReload && context != Context_OnImpact &&
			context != Context_OnSurfaceImpact && context != Context_OnExplosionStatus && context != Context_OnExpire)
		{
			continue;
		}
		if (GetDefinition(context) != 0)
		{
			continue;
		}
		// a new definition for the context, filled in place
		{
			const FxDefinition empty = FxDefinition();
			m_definitions.push_back(empty);
		}
		m_definitions.back().Create(context, worksheet, assets);
	}
}

void WeaponFx::WeaponFxDatabase::SetupDatabase()
{
	const unsigned int worksheetCount = m_worksheetCount;
	m_assets.clear();
	for (unsigned int i = 0; i < worksheetCount; ++i)
	{
		Worksheet* const worksheet = GetWorksheetByIndex(i);
		if (worksheet == 0)
		{
			continue;
		}
		const unsigned int name = FnvHashString(worksheet->m_name);
		const FxDefinitionGroupMap::iterator group = m_groups.insert(FxDefinitionGroupMap::value_type(name, FxDefinitionGroup())).first;
		group->second.Create(worksheet, m_assets);
	}
}

// the weapon effects resource added to a list (ret 4: __stdcall)
void __stdcall WeaponFx_AddResources(ResourceList* list)
{
	list->AddResource(g_WeaponFx_resourceName);
}

// Lookups.
const WeaponFx::FxDefinitionGroup* WeaponFx::GetDefinitionGroup(const WeaponFxDatabase& database, unsigned int name)
{
	const FxDefinitionGroupMap::const_iterator found = database.m_groups.find(name);
	return found != database.m_groups.end() ? &found->second : 0;
}

const WeaponFx::FxDefinitionGroup* WeaponFx::GetDefinitionGroupForRacer(const Racer& racer, WeaponFx::FxDefinitionType type)
{
	if (static_cast<unsigned int>(type) >= 4)
	{
		return 0;
	}
	const unsigned int name = racer.m_pRacerInfo->m_weaponFxDefs[type].GetHash();
	return GetDefinitionGroup(*GameDatabase::m_weaponFxDatabase, name);
}

unsigned int WeaponFx::GetFirstAssetHashInContext(const Racer& racer, WeaponFx::FxDefinitionType type, unsigned int context)
{
	if (static_cast<unsigned int>(type) >= 4)
	{
		return 0;
	}
	const unsigned int name = racer.m_pRacerInfo->m_weaponFxDefs[type].GetHash();
	const FxDefinitionGroup* const group = GetDefinitionGroup(*GameDatabase::m_weaponFxDatabase, name);
	if (group != 0)
	{
		const FxDefinition* const definition = group->GetDefinition(context);
		if (definition != 0 && definition->m_assets.size() != 0)
		{
			return const_cast<FxAsset&>(definition->m_assets[0]).m_name.GetHash();
		}
	}
	return 0;
}
