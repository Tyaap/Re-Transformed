#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeLimbo.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/PcDx9/SeAppPlatform.h"
#include "SeAppCmdLineArg.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlEventSlow.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SeNodeBase.h"

class SE_RTTI;

class SeApp : public SeNodeBase
{
public:
    virtual ~SeApp(); // 0x005089A0
    virtual int OnReset() override { return 1; } // 0x0052CCC0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual SePtr<SeNodeBase > FindNodeByName(const char *, const char *, unsigned int, unsigned int); // 0x00505AF0
    virtual SePtr<SeNodeBase > FindNodeByName(const char *, unsigned int, unsigned int); // 0x00505BB0
    virtual SePtr<SeNodeBase > FindNodeByUid(unsigned int, unsigned int, unsigned int); // 0x00505970
    virtual SePtr<SeNodeBase > FindNodeByTag(const char *, unsigned int, unsigned int) const; // 0x005069F0
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual SeManagerBase *FindManager(const char *); // 0x005048D0
    virtual SeManagerBase *FindManager(unsigned int); // 0x00504BB0
    virtual int IsEditorOwnedNode(SeNodeBase*) const { return 0; } // 0x00586D10
    virtual SePtr<SeNodeBase > CreateObject(const SlStringT<char> &type, unsigned int first, const char *second); // 0x00505D70
    virtual int ExecuteStart(); // 0x00509630
    virtual unsigned int ExecuteTick(); // 0x00507600
    virtual void ExecuteFinish(); // 0x00507910
    virtual int Execute(); // 0x00504A60
    virtual void PreExecute() {} // 0x0075B850
    virtual int Main() { return 0; } // 0x0045FC10
    virtual int UserControledMain() { return 0; } // 0x0045FC10
    virtual int OnManagerOpenFailure(SeManagerBase*); // 0x00586D10
    virtual int OpenPlatform() { return m_platform.Open(); } // 0x00401A00
    virtual int ClosePlatform() { return m_platform.Close(); } // 0x00401A10
    virtual int ExitPlatform() { return m_platform.Exit(); } // 0x00401A20
    virtual int OpenApplication() { return 1; } // 0x0052CCC0
    virtual int CloseApplication() { return 1; } // 0x0052CCC0

    SeManagerBase *GetFirstManager() const;
    SeApp();
    enum SeAppState { SeAppState_Running = 0, SeAppState_Close = 1, SeAppState_Suspended = 3, SeAppState_Inactive = 4, SeAppState_Closing = 5, SeAppState_Closed = 6, SeAppState_Resumed = 7, SeAppState_Idle = 8, SeAppState_Quit = 9 };  // the values: ExecuteTick, the window messages; guessed names (2 unused)
    const SeAppCmdLineArg *FindCommandLineArg(const char *) const;
    void CollectManagedNodes(Se_TPointerArray<SeNodeBase > *nodes);
    void DumpNodeWatermark();
    int AppStart();
    void AppFinish();
    void ReadCommandLineArgs();
    void SortManagers();
    void UpdateManagers();
    void PreUpdateManagers();
    void PostUpdateManagers();
    void RenderManagers();
    int ASCIISanitiseString(SlStringT<char> &);
    void OnSynchronisedUpdate();
    int LimboHasNodes() const;
    int CloseManagers();
    static SeApp *ms_pSingleton;  // 0x00BC3E28

    // SortManagers();  // 0x00504850
    SeOnGameResult GameStart(unsigned int);  // 0x00504980
    SeOnGameResult GameStop(unsigned int);  // 0x005049F0
    void SetAppState(unsigned int);  // 0x00504AB0
    static unsigned int OnTerminateUpdate();  // 0x00504B70 [file-fp]
    void AddToLimbo(SeNodeBase*);  // 0x00504BA0
    // LimboHasNodes() const;  // 0x00504C00
    // UpdateManagers();  // 0x00504C30
    // PreUpdateManagers();  // 0x00504C90
    // PostUpdateManagers();  // 0x00504CF0
    // RenderManagers();  // 0x00504D50
    // ASCIISanitiseString(SlStringT<char>&);  // 0x00504DA0
    int RTTIDerivesFrom(const SE_RTTI&, const SE_RTTI&);  // 0x00504E60
    // OnSynchronisedUpdate();  // 0x00504EB0
    void InitialiseRTTIObjects(int);  // 0x00505290
    static void InitialiseRTTIObjectsTail();  // 0x0050535F
    void SetCommandLine(const char*);  // 0x00505530
    // FindCommandLineArg(const char*) const;  // 0x00505660 [callgraph3]
    void AddCallback(SeManagerBase*, int);  // 0x005056B0
    // CloseManagers();  // 0x00505F20
    // AppFinish();  // 0x005064C0
    void CollectAllNodes();  // 0x00506C00
    // CollectManagedNodes(Se_TPointerArray<SeNodeBase>*);  // 0x00506D70
    // DumpNodeWatermark();  // 0x00507300
    // SeApp();  // 0x00507B10
    // ~SeApp();  // 0x00507D00
    // ReadCommandLineArgs();  // 0x00508000
    int OpenManagers();  // 0x00508A60
    // AppStart();  // 0x00509480

    SeAppDisplaySettings m_settings; // +0x40
    int m_deviceGuidWord0; // +0xE4
    int m_deviceGuidWord1; // +0xE8
    int m_deviceGuidWord2; // +0xEC
    int m_deviceGuidWord3; // +0xF0
    unsigned int m_appFlags; // +0xF4
    volatile unsigned int m_state; // +0xF8
    unsigned int m_previousState; // +0xFC
    SlStringT<char> m_commandLine; // +0x100
    Se_TDataArray<SeAppCmdLineArg > m_args; // +0x120
    char m_unknown138[0x8];
    Se_TPointerArray<SE_RTTI > m_rttiByIndex; // +0x140
    SeManagerCallbackList m_callbacks[6]; // +0x158
    unsigned char * m_derivationBits; // +0x1B8
    SlInterlockedS32 m_unknown1BC; // +0x1BC
    SlInterlockedS32 m_unknown1C0; // +0x1C0
    SeLimbo m_limbo; // +0x1C4
    Se_TPointerArray<SeNodeBase > m_nodeList; // +0x24C
    SlEventSlow m_resumeEvent; // +0x264
    SeManagerBase * m_pManagers; // +0x26C
    unsigned int m_gameStopAttempts; // +0x270
    SeAppPlatform m_platform; // +0x274
};

// SeNodeBase's RTTI test through the application: the node's RTTI against another RTTI (defined here,
// where SeApp is complete; SeApp.h includes SeNodeBase.h)
inline int SeNodeBase::DerivesFrom(const SE_RTTI& rtti) const
{
	return SeApp::ms_pSingleton->RTTIDerivesFrom(*GetSE_RTTIPtr(), rtti);
}
