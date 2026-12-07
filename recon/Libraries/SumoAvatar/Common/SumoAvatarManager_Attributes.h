#pragma once
#include "Libraries/SumoAvatar/PcDx9/SumoAvatarManager_Platform.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SumoAvatarManager : public SeManagerBase
{
public:
    virtual ~SumoAvatarManager(); // 0x0044CE00
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0044CD90
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0044CDA0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0044CDA0
    virtual SeManagerBase * GetManager() const override; // 0x0044CDB0
    virtual int GetManagerListVisible() override; // 0x0044CDD0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0044CDE0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0044CDF0
    virtual int OnOpen() override; // 0x0052CCC0
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x0075B850

    int HasAvatars() const;  // 0x0045FC10 (folded body: no avatars on PC)
    void InitialiseAvatars();  // 0x0075B850 (folded empty body)
    SumoAvatarManager() : m_unknownD0(0), m_platform(this) {}  // inlined in SumoAvatarManager_Create / _PlacementCreate
    static SumoAvatarManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A440
    static SE_RTTI m_SE_RTTI;  // 0x00EB7AD0

    int m_unknownD0; // +0xD0
    SumoAvatarManager_Platform m_platform; // +0xD4
};
