#pragma once

#include <windows.h>
#include <string>

namespace nm::directory {
bool IsLoopback(const char *address);
bool CreateSpeedDial(HWND owner, const char *initial);
std::string Find(HWND owner, bool canCall);
} // namespace nm::directory
