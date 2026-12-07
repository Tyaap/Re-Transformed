#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlInputDevice.h"

class SlTouchPad;

// Base class given by hand (docs/Overrides.csv).
class SlGamepad : public SlInputDevice
{
public:
    virtual void Open();  // 0x0075B850 (folded empty body; called by the platform pads)
    virtual void Update();  // 0x0075B850 (folded empty body; called by the platform pads)
    virtual void Close();  // 0x0075B850 (folded empty body; called by the platform pads)
    virtual unsigned int GetType() { return SlInputDeviceType_Gamepad; }
    virtual void SetRumble(float, int) {}
    virtual void SetRumbleEX(float, float) {}
    virtual SlStringT<char> GetDeviceFriendlyName() const;
    virtual SlStringT<char> GetButtonFriendlyName(unsigned int) const;
    virtual SlStringT<char> GetAnalogFriendlyName(unsigned int, bool) const;
    virtual void ProcessState() {}
    virtual int IsViewport() const { return 0; }
    virtual int IsAudioCapable() const { return 0; }
    virtual int GetPadType(unsigned int &);
    virtual int UseAlternativePrimaryUIButton() const { return 0; }
    virtual unsigned int GetRawAnalogFromChannel(unsigned int) const;
    static unsigned int ms_bDisableRumble;  // 0x00BC5EC4
    // GetPadType(unsigned int&);  // 0x00610C20
    // GetRawAnalogFromChannel(unsigned int) const;  // 0x00610C30
    float GetAnalogValue(unsigned int channel, unsigned int index) const  // 0x00610D50
    {
        return m_pPadChannels[GetCleanedFocusChannelRead(channel)].m_analogs[index];
    }
    ~SlGamepad();  // 0x00611DF0
    void UpdateState(unsigned int, const float*);  // 0x00611E30
    void ResetState(unsigned int);  // 0x00612340
    void SetFocusChannel(unsigned int);  // 0x006123C0
    // ~SlGamepad();  // 0x00612440
    void ResetStates();  // 0x006124F0
    // GetDeviceFriendlyName() const;  // 0x00612580
    // GetButtonFriendlyName(unsigned int) const;  // 0x00612600
    // GetAnalogFriendlyName(unsigned int, bool) const;  // 0x00612680
    SlGamepad();  // 0x00612700
    void Remove(bool);  // 0x006127D0
    void Add();  // 0x00612830

    int m_unknown580; // +0x580
    unsigned int m_unknown584; // +0x584
    unsigned int m_pressedSinceFocus; // +0x588
    unsigned char m_touchConnected; // +0x58C
    SlTouchPad * m_pTouchPads[1]; // +0x590
    unsigned char m_advancedControls; // +0x594
};
