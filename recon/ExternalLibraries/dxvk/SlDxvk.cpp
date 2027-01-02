// Not in the original game: the game's way into DXVK (see SlDxvk.h). In place of DXVK's d3d9_main.cpp, whose
// exports (Direct3DCreate9 and the rest) would take the place of the system's Direct3D 9: the two definitions
// d3d9_main.cpp makes for the rest of DXVK are here, the exports are not.

#include "d3d9_interface.h"
#include "d3d9_annotation.h"

#include <shlobj.h>

#include "SlDxvk.h"
#include "SlUpscaler.h"
#include "SlRayTracing.h"

namespace dxvk {
  Logger Logger::s_instance("d3d9.log");
  D3D9GlobalAnnotationList D3D9GlobalAnnotationList::s_instance;
}

namespace
{
	// DXVK writes its log beside the working directory's exe name unless DXVK_LOG_PATH says where: the game runs in
	// its install folder, which is left alone, so the log goes to the game's folder in Documents
	void SlDxvk_SetLogPath()
	{
		char path[MAX_PATH];
		const DWORD length = GetEnvironmentVariableA("DXVK_LOG_PATH", path, MAX_PATH);
		if (length != 0 && length < MAX_PATH)
		{
			return;
		}
		if (SHGetFolderPathA(0, CSIDL_PERSONAL, 0, 0, path) < 0 || strlen(path) + 6 >= MAX_PATH)
		{
			SetEnvironmentVariableA("DXVK_LOG_PATH", "none");
			return;
		}
		strcat_s(path, "\\SART");
		CreateDirectoryA(path, 0);
		// DXVK appends the file name after a '/'
		for (char* c = path; *c != 0; ++c)
		{
			if (*c == '\\')
			{
				*c = '/';
			}
		}
		SetEnvironmentVariableA("DXVK_LOG_PATH", path);
	}

	// The game's options for DXVK, read when its instance is made. They go first in DXVK_CONFIG, so a player's own
	// DXVK_CONFIG can still set them (later lines win), and the player's is put back afterwards.
	// - DXVK makes the process DPI aware by default (d3d9.dpiAware), system wide. The game's manifest has already made
	//   it DPI aware per monitor (Game\Build\ASN_App.manifest), the same with either renderer, so DXVK's is left off.
	// - DXVK's profile for this exe keeps dynamic buffers in cached memory (d3d9.cachedWriteOnlyBuffers), for the
	//   original game on discrete GPUs with Resizable BAR. This game's dynamic buffers are written whole and in order
	//   (the skinning: about 60 MB a frame), as write-combined memory wants, and on an integrated GPU the GPU's reads
	//   from cached memory cost about a fifth of the frame rate: DXVK's default (write-combined, in
	//   the GPU's memory where Resizable BAR lets the CPU write to it) unless the <resizablebar> setting is 0
	// - DXVK binds its resources with VK_EXT_descriptor_heap on NVIDIA's drivers from 595.84 (dxvk.enableDescriptorHeap).
	//   DLSS then reports success but its picture is black, so with DLSS chosen DXVK binds them as on other drivers
	// - With that, or VK_EXT_descriptor_buffer (dxvk.enableDescriptorBuffer, on by default for AMD's RX 7000 and later too),
	//   its image views have no Vulkan handle, by which the traced rays read the textures: both are off for those
	// - DXVK keeps the driver from giving a full screen window the display to itself (dxvk.allowFse). The game's
	//   exclusive full screen is meant to have it, and G-SYNC set to full screen only, NVIDIA's default, needs it
	struct SlDxvkConfig
	{
		std::string m_user;
		bool m_hadUser;

		SlDxvkConfig(bool resizableBar, bool exclusive) : m_hadUser(false)
		{
			std::string config = "d3d9.dpiAware = False;d3d9.cachedWriteOnlyBuffers = ";
			config += resizableBar ? "False" : "True";
			if (SlUpscaler_IsWithoutDescriptorHeap() || SlRayTracing_IsChosen())
			{
				config += ";dxvk.enableDescriptorHeap = False";
			}
			if (SlRayTracing_IsChosen())
			{
				config += ";dxvk.enableDescriptorBuffer = False";
			}
			if (exclusive)
			{
				config += ";dxvk.allowFse = True";
			}
			// (the length asked for first: a user's setting of any length is kept, and given back afterwards)
			const DWORD size = GetEnvironmentVariableA("DXVK_CONFIG", 0, 0);
			std::string user(size, '\0');
			const DWORD length = size != 0 ? GetEnvironmentVariableA("DXVK_CONFIG", &user[0], size) : 0;
			if (length != 0 && length < size)
			{
				user.resize(length);
				m_user = user;
				m_hadUser = true;
				config += ";";
				config += user;
			}
			SetEnvironmentVariableA("DXVK_CONFIG", config.c_str());
		}
		~SlDxvkConfig()
		{
			SetEnvironmentVariableA("DXVK_CONFIG", m_hadUser ? m_user.c_str() : 0);
		}
	};
}

IDirect3D9* SlDxvk_Direct3DCreate9(bool resizableBar, bool exclusive)
{
	SlDxvk_SetLogPath();
	try
	{
		const SlDxvkConfig config(resizableBar, exclusive);
		IDirect3D9Ex* const d3d = dxvk::ref(new dxvk::D3D9InterfaceEx(false, nullptr, 0));
		if (d3d->GetAdapterCount() == 0)
		{
			dxvk::Logger::err("SlDxvk: no adapter, back to the system's Direct3D 9");
			d3d->Release();
			return 0;
		}
		return d3d;
	}
	catch (const dxvk::DxvkError& error)
	{
		dxvk::Logger::err(std::string("SlDxvk: ") + error.message() + ", back to the system's Direct3D 9");
		return 0;
	}
	catch (...)
	{
		dxvk::Logger::err("SlDxvk: failed, back to the system's Direct3D 9");
		return 0;
	}
}

namespace
{
	dxvk::Com<ID3D9VkExtSwapchain> SlDxvk_GetSwapchain(IDirect3DDevice9* device)
	{
		dxvk::Com<IDirect3DSwapChain9> chain;
		dxvk::Com<ID3D9VkExtSwapchain> extended;
		if (device != 0 && SUCCEEDED(device->GetSwapChain(0, &chain)))
		{
			chain->QueryInterface(__uuidof(ID3D9VkExtSwapchain), reinterpret_cast<void**>(&extended));
		}
		return extended;
	}
}

void SlDxvk_UnlockHdrFormats(IDirect3D9* d3d)
{
	dxvk::Com<ID3D9VkExtInterface> extended;
	if (d3d != 0 && SUCCEEDED(d3d->QueryInterface(__uuidof(ID3D9VkExtInterface), reinterpret_cast<void**>(&extended))))
	{
		extended->UnlockAdditionalFormats();
	}
}

bool SlDxvk_IsHdrSupported(IDirect3DDevice9* device, bool scRgb)
{
	const dxvk::Com<ID3D9VkExtSwapchain> chain = SlDxvk_GetSwapchain(device);
	return chain != nullptr && chain->CheckColorSpaceSupport(scRgb ? VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT : VK_COLOR_SPACE_HDR10_ST2084_EXT);
}

bool SlDxvk_SetHdr(IDirect3DDevice9* device, bool hdr10, bool scRgb, float peak)
{
	const dxvk::Com<ID3D9VkExtSwapchain> chain = SlDxvk_GetSwapchain(device);
	if (chain == nullptr)
	{
		return !hdr10 && !scRgb;
	}
	const VkColorSpaceKHR space = hdr10 ? VK_COLOR_SPACE_HDR10_ST2084_EXT : scRgb ? VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT : VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
	if (FAILED(chain->SetColorSpace(space)))
	{
		return false;
	}
	if (hdr10)
	{
		VkHdrMetadataEXT data = { VK_STRUCTURE_TYPE_HDR_METADATA_EXT };
		data.displayPrimaryRed = { 0.708f, 0.292f };
		data.displayPrimaryGreen = { 0.170f, 0.797f };
		data.displayPrimaryBlue = { 0.131f, 0.046f };
		data.whitePoint = { 0.3127f, 0.3290f };
		data.maxLuminance = peak;
		data.maxContentLightLevel = peak;
		chain->SetHDRMetaData(&data);
	}
	return true;
}

float SlDxvk_GetHdrPeak(IDirect3DDevice9* device)
{
	const dxvk::Com<ID3D9VkExtSwapchain> chain = SlDxvk_GetSwapchain(device);
	D3D9VkExtOutputMetadata screen = {};
	return chain != nullptr && SUCCEEDED(chain->GetCurrentOutputDesc(&screen)) ? screen.MaxLuminance : 0.0f;
}
