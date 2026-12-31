#pragma once
#include "SePtr.h"
#include "SeLimbo.h"
#include "SlCore/Common/SlStringT.h"
#include "SeManagerBaseTypes.h"
#include "SeCore/PcDx9/SeApp_Platform.h"
#include "SeAppCmdLineArg.h"
#include "SlCore/Common/SlEventSlow.h"
#include "SeTArray.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SeNodeBase.h"

class SE_RTTI;

class SeApp : public SeNodeBase
{
public:
	// m_appFlags. Guessed: the names.
	enum
	{
		kAppFlag_Running = 1,
		kAppFlag_EditMode = 4  // while the game is being started
	};

	virtual ~SeApp(); // 0x005089A0
	virtual int OnReset() override { return 1; } // 0x0052CCC0
	virtual SePtr<SeNodeBase> FindNodeByName(const char* managerName, const char* name, unsigned int definitions, unsigned int instances); // 0x00505AF0
	virtual SePtr<SeNodeBase> FindNodeByName(const char* name, unsigned int definitions, unsigned int instances); // 0x00505BB0
	virtual SePtr<SeNodeBase> FindNodeByUid(unsigned int uid, unsigned int definitions, unsigned int instances); // 0x00505970
	virtual SePtr<SeNodeBase> FindNodeByTag(const char* tag, unsigned int definitions, unsigned int instances) const; // 0x005069F0
	virtual SeManagerBase* FindManager(const char* name); // 0x005048D0
	virtual SeManagerBase* FindManager(unsigned int classId); // 0x00504BB0
	virtual int IsEditorOwnedNode(SeNodeBase*) const { return 0; } // 0x00586D10
	virtual SePtr<SeNodeBase> CreateObject(const SlStringT<char>& type, unsigned int first, const char* second); // 0x00505D70
	virtual int ExecuteStart(); // 0x00509630
	virtual unsigned int ExecuteTick(); // 0x00507600
	virtual void ExecuteFinish(); // 0x00507910
	virtual int Execute(); // 0x00504A60
	virtual void PreExecute() {} // 0x0075B850
	virtual int Main() { return 0; } // 0x0045FC10
	virtual int UserControledMain() { return 0; } // 0x0045FC10
	virtual int OnManagerOpenFailure(SeManagerBase*); // 0x00586D10
	virtual int OpenPlatform() { return m_platform.OnOpen(); } // 0x00401A00
	virtual int ClosePlatform() { return m_platform.OnClose(); } // 0x00401A10
	virtual int ExitPlatform() { return m_platform.OnExit(); } // 0x00401A20
	virtual int OpenApplication() { return 1; } // 0x0052CCC0
	virtual int CloseApplication() { return 1; } // 0x0052CCC0

	SeManagerBase* GetFirstManager() const;
	SeApp();  // 0x00507B10
	// the values: ExecuteTick, the window messages; guessed names (2 unused)
	enum SeAppState
	{
		SeAppState_Running = 0,
		SeAppState_Close = 1,
		SeAppState_Suspended = 3,
		SeAppState_Inactive = 4,
		SeAppState_Closing = 5,
		SeAppState_Closed = 6,
		SeAppState_Resumed = 7,
		SeAppState_Idle = 8,
		SeAppState_Quit = 9
	};
	const SeAppCmdLineArg* FindCommandLineArg(const char* name) const;  // 0x00505660
	void CollectManagedNodes(Se_TPointerArray<SeNodeBase>* nodes);  // 0x00506D70
	void DumpNodeWatermark();  // 0x00507300
	int AppStart();  // 0x00509480
	void AppFinish();  // 0x005064C0
	int ParseCommandLineArgs();  // 0x00508000
	void SortManagers();  // 0x00504850
	void UpdateManagers();  // 0x00504C30
	void PreUpdateManagers();  // 0x00504C90
	void PostUpdateManagers();  // 0x00504CF0
	void RenderManagers();  // 0x00504D50
	// Not from the original game: the uncapped frame rate work splits ExecuteTick's running pass in two,
	// in the original order. One simulation tick, then the frame's render and the end of frame
	// handshake (particles, the clock).
	void RunSimulationTick();
	void RunFrameEnd();
	// The running pass: the ticks that fell due on the real-time timeline, then a frame
	// when one may be built (SeApp.cpp).
	void RunTickGroupFrame();
	// the last tick's synchronised update, if it has not run (after its frame, or before the next tick)
	void RunPendingSynchronisedUpdate();
	// the last hand-over completed, its frame end run, if the render thread has finished the frame before it and the
	// work fits before the next tick, or regardless with force (waiting for the render thread: SeApp.cpp); nonzero
	// when no hand-over is left pending
	unsigned int TryTickGroupFrameEnd(__int64 now, unsigned int force);
	void ServeRenderWait();
	int ASCIISanitiseString(SlStringT<char>& string);  // 0x00504DA0
	void OnSynchronisedUpdate();  // 0x00504EB0
	int LimboHasNodes() const;  // 0x00504C00
	int CloseManagers();  // 0x00505F20
	static SeApp* ms_pSingleton;  // 0x00BC3E28

	SeOnGameResult GameStart(unsigned int type);  // 0x00504980
	SeOnGameResult GameStop(unsigned int type);  // 0x005049F0
	void SetAppState(unsigned int state);  // 0x00504AB0
	static unsigned int OnTerminateUpdate();  // 0x00504B70
	void AddNodeToLimbo(SeNodeBase* node);  // 0x00504BA0
	int RTTIDerivesFrom(const SE_RTTI& derived, const SE_RTTI& base);  // 0x00504E60
	void InitialiseRTTIObjects(int type);  // 0x00505290
	static void InitialiseRTTIObjectsTail();  // 0x0050535F
	void SetCommandLine(const char* commandLine);  // 0x00505530
	void AddCallback(SeManagerBase* manager, int kind);  // 0x005056B0
	void CollectAllNodes();  // 0x00506C00
	int OpenManagers();  // 0x00508A60

	SeAppDisplaySettings m_settings; // +0x40
	int m_deviceGuidWord0; // +0xE4
	int m_deviceGuidWord1; // +0xE8
	int m_deviceGuidWord2; // +0xEC
	int m_deviceGuidWord3; // +0xF0
	unsigned int m_appFlags; // +0xF4
	volatile unsigned int m_state; // +0xF8
	unsigned int m_previousState; // +0xFC
	SlStringT<char> m_commandLine; // +0x100
	Se_TDataArray<SeAppCmdLineArg> m_args; // +0x120
	char m_unknown138[0x8];
	Se_TPointerArray<SE_RTTI> m_rttiByIndex; // +0x140
	SeManagerCallbackList m_callbacks[6]; // +0x158
	unsigned char* m_derivationBits; // +0x1B8
	SlInterlockedS32 m_unknown1BC; // +0x1BC
	SlInterlockedS32 m_unknown1C0; // +0x1C0
	SeLimbo m_limbo; // +0x1C4
	Se_TPointerArray<SeNodeBase> m_nodeList; // +0x24C
	SlEventSlow m_resumeEvent; // +0x264
	SeManagerBase* m_pManagers; // +0x26C
	unsigned int m_gameStopAttempts; // +0x270
	SeApp_Platform m_platform; // +0x274
	static unsigned int ms_GameStartStopTimeout;  // 0x00AF0054
};

// SeNodeBase's RTTI test through the application: the node's RTTI against another RTTI (defined here,
// where SeApp is complete; SeApp.h includes SeNodeBase.h)
inline int SeNodeBase::DerivesFrom(const SE_RTTI& rtti) const
{
	return SeApp::ms_pSingleton->RTTIDerivesFrom(*GetSE_RTTIPtr(), rtti);
}
