#pragma once
#include "Libraries/DataConvert/Common/DataLayout.h"

void Check(bool ok, const char* what, const char* where);
#define CHECK(x) Check(x, #x, where)

unsigned int FileSize(const DataConvert::Member& m);   // a member's size in the files

// test_files.cpp: small SumoTool, navigation and table files made here
void CheckBuiltInFiles();
void PrintNotes();   // what the files showed about the layouts
// a SumoTool file (.dat with its .rel, or .dat1 and .rel1), navigation data (.navpc)
// the first buffer of a scene package (.cpu.spc), a table (.dat, .zat decrypted), or a list of
// such names (@file); false for another kind
bool CheckFile(const char* name);
