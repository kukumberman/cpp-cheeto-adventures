#pragma once
#include <Windows.h>
#include <TlHelp32.h>

namespace Process
{
	bool FindProcess(const char* processName, PROCESSENTRY32& entry);

	bool GetProcessModule(const DWORD processId, const char* moduleName, MODULEENTRY32& entry);

	uintptr_t GetModuleBaseAddress(const DWORD processId, const char* moduleName);
}
