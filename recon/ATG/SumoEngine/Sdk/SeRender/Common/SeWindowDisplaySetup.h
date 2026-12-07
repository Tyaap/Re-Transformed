#pragma once
// Hand-written: the window manager's member at +0x168 (4 bytes, the manager itself). OnOpen
// calls the display set-up on it: the application's settings go into the display's
// init parameters. The call is a member call on +0x168 although the function does not use it.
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
	~SeWindowDisplaySetup();  // 0x0075B850 (folded empty body; called by ~SeWindowManager)

	void SetDisplayFromApp(SlRendererInitParams* renderer, SlDisplayInitParams* display, SlAnimManagerInitParams* anim);   // 0x00558B90

	SeWindowManager* m_pManager;      // +0x00
};
