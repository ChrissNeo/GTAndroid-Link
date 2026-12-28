#include "util.hpp"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <shlobj.h>
#include <tlhelp32.h>
#include <vector>

#include "main.h"

namespace vs {

uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s); *p; ++p) {
        h += *p;
        h += (h << 10);
        h ^= (h >> 6);
    }
    h += (h << 3);
    h ^= (h >> 11);
    h += (h << 15);
    return h;
}

namespace {

inline uint64_t rotl64(uint64_t x, int r) { return (x << r) | (x >> (64 - r)); }

inline uint64_t fmix64(uint64_t k) {
    k ^= k >> 33;
    k *= 0xFF51AFD7ED558CCDull;
    k ^= k >> 33;
    k *= 0xC4CEB9FE1A85EC53ull;
    return k ^ (k >> 33);
}

}  // namespace

uint64_t name64(const std::string& name) {
    std::string s(name);
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const uint8_t* data = reinterpret_cast<const uint8_t*>(s.data());
    const size_t len = s.size(), blocks = len / 16;
    const uint64_t c1 = 0x87C37B91114253D5ull, c2 = 0x4CF5AD432745937Full;
    uint64_t h1 = 0, h2 = 0;
    for (size_t i = 0; i < blocks; i++) {
        uint64_t k1, k2;
        memcpy(&k1, data + i * 16, 8);
        memcpy(&k2, data + i * 16 + 8, 8);
        k1 *= c1, k1 = rotl64(k1, 31), k1 *= c2, h1 ^= k1;
        h1 = rotl64(h1, 27), h1 += h2, h1 = h1 * 5 + 0x52DCE729;
        k2 *= c2, k2 = rotl64(k2, 33), k2 *= c1, h2 ^= k2;
        h2 = rotl64(h2, 31), h2 += h1, h2 = h2 * 5 + 0x38495AB5;
    }
    const uint8_t* tail = data + blocks * 16;
    uint64_t k1 = 0, k2 = 0;
    switch (len & 15) {
    case 15: k2 ^= uint64_t(tail[14]) << 48; [[fallthrough]];
    case 14: k2 ^= uint64_t(tail[13]) << 40; [[fallthrough]];
    case 13: k2 ^= uint64_t(tail[12]) << 32; [[fallthrough]];
    case 12: k2 ^= uint64_t(tail[11]) << 24; [[fallthrough]];
    case 11: k2 ^= uint64_t(tail[10]) << 16; [[fallthrough]];
    case 10: k2 ^= uint64_t(tail[9]) << 8; [[fallthrough]];
    case 9: k2 ^= uint64_t(tail[8]); k2 *= c2, k2 = rotl64(k2, 33), k2 *= c1, h2 ^= k2; [[fallthrough]];
    case 8: k1 ^= uint64_t(tail[7]) << 56; [[fallthrough]];
    case 7: k1 ^= uint64_t(tail[6]) << 48; [[fallthrough]];
    case 6: k1 ^= uint64_t(tail[5]) << 40; [[fallthrough]];
    case 5: k1 ^= uint64_t(tail[4]) << 32; [[fallthrough]];
    case 4: k1 ^= uint64_t(tail[3]) << 24; [[fallthrough]];
    case 3: k1 ^= uint64_t(tail[2]) << 16; [[fallthrough]];
    case 2: k1 ^= uint64_t(tail[1]) << 8; [[fallthrough]];
    case 1: k1 ^= uint64_t(tail[0]); k1 *= c1, k1 = rotl64(k1, 31), k1 *= c2, h1 ^= k1;
    }
    h1 ^= len, h2 ^= len;
    h1 += h2, h2 += h1;
    h1 = fmix64(h1), h2 = fmix64(h2);
    h1 += h2;
    return h1;
}

std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n);
    return out;
}

std::string wideToUtf8(const std::wstring& s) {
    if (s.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return std::string();
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n, nullptr, nullptr);
    return out;
}

std::string toLower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}

bool containsI(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return false;
    return toLower(hay).find(toLower(needle)) != std::string::npos;
}

bool containsIW(const std::wstring& hay, const std::wstring& needle) {
    if (needle.empty()) return false;
    std::wstring h = hay, n = needle;
    for (wchar_t& c : h) if (c >= L'A' && c <= L'Z') c = wchar_t(c - L'A' + L'a');
    for (wchar_t& c : n) if (c >= L'A' && c <= L'Z') c = wchar_t(c - L'A' + L'a');
    return h.find(n) != std::wstring::npos;
}

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (unsigned char)s[a] <= ' ') ++a;
    while (b > a && (unsigned char)s[b - 1] <= ' ') --b;
    return s.substr(a, b - a);
}

void utf8PopBack(std::string& s) {
    if (s.empty()) return;
    size_t i = s.size() - 1;
    while (i > 0 && (s[i] & 0xC0) == 0x80) --i;
    s.erase(i);
}

std::string utf8Prefix(const std::string& s, size_t maxBytes) {
    if (s.size() <= maxBytes) return s;
    size_t n = maxBytes;
    while (n > 0 && (s[n] & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}

std::string unescapeXml(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        if (s[i] != '&') {
            out += s[i++];
            continue;
        }
        size_t semi = s.find(';', i);
        if (semi == std::string::npos || semi - i > 10) {
            out += s[i++];
            continue;
        }
        const std::string ent = s.substr(i + 1, semi - i - 1);
        if (ent == "amp") out += '&';
        else if (ent == "lt") out += '<';
        else if (ent == "gt") out += '>';
        else if (ent == "quot") out += '"';
        else if (ent == "apos") out += '\'';
        else if (!ent.empty() && ent[0] == '#') {
            unsigned long code = 0;
            const char* p = ent.c_str() + 1;
            int base = 10;
            if (*p == 'x' || *p == 'X') {
                base = 16;
                ++p;
            }
            code = strtoul(p, nullptr, base);
            if (code > 0 && code < 0x110000) {
                char buf[8];
                int n = 0;
                if (code < 0x80) {
                    buf[n++] = (char)code;
                } else if (code < 0x800) {
                    buf[n++] = (char)(0xC0 | (code >> 6));
                    buf[n++] = (char)(0x80 | (code & 0x3F));
                } else if (code < 0x10000) {
                    buf[n++] = (char)(0xE0 | (code >> 12));
                    buf[n++] = (char)(0x80 | ((code >> 6) & 0x3F));
                    buf[n++] = (char)(0x80 | (code & 0x3F));
                } else {
                    buf[n++] = (char)(0xF0 | (code >> 18));
                    buf[n++] = (char)(0x80 | ((code >> 12) & 0x3F));
                    buf[n++] = (char)(0x80 | ((code >> 6) & 0x3F));
                    buf[n++] = (char)(0x80 | (code & 0x3F));
                }
                out.append(buf, (size_t)n);
            }
        } else {
            out += s[i];
            ++i;
            continue;
        }
        i = semi + 1;
    }
    return out;
}

std::vector<std::string> xmlTexts(const std::string& xml) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (pos < xml.size()) {
        const size_t open = xml.find("<text", pos);
        if (open == std::string::npos) break;
        const size_t close = xml.find('>', open);
        if (close == std::string::npos) break;
        if (close > 0 && xml[close - 1] == '/') {  // <text/>
            pos = close + 1;
            continue;
        }
        const size_t end = xml.find("</text>", close);
        if (end == std::string::npos) break;
        std::string raw = xml.substr(close + 1, end - close - 1);
        // A toast's text can hold inline <bind> or <break/> markers; keep their words only.
        std::string clean;
        for (size_t i = 0; i < raw.size();) {
            if (raw[i] == '<') {
                const size_t e = raw.find('>', i);
                if (e == std::string::npos) break;
                i = e + 1;
                continue;
            }
            clean += raw[i++];
        }
        clean = trim(unescapeXml(clean));
        if (!clean.empty()) out.push_back(clean);
        pos = end + 7;
    }
    return out;
}

std::string singleLine(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) {
        if (c == '\r' || c == '\n' || c == '\t') {
            if (!out.empty() && out.back() != ' ') out += ' ';
        } else if (c >= 0x20 || c == 0x09) {
            out += (char)c;
        }
    }
    return trim(out);
}

int64_t nowSec() { return (int64_t)time(nullptr); }
int64_t nowMs() { return (int64_t)GetTickCount64(); }

std::string clockText(int64_t sec) {
    time_t t = (time_t)sec;
    tm lt{};
    localtime_s(&lt, &t);
    char buf[16];
    snprintf(buf, sizeof(buf), "%02d:%02d", lt.tm_hour, lt.tm_min);
    return buf;
}

std::string relativeText(int64_t sec) {
    if (sec <= 0) return "";
    int64_t diff = nowSec() - sec;
    if (diff < 0) diff = 0;
    if (diff < 60) return "now";
    if (diff < 3600) return std::to_string(diff / 60) + "m";
    if (diff < 86400) return std::to_string(diff / 3600) + "h";
    if (diff < 172800) return "yesterday";
    time_t t = (time_t)sec;
    tm lt{};
    localtime_s(&lt, &t);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d/%d", lt.tm_mon + 1, lt.tm_mday);
    return buf;
}

std::wstring localAppData() {
    wchar_t* p = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p)) && p) {
        std::wstring out(p);
        CoTaskMemFree(p);
        return out;
    }
    wchar_t buf[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) return std::wstring(buf, n);
    return L".";
}

std::wstring tempDir() {
    wchar_t buf[MAX_PATH];
    DWORD n = GetTempPathW(MAX_PATH, buf);
    if (n > 0 && n < MAX_PATH) return std::wstring(buf, n);
    return localAppData() + L"\\Temp\\";
}

bool copyFileRetry(const std::wstring& from, const std::wstring& to, int tries, DWORD delayMs) {
    for (int i = 0; i < tries; ++i) {
        if (CopyFileW(from.c_str(), to.c_str(), FALSE)) return true;
        DWORD e = GetLastError();
        if (e != ERROR_SHARING_VIOLATION && e != ERROR_LOCK_VIOLATION && e != ERROR_ACCESS_DENIED) return false;
        Sleep(delayMs);
    }
    return false;
}

bool copyDatabase(const std::wstring& from, const std::wstring& to) {
    // A WAL or SHM left from an earlier copy would be read with the new main
    // file, so take them out first.
    DeleteFileW((to + L"-wal").c_str());
    DeleteFileW((to + L"-shm").c_str());
    if (!copyFileRetry(from, to, 3, 60)) return false;
    const std::wstring wal = from + L"-wal", shm = from + L"-shm";
    const std::wstring walTo = to + L"-wal", shmTo = to + L"-shm";
    if (GetFileAttributesW(wal.c_str()) != INVALID_FILE_ATTRIBUTES)
        copyFileRetry(wal, walTo, 2, 40);
    if (GetFileAttributesW(shm.c_str()) != INVALID_FILE_ATTRIBUTES)
        copyFileRetry(shm, shmTo, 2, 40);
    return true;
}

bool phoneLinkRunning() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    bool found = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !found; ok = Process32NextW(snap, &pe)) {
        std::wstring name = pe.szExeFile;
        for (wchar_t& c : name) if (c >= L'A' && c <= L'Z') c = wchar_t(c - L'A' + L'a');
        if (name == L"phoneexperiencehost.exe" || name == L"phonelink.exe" ||
            name == L"crossdeviceservice.exe")
            found = true;
    }
    CloseHandle(snap);
    return found;
}

bool setClipboardText(const std::wstring& text) {
    if (!OpenClipboard(nullptr)) return false;
    bool ok = false;
    if (EmptyClipboard()) {
        size_t bytes = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL h = GlobalAlloc(GHND, bytes);
        if (h) {
            void* p = GlobalLock(h);
            if (p) {
                memcpy(p, text.c_str(), bytes);
                GlobalUnlock(h);
                if (SetClipboardData(CF_UNICODETEXT, h)) ok = true;
            }
            if (!ok) GlobalFree(h);
        }
    }
    CloseClipboard();
    return ok;
}

std::wstring getClipboardText() {
    std::wstring out;
    if (!OpenClipboard(nullptr)) return out;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (h) {
        const wchar_t* p = static_cast<const wchar_t*>(GlobalLock(h));
        if (p) {
            out = p;
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return out;
}

void vlog(const std::string& s) {
    std::string line = "GTAndroidLink: " + s;
    modLog(line.c_str());
}

void vlogf(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    vlog(buf);
}

namespace {

thread_local const char* tl_stage = nullptr;
thread_local bool tl_ours = false;

}  // namespace

void setStage(const char* s) { tl_stage = s; }

const char* stage() { return tl_stage ? tl_stage : "start"; }

void nameThisThread(const char* role) {
    tl_ours = true;
    tl_stage = role;
}

bool threadIsOurs() { return tl_ours; }

namespace {

// The game reports text narrower than it draws it, and by more than a few
// percent on some fonts. A width used for layout is therefore the larger of
// what it reports and an estimate from the number of characters, so text is
// spaced and cut for the wider of the two: at worst a character is lost, where
// trusting the report alone ran the text off the screen.
float estimateWidth(const std::string& s, float size) {
    size_t chars = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++chars;
    }
    return (float)chars * size * 0.62f;
}

float measuredWidth(const std::string& s, float size, int font) {
    const float w =
        font == 0 ? getTextWidth(s.c_str(), size) : getTextWidthFont(s.c_str(), size, font);
    return (std::max)(w, estimateWidth(s, size));
}

}  // namespace

std::string truncateToWidth(const std::string& s, float maxWidth, float size, int font) {
    if (s.empty() || maxWidth <= 0.0f) return s;
    // Cut a little before the edge: the measure reads narrower than the game
    // draws (worse for accented letters), so a text that only just fits by the
    // numbers still ran past the edge it was cut to.
    maxWidth *= 0.96f;
    float w = measuredWidth(s, size, font);
    if (w <= maxWidth) return s;
    const std::string ell = "\xE2\x80\xA6";  // ...
    float ellW = measuredWidth(ell, size, font);
    float limit = maxWidth - ellW;
    if (limit <= 0.0f) return ell;
    std::string out;
    float cur = 0.0f;
    size_t i = 0;
    while (i < s.size()) {
        size_t j = i + 1;
        while (j < s.size() && (s[j] & 0xC0) == 0x80) ++j;
        std::string piece = s.substr(i, j - i);
        float pw = measuredWidth(piece, size, font);
        if (cur + pw > limit) break;
        out += piece;
        cur += pw;
        i = j;
    }
    return out + ell;
}

}  // namespace vs
