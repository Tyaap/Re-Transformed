// The pair manager hashes a pair of object ids (the larger in the high half) into buckets (each the
// first pair's index, -1 for none) and chains the pairs of a bucket through m_pNext. Pairs are kept
// packed: removing one moves the last pair into its place. The table starts at 0x100 pairs and
// doubles.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

SlCollisionPairManager::~SlCollisionPairManager()
{
	if (m_pPairs != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pPairs);
	}
	m_pPairs = 0;
	if (m_pHashTable != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pHashTable);
	}
	m_pHashTable = 0;
	if (m_pNext != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pNext);
	}
	m_pNext = 0;
	m_hashMask = 0;
	m_capacity = 0;
	m_numPairs = 0;
}

// no pairs, every bucket empty
void SlCollisionPairManager::Empty()
{
	m_hashMask = 0;
	m_numPairs = 0;
	for (unsigned int i = 0; i < m_capacity; ++i)
	{
		m_pHashTable[i] = -1;
	}
}

// room for the capacity (a power of two): new tables, the pairs copied and hashed again
void SlCollisionPairManager::GrowTo(unsigned int capacity)
{
	if (capacity <= m_numPairs || capacity == m_capacity)
	{
		return;
	}
	m_capacity = capacity;
	m_hashMask = capacity - 1;
	int* const next = static_cast<int*>(SlPhysicsAllocator::ms_pAllocateFunc(capacity * sizeof(int), 0x10));
	SlCollisionPair* const pairs = static_cast<SlCollisionPair*>(SlPhysicsAllocator::ms_pAllocateFunc(m_capacity * sizeof(SlCollisionPair), 0x10));
	if (m_pPairs != 0)
	{
		memcpy(pairs, m_pPairs, m_numPairs * sizeof(SlCollisionPair));
	}
	if (m_pHashTable != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pHashTable);
	}
	m_pHashTable = static_cast<int*>(SlPhysicsAllocator::ms_pAllocateFunc(m_capacity * sizeof(int), 0x10));
	for (unsigned int i = 0; i < m_capacity; ++i)
	{
		m_pHashTable[i] = -1;
	}
	for (unsigned int i = 0; i < m_numPairs; ++i)
	{
		const unsigned int hash = SlCollisionPair_Hash(m_pPairs[i].m_idB, m_pPairs[i].m_idA, m_hashMask);
		next[i] = m_pHashTable[hash];
		m_pHashTable[hash] = i;
	}
	if (m_pPairs != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pPairs);
	}
	m_pPairs = pairs;
	if (m_pNext != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pNext);
	}
	m_pNext = next;
}

// the pair of the two objects, added when it is new (none for an object with itself)
SlCollisionPair* SlCollisionPairManager::AddCollisionPair(unsigned short idA, unsigned short idB, void* objectA, void* objectB)
{
	if (idA == idB || objectA == objectB)
	{
		return 0;
	}
	if (idB < idA)
	{
		const unsigned short id = idA;
		idA = idB;
		idB = id;
		void* const object = objectA;
		objectA = objectB;
		objectB = object;
	}
	unsigned int hash = SlCollisionPair_Hash(idB, idA, m_hashMask);
	SlCollisionPair* pair = FindPair(idA, idB, hash);
	if (pair != 0)
	{
		return pair;
	}
	if (m_capacity <= m_numPairs)
	{
		if (m_capacity == 0)
		{
			m_capacity = 0x100;
		}
		GrowTo(m_capacity * 2);
		hash = SlCollisionPair_Hash(idB, idA, m_hashMask);
	}
	pair = &m_pPairs[m_numPairs];
	pair->m_idA = idA;
	pair->m_idB = idB;
	pair->m_pObjectA = objectA;
	pair->m_pObjectB = objectB;
	pair->m_resultIndex = -1;
	m_pNext[m_numPairs] = m_pHashTable[hash];
	m_pHashTable[hash] = m_numPairs;
	++m_numPairs;
	return pair;
}

int SlCollisionPairManager::FindPairIndex(unsigned int hash, unsigned short idA, unsigned short idB) const
{
	if (m_pHashTable == 0)
	{
		return -1;
	}
	int index = m_pHashTable[hash];
	while (index != -1)
	{
		const SlCollisionPair& pair = m_pPairs[index];
		if (pair.m_idA == idA && pair.m_idB == idB)
		{
			break;
		}
		index = m_pNext[index];
	}
	return index;
}

SlCollisionPair* SlCollisionPairManager::FindPair(unsigned short idA, unsigned short idB, unsigned int hash)
{
	const int index = FindPairIndex(hash, idA, idB);
	return index != -1 ? &m_pPairs[index] : 0;
}

// the pair taken out of its bucket; the last pair moves into its place
int SlCollisionPairManager::RemovePair(unsigned short idA, unsigned short idB)
{
	if (idA == idB)
	{
		return 0;
	}
	if (idB < idA)
	{
		const unsigned short id = idA;
		idA = idB;
		idB = id;
	}
	const unsigned int hash = SlCollisionPair_Hash(idB, idA, m_hashMask);
	const int index = FindPairIndex(hash, idA, idB);
	if (index == -1)
	{
		return 0;
	}
	// out of its bucket's chain
	int previous = -1;
	for (int at = m_pHashTable[hash]; at != index; at = m_pNext[at])
	{
		previous = at;
	}
	if (previous == -1)
	{
		m_pHashTable[hash] = m_pNext[index];
	}
	else
	{
		m_pNext[previous] = m_pNext[index];
	}
	m_pNext[index] = -1;

	const int last = static_cast<int>(m_numPairs) - 1;
	if (last == index)
	{
		m_numPairs = last;
		return 1;
	}
	// the last pair out of its bucket's chain, then into the freed place
	const unsigned int lastHash = SlCollisionPair_Hash(m_pPairs[last].m_idB, m_pPairs[last].m_idA, m_hashMask);
	previous = -1;
	for (int at = m_pHashTable[lastHash]; at != last; at = m_pNext[at])
	{
		previous = at;
	}
	if (previous == -1)
	{
		m_pHashTable[lastHash] = m_pNext[last];
	}
	else
	{
		m_pNext[previous] = m_pNext[last];
	}
	m_pNext[last] = -1;
	m_pPairs[index] = m_pPairs[last];
	m_pNext[index] = m_pHashTable[lastHash];
	m_pHashTable[lastHash] = index;
	--m_numPairs;
	return 1;
}

// the hash bucket of a pair of object ids (the first in EAX)
unsigned int SlCollisionPair_Hash(unsigned int first, unsigned int second, unsigned int mask)
{
	unsigned int key = first << 16 | (second & 0xFFFF);
	key += ~(key << 15);
	key = (key >> 10 ^ key) * 9;
	key ^= key >> 6;
	key += ~(key << 11);
	return (key >> 16 ^ key) & mask;
}
