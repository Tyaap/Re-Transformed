// Not in the original game: the game's way into DXVK (see SlDxvk.h). In place of DXVK's d3d9_main.cpp, whose
// exports (Direct3DCreate9 and the rest) would take the place of the system's Direct3D 9: the two definitions
// d3d9_main.cpp makes for the rest of DXVK are here, the exports are not.

#include "d3d9_interface.h"
#include "d3d9_annotation.h"

#include <shlobj.h>

#include "SlDxvk.h"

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

	// DXVK makes the process DPI aware by default (d3d9.dpiAware), system wide. The game's manifest has already made it DPI
	// aware per monitor (Game\Build\ASN_App.manifest), the same with either renderer, so DXVK's is left off. The option
	// goes first in DXVK_CONFIG, so a player's own DXVK_CONFIG can still set it (later lines win)
	void SlDxvk_SetConfig()
	{
		std::string config = "d3d9.dpiAware = False";
		char user[4096];
		const DWORD length = GetEnvironmentVariableA("DXVK_CONFIG", user, sizeof(user));
		if (length != 0 && length < sizeof(user))
		{
			config += ";";
			config += user;
		}
		SetEnvironmentVariableA("DXVK_CONFIG", config.c_str());
	}
}

IDirect3D9* SlDxvk_Direct3DCreate9()
{
	SlDxvk_SetLogPath();
	SlDxvk_SetConfig();
	try
	{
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
}
