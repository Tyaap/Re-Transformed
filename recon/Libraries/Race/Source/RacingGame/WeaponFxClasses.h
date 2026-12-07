#pragma once
// Hand-written (docs/Overrides.csv: hand). The weapon effect database (Libraries/Race, WeaponFxDatabase.cpp): WeaponFx.xls, one
// worksheet per effect definition group, one column per asset. Each asset column names its context (when it plays: OnLaunch,
// OnImpact, ...), its type (model, particle system, poly trail, ...), its parent, the asset name and an optional texture. The
// database groups the assets by worksheet (FxDefinitionGroup) and context (FxDefinition) and keeps one FxAssetRef per distinct
// asset name for loading. Known: the sizes (FxAsset 0x90, FxDefinition 0x14, FxDefinitionGroup 0x30, the database 0x30), the
// offsets, the containers (MSVC 2010 std::vector / std::map; the instantiated bodies are in WeaponFxDatabase.cpp) and the class
// and function names (the original's symbols). Assumed: the member names. Each string member occupies 0x20 bytes in these
// objects: two words follow the six that SlStringT<char> is known to have, which the copy constructors leave alone (written as
// padding).
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "SlCore/Common/SlStringT.h"
#include <map>
#include <vector>
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"

class ResourceList;
class Racer;

namespace WeaponFx
{
	class FxAsset
	{
	public:
		// reads the asset column and counts a use of its asset name in the database's asset list
		void Create(Column* column, std::map<unsigned int, class FxAssetRef>& assets);  // 0x007E3E20

		SlStringT<char> m_column;         // +0x00 the column's name
		unsigned int m_context;             // +0x20 "Context" (a WeaponFx::Context_* hash)
		unsigned int m_type;                // +0x24 "Type" (a WeaponFx::AssetType_* hash)
		SlStringT<char> m_parent;         // +0x28 "Parent"
		SlStringT<char> m_name;           // +0x48 "Name", the asset
		SlStringT<char> m_texture;        // +0x68 "Texture"
		unsigned int m_loopingAnim;         // +0x88 "LoopingAnim" != 0
		int m_poolSize;                     // +0x8C "PoolSize" (-1: the default)
	};

	// one asset name the effects use, with its type and the number of columns naming it
	class FxAssetRef
	{
	public:
		SlStringT<char> m_name;           // +0x00
		unsigned int m_type;                // +0x20
		unsigned int m_useCount;            // +0x24
	};

	// the assets of one context of a group
	class FxDefinition
	{
	public:
		// the asset columns of the worksheet with this context (all types but the unknown ones;
		// columns without an asset name are skipped with a warning, except anim triggers)
		void Create(unsigned int context, Worksheet* worksheet, std::map<unsigned int, FxAssetRef>& assets);  // 0x007E41E0

		unsigned int m_context;             // +0x00
		std::vector<FxAsset> m_assets;      // +0x04
	};

	// one worksheet: an effect definition group, keyed by the hash of the worksheet name
	class FxDefinitionGroup
	{
	public:
		// one FxDefinition per context the worksheet's columns use (each once)
		void Create(Worksheet* worksheet, std::map<unsigned int, FxAssetRef>& assets);  // 0x007E49C0
		const FxDefinition* GetDefinition(unsigned int context) const;                      // 0x007E3040

		SlStringT<char> m_name;           // +0x00 the worksheet's name
		std::vector<FxDefinition> m_definitions;  // +0x20
	};

	typedef std::map<unsigned int, FxAssetRef> FxAssetRefMap;
	typedef std::map<unsigned int, FxDefinitionGroup> FxDefinitionGroupMap;

	class WeaponFxDatabase : public ExcelData
	{
	public:
		// inline: the copy is GameDatabase's, which owns the database.
		WeaponFxDatabase()
		{
			m_base = 0;
			m_unknown4 = 0;
			m_worksheetCount = 0;
			m_worksheets = 0;
			InitHashes();
		}
		void SetupSpreadsheets(ResourceList& resources);       // 0x007E2FD0
		void SetupDatabase();                                    // 0x007E5090

		FxAssetRefMap m_assets;             // +0x10 every asset name used, by hash
		FxDefinitionGroupMap m_groups;      // +0x20 the worksheets, by name hash
	};

	// the group a racer uses for one definition type (its RacerInfo names one worksheet per type)
	const FxDefinitionGroup* GetDefinitionGroup(const WeaponFxDatabase& database, unsigned int name);   // 0x007E3460
	const FxDefinitionGroup* GetDefinitionGroupForRacer(const Racer& racer, WeaponFx::FxDefinitionType type);  // 0x007E3490
	unsigned int GetFirstAssetHashInContext(const Racer& racer, WeaponFx::FxDefinitionType type, unsigned int context);  // 0x007E34F0
}
