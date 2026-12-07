#pragma once

class CSizedStringGen;

class cHeaderHelper
{
public:
    cHeaderHelper();
    ~cHeaderHelper();
    // cHeaderHelper();  // 0x00740DB0
    // ~cHeaderHelper();  // 0x00740E70
    void SetDetails(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);  // 0x00740E90 [callgraph3]
    void TriggerOnForward();  // 0x00741040
    void TriggerOnBack();  // 0x00741160
    bool HasHeaderHelperAnimFinished();  // 0x00741280 [callgraph3]
    void TriggerOffBack();  // 0x007412E0
    void TriggerOffForward();  // 0x00741400
    void Kill();  // 0x00741520 [callgraph3]
    void TriggerOn();  // 0x00741580 [callgraph3]
    void TriggerOff(bool);  // 0x00741590 [callgraph3]

    unsigned char m_bForward; // +0x0
    unsigned int m_uHeaderMask; // +0x4
    CSizedStringGen * m_pText; // +0x8
};
