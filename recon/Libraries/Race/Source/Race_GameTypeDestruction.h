#pragma once
#include "Race_GameTypeRace.h"

class RacePosition;
class SlXMLAttribute;

class Race_GameTypeDestruction : public Race_GameTypeRace
{
public:
    virtual void Init() override; // 0x0078FAD0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x0075B850
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007984F0
    virtual int EnableGameNodes(unsigned int) override; // 0x00768710
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A9BC0

    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x0076DC00
    Race_GameTypeDestruction();  // 0x0076DC30 [vtable-ref]
};
