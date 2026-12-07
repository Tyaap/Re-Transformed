#pragma once
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeRttiTypes.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

class SE_RTTI;

unsigned int RttiSlRegisterHandler(void* resource, unsigned int, void*, unsigned int, void*, unsigned int size, SE_RTTI* rtti);  // 0x00501A80

class SeManagerBase;
class SeNodeBase;

class SE_RTTI /* public  */
{
public:
    virtual void RegisterNodes(); // 0x00502020
    virtual ~SE_RTTI(); // 0x00501FE0
    virtual void Close(); // 0x00501C90

    SE_RTTI(const char *name, const SE_RTTI *parent, SeClassId id, SeManagerBase **ppManager, unsigned int size, unsigned int unknown, const char *description, SeNodeBase *kind, SeRttiCreateFn create, SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler, SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile);
    SE_RTTI(const char *name, const SE_RTTI *parent, SeClassId id, SeManagerBase **ppManager, unsigned int size, unsigned int unknown, const char *description, SeBaseClass *kind, SeRttiCreateFn create, SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler, SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile);
    SE_RTTI(const char *name, const SE_RTTI *parent, SeClassId id, SeManagerBase **ppManager, unsigned int size, unsigned int unknown, const char *description, SeManagerBase *kind, SeRttiCreateFn create, SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler, SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile);
    void Construct(const char *name, const SE_RTTI *parent, SeClassId id, SeManagerBase **ppManager, unsigned int size, unsigned int unknown, const char *description, int objectType, SeRttiCreateFn create, SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler, SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile);
    static SE_RTTI *ms_pFirstRTTI;  // 0x00BC3D28

    int IsA(const SE_RTTI&) const;  // 0x00501850 [callgraph2]
    void SetRTTIIndex(int);  // 0x00501860
    static SE_RTTI * GetFirstRTTI();  // 0x00501870
    SE_RTTI * GetNextRTTI() const;  // 0x00501880
    int GetObjectType() const;  // 0x00501890
    int IsInitialised() const;  // 0x005018A0
    void RegisterSlResourceNodeHandler();  // 0x005018B0
    void UnregisterSlResourceNodeHandler();  // 0x005018D0
    static void Shutdown();  // 0x005018F0
    int DerivesFrom(const char*) const;  // 0x00501A20
    // ~SE_RTTI();  // 0x00501B80
    void Init(const SE_RTTI*);  // 0x00501E80

    unsigned int m_unknown4; // +0x4
    Se_TPointerArray<SE_RTTI > m_owned; // +0x8
    SeNodeBase * m_pTemporary; // +0x20
    int m_managerListVisible; // +0x24
    int m_nodeNameIsAFilename; // +0x28
    int m_isUserCreatable; // +0x2C
    int m_isSerialised; // +0x30
    unsigned int m_metaFileSerialise; // +0x34
    const char * m_pszNamePrefix; // +0x38
    unsigned int m_instanceCount; // +0x3C
    const char * m_pszIcon; // +0x40
    const char * m_pszOpenIcon; // +0x44
    const char * m_pszCategory; // +0x48
    SeRttiRegisterHandlerFn m_pRegisterHandler; // +0x4C
    SeRttiPlacementCreateFn m_pPlacementCreate; // +0x50
    SeRttiCreateFn m_pCreate; // +0x54
    SeRttiOnCreateObjectFromFileFn m_pOnCreateObjectFromFile; // +0x58
    SeNodeBase * m_pSingleton; // +0x5C
    int m_objectType; // +0x60
    unsigned int m_unknown64; // +0x64
    unsigned int m_unknown68; // +0x68
    char m_unknown6C[0x8];
    int m_classShowInEditor; // +0x74
    char m_unknown78[0x8];
    SeAttribute m_attributes; // +0x80
    unsigned int m_classId; // +0x220
    unsigned int m_size; // +0x224
    void ** m_pObjectVtable; // +0x228
    unsigned int m_unknown22C; // +0x22C
    int m_index; // +0x230
    int m_initialised; // +0x234
    int m_unknown238; // +0x238
    int m_keepSingletonOnClose; // +0x23C
    SE_RTTI * m_pNext; // +0x240
    int m_unknown244; // +0x244
    int m_isDuplicateName; // +0x248
    const char * m_pName; // +0x24C
    SeWeakPtr< const SE_RTTI > m_pParent; // +0x250
    SeManagerBase ** m_ppManager; // +0x258
};
