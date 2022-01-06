#pragma once
#include <Windows.h>
#include <TlHelp32.h>

namespace Process
{
	bool FindProcess(const wchar_t* processName, PROCESSENTRY32& entry);

	bool GetProcessModule(const DWORD processId, const wchar_t* moduleName, MODULEENTRY32& entry);

	uintptr_t GetModuleBaseAddress(const DWORD processId, const wchar_t* moduleName);
}
