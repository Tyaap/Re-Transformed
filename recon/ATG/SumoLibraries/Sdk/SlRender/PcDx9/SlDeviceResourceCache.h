#pragma once
// Hand-written. A table of device resources, kept by a key, that SlDisplay_Platform::ResetDevice empties
// when the device is lost. Nothing in the PC build creates the table: the pointer to it stays null and
// only the reset's clean-up remains.
// Guessed: the names.
#include "SlNodePool.h"
#include <map>
#include <vector>

struct IUnknown;

// two device objects, kept together
struct SlDeviceResource
{
	~SlDeviceResource();                            // inlined

	char m_unknown0[0x18];
	IUnknown* m_pFirst;                           // +0x18
	IUnknown* m_pSecond;                          // +0x1C
};

// the resources of one key
class SlDeviceResourceGroup
{
public:
	~SlDeviceResourceGroup();                       // 0x00449A00

	unsigned int m_unknown0;
	unsigned int m_unknown4;
	std::vector<SlDeviceResource*> m_resources; // +0x08
	unsigned int m_unknown18;
};

typedef std::pair<const unsigned int, SlDeviceResourceGroup> SlDeviceResourceValue;
typedef std::map<unsigned int, SlDeviceResourceGroup, std::less<unsigned int>, SlNodePoolAllocator<SlDeviceResourceValue> > SlDeviceResourceMap;

class SlDeviceResourceCache
{
public:
	char m_unknown0[0x24];
	SlDeviceResourceMap m_groups;                 // +0x24
};
