#pragma once

// A loaded navigation file as the nav loader hands it to KSiffLoader_LinkFile / UnlinkFile.
struct NavFileHandle
{
	NavFileHandle(void* data, unsigned int size)
		: m_data(data), m_size(size), m_pLinkData(0), m_readSize(0)
	{
	}

	void* m_data;
	unsigned int m_size;
	void* m_pLinkData;          // +0x8, passed to each handler's Link
	unsigned int m_readSize;
};
