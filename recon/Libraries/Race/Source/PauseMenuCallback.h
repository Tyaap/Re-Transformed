#pragma once
// The pause menu's callbacks: pointers to PauseHandler member functions. An option's callback takes
// the address of the option's value; a menu's init and exit callbacks take the menu and a stage or option.
class PauseHandler;
class PauseMenu;

typedef void (PauseHandler::* PauseMenuCallback)(void* value);
typedef void (PauseHandler::* PauseMenuHook)(PauseMenu* menu, unsigned int stage);
