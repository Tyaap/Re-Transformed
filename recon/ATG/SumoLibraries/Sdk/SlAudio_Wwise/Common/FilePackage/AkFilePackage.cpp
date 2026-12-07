// A package lives in the memory it was loaded into. Destroying it runs its destructor, then gives
// the memory back: the block and the pool when the pool is its own, the block of a pool of
// fixed-size blocks, or the pool's heap memory.
#include "SlAudio_Wwise_FilePackage.h"

void CAkFilePackage::Destroy()
{
	const bool internalPool = m_bIsInternalPool;
	const AkMemPoolId pool = m_poolID;
	void* const memory = m_pToRelease;
	this->~CAkFilePackage();
	if (pool == AK_INVALID_POOL_ID || memory == 0)
	{
		return;
	}
	if (internalPool)
	{
		AK::MemoryMgr::ReleaseBlock(pool, memory);
		AK::MemoryMgr::DestroyPool(pool);
		return;
	}
	if ((AK::MemoryMgr::GetPoolAttributes(pool) & AkFixedSizeBlocksMode) != 0)
	{
		AK::MemoryMgr::ReleaseBlock(pool, memory);
		return;
	}
	AK::MemoryMgr::Free(pool, memory);
}
