#pragma once
#include <Windows.h>
#include <vector>

// https://guidedhacking.com/threads/external-signature-scanning-address-outside-of-module.11087/

namespace Memory
{
	void PatchEx(const HANDLE hProcess, BYTE* const destination, const BYTE* source, const size_t size);
	void NopEx(const HANDLE hProcess, BYTE* const destination, const size_t size);
	
	void ParsePattern(const char* combo, std::vector<char>& pattern, std::vector<char>& mask);

	void ParsePattern(const char* combo, char* const pattern, char* const mask);
	char* PatternScan(const char* pattern, const char* mask, char* const begin, const size_t size);
	char* PatternScanEx(const HANDLE hProcess, const char* pattern, const char* mask, char* const begin, const char* end);
	char* FindPatternEx(const HANDLE hProcess, const char* combopattern, char* const start, const char* end);
}
