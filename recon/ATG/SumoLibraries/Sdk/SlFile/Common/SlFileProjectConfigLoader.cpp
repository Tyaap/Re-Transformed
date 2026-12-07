// The engine's runtime configuration: "runtimesumoengine.config" (device 1) is read whole into a string and
// parsed into categories (a std::vector of {name, a std::vector of {name, value} properties}); a flag says
// that a file was loaded. The script is "[category]" lines and "name = value" lines (a property line without a
// header keeps the last category); ';' starts a comment to the end of the line, blanks are skipped, quotes are
// removed and a name starting with "." is made lower case. Categories are found by the hash of their name
// (the string's cached FNV-1a hash).
// SlRuntimeConfigCategory is a descriptive name.
#include "SlFile.h"
#include "SlFileHandle.h"
#include "SlFile/Common/SlFileProjectConfigLoader.h"
#include "SlFileDevice.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <stdlib.h>
#include <vector>
#include "SlCore/Common/SlDebug.h"

struct SlRuntimeConfigProperty
{
	SlStringT<char> m_name;     // +0x00 (the strings are 0x20 apart here too)
	SlStringT<char> m_value;    // +0x20

	SlRuntimeConfigProperty(const SlStringT<char>& name, const SlStringT<char>& value)
	{
		m_name = name;
		m_value = value;
	}
};

struct SlRuntimeConfigCategory
{
	SlStringT<char> m_name;                          // +0x00
	std::vector<SlRuntimeConfigProperty> m_properties;   // +0x20
};

int g_SlRuntimeConfig_loaded;                                                // 0x00BC5E08
SlStringT<char> g_SlRuntimeConfig_script;                                 // 0x00BC5E0C
std::vector<SlRuntimeConfigCategory> g_SlRuntimeConfig_categories;          // 0x00BC5E2C

namespace
{
	const char kConfigFile[] = "runtimesumoengine.config";
}

// the category of a name (by its hash), 0 when there is none
SlRuntimeConfigCategory* SlRuntimeProjectConfigLoader::FindCategory(const SlStringT<char>& name)
{
	const unsigned int hash = const_cast<SlStringT<char> &>(name).GetHash();
	for (unsigned int i = 0; i < g_SlRuntimeConfig_categories.size(); ++i)
	{
		if (g_SlRuntimeConfig_categories[i].m_name.GetHash() == hash)
		{
			return &g_SlRuntimeConfig_categories[i];
		}
	}
	return 0;
}

void SlRuntimeProjectConfigLoader::Clear()
{
	g_SlRuntimeConfig_loaded = 0;
	g_SlRuntimeConfig_script = "";
	g_SlRuntimeConfig_categories.clear();
}

// a property added to its category (a new category when the name is new)
void SlRuntimeProjectConfigLoader::AddProperty(const SlStringT<char>& category, const SlStringT<char>& name, const SlStringT<char>& value)
{
	SlRuntimeConfigCategory* const found = FindCategory(category);
	const SlRuntimeConfigProperty property(name, value);
	if (found == 0)
	{
		SlRuntimeConfigCategory added;
		added.m_name = category;
		added.m_properties.push_back(property);
		g_SlRuntimeConfig_categories.push_back(added);
	}
	else
	{
		found->m_properties.push_back(property);
	}
}

void SlRuntimeProjectConfigLoader::ParseConfigScript(const SlStringT<char>& script)
{
	SlStringT<char> fields[3];    // (0x20 apart, as the vector strings)
	// the parser's states: the character each one waits for and the field it collects (built on the stack)
	const int kExpected[6] = { '[', ']', '\n', '=', '\n', -1 };
	const int kField[5] = { -1, 0, -1, 1, 2 };
	int state = 0;
	unsigned int collected = 0;
	int properties = 0;
	for (unsigned int i = 0; i < script.GetLength(); ++i)
	{
		const char c = script.AsChar()[i];
		if (c == ';')
		{
			do
			{
				++i;
			} while (i < script.GetLength() && script.AsChar()[i] != '\n');
			continue;
		}
		if (c == ' ' || c == '\t' || c == '\r' || (c == '\n' && kExpected[state] != '\n'))
		{
			continue;
		}
		if (c == kExpected[state])
		{
			++state;
			collected = 0;
		}
		else
		{
			if (kExpected[state] == '[')
			{
				state = 3;
			}
			const int field = kField[state];
			if (field >= 0)
			{
				if (collected < fields[field].GetLength())
				{
					fields[field] = "";
				}
				const char text[1] = { c };
				SlStringT<char>::IntConcat(fields[field], text, 1);
				++collected;
			}
		}
		if (kExpected[state] == -1)
		{
			if (!(fields[0] == "") && !(fields[1] == "") && !(fields[2] == ""))
			{
				fields[0].Remove('"');
				fields[1].Remove('"');
				fields[2].Remove('"');
				if (fields[1].FindFirst(".") == 0)
				{
					fields[1].SetToLower();
				}
				SlDebugPrintfNoLevel("Adding Property:[%s] %s = %s\n", fields[0].AsChar(), fields[1].AsChar(), fields[2].AsChar());
				AddProperty(fields[0], fields[1], fields[2]);
				// The empty function called here is left out; its name is unknown.
			}
			state = 0;
			++properties;
		}
	}
}

void SlRuntimeProjectConfigLoader::LoadProjectConfig()
{
	Clear();
	g_SlRuntimeConfig_loaded = 0;
	SlFileDevice device = SlFileDevice_Disk;
	const bool exists = SlFile::DoesFileExist(SlStringT<char>(kConfigFile), device) != 0;
	if (!exists)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlFileProjectConfigLoader.cpp", 0x56);
		SlDebugPrintf(SlDebugLevel_Error, "SlRuntimeProjectConfigLoader::LoadProjectConfig Failed to find runtime config file RuntimeSumoEngine.Config in default working path");
		return;
	}
	SlFileHandle* const handle = SlFile::OpenBinary(SlStringT<char>(kConfigFile), SlFileHandle::kFlag_Read | SlFileHandle::kFlag_Unknown2, device, 2, 0);
	const unsigned int size = handle->GetSize();
	if (size == 0)
	{
		SlDebugPrintfNoLevel("SlRuntimeProjectConfigLoader::LoadProject Warning: Failed to find RuntimeSumoEngine.config in Root\n");
		return;
	}
	char* const text = static_cast<char*>(malloc(size + 1));
	if (text != 0)
	{
		handle->Read(text, size, 0, 0, 0);
		handle->Close(0, 0);
		SlFile::DeleteHandle(handle);
		text[size - 1] = '\0';
		g_SlRuntimeConfig_script = text;
		ParseConfigScript(g_SlRuntimeConfig_script);
		free(text);
	}
	g_SlRuntimeConfig_loaded = 1;
	SlDebugPrintfNoLevel("SlRuntimeProjectConfigLoader::LoadProject Success.\n");
}
