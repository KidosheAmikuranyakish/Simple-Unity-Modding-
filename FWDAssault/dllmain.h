#pragma once
#include <Windows.h>
#include <cstdio>
#include "Cheat.h"
#pragma comment(lib,"include//libMinHook.x64.lib")
#include <memory>


static inline void Console()
{
    FILE* FStream;
    AllocConsole();
    freopen_s(&FStream, "CONOUT$", "w", stdout);
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}
