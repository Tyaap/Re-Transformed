// RTTI: .?AVTouchCallback@SecondaryScreenManager@@ (vtable 0x009F8814, 2 slots). The interface the
// pad screen's touch objects report to (JumboMapHUD, ShinobiUI, PursuitWeaponUI derive from it):
// every registered object whose SumoTool object contains a touch hears of it.
class TouchCallback
{
public:
	virtual ~TouchCallback() {}                                              // slot 0, 0x00403440 (inline: inlined into the derived destructors)
	virtual void OnTouch(unsigned int object, float x, float y, int event) = 0;  // slot 1 (event 0 down, 1 off)
};
