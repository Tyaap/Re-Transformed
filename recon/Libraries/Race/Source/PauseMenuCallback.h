#pragma once
// Hand-written: the pause menu's callbacks, pointers to PauseHandler member functions: an option's
// callback takes the address of the option's value (AddOption(void (PauseHandler::*)(void *),
// ...)), a menu's init / exit callback the menu and a stage or option (RegisterInitCallback /
// RegisterExitCallback(void (PauseHandler::*)(PauseMenu *, unsigned int))). They are declared while
// PauseHandler is incomplete (PauseHandler.h holds PauseMenus and so includes PauseMenu.h first),
// so MSVC gives them the general 16-byte form: the function, the 'this' adjustment, the vbptr
// offset and the vbtable index; null is 0, 0, 0, -1 (PauseMenu's constructor).
class PauseHandler;
class PauseMenu;

typedef void (PauseHandler::* PauseMenuCallback)(void* value);
typedef void (PauseHandler::* PauseMenuHook)(PauseMenu* menu, unsigned int stage);
