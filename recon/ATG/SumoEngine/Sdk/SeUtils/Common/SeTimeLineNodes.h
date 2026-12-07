#pragma once
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;

class SeDefinitionTimeLineEventBaseNode : public SeDefinitionNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00573590
    virtual SE_RTTI *GetSE_RTTI() const; // 0x005749B0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x005749B0
    virtual SeManagerBase *GetManager() const; // 0x005749C0
    virtual int GetManagerListVisible(); // 0x005749E0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005749F0
    virtual void SetMetaFileSerialise(unsigned int); // 0x00574A00
    virtual void OnAddedToGraph(); // 0x005767A0

    static SE_RTTI m_SE_RTTI;  // 0x00EB3840

    SeDefinitionTimeLineEventBaseNode();  // 0x005748A0

    float m_activation; // +0x80
    float m_duration; // +0x84
    char m_unknown88[0x8]; // up to the class size 0x90
};

#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeInstanceTimelineNode;
class SeManagerBase;

class SeInstanceTimeLineEventNodeBase : public SeInstanceNode
{
public:
    virtual ~SeInstanceTimeLineEventNodeBase() {} // 0x005764F0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00573D60
    virtual int OnCreate() override; // 0x00687920
    virtual int OnScheduledForDeletion() override; // 0x00575080
    virtual void OnUpdate() override; // 0x00575B90
    virtual int OnReset() override; // 0x005750A0
    virtual int OnCreatedObjectFromFile() override; // 0x00573550
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00575AC0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00575AC0
    virtual SeManagerBase *GetManager() const; // 0x00575AD0
    virtual int GetManagerListVisible(); // 0x00575AF0
    virtual unsigned int GetMetaFileSerialise() const; // 0x00575B00
    virtual void SetMetaFileSerialise(unsigned int); // 0x00575B10
    virtual void OnAddedToGraph() override; // 0x005767A0
    virtual void OnInstance(); // 0x00574F30
    virtual void OnEventStart() {} // 0x0075B850
    virtual void OnEventEnd() {} // 0x0075B850
    virtual void SetStartTime(float); // 0x005748F0
    virtual void SetDuration(float); // 0x00574910
    virtual bool HasStartRecipient() { return true; } // 0x0052CCC0
    virtual bool HasEndRecipient() { return true; } // 0x0052CCC0
    virtual void *GetNodePointerA() { return 0; } // 0x0045FC10
    virtual void *GetNodePointerB() { return 0; } // 0x0045FC10

    static SE_RTTI m_SE_RTTI;  // 0x00EB16F8

    float GetActivationTime() const;  // 0x00574930
    float GetDurationTime() const;  // 0x00574940
    int RecipientIsAncestor(SeNodeBase*);  // 0x005750D0
    SeInstanceTimeLineEventNodeBase();  // 0x00575A90
    void DestructorBody();  // 0x00575B20

    int m_fired; // +0x80
    float m_activation; // +0x84
    float m_duration; // +0x88
    float m_end; // +0x8C
    SePtr<SeInstanceTimelineNode > m_timeline; // +0x90
    char m_unknown98[0x8]; // up to the class size 0xA0
};

class SlAABB;

class SeInstanceTimelineNode : public SeInstanceNode
{
public:
    virtual ~SeInstanceTimelineNode() {} // 0x00574B10
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00574410
    virtual void OnInit() override; // 0x00576160
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x00574B50
    virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x00574B70
    virtual void OnUpdate() override; // 0x00575600
    virtual int OnReset() override; // 0x005765D0
    virtual void OnTrigger(); // 0x005757D0
    virtual int OnPostLoadResolve() override; // 0x00574C70
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00574A70
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00574A70
    virtual SeManagerBase *GetManager() const; // 0x00574A80
    virtual int GetManagerListVisible(); // 0x00574AA0
    virtual unsigned int GetMetaFileSerialise() const; // 0x00574AB0
    virtual void SetMetaFileSerialise(unsigned int); // 0x00574AC0
    virtual int GetBoundingBox(SlAABB&); // 0x00586D10

    static SE_RTTI m_SE_RTTI;  // 0x00E9BFC0

    SeInstanceTimelineNode();  // 0x00574970
    float GetGroupEndTime(SeGraphNode*) const;  // 0x00574B90
    void FindEndTime();  // 0x00575810

    float m_endTime; // +0x80
    float m_length; // +0x84
    int m_hideAtEnd; // +0x88
    unsigned int m_unknown8C; // +0x8C
};

#include "SeCore/Common/SePtr.h"
#include "SeUtils/Common/TimeLineEventMessage.h"

class SeInstanceNode;

class SeDefinitionTimeLineEventNode : public SeDefinitionTimeLineEventBaseNode
{
public:
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00573780
    virtual int OnCreate() override; // 0x005748D0
    virtual int OnScheduledForDeletion() override; // 0x00574C40
    virtual int OnReset() override; // 0x005748E0
    virtual int OnPostLoadResolve() override; // 0x00574770
    virtual int OnCreatedObjectFromFile() override; // 0x00573550
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00575A30
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00575A30
    virtual SeManagerBase *GetManager() const; // 0x00575A40
    virtual int GetManagerListVisible(); // 0x00575A60
    virtual unsigned int GetMetaFileSerialise() const; // 0x00575A70
    virtual void SetMetaFileSerialise(unsigned int); // 0x00575A80
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00576410

    static SE_RTTI m_SE_RTTI;  // 0x00E9BB00

    SeDefinitionTimeLineEventNode();  // 0x00575960

    TimeLineEventMessage m_startMessage; // +0x90
    TimeLineEventMessage m_endMessage; // +0xB0
};

class SeInstanceTimeLineEventNode : public SeInstanceTimeLineEventNodeBase
{
public:
    virtual ~SeInstanceTimeLineEventNode() {} // 0x00576590
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005740B0
    virtual int OnCreate() override; // 0x005748D0
    virtual int OnScheduledForDeletion(); // 0x00575210
    virtual int OnReset() override; // 0x00575250
    virtual int OnPostLoadResolve() override; // 0x005754D0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00575ED0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00575ED0
    virtual SeManagerBase *GetManager() const; // 0x00575EE0
    virtual int GetManagerListVisible(); // 0x00575F00
    virtual unsigned int GetMetaFileSerialise() const; // 0x00575F10
    virtual void SetMetaFileSerialise(unsigned int); // 0x00575F20
    virtual void OnInstance() override; // 0x005751D0
    virtual void OnEventStart() override; // 0x005752D0
    virtual void OnEventEnd() override; // 0x005753D0
    virtual bool HasStartRecipient() override; // 0x00575F30
    virtual bool HasEndRecipient() override; // 0x00575F40
    virtual void OnFirstUpdate(); // 0x0082AA10

    static SE_RTTI m_SE_RTTI;  // 0x00EA7C98

    SeInstanceTimeLineEventNode();  // 0x00575E20
    void DestructorBody();  // 0x00575F50

    SePtr<SeNodeBase > m_startNode; // +0xA0
    unsigned int m_startUid; // +0xA8
    unsigned int m_endUid; // +0xAC
    SePtr<SeNodeBase > m_endNode; // +0xB0
    unsigned int m_unknownB8; // +0xB8
    unsigned int m_unknownBC; // +0xBC
};
