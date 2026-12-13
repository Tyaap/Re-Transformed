#pragma once
// Water resource name hashes whose names are not known, given descriptive names from their use. These names do
// NOT hash to the values: replace an entry with the real name's hash when it is found.
//
// Guessed: enumerators, the enum unnamed.
enum : unsigned int
{
	DESC_FlowMap_None = 0xA4C77627    // the flow map name that means "none" (WaterShader4Definition)
};
