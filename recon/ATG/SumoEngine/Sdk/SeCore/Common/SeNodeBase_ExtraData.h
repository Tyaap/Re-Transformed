#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeHashedText.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SeCore/Common/SeBaseClass.h"

class SeNodeBase;

void SeNodeBase_CreateStoredExtraData(SeNodeBase* node);  // 0x005109A0

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

// SeExtraData::m_flags (Guessed: the names; what Unknown2 means is not known)
enum
{
    kExtraDataFlag_ObjectNotOwned = 1,     // the object at m_pOwnedObject is not deleted
    kExtraDataFlag_Unknown2 = 2,
    kExtraDataFlag_Unsaved = 4
};

class SeExtraData : public SeBaseClass
{
public:
    virtual ~SeExtraData(); // 0x004018E0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*); // 0x0079C370
    virtual char * GetClassName() const; // 0x004017D0
    virtual unsigned int GetClassSize() const; // 0x00707470
    virtual void OnUpdate(); // 0x0075B850
    virtual void OnReset(); // 0x0075B850
    virtual int OnCreatedObjectFromFile(); // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const; // 0x004017A0
    virtual SE_RTTI * GetSE_RTTIPtr() const; // 0x004017A0
    virtual SeManagerBase * GetManager() const; // 0x004017B0
    virtual int GetClassNameIdHash(); // 0x004017E0
    virtual const unsigned int & GetClassId(); // 0x004017F0
    virtual int GetClassShowInEditor() const; // 0x00401800
    virtual int GetManagerListVisible(); // 0x00401810
    virtual int GetNodeNameIsAFilename() const; // 0x00401820
    // overloads: declared in reverse of their slot order, which is how MSVC lays them out
    virtual int DerivesFrom(const SE_RTTI&) const; // 0x00401830
    virtual int DerivesFrom(const unsigned int&) const; // 0x00401850
    virtual int DerivesFrom(const char*) const; // 0x00401880
    virtual int IsA(const SE_RTTI&) const; // 0x004018A0
    virtual unsigned int GetMetaFileSerialise() const; // 0x004018C0
    virtual void SetMetaFileSerialise(unsigned int); // 0x004018D0

    SeExtraData() : m_unknown4(0), m_objectSize(0), m_size(0), m_pName(0), m_unknown14(0), m_attributeFlags(0), m_flags(0), m_pOwnedObject(0), m_unknown3C(0) {}   // the SE_RTTI factories' empty extra data, every field 0
    static SE_RTTI m_SE_RTTI;  // 0x00EAEC38
    void SetName(const char* text);  // inline in SeNodeBase_ExtraData.cpp
    void SetClassName(const char* text);  // inline in SeNodeBase_ExtraData.cpp

    void CopyDataFrom(const SeExtraData*);  // 0x00502540
    // Guessed: the name
    void SetAttribute(SeAttribute* attribute) { if (m_pAttribute != attribute) { m_pAttribute = attribute; } }
    SeExtraData(const SlStringT<char>&, unsigned int, unsigned int, const void*, unsigned int);  // 0x00502580

    unsigned int m_unknown4; // +0x4
    unsigned int m_objectSize; // +0x8
    unsigned int m_size; // +0xC
    SeHashedText * m_pName; // +0x10
    unsigned int m_unknown14; // +0x14
    SeWeakPtr<SeHashedText > m_pClassName; // +0x18
    SeWeakPtr<SeExtraData > m_pNext; // +0x20
    SeWeakPtr< void > m_pValue; // +0x28
    unsigned int m_attributeFlags; // +0x30
    unsigned int m_flags; // +0x34
    union { SeBaseClassEnsureVTableAtZeroOffset * m_pOwnedObject; SeAttribute * m_pAttribute; }; // +0x38
    unsigned int m_unknown3C; // +0x3C
};
