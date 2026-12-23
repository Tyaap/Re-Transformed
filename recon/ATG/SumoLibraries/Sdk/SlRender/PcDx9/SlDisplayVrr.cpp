// Not from the original game: the frame limit for a variable refresh rate display (see SlDisplayVrr.h).
#include <windows.h>
#include "SlDisplayVrr.h"
#include <share.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace
{
	// NVIDIA's NVAPI: its functions are asked for by number (nvapi_interface.h in its SDK), 0 is success
	const unsigned int kNvApi_Initialize = 0x0150E828;
	const unsigned int kNvApi_GetDisplayIdByDisplayName = 0xAE457190;
	const unsigned int kNvApi_GetVrrInfo = 0xDF8FDA57;  // (drivers from 525)
	struct NvApiVrrInfo  // NV_GET_VRR_INFO_V1
	{
		unsigned int m_version;
		unsigned int m_enabled : 1;  // in use now
		unsigned int m_other : 31;
		unsigned int m_reserved[4];
	};
	typedef void* (__cdecl* NvApiQueryInterface)(unsigned int);
	typedef int (__cdecl* NvApiInitialize)();
	typedef int (__cdecl* NvApiGetDisplayIdByDisplayName)(const char*, unsigned int*);
	typedef int (__cdecl* NvApiGetVrrInfo)(unsigned int, NvApiVrrInfo*);

	// Windows' display driver interface (d3dkmthk.h in the driver kit), in gdi32.dll: 0 is success
	struct KmtOpenAdapterFromHdc
	{
		HDC m_dc;
		UINT m_adapter;
		LUID m_luid;
		UINT m_source;
	};
	struct KmtWaitForVerticalBlankEvent
	{
		UINT m_adapter;
		UINT m_device;
		UINT m_source;
	};
	struct KmtCloseAdapter
	{
		UINT m_adapter;
	};
	typedef LONG (APIENTRY* KmtOpen)(KmtOpenAdapterFromHdc*);
	typedef LONG (APIENTRY* KmtWait)(const KmtWaitForVerticalBlankEvent*);
	typedef LONG (APIENTRY* KmtClose)(const KmtCloseAdapter*);

	enum VrrState
	{
		kVrr_Unknown,
		kVrr_Fixed,
		kVrr_Variable
	};

	const unsigned int kTrials = 5;  // measures with the limit on trial, at most

	HWND volatile g_SlDisplayVrr_window;
	volatile LONG g_SlDisplayVrr_period;  // nanoseconds (0: no limit)
	SRWLOCK g_SlDisplayVrr_lock = SRWLOCK_INIT;
	unsigned int g_SlDisplayVrr_frames;   // frames built, and when the last one was
	__int64 g_SlDisplayVrr_frameAt;
	FILE* g_SlDisplayVrr_log;

	// what the answer hangs on: another one, and it is found out again
	struct VrrPlace
	{
		wchar_t m_device[CCHDEVICENAME];
		RECT m_window;
		double m_rate;  // the display's refresh rate as it is set, exactly (143.988, where EnumDisplaySettings says 144)
		bool m_shown;   // the window is in front and not minimized

		bool operator==(const VrrPlace& other) const
		{
			return wcscmp(m_device, other.m_device) == 0 && EqualRect(&m_window, &other.m_window) != 0 && m_rate == other.m_rate && m_shown == other.m_shown;
		}
	};

	double SlDisplayVrr_RefreshRate(const wchar_t* device)
	{
		UINT32 pathCount = 0;
		UINT32 modeCount = 0;
		if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &pathCount, &modeCount) != ERROR_SUCCESS || pathCount == 0 || modeCount == 0)
		{
			return 0.0;
		}
		std::vector<DISPLAYCONFIG_PATH_INFO> paths(pathCount);
		std::vector<DISPLAYCONFIG_MODE_INFO> modes(modeCount);
		if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &pathCount, &paths[0], &modeCount, &modes[0], 0) != ERROR_SUCCESS)
		{
			return 0.0;
		}
		for (UINT32 i = 0; i < pathCount; ++i)
		{
			DISPLAYCONFIG_SOURCE_DEVICE_NAME source;
			memset(&source, 0, sizeof(source));
			source.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
			source.header.size = sizeof(source);
			source.header.adapterId = paths[i].sourceInfo.adapterId;
			source.header.id = paths[i].sourceInfo.id;
			const DISPLAYCONFIG_RATIONAL& rate = paths[i].targetInfo.refreshRate;
			if (DisplayConfigGetDeviceInfo(&source.header) == ERROR_SUCCESS && wcscmp(source.viewGdiDeviceName, device) == 0 && rate.Denominator != 0)
			{
				return static_cast<double>(rate.Numerator) / static_cast<double>(rate.Denominator);
			}
		}
		return 0.0;
	}

	VrrPlace SlDisplayVrr_Place()
	{
		VrrPlace place;
		memset(&place, 0, sizeof(place));
		const HWND window = g_SlDisplayVrr_window;
		MONITORINFOEXW monitor;
		monitor.cbSize = sizeof(monitor);
		if (GetWindowRect(window, &place.m_window) != 0 && GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor) != 0)
		{
			wcscpy_s(place.m_device, monitor.szDevice);
			place.m_rate = SlDisplayVrr_RefreshRate(monitor.szDevice);
			place.m_shown = GetForegroundWindow() == window && IsIconic(window) == 0;
		}
		return place;
	}

	// NVIDIA's answer
	class VrrNvidia
	{
	public:
		VrrNvidia() : m_getDisplayId(0), m_getVrrInfo(0)
		{
			// (the driver's own, from the system's folder: absent without an NVIDIA graphics card)
			const HMODULE library = LoadLibraryExW(sizeof(void*) == 8 ? L"nvapi64.dll" : L"nvapi.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
			const NvApiQueryInterface query = library != 0 ? reinterpret_cast<NvApiQueryInterface>(GetProcAddress(library, "nvapi_QueryInterface")) : 0;
			const NvApiInitialize initialize = query != 0 ? reinterpret_cast<NvApiInitialize>(query(kNvApi_Initialize)) : 0;
			if (initialize != 0 && initialize() == 0)
			{
				m_getDisplayId = reinterpret_cast<NvApiGetDisplayIdByDisplayName>(query(kNvApi_GetDisplayIdByDisplayName));
				m_getVrrInfo = reinterpret_cast<NvApiGetVrrInfo>(query(kNvApi_GetVrrInfo));
			}
		}

		// (unknown: no NVIDIA driver, one too old, or the display is on another graphics card)
		VrrState Ask(const wchar_t* device) const
		{
			char name[CCHDEVICENAME * 2];
			unsigned int id = 0;
			NvApiVrrInfo info;
			memset(&info, 0, sizeof(info));
			info.m_version = sizeof(info) | 1 << 16;
			if (m_getDisplayId == 0 || m_getVrrInfo == 0 || WideCharToMultiByte(CP_ACP, 0, device, -1, name, sizeof(name), 0, 0) == 0
				|| m_getDisplayId(name, &id) != 0 || m_getVrrInfo(id, &info) != 0)
			{
				return kVrr_Unknown;
			}
			return info.m_enabled != 0 ? kVrr_Variable : kVrr_Fixed;
		}

	private:
		NvApiGetDisplayIdByDisplayName m_getDisplayId;
		NvApiGetVrrInfo m_getVrrInfo;
	};

	// the display's refreshes, and the frames built meanwhile
	class VrrRefreshes
	{
	public:
		VrrRefreshes() : m_adapter(0), m_source(0), m_isOpen(false)
		{
			m_device[0] = 0;
			const HMODULE library = GetModuleHandleW(L"gdi32.dll");
			m_openAdapter = reinterpret_cast<KmtOpen>(GetProcAddress(library, "D3DKMTOpenAdapterFromHdc"));
			m_wait = reinterpret_cast<KmtWait>(GetProcAddress(library, "D3DKMTWaitForVerticalBlankEvent"));
			m_closeAdapter = reinterpret_cast<KmtClose>(GetProcAddress(library, "D3DKMTCloseAdapter"));
		}

		// over about a second: refreshes and frames a second. False: they can't be told
		bool Measure(const wchar_t* device, double rate, double* refreshRate, double* frameRate)
		{
			if (!Open(device))
			{
				return false;
			}
			LARGE_INTEGER frequency;
			QueryPerformanceFrequency(&frequency);
			const __int64 period = static_cast<__int64>(static_cast<double>(frequency.QuadPart) / rate);
			KmtWaitForVerticalBlankEvent wait;
			wait.m_adapter = m_adapter;
			wait.m_device = 0;
			wait.m_source = m_source;
			__int64 first = 0;
			__int64 last = 0;
			unsigned int refreshes = 0;
			unsigned int firstFrame = 0;
			__int64 firstFrameAt = 0;
			unsigned int lastFrame = 0;
			__int64 lastFrameAt = 0;
			do
			{
				if (m_wait(&wait) != 0)
				{
					Close();
					return false;
				}
				LARGE_INTEGER now;
				QueryPerformanceCounter(&now);
				AcquireSRWLockShared(&g_SlDisplayVrr_lock);
				lastFrame = g_SlDisplayVrr_frames;
				lastFrameAt = g_SlDisplayVrr_frameAt;
				ReleaseSRWLockShared(&g_SlDisplayVrr_lock);
				if (first == 0)
				{
					first = last = now.QuadPart;
					firstFrame = lastFrame;
					firstFrameAt = lastFrameAt;
				}
				else if (now.QuadPart - last > period / 2)  // (one refresh is at times signalled twice)
				{
					last = now.QuadPart;
					++refreshes;
				}
			}
			while (last - first < frequency.QuadPart);
			*refreshRate = static_cast<double>(refreshes) * static_cast<double>(frequency.QuadPart) / static_cast<double>(last - first);
			*frameRate = lastFrameAt > firstFrameAt
				? static_cast<double>(lastFrame - firstFrame) * static_cast<double>(frequency.QuadPart) / static_cast<double>(lastFrameAt - firstFrameAt) : 0.0;
			return true;
		}

	private:
		bool Open(const wchar_t* device)
		{
			if (m_isOpen && wcscmp(m_device, device) == 0)
			{
				return true;
			}
			Close();
			if (m_openAdapter == 0 || m_wait == 0 || m_closeAdapter == 0)
			{
				return false;
			}
			KmtOpenAdapterFromHdc open;
			memset(&open, 0, sizeof(open));
			open.m_dc = CreateDCW(0, device, 0, 0);
			if (open.m_dc == 0)
			{
				return false;
			}
			m_isOpen = m_openAdapter(&open) == 0;
			DeleteDC(open.m_dc);
			m_adapter = open.m_adapter;
			m_source = open.m_source;
			wcscpy_s(m_device, device);
			return m_isOpen;
		}

		void Close()
		{
			if (m_isOpen)
			{
				KmtCloseAdapter close;
				close.m_adapter = m_adapter;
				m_closeAdapter(&close);
				m_isOpen = false;
			}
		}

		KmtOpen m_openAdapter;
		KmtWait m_wait;
		KmtClose m_closeAdapter;
		wchar_t m_device[CCHDEVICENAME];
		UINT m_adapter;
		UINT m_source;
		bool m_isOpen;
	};

	// what a measure says. Frames at the display's rate say nothing, nor do frames so slow that a variable refresh rate
	// shows each one twice. A fixed rate is exact (143.98 to 144.00 at 143.988), so anything less is no sign of one: with
	// uneven frames, as when loading, a variable one can come near it
	VrrState SlDisplayVrr_Judge(double rate, double refreshRate, double frameRate)
	{
		if (frameRate > rate * 0.99 || frameRate < rate * 0.55)
		{
			return kVrr_Unknown;
		}
		if (refreshRate > rate * 0.998 && refreshRate < rate * 1.002)
		{
			return kVrr_Fixed;
		}
		const double followed = (rate - refreshRate) / (rate - frameRate);  // 1: the refreshes are the frames', 0: the display's own
		return followed > 0.7 && followed < 1.5 ? kVrr_Variable : kVrr_Unknown;
	}

	DWORD WINAPI SlDisplayVrr_Thread(void*)
	{
		const char* const logPath = getenv("SART_VRRLOG");
		if (logPath != 0 && logPath[0] != 0)
		{
			g_SlDisplayVrr_log = _fsopen(logPath, "w", _SH_DENYWR);
		}
		const char* const check = getenv("SART_VRRCHECK");
		const bool withoutNvidia = check != 0 && check[0] == '1';
		const VrrNvidia nvidia;
		VrrRefreshes refreshes;
		VrrPlace place;
		memset(&place, 0, sizeof(place));
		VrrState state = kVrr_Unknown;
		VrrState differs = kVrr_Unknown;  // the last measure's answer when it was not the state
		unsigned int trials = 0;
		bool trying = false;
		for (;;)
		{
			const VrrPlace now = SlDisplayVrr_Place();
			if (!(now == place))
			{
				place = now;
				state = kVrr_Unknown;
				differs = kVrr_Unknown;
				trials = 0;
				trying = false;
			}
			const double limit = place.m_rate - place.m_rate * place.m_rate / 3600.0;
			const bool known = place.m_shown && place.m_rate >= 30.0 && limit >= 30.0;
			const VrrState told = known ? nvidia.Ask(place.m_device) : kVrr_Unknown;
			const bool measures = known && (withoutNvidia || told == kVrr_Unknown);
			if (!measures)
			{
				state = told;
				trying = false;
			}
			InterlockedExchange(&g_SlDisplayVrr_period, known && (state == kVrr_Variable || trying) ? static_cast<LONG>(1.0e9 / limit) : 0);
			double refreshRate = 0.0;
			double frameRate = 0.0;
			if (measures)
			{
				Sleep(200);  // (the frames built before the limit are shown)
				if (!refreshes.Measure(place.m_device, place.m_rate, &refreshRate, &frameRate))
				{
					trying = false;
					state = kVrr_Unknown;
				}
				else if (SlDisplayVrr_Place() == place)
				{
					const VrrState seen = SlDisplayVrr_Judge(place.m_rate, refreshRate, frameRate);
					if (seen == kVrr_Variable || (seen == kVrr_Fixed && (trying || state != kVrr_Unknown)))
					{
						// (an answer once given is changed by two measures in a row; the first "fixed" is a trial's, as after
						// it frames at the display's rate are not tried again)
						state = state == kVrr_Unknown || seen == differs ? seen : state;
						differs = seen != state ? seen : kVrr_Unknown;
						trying = false;
					}
					else if (state == kVrr_Unknown)
					{
						trying = trials < kTrials && frameRate > place.m_rate * 0.9;
						trials += trying ? 1 : 0;
					}
				}
			}
			if (g_SlDisplayVrr_log != 0)
			{
				fprintf(g_SlDisplayVrr_log, "%llu rate %.3f limit %.2f shown %d told %d measured %d refreshes %.2f frames %.2f state %d trying %d\n",
					GetTickCount64(), place.m_rate, limit, place.m_shown ? 1 : 0, told, measures ? 1 : 0, refreshRate, frameRate, state, trying ? 1 : 0);
				fflush(g_SlDisplayVrr_log);
			}
			if (!measures || (state != kVrr_Unknown && differs == kVrr_Unknown))
			{
				// (the limit starts or ends at once when a measure has just said so)
				InterlockedExchange(&g_SlDisplayVrr_period, known && state == kVrr_Variable ? static_cast<LONG>(1.0e9 / limit) : 0);
				Sleep(1000);
			}
			else if (refreshRate == 0.0)
			{
				Sleep(1000);
			}
		}
	}
}

double SlDisplayVrr_FramePeriod(HWND__* window)
{
	if (window == 0 || window == INVALID_HANDLE_VALUE)
	{
		return 0.0;
	}
	g_SlDisplayVrr_window = window;
	static bool s_started = false;
	if (!s_started)
	{
		s_started = true;
		const HANDLE thread = CreateThread(0, 0, SlDisplayVrr_Thread, 0, 0, 0);
		if (thread != 0)
		{
			CloseHandle(thread);
		}
	}
	return static_cast<double>(g_SlDisplayVrr_period) * 1.0e-9;
}

void SlDisplayVrr_FrameBuilt(__int64 now)
{
	AcquireSRWLockExclusive(&g_SlDisplayVrr_lock);
	++g_SlDisplayVrr_frames;
	g_SlDisplayVrr_frameAt = now;
	ReleaseSRWLockExclusive(&g_SlDisplayVrr_lock);
}
