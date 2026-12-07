// criVdec forwards each call to the function at its slot of the interface set by
// criVdec_SetInterface (0x00FF02A8; criVmpv's table 0x00BBCF60), doing nothing when the slot is
// empty. The forwarders and the slots are named after the CRI criVdec API; each slot's criVmpv
// function does what the name says (crivmpv_lib.cpp). The alpha
// channel's table (0x00BBCFC0) has its own layout (CriVdecAlphaInterface, crimvply_amng.cpp).

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

extern "C"
{
	void criUsfDmx_Finalize();

	const char* g_criVdec_VersionString;                             // 0x00CDA4A0
	const CriVdecInterface* g_criVdec_Interface;                     // 0x00FF02A8
	extern CriMvPlyLibWork g_criMvPly_Work;                          // 0x00FF02C0
	int g_criUsfDmx_InitCount;                                       // 0x00CDA49C
	const char* g_criUsfDmx_VersionString;                          // 0x00CDA498
}

extern "C"
{
	void criVdec_SetInterface(const CriVdecInterface* vdecInterface)
	{
		g_criVdec_Interface = vdecInterface;
	}

	void criVdec_Initialize()
	{
		g_criVdec_VersionString = "\ncriVdec/PCx86 Ver.1.16 Build:Mar 20 2009 19:32:59\n\0Append: MSC1400\n";
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->Initialize != 0)
		{
			g_criVdec_Interface->Initialize();
		}
	}

	void criVdec_Finalize()
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->Finalize != 0)
		{
			g_criVdec_Interface->Finalize();
		}
	}

	CriVmpv* criVdec_Create(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->Create != 0)
		{
			return g_criVdec_Interface->Create(heap, width, height, frames, buffer, size, extra);
		}
		return 0;
	}

	void criVdec_Destroy(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->Destroy != 0)
		{
			g_criVdec_Interface->Destroy(vmpv);
		}
	}

	CriSjObject* criVdec_GetInputSj(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->GetInputSj != 0)
		{
			return g_criVdec_Interface->GetInputSj(vmpv);
		}
		return 0;
	}

	int criVdec_GetStatus(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->GetStatus != 0)
		{
			return g_criVdec_Interface->GetStatus(vmpv);
		}
		return 0;
	}

	void criVdec_Execute(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->Execute != 0)
		{
			g_criVdec_Interface->Execute(vmpv);
		}
	}

	int criVdec_DecodeFrame(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->DecodeFrame != 0)
		{
			return g_criVdec_Interface->DecodeFrame(vmpv);
		}
		return 0;
	}

	void criVdec_Start(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->Start != 0)
		{
			g_criVdec_Interface->Start(vmpv);
		}
	}

	void criVdec_RequestStop(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->RequestStop != 0)
		{
			g_criVdec_Interface->RequestStop(vmpv);
		}
	}

	void criVdec_TerminateSupply(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->TerminateSupply != 0)
		{
			g_criVdec_Interface->TerminateSupply(vmpv);
		}
	}

	int criVdec_GetNumPictureData(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->GetNumPictureData != 0)
		{
			return g_criVdec_Interface->GetNumPictureData(vmpv);
		}
		return 0;
	}

	int criVdec_GetNumDecPool(CriVmpv* vmpv)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->GetNumDecPool != 0)
		{
			return g_criVdec_Interface->GetNumDecPool(vmpv);
		}
		return 0;
	}

	unsigned int criVdec_GetNextFrameInfo(CriVmpv* vmpv, CriMvFrameInfo* info)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->GetNextFrameInfo != 0)
		{
			return g_criVdec_Interface->GetNextFrameInfo(vmpv, info);
		}
		return 0;
	}

	unsigned int criVdec_GetFramePointer(CriVmpv* vmpv, CriMvFrameInfo* info)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->GetFramePointer != 0)
		{
			return g_criVdec_Interface->GetFramePointer(vmpv, info);
		}
		return 0;
	}

	void criVdec_ReleaseFramePointer(CriVmpv* vmpv, const CriMvFrameInfo* frame)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->ReleaseFramePointer != 0)
		{
			g_criVdec_Interface->ReleaseFramePointer(vmpv, frame);
		}
	}

	void criVdec_GetOffsetConcatenated(CriVmpv* vmpv, int picture, unsigned long long* time, unsigned long long* rate)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->GetOffsetConcatenated != 0)
		{
			g_criVdec_Interface->GetOffsetConcatenated(vmpv, picture, time, rate);
		}
	}

	void criVdec_SetFramerate(CriVmpv* vmpv, int framerate)
	{
		if (g_criVdec_Interface != 0 && g_criVdec_Interface->SetFramerate != 0)
		{
			g_criVdec_Interface->SetFramerate(vmpv, framerate);
		}
	}

	void criUsfDmx_Initialize()
	{
		if (g_criUsfDmx_InitCount == 0)
		{
			g_criUsfDmx_VersionString = "\nCRI UsfDmx/PCx86 Ver.1.00.00 Build:Mar 12 2009 21:35:27\n\0Append: MSC1400\n";
		}
		++g_criUsfDmx_InitCount;
	}

	void criUsfDmx_Finalize()
	{
		--g_criUsfDmx_InitCount;
	}
}
