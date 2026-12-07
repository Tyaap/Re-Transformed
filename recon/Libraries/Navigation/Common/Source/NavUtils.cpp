// Returns the file extension of the navigation data for this platform: the global
// holds a pointer to the string "navpc" on the PC build.
// g_PlatformNavExtension is a descriptive guess.
#include "SlMemory/Common/SlMemory.h"
#include "NavUtils.h"

extern const char* g_PlatformNavExtension = "navpc";      // 0x00BBF8A4  points at "navpc"

char* NavUtils::GetPlatformNavExtension()
{
	return const_cast<char*>(g_PlatformNavExtension);
}