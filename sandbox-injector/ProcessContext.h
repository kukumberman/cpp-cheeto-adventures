#pragma once
#include <Windows.h>
#include <TlHelp32.h>

class ProcessContext
{
private:
	PROCESSENTRY32 m_ProcessEntry;
	bool m_IsValid;

public:
	ProcessContext(const char* processName)
	{
		m_IsValid = Find(processName, m_ProcessEntry);
	}

	int Id()
	{
		return m_ProcessEntry.th32ProcessID;
	}

	bool isValid()
	{
		return m_IsValid;
	}

public:
	static bool Find(const char* processName, PROCESSENTRY32& entry);
};
