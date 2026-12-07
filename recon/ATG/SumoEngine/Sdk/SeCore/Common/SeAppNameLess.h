#pragma once
// Hand-written. The order of the RTTI category map SeApp::OpenManagers builds in tool mode
// (std::map<const char *, SE_RTTI *, SeAppNameLess>): no string first, then strcmp order.
struct SeAppNameLess
{
	bool operator()(const char* a, const char* b) const;    // 0x00504920
};
