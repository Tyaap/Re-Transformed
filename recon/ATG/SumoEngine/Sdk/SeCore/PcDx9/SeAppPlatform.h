#pragma once
// Hand-written (docs/Overrides.csv: hand). The application's settings (a copy in SeApp and one in the
// platform) and the Windows platform layer embedded in SeApp.
// Known: the layouts (the constructors and the destructors, the global SeApp is 0x388 bytes), the
// platform's 4-slot virtual table, the accelerator entries {active, window, table} the message pump walks.
// Assumed: the names of the members only the constructors touch (m_unknown*), of the two empty virtual
// slots and of the settings strings. Not verified against the running game.
#include "SeCore/Common/Se_TDataArray.h"
#include "SlCore/Common/SlColourf.h"
#include "SlCore/Common/SlStringT.h"

class SeApp;
class SlRenderContext;

// the render task data of SeAppPlatform::QueueWindowTitle: the window and its new title
struct SeAppWindowTitle
{
	void* m_hWnd;                       // +0x0
	const char* m_pTitle;               // +0x4
};

class SeAppSettings
{
public:
	SeAppSettings();                                                        // 0x00502F80

	int m_width;                        // +0x00
	int m_height;                       // +0x04
	int m_noAudio;                      // +0x08
	int m_toolMode;                     // +0x0C
	int m_ambientOcclusion;             // +0x10
	int m_antiAliasing;                 // +0x14 read by SeFSAAInstanceNode::OnUpdateForSceneManagerTask (FXAA on when set)
	int m_splitScreen;                  // +0x18
	int m_motionBlurEnabled;            // +0x1C
	int m_motionBlur;                   // +0x20
	int m_screenSplashes;               // +0x24
	int m_shadowLevel;                  // +0x28
	int m_unknown2C;                   // +0x2C
	SlStringT<char> m_string30;       // +0x30
	SlStringT<char> m_string50;       // +0x50
	int m_unknown70;                   // +0x70
	float m_unknown74;                 // +0x74
	float m_unknown78;                 // +0x78
	int m_unknown7C;                   // +0x7C
	int m_unknown80;                   // +0x80
	SlColourf<0, 1, 2, 3> m_defaultWindowColour; // +0x84 the default window's background
};

// The settings with the display wanted (descriptive name; SeApp and SeAppPlatform each hold one,
// set up in the same order right after the settings' constructor): a 1280 x 720 window, 32 bit
// colour, display setting 1, windowed and not desktop full screen.
class SeAppDisplaySettings : public SeAppSettings
{
public:
	SeAppDisplaySettings()
	{
		m_width = 0x500;
		m_height = 0x2D0;
		m_displayColourBits = 0x20;
		m_displaySettingDC = 1;
		m_windowed = 1;
		m_desktopFullScreen = 0;
	}

	int m_windowed;                     // +0x94
	int m_desktopFullScreen;            // +0x98
	int m_displaySettingDC;             // +0x9C
	int m_displayColourBits;            // +0xA0
};

// a window whose keyboard accelerators the message pump translates while it is active
struct SeAppAccelerator
{
	char m_active;                      // +0x0
	void* m_hWnd;                       // +0x4
	void* m_hAccel;                     // +0x8
};

class SeAppPlatform
{
public:
	explicit SeAppPlatform(SeApp* app);                                   // 0x005032D0
	// ~SeAppPlatform() is implicit: the settings, the accelerator array (called from ~SeApp).

	virtual void EmptySlot0() {}                                            // empty function
	virtual void EmptySlot1() {}                                            // empty function
	virtual void* GetIcon() { return m_hIcon; }
	virtual void ShowAlreadyRunning();                                      // 0x00502BF0

	int Open();                                                             // 0x00502850
	int Exit();                                                             // 0x005028A0
	void* GetWindow() const;                                                // 0x005028C0
	void* GetRenderWindow() const;                                          // 0x0060C9F0 (folded with SlFileSystemEntry::GetDevice)
	int Close();                                                            // 0x005028F0
	void PumpMessages();                                                    // 0x00502E40
	int InitWindow();                                                       // 0x00503F00
	void QueueWindowTitle();                                                // 0x00503510
	void ProcessCommandLineArgs();                                          // 0x005033E0 (this unused)
	void SetWindowTitle_RT_Task(SlRenderContext& context, void* data);    // 0x005028D0 (render task)
	int GetPollWithoutWait() const;                                         // 0x007FB5C0 (folded with SumoNet::NetManager::GetMatchSearch)

	unsigned int m_unknown4;           // +0x04
	int m_unknown8;                   // +0x08
	int m_unknownC;                   // +0x0C
	void* m_hInstance;                  // +0x10
	int m_pollWithoutWait;              // +0x14 (read through the singleton: messages are polled without waiting)
	int m_pauseWhenInactive;           // +0x18 (the window proc: losing the focus pauses the application)
	int m_escapeQuits;                  // +0x1C (the window proc: Escape quits outside the tools)
	int m_unknown20;                   // +0x20
	Se_TDataArray<SeAppAccelerator> m_accelerators; // +0x24
	unsigned int m_unknown3C[2];        // +0x3C
	void* m_hWnd;                       // +0x44
	void* m_hWndRender;                 // +0x48
	int m_hasWindow;                    // +0x4C
	SeAppDisplaySettings m_settings;  // +0x50
	unsigned int m_unknownF4[4];        // +0xF4
	void* m_hIcon;                      // +0x104
	const char* m_pCommandLine;         // +0x108 (SeApp_Initialise: GetCommandLineA)
	SeApp* m_pApp;                    // +0x10C
};
