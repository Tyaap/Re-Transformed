#pragma once
#include "SlCore/Common/SlStringT.h"

struct SlRuntimeConfigCategory;

class SlRuntimeProjectConfigLoader
{
public:
    static SlRuntimeConfigCategory* FindCategory(const SlStringT<char>&);  // 0x0060A230
    static void Clear();  // 0x0060AFA0
    static void AddProperty(const SlStringT<char>&, const SlStringT<char>&, const SlStringT<char>&);  // 0x0060B130
    static void ParseConfigScript(const SlStringT<char>&);  // 0x0060B290
    static void LoadProjectConfig();  // 0x0060B590
};
