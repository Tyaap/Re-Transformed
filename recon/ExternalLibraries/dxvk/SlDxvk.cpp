// Not in the original game: the game's way into DXVK (see SlDxvk.h). In place of DXVK's d3d9_main.cpp, whose
// exports (Direct3DCreate9 and the rest) would take the place of the system's Direct3D 9: the two definitions
// d3d9_main.cpp makes for the rest of DXVK are here, the exports are not.

#include "d3d9_interface.h"
#include "d3d9_annotation.h"
#include "d3d9_device.h"

#include <shlobj.h>

#include "SlDxvk.h"

namespace dxvk {
  Logger Logger::s_instance("d3d9.log");
  D3D9GlobalAnnotationList D3D9GlobalAnnotationList::s_instance;

  // (a friend of D3D9DeviceEx: tools\setup.ps1, Update-DxvkSource)
  struct SlLatencyAccess
  {
    // tells the game when the GPU gets to it
    struct Signal final : public sync::Signal
    {
      explicit Signal(void (*finished)(unsigned __int64)) : m_finished(finished) { }

      uint64_t value() const override { return 0u; }
      void signal(uint64_t value) override { m_finished(value); }
      void wait(uint64_t) override { }

      void (*m_finished)(unsigned __int64);
    };

    static void Emit(D3D9DeviceEx* device, const Rc<sync::Signal>& signal, uint64_t frame)
    {
      device->EmitCs([cSignal = signal, cFrame = frame](DxvkContext* ctx) {
        ctx->signal(cSignal, cFrame);
      });
    }
  };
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
	//   from cached memory cost about a fifth of the frame rate: DXVK's default (write-combined) unless the
	//   <resizablebar> setting asks for the profile's
	struct SlDxvkConfig
	{
		std::string m_user;
		bool m_hadUser;

		explicit SlDxvkConfig(bool resizableBar) : m_hadUser(false)
		{
			std::string config = "d3d9.dpiAware = False;d3d9.cachedWriteOnlyBuffers = ";
			config += resizableBar ? "True" : "False";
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

IDirect3D9* SlDxvk_Direct3DCreate9(bool resizableBar)
{
	SlDxvk_SetLogPath();
	try
	{
		const SlDxvkConfig config(resizableBar);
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

void SlDxvk_SignalFrame(IDirect3DDevice9* direct3D, unsigned __int64 frame, void (*finished)(unsigned __int64 frame))
{
	dxvk::D3D9DeviceEx* const device = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
	const dxvk::D3D9DeviceLock lock = device->LockDevice();
	dxvk::SlLatencyAccess::Emit(device, new dxvk::SlLatencyAccess::Signal(finished), frame);
}
