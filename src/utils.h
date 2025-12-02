#pragma once
#include <windows.h>
#include <string>

std::string trim(const std::string &s);
std::string PromptInput(HWND parent, const char* title, const char* prompt, const char* defaultText = "");

// Settings (INI) helpers
std::wstring GetSettingsFilePath();
void SettingsWriteString(const wchar_t* section, const wchar_t* key, const std::wstring &value);
std::wstring SettingsReadString(const wchar_t* section, const wchar_t* key, const wchar_t* defValue);
void SettingsWriteInt(const wchar_t* section, const wchar_t* key, int value);
int SettingsReadInt(const wchar_t* section, const wchar_t* key, int defValue);

// Open embedded HTML docs (or fallback to local docs/index.html). Returns true on success.
bool OpenEmbeddedHtmlDocs();
