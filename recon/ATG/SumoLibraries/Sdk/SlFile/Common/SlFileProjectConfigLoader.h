#pragma once
#include "SlCore/Common/SlStringT.h"
#include <vector>

struct SlRuntimeConfigCategory;

class SlRuntimeProjectConfigLoader
{
public:
	static SlRuntimeConfigCategory* FindCategory(const SlStringT<char>& name);  // 0x0060A230
	static void Clear();  // 0x0060AFA0
	static void AddProperty(const SlStringT<char>& category, const SlStringT<char>& name, const SlStringT<char>& value);  // 0x0060B130
	static int ParseConfigScript(const SlStringT<char>& script);  // 0x0060B290
	static int LoadProjectConfig();  // 0x0060B590
	static int ms_bConfigFileValid;  // 0x00BC5E08
	static SlStringT<char> ms_ConfigFile;  // 0x00BC5E0C
	static std::vector<SlRuntimeConfigCategory> m_Categories;  // 0x00BC5E2C
};
