#pragma once
#include "NetCollisionManager.h"
#include "Libraries/SumoNet/SumoNet/NetId.h"
#include "Libraries/Race/Source/Frontend/FeLicenceInfo.h"
#include "SeCore/Common/SeManagerBase.h"

class RaceNetMessageFactory;
class RaceNetReplay;
class SE_RTTI;
class SeAttribute;
class SeMenu;
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMessage; }
namespace SumoNet { class NetMessageManager; }
namespace SumoNet { class NetPlay; }

class RaceNetworkManager : public SeManagerBase
{
public:
    virtual ~RaceNetworkManager(); // 0x0066E1E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual void OnDelete() override; // 0x0050CA90
    virtual void OnRender() override; // 0x0066D370
    virtual int OnReset() override; // 0x0052CCC0
    virtual void OnPostUpdate() override; // 0x0066F2B0
    virtual void OnTrigger() override; // 0x0066E9A0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0066D2B0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0066D2B0
    virtual SeManagerBase * GetManager() const override; // 0x0066E1C0
    virtual int GetManagerListVisible() override; // 0x0066D2C0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0066D2D0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0066D2E0
    virtual int OnOpen() override; // 0x0066D2F0
    virtual void OnClose() { SeManagerBase::OnClose(); } // 0x00519B60

    static void ErrorResultCallBack(void *data, int result);
    static void NetMessageRecv(const SumoNet::NetMessage *message, const void *data);
    static void NetMessageSent(const SumoNet::NetMessage *message, const void *data);
    static RaceNetworkManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A438
    static SE_RTTI m_SE_RTTI;  // 0x00EA37B0
    void OnNetworkInit();  // 0x0075B850 (empty; ICF-folded with SeNodeBase::OnInit)
    void RegisterError(int error, bool immediate);  // no PC copy
    void HandleError(int error);  // no PC copy
    void ResetError(int error);  // no PC copy
    void Update_InGame(unsigned int elapsed);  // no PC copy

    // ~RaceNetworkManager();  // 0x0066D1D0
    void OnNetworkReset();  // 0x0066D330
    void CreateNetReplay();  // 0x0066D380
    void DestroyInGameNetManagers();  // 0x0066D410
    void OnRecvNetMessage(const SumoNet::NetMessage*);  // 0x0066D470
    int LobbyCountDownTimeUp();  // 0x0066DA20
    void UpdateRaceProgress();  // 0x0066DAB0
    void DistributeAIRacers();  // 0x0066DBD0
    void HandleInvites();  // 0x0066DD20 [scored]
    void CheckLenientTimeouts();  // 0x0066DD90
    void VerifyRound();  // 0x0066DE40 [scored]
    void OnReceivedLicence(SumoNet::NetInPacket&, const SumoNet::NetId&);  // 0x0066DEB0
    bool IsLicenceReceived() const;  // 0x0066DF40
    bool IsLicenceError() const;  // 0x0066DF50
    const FeLicenceInfo * GetReceivedLicence() const;  // 0x0066DF90
    void DestroyActiveDialogs();  // 0x0066DFA0
    void ClearPendingErrors();  // 0x0066E010
    int IsNetworkError(bool) const;  // 0x0066E090 [callgraph2]
    int IsNetworkError(int) const;  // 0x0066E0E0
    int AreErrorsHandled(bool) const;  // 0x0066E110
    // ErrorResultCallBack(void*, int) static;  // 0x0066E160
    // NetMessageRecv(const SumoNet::NetMessage*, const void*) static;  // 0x0066E220
    // NetMessageSent(const SumoNet::NetMessage*, const void*) static;  // 0x0066E230
    void HandleLobbyCountDown(unsigned int);  // 0x0066E240
    void CheckPeers();  // 0x0066E320 [scored]
    void RequestLicenceData(const SumoNet::NetId&);  // 0x0066E4F0
    void OnLicenceRequest(const SumoNet::NetId&);  // 0x0066E600
    void UpdatePendingErrors();  // 0x0066E700
    RaceNetworkManager();  // 0x0066E850 [scored]
    void Update_InLobby(unsigned int);  // 0x0066E9F0
    void CreateInGameNetManagers();  // 0x0066EAB0
    static void RecvLicenceCallback(int, SumoNet::NetInPacket&, void*, void*);  // 0x0066EC10
    void CheckError_Lobby();  // 0x0066EE20
    void CheckError_Game();  // 0x0066F050
    void ForceCheckError_Lobby();  // 0x0066F220
    int Init();  // 0x0066F250

    SumoNet::NetPlay * m_pNetPlay; // +0xD0
    RaceNetReplay * m_pReplay; // +0xD4
    RaceNetMessageFactory * m_pMessageFactory; // +0xD8
    SumoNet::NetMessageManager * m_pMessageManager; // +0xDC
    NetCollisionManager m_collisionManager; // +0xE0
    unsigned int m_lastTick; // +0x144
    int m_messagesSent; // +0x148
    int m_countdown; // +0x14C
    unsigned char m_invitePads; // +0x150
    char m_unknown151[0x1];
    SumoNet::NetId m_licencePeer; // +0x152
    bool m_licenceReceived; // +0x154
    char m_pad155[0x3];
    FeLicenceInfo m_licence; // +0x158
    int m_errors[8]; // +0x198
    float m_errorTimers[8]; // +0x1B8
};

class cASNProfile;
extern ::cASNProfile* g_ASNProfile;                                          // 0x00BD07A0
