#pragma once
// The window manager's member (4 bytes, the manager itself). OnOpen calls the display set-up on it: the application's
// settings go into the display's init parameters.
class SeWindowManager;
struct SlRendererInitParams;
struct SlDisplayInitParams;
class SlAnimManagerInitParams;

class SeWindowDisplaySetup
{
public:
	explicit SeWindowDisplaySetup(SeWindowManager* manager) : m_pManager(manager)
	{
	}
	~SeWindowDisplaySetup();  // 0x0075B850 (empty body; called by ~SeWindowManager)

	void SetDisplayFromApp(SlRendererInitParams* renderer, SlDisplayInitParams* display, SlAnimManagerInitParams* anim);  // 0x00558B90

	SeWindowManager* m_pManager; // +0x00
};
