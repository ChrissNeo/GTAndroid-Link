// Small helpers: strings, time, paths, clipboard, XML and logging.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

namespace vs {

// The game's string hash (joaat), used for the phone app id.
uint32_t joaat(const char* s);

// The game's name64: the low 64 bits of MurmurHash3_x64_128 (seed 0) of the
// lower-case name. Phone app icons are keyed by it.
uint64_t name64(const std::string& name);

std::wstring utf8ToWide(const std::string& s);
std::string wideToUtf8(const std::wstring& s);

std::string toLower(std::string s);
bool containsI(const std::string& hay, const std::string& needle);
bool containsIW(const std::wstring& hay, const std::wstring& needle);
std::string trim(const std::string& s);

// UTF-8 aware string helpers.
void utf8PopBack(std::string& s);
std::string utf8Prefix(const std::string& s, size_t maxBytes);

// The text of every <text> element in a toast payload, unescaped and trimmed.
std::vector<std::string> xmlTexts(const std::string& xml);
std::string unescapeXml(const std::string& s);

// Turns line breaks and other control characters into spaces (the game's text
// card takes one line of text).
std::string singleLine(const std::string& s);

int64_t nowSec();
int64_t nowMs();
std::string clockText(int64_t sec);
std::string relativeText(int64_t sec);

std::wstring localAppData();
std::wstring tempDir();
bool copyFileRetry(const std::wstring& from, const std::wstring& to, int tries, DWORD delayMs);
// Copies a SQLite database with its -wal and -shm files, so a copy made while
// Windows has it open still holds the newest rows.
bool copyDatabase(const std::wstring& from, const std::wstring& to);

// True while Windows' Phone Link app (PhoneExperienceHost.exe) is running.
bool phoneLinkRunning();

bool setClipboardText(const std::wstring& text);
std::wstring getClipboardText();

// Logging to GTAndroidLink.log beside the plugin.
void vlog(const std::string& s);
void vlogf(const char* fmt, ...);

// Crash diagnostics: what a thread was last doing, so a crash note can name
// the part that was running when the game died. Cheap enough to set freely.
void setStage(const char* s);
const char* stage();
// Marks this thread as the plugin's, with the role it plays; only such
// threads (and anything that faults inside GTAndroidLink.asi) get a note.
void nameThisThread(const char* role);
bool threadIsOurs();

// Cuts a text to a width (0..1 of the window), at a whole character, with an ellipsis.
std::string truncateToWidth(const std::string& s, float maxWidth, float size, int font);

}  // namespace vs
