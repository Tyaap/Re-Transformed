#pragma once
#include "SeCore/Common/SeCallback.h"

class IMouseMenu
{
public:
    virtual ~IMouseMenu() {} // 0x0068CB40
    virtual void MouseMenu_AreaPressed(unsigned int) {} // 0x0068CB30
    virtual void MouseMenu_AreaReleased(unsigned int) {} // 0x0068CB30
    virtual void MouseMenu_AreaReleasedOutside(unsigned int) {} // 0x0068CB30
    virtual void MouseMenu_AreaClicked(unsigned int) {} // 0x0068CB30
    virtual void MouseMenu_AreaHover(unsigned int, unsigned int) {} // 0x0079C370
    virtual void MouseMenu_AreaRollOver(unsigned int) {} // 0x0068CB30
    virtual void MouseMenu_AreaRollOff(unsigned int) {} // 0x0068CB30
    virtual void MouseMenu_SelectionChanged(unsigned int) {} // 0x0068CB30
    virtual void MouseMenu_ValueChanged(unsigned int, unsigned int) {} // 0x0079C370
    virtual void MouseMenu_Progress() {} // 0x0075B850
};

class ITouchMenu
{
public:
    virtual ~ITouchMenu() {} // 0x0068CAE0
    virtual void TouchMenu_AreaPressed(unsigned int) {} // 0x0068CB30
    virtual void TouchMenu_AreaReleased(unsigned int) {} // 0x0068CB30
    virtual void TouchMenu_AreaReleasedOutside(unsigned int) {} // 0x0068CB30
    virtual bool TouchMenu_AreaRollOver(unsigned int); // 0x00494960
    virtual bool TouchMenu_AreaRollOff(unsigned int) { return false; } // 0x00494960
    virtual void TouchMenu_SelectionChanged(unsigned int) {} // 0x0068CB30
    virtual void TouchMenu_ValueChanged(unsigned int, unsigned int) {} // 0x0079C370
    virtual void TouchMenu_Progress() {} // 0x0075B850
};

#include "Libraries/Race/Source/PopUpManagerTypes.h"
#include "SeCore/Common/SeManagerBase.h"

class ResourceList;
class SE_RTTI;
class SeAttribute;
class SeMenu;
class SlInputDevice;

// base ITouchMenu at +0xD0
// base IMouseMenu at +0xD4
class PopUpManager : public SeManagerBase, public ITouchMenu, public IMouseMenu
{
public:
    virtual ~PopUpManager(); // 0x0069B900
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual void OnUpdate() override; // 0x0069B940
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x0069ABF0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x0069ABF0
    virtual SeManagerBase * GetManager() const override; // 0x0069AC50
    virtual int GetManagerListVisible() override; // 0x0069AC00
    virtual unsigned int GetMetaFileSerialise() const override; // 0x0069AC10
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x0069AC20
    virtual int OnOpen() override; // 0x005768C0

    int PostOpenRequest(unsigned int id, void (*onClose)(void *, int), void *data, int pad, unsigned int closeLower, void (*onCancel)(void *), int defaultButton, int allPads);
    virtual void TouchMenu_SelectionChanged(unsigned int);
    virtual void TouchMenu_Progress();
    virtual void MouseMenu_Progress();
    virtual void MouseMenu_SelectionChanged(unsigned int) override;
    static PopUpManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A400
    static SE_RTTI m_SE_RTTI;  // 0x00EB6C90

    int IsPopUpDisplayed();  // 0x00699F60 [callgraph2]
    void CloseDialog();  // 0x00699F70
    int FindDialog(unsigned int, const void**);  // 0x00699FA0
    void DialogComplete();  // 0x00699FF0
    bool PopCloseRequest(unsigned int);  // 0x0069A180
    void SetReturnFocus(unsigned int);  // 0x0069A1E0 [callgraph2]
    void LoadPopupResources(ResourceList*);  // 0x0069A220
    static int CreatePopupScenes();  // 0x0069A370
    void DisplayDialog();  // 0x0069A4A0 [fp-callees]
    void UpdateGamepad();  // 0x0069A630
    void SetBackIndex(unsigned int, int);  // 0x0069A910
    PopUpManager();  // 0x0069A960
    // PostOpenRequest(unsigned int, void (void*, int)*, void*, int, unsigned int, void (void*)*, int);  // 0x0069ADC0 [callgraph2]  RETURNS AN OBJECT BY VALUE (hidden pointer); type not known
    void PostCloseRequest(unsigned int);  // 0x0069B4D0 [callgraph2]
    void RequeueShownDialog();  // 0x0069B670
    void UpdateRenderLists();  // 0x0069C010
    void FlushRequests();  // 0x0069C2F0

    Se_TSortedDataArray<StackDlg> m_requests; // +0xD8
    Se_TDataArray<unsigned int> m_closeList; // +0x100 the dialog ids
    char m_unknown118[0x8];
    StackDlg m_current; // +0x120
    int m_inputState; // +0x14C
    int m_highlighted; // +0x150
    int m_lastButton; // +0x154
    int m_openCounter; // +0x158
    int m_openCounterSaved; // +0x15C
    int m_closeRequests; // +0x160
    int m_closesQueued; // +0x164
    int m_closesDone; // +0x168
    int m_displayCount; // +0x16C
    int m_dialogsDone; // +0x170
    int m_completedOnShow; // +0x174
    int m_touchedAgain; // +0x178
    SlInputDevice * m_pKeptGamepad; // +0x17C
    SlInputDevice * m_pGamepad; // +0x180
};
