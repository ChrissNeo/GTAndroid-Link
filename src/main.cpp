// GTAndroid Link - Windows/Phone Link notifications on the in-game phone, with a
// best-effort reply through the notification's own Reply box.
//
// A ViceHook plugin for the Xbox build of GTA VI running under VODKA and the
// other compatibility layers.
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "main.h"
#include "natives.h"
#include "notifications.hpp"
#include "reply.hpp"
#include "ui.hpp"
#include "util.hpp"

// The plugin's version, from the VERSION file at the repository's root: the
// build writes version.h next to the object files. Without it (an IDE's own
// build) the plugin says it is a development build.
#if __has_include("version.h")
#include "version.h"
#endif
#ifndef GTAL_VERSION
#define GTAL_VERSION "dev build"
#endif

using vs::vlog;

namespace {

// The tile's icon. The game has no picture of its own for a plugin's app, so
// the grey placeholder it always has is the default; [general] icon can try the
// game's Messages or Camera picture instead.
constexpr uint64_t kIconDefault = 0x7F76BAFA77B67264ull;
constexpr uint64_t kIconMessages = 0xCB7345D67EDA5B81ull;
constexpr uint64_t kIconCamera = 0xC25D6A6B7CA1E49Full;
// The game's own picture for a text message from no contact: makes the card
// look like one of the game's texts (from ViceHook's B41 test).
constexpr uint64_t kStockPicture = 0x45A6A00E796DD897ull;

// The pad's button bits, in the XInput layout getPadState uses.
constexpr WORD kPadDpadUp = 0x0001;
constexpr WORD kPadDpadDown = 0x0002;
constexpr WORD kPadDpadLeft = 0x0004;
constexpr WORD kPadDpadRight = 0x0008;
constexpr WORD kPadRightThumb = 0x0080;
constexpr WORD kPadLeftShoulder = 0x0100;
constexpr WORD kPadRightShoulder = 0x0200;
constexpr WORD kPadA = 0x1000;
constexpr WORD kPadB = 0x2000;
constexpr WORD kPadX = 0x4000;
constexpr WORD kPadY = 0x8000;
constexpr uint32_t kPadHoldMask = kPadDpadUp | kPadDpadDown | kPadDpadLeft | kPadDpadRight |
                                  kPadRightThumb | kPadLeftShoulder | kPadRightShoulder | kPadA |
                                  kPadB | kPadX | kPadY | VH_PADMASK_LEFT_STICK;

constexpr int kSettingRows = 7;  // keep in step with ui.cpp's settings sheet

HMODULE g_module = nullptr;
vs::Store g_store;
vs::Replier g_reply;
vs::UiState g_ui;

std::atomic<bool> g_run{true};
std::atomic<int> g_pollMs{1500};
HANDLE g_pollThread = nullptr;
HANDLE g_pollWake = nullptr;

bool g_selected = false;   // our tile was chosen on the phone
bool g_screenActive = false;  // the app is up and takes the input
// The app was closed with a button that is still down. Its input block stays
// until that button is up: a block released on the frame of the press lets the
// same press through to the game, which then acts on the home screen as if the
// player had chosen an item there (the Reminders card, for one).
bool g_holdUntilRelease = false;
int64_t g_activeSinceMs = 0;  // when the app last came up, to ignore the key that opened it
int g_owner = 0;
int g_page = 0;
int g_itemPopups = -1, g_itemReply = -1, g_itemSource = -1, g_itemBadge = -1,
    g_itemOpenPhone = -1;
int64_t g_pendingReply = 0;
// A refresh asked for from the settings: the poll whose result is reported.
bool g_refreshPending = false;
uint64_t g_refreshAfterPolls = 0;
int64_t g_refreshAskedMs = 0;
// The worker's reads, so a refresh can be answered with the read after it.
std::atomic<uint64_t> g_polls{0};
std::atomic<bool> g_pollBusy{false};
size_t g_lastUnread = 0;
uint64_t g_icon = 0;

WORD g_padPrev = 0;
uint32_t g_mousePrev = 0;
int32_t g_mouseWheelPrev = 0;
int g_padKind = 0;
bool g_lastInputPad = false;

// A notification waiting to be placed as the game's own text-message card.
struct Card {
    int id = 0;      // hudTextCard's id, 0 while the game keeps refusing it
    int layer = 0;   // the page the phone shows when it is opened on the card
    std::string sender, text;
    vs::Notif notif;
    int tries = 0;
};
std::vector<Card> g_cards;
int g_cardOnPhone = 0;  // the card whose page the phone is showing

vs::LinkState g_lastState = vs::LinkState::NoWindows;
int64_t g_lastStatusLog = 0;

// ---- crash diagnostics -------------------------------------------------------
// A first-chance handler that notes, once, where the process died: the
// exception, how far into GTAndroidLink.asi it happened, the thread, and what
// that thread was doing at that moment. The note goes to GTAndroidLink-crash.txt
// beside the plugin; the handler never swallows the crash, so the game handles
// it exactly as it would have. Without the note a report can only say "the game
// crashed with the mod installed", and the part that was running cannot be
// named.
PVOID g_crashHandler = nullptr;
uintptr_t g_moduleBase = 0;
uintptr_t g_moduleSize = 0;

LONG CALLBACK crashNote(EXCEPTION_POINTERS* ep) {
    const DWORD code = ep->ExceptionRecord->ExceptionCode;
    const bool fatal = code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_IN_PAGE_ERROR ||
                       code == EXCEPTION_ILLEGAL_INSTRUCTION || code == EXCEPTION_PRIV_INSTRUCTION ||
                       code == EXCEPTION_DATATYPE_MISALIGNMENT || code == EXCEPTION_STACK_OVERFLOW ||
                       code == 0xC0000409;
    if (!fatal) return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t addr = (uintptr_t)ep->ExceptionRecord->ExceptionAddress;
    const bool inside = g_moduleBase && addr >= g_moduleBase && addr < g_moduleBase + g_moduleSize;
    if (!inside && !vs::threadIsOurs()) return EXCEPTION_CONTINUE_SEARCH;
    static volatile LONG noted = 0;
    if (InterlockedExchange(&noted, 1)) return EXCEPTION_CONTINUE_SEARCH;

    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(g_module, path, MAX_PATH);
    std::wstring file(path);
    const size_t slash = file.find_last_of(L"\\/");
    if (slash != std::wstring::npos) file.resize(slash + 1);
    file += L"GTAndroidLink-crash.txt";
    char buf[640];
    const int n = snprintf(buf, sizeof(buf),
        "GTAndroid Link " GTAL_VERSION " - the game crashed while it was running.\r\n"
        "Exception 0x%08lX at address %p.\r\n"
        "It happened %s GTAndroidLink.asi at offset 0x%llX.\r\n"
        "Thread %lu was: %s.\r\n"
        "Please send this file with GTAndroidLink.log and ViceHook.log to the\r\n"
        "author, so the crash can be named and fixed.\r\n",
        (unsigned long)code, ep->ExceptionRecord->ExceptionAddress,
        inside ? "inside" : "outside",
        (unsigned long long)(inside ? addr - g_moduleBase : 0),
        (unsigned long)GetCurrentThreadId(), vs::stage());
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD wrote = 0;
        WriteFile(h, buf, (DWORD)n, &wrote, nullptr);
        CloseHandle(h);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

struct Cfg {
    int pollMs = 1500;
    int maxItems = 60;
    bool popups = true;
    bool badge = true;
    bool openPhone = true;
    int replyMode = 0;
    int source = 0;
    bool whatsapp = true, instagram = true, other = true;
};
Cfg g_cfg;

uint32_t appId() {
    static const uint32_t id = vs::joaat("gtandroidlink");
    return id;
}

bool g_tileIconTried = false;

// [general] icon=custom puts the Neon City picture on the tile without a
// texture mod: ViceHook swaps GTAndroidLink-tile.png (beside the plugin; the
// release zip carries it) into the phone's stock placeholder picture, which is
// the picture the tile uses. Experimental: the placeholder is shared, so every
// tile that uses it shows the picture, and a build whose placeholder is not
// the picture's size may refuse it; ViceHook.log says when the swap was refused,
// and the tile then keeps the placeholder.
void tryCustomTileIcon() {
    if (g_tileIconTried) return;
    g_tileIconTried = true;
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(g_module, path, MAX_PATH);
    std::wstring png = path;
    const size_t slash = png.find_last_of(L"\\/");
    png = (slash == std::wstring::npos ? std::wstring() : png.substr(0, slash + 1)) +
           L"GTAndroidLink-tile.png";
    const int id = textureReplace("data/ttdb/ui/ttdb_ui.ttpf", kIconDefault,
                                  vs::wideToUtf8(png).c_str());
    vlog(id ? "tile icon: the Neon City picture is swapped into the phone's placeholder icon"
            : "tile icon: ViceHook could not swap the picture in (ViceHook.log says why); the placeholder stays");
}

uint64_t iconSetting() {
    char buf[32];
    configGetString("general", "icon", "custom", buf, (int)sizeof(buf));
    const std::string s = vs::toLower(buf);
    if (s == "messages") return kIconMessages;
    if (s == "camera") return kIconCamera;
    if (s == "default" || s == "custom") {
        if (s == "default") configSet("general", "icon", "custom");
        tryCustomTileIcon();
        return kIconDefault;  // the placeholder, which now holds the picture
    }
    return kIconDefault;
}

void requestPoll() {
    if (g_pollWake) SetEvent(g_pollWake);
}

void closeComposer() {
    if (!g_ui.composer) return;
    g_ui.composer = false;
    g_ui.draft.clear();
    g_ui.replyTo = 0;
    g_ui.touch();
}

void closeSettings() {
    if (!g_ui.settings) return;
    g_ui.settings = false;
    g_ui.touch();
}

// Puts the app away: the phone's home screen is back. The input block stays
// until the button or key that did it is released (see g_holdUntilRelease).
void closeApp() {
    g_selected = false;
    g_ui.detail = false;
    closeComposer();
    closeSettings();
    g_holdUntilRelease = true;
    g_ui.touch();
}

// Asks the worker to read the database now, and says so until it has.
void refreshNow() {
    requestPoll();
    g_refreshPending = true;
    g_refreshAfterPolls = g_polls.load() + (g_pollBusy.load() ? 1u : 0u);
    g_refreshAskedMs = vs::nowMs();
    g_ui.status = "Refreshing...";
    g_ui.statusUntil = vs::nowSec() + 12;
    g_ui.touch();
}

// What the refresh found, once the worker has read the database.
void refreshDone() {
    g_refreshPending = false;
    const vs::LinkStatus st = g_store.status();
    const size_t unread = g_store.unread();
    g_ui.status = "Updated: " + std::to_string(g_store.snapshot().size()) + " notifications, " +
                  std::to_string(unread) + " unread";
    if (st.state != vs::LinkState::Connected) g_ui.status += " (" + st.detail + ")";
    g_ui.statusUntil = vs::nowSec() + 5;
    g_ui.touch();
}

void sendDraft() {
    if (g_ui.draft.empty()) return;
    const auto items = g_store.snapshot();
    const vs::Notif* found = nullptr;
    for (const auto& n : items)
        if (n.id == g_ui.replyTo) {
            found = &n;
            break;
        }
    if (!found) {
        closeComposer();
        return;
    }
    g_pendingReply = found->id;
    g_reply.send(found->app, found->title, found->body, vs::utf8ToWide(g_ui.draft));
    g_ui.composer = false;
    g_ui.draft.clear();
    g_ui.status = "Sending...";
    g_ui.statusUntil = vs::nowSec() + 6;
    g_ui.touch();
}

void openComposer() {
    const auto items = vs::visibleItems(g_store, g_ui.tab);
    if (items.empty()) return;
    if (g_ui.selected >= (int)items.size()) g_ui.selected = (int)items.size() - 1;
    if (g_ui.selected < 0) g_ui.selected = 0;
    g_ui.replyTo = items[(size_t)g_ui.selected].id;
    g_ui.composer = true;
    g_ui.settings = false;
    g_ui.draft.clear();
    g_ui.padKb = g_lastInputPad;
    g_ui.kbRow = 0;
    g_ui.kbCol = 0;
    g_ui.touch();
}

// The tile's red dot follows the unread count at once. Without this the dot
// caught up on the next poll, so marking something read looked like nothing
// had happened.
void refreshBadge() {
    const size_t unread = g_store.unread();
    g_lastUnread = unread;
    phoneAppBadge(appId(), g_cfg.badge && unread > 0 ? TRUE : FALSE);
}

void markSelectedRead() {
    const auto items = vs::visibleItems(g_store, g_ui.tab);
    if (items.empty()) return;
    if (g_ui.selected >= (int)items.size()) g_ui.selected = (int)items.size() - 1;
    if (g_ui.selected < 0) g_ui.selected = 0;
    bool changed = false;
    const auto messages = vs::conversationItems(g_store, items[(size_t)g_ui.selected]);
    for (const auto& message : messages)
        changed = g_store.markRead(message.id) || changed;
    if (changed) refreshBadge();
    g_ui.status = changed ? "Marked as read" : "Already read";
    g_ui.statusUntil = vs::nowSec() + 3;
    g_ui.touch();
}

void activateKey() {
    const std::string key = vs::kbKey(g_ui.kbRow, g_ui.kbCol);
    if (key.size() == 1) {
        if (g_ui.draft.size() < 500) {
            g_ui.draft += key;
            g_ui.touch();
        }
        return;
    }
    if (key == "space") {
        if (g_ui.draft.size() < 500) {
            g_ui.draft += ' ';
            g_ui.touch();
        }
    } else if (key == "backspace") {
        vs::utf8PopBack(g_ui.draft);
        g_ui.touch();
    } else if (key == "send") {
        sendDraft();
    } else if (key == "close") {
        closeComposer();
    }
}

void moveSelection(int delta) {
    const int count = (int)vs::visibleItems(g_store, g_ui.tab).size();
    if (count <= 0) return;
    g_ui.selected = (g_ui.selected + delta + count) % count;
    vs::ensureVisible(g_ui, count);
    g_ui.touch();
}

void switchTab(int delta) {
    g_ui.tab = (g_ui.tab + delta + 4) % 4;
    g_ui.selected = 0;
    g_ui.scroll = 0;
    g_ui.touch();
}

// ---- the settings the sheet and ViceMenu change ----------------------------

void setPopups(bool on) {
    g_cfg.popups = on;
    configSet("general", "popups", on ? "1" : "0");
    if (g_itemPopups >= 0) menuItemSet(g_page, g_itemPopups, on ? 1 : 0);
}

void setOpenPhone(bool on) {
    g_cfg.openPhone = on;
    configSet("general", "open_phone", on ? "1" : "0");
    if (g_itemOpenPhone >= 0) menuItemSet(g_page, g_itemOpenPhone, on ? 1 : 0);
}

void setBadge(bool on) {
    g_cfg.badge = on;
    configSet("general", "badge", on ? "1" : "0");
    const size_t unread = g_store.unread();
    g_lastUnread = unread;
    phoneAppBadge(appId(), on && unread > 0 ? TRUE : FALSE);
    if (g_itemBadge >= 0) menuItemSet(g_page, g_itemBadge, on ? 1 : 0);
}

void setSource(int value) {
    if (value < 0 || value > 2) value = 0;
    g_cfg.source = value;
    configSet("filter", "source", std::to_string(value).c_str());
    vs::FilterCfg f;
    f.source = g_cfg.source;
    f.whatsapp = g_cfg.whatsapp;
    f.instagram = g_cfg.instagram;
    f.other = g_cfg.other;
    f.maxItems = g_cfg.maxItems;
    g_store.configure(f);
    if (g_itemSource >= 0) menuItemSet(g_page, g_itemSource, value);
    requestPoll();
}

void setReplyMode(int value) {
    if (value < 0 || value > 3) value = 0;
    g_cfg.replyMode = value;
    configSet("reply", "mode", std::to_string(value).c_str());
    g_reply.configure(g_cfg.replyMode);
    if (g_itemReply >= 0) menuItemSet(g_page, g_itemReply, value);
}

void activateSetting(int row) {
    switch (row) {
        case 0: setPopups(!g_cfg.popups); break;
        case 1: setOpenPhone(!g_cfg.openPhone); break;
        case 2: setBadge(!g_cfg.badge); break;
        case 3: setSource((g_cfg.source + 1) % 3); break;
        case 4: setReplyMode((g_cfg.replyMode + 1) % 4); break;
        case 5: {
            const bool changed = g_store.markAllRead();
            if (changed) refreshBadge();
            g_ui.status = changed ? "All read" : "No unread notifications";
            g_ui.statusUntil = vs::nowSec() + 3;
            break;
        }
        case 6: refreshNow(); break;
    }
    g_ui.touch();
}

// ---- input ----------------------------------------------------------------

void handleSettingsKey(int key) {
    if (key == VK_BACK || key == VK_ESCAPE || key == 'S' || key == 's') {
        closeSettings();
        return;
    }
    if (key == VK_UP || key == VK_DOWN) {
        g_ui.setRow = (g_ui.setRow + (key == VK_UP ? -1 : 1) + kSettingRows) % kSettingRows;
        g_ui.touch();
        return;
    }
    if (key == VK_LEFT || key == VK_RIGHT) {
        // Left and Right step a value back or forward, without wrapping.
        const int dir = key == VK_RIGHT ? 1 : -1;
        const int row = g_ui.setRow;
        if (row == 3) {
            int v = g_cfg.source + dir;
            if (v >= 0 && v <= 2) setSource(v);
        } else if (row == 4) {
            int v = g_cfg.replyMode + dir;
            if (v >= 0 && v <= 3) setReplyMode(v);
        } else if (row == 0) {
            if (dir > 0 != g_cfg.popups) setPopups(!g_cfg.popups);
        } else if (row == 1) {
            if (dir > 0 != g_cfg.openPhone) setOpenPhone(!g_cfg.openPhone);
        } else if (row == 2) {
            if (dir > 0 != g_cfg.badge) setBadge(!g_cfg.badge);
        }
        g_ui.touch();
        return;
    }
    if (key == VK_SPACE || key == VK_RETURN) activateSetting(g_ui.setRow);
}

void handlePad(WORD pressed) {
    if (g_ui.settings) {
        if (pressed & (kPadDpadUp | kPadDpadDown)) {
            const int dir = (pressed & kPadDpadUp) ? -1 : 1;
            g_ui.setRow = (g_ui.setRow + dir + kSettingRows) % kSettingRows;
            g_ui.touch();
        }
        if (pressed & kPadA) activateSetting(g_ui.setRow);
        if (pressed & kPadB) closeSettings();
        if (pressed & (kPadLeftShoulder | kPadRightShoulder)) {
            const int dir = (pressed & kPadRightShoulder) ? 1 : -1;
            const int row = g_ui.setRow;
            if (row == 3) {
                int v = g_cfg.source + dir;
                if (v >= 0 && v <= 2) setSource(v);
            } else if (row == 4) {
                int v = g_cfg.replyMode + dir;
                if (v >= 0 && v <= 3) setReplyMode(v);
            }
            g_ui.touch();
        }
        return;
    }

    if (g_ui.composer) {
        if (!g_ui.padKb) {
            // A pad picked up after the box was opened with the keyboard.
            g_ui.padKb = true;
            g_ui.kbRow = 0;
            g_ui.kbCol = 0;
            g_ui.touch();
        }
        if (pressed & (kPadDpadUp | kPadDpadDown)) {
            const int dir = (pressed & kPadDpadUp) ? -1 : 1;
            g_ui.kbRow = (g_ui.kbRow + dir + 4) % 4;
            if (g_ui.kbCol >= vs::kbRowCols(g_ui.kbRow)) g_ui.kbCol = vs::kbRowCols(g_ui.kbRow) - 1;
            g_ui.touch();
        }
        if (pressed & (kPadDpadLeft | kPadDpadRight)) {
            const int n = vs::kbRowCols(g_ui.kbRow);
            const int dir = (pressed & kPadDpadLeft) ? -1 : 1;
            g_ui.kbCol = (g_ui.kbCol + dir + n) % n;
            g_ui.touch();
        }
        if (pressed & kPadA) activateKey();
        if (pressed & kPadB) {
            vs::utf8PopBack(g_ui.draft);
            g_ui.touch();
        }
        if (pressed & kPadY) {
            if (g_ui.draft.size() < 500) {
                g_ui.draft += ' ';
                g_ui.touch();
            }
        }
        if (pressed & kPadX) sendDraft();
        return;
    }

    if (pressed & (kPadDpadUp | kPadDpadDown))
        moveSelection((pressed & kPadDpadUp) ? -1 : 1);
    if (pressed & (kPadDpadLeft | kPadDpadRight | kPadLeftShoulder | kPadRightShoulder))
        switchTab((pressed & (kPadDpadLeft | kPadLeftShoulder)) ? -1 : 1);
    // A is Select, as in the phone's own apps: a conversation opens, and in
    // one it opens the reply box.
    if (pressed & kPadA) {
        if (g_ui.detail) openComposer();
        else {
            g_ui.detail = true;
            g_ui.detailScroll = 0;
            g_ui.touch();
        }
    }
    if (pressed & kPadB) {
        if (g_ui.detail) {
            g_ui.detail = false;  // back to the list
            g_ui.touch();
        } else {
            closeApp();
        }
    }
    if (pressed & kPadX) markSelectedRead();
    if (pressed & kPadY) refreshNow();
    if (pressed & kPadRightThumb) {
        g_ui.settings = true;
        g_ui.setRow = 0;
        g_ui.touch();
    }
}

void handleKey(int key) {
    g_lastInputPad = false;
    // Space is the phone's own Select key, as Enter is; it types a space only
    // in the reply box.
    if (key == VK_SPACE && !g_ui.composer) key = VK_RETURN;
    if (g_ui.settings) {
        handleSettingsKey(key);
        return;
    }
    if (g_ui.composer) {
        if (key == VK_ESCAPE || (key == VK_BACK && g_ui.draft.empty())) {
            closeComposer();  // Esc closes; Backspace closes once nothing is left to delete
            return;
        }
        if (key == VK_RETURN) {
            sendDraft();
            return;
        }
        if (key == VK_BACK) {
            vs::utf8PopBack(g_ui.draft);
            g_ui.touch();
            return;
        }
        if ((key == 'V' || key == 'v') && keyIsDown(VK_CONTROL)) {
            std::wstring w = vs::getClipboardText();
            if (!w.empty()) {
                std::string s = vs::wideToUtf8(w);
                const size_t room = g_ui.draft.size() < 500 ? 500 - g_ui.draft.size() : 0;
                if (room > 0) {
                    s = vs::utf8Prefix(s, room);
                    g_ui.draft += s;
                    g_ui.touch();
                }
            }
            return;
        }
        char buf[8];
        const int n = keyToText((DWORD)key, buf, sizeof(buf));
        if (n > 0 && g_ui.draft.size() + (size_t)n <= 500) {
            g_ui.draft.append(buf, (size_t)n);
            g_ui.touch();
        }
        return;
    }

    if (key == VK_BACK || key == VK_ESCAPE) {
        if (g_ui.detail) {
            g_ui.detail = false;  // back to the list
            g_ui.touch();
            return;
        }
        closeApp();
        return;
    }
    if (g_ui.detail && (key == 'S' || key == 's')) return;  // S is settings from the list only
    if (key == 'S' || key == 's') {
        g_ui.detail = false;
        g_ui.settings = true;
        g_ui.setRow = 0;
        g_ui.touch();
        return;
    }
    if (key == 'M' || key == 'm') {
        markSelectedRead();
        return;
    }
    if (g_ui.detail && (key == VK_UP || key == VK_DOWN || key == VK_PRIOR || key == VK_NEXT)) {
        const std::vector<vs::Notif> shown = vs::visibleItems(g_store, g_ui.tab);
        if (!shown.empty()) {
            const int at = (std::min)(g_ui.selected, (int)shown.size() - 1);
            const auto messages = vs::conversationItems(g_store, shown[(size_t)at]);
            const int step = (key == VK_PRIOR) ? 5 : (key == VK_NEXT) ? -5 : (key == VK_UP ? 1 : -1);
            g_ui.detailScroll += step;
            if (g_ui.detailScroll < 0) g_ui.detailScroll = 0;
            if (g_ui.detailScroll >= (int)messages.size())
                g_ui.detailScroll = (std::max)(0, (int)messages.size() - 1);
            g_ui.touch();
        }
        return;
    }
    if (key == VK_UP || key == VK_DOWN || key == VK_HOME || key == VK_END) {
        const int count = (int)vs::visibleItems(g_store, g_ui.tab).size();
        if (count > 0) {
            if (key == VK_UP) g_ui.selected = (g_ui.selected + count - 1) % count;
            else if (key == VK_DOWN) g_ui.selected = (g_ui.selected + 1) % count;
            else if (key == VK_HOME) g_ui.selected = 0;
            else g_ui.selected = count - 1;
            vs::ensureVisible(g_ui, count);
            g_ui.touch();
        }
        return;
    }
    if (key == VK_LEFT || key == VK_RIGHT || key == VK_TAB) {
        switchTab(key == VK_LEFT ? -1 : 1);
        return;
    }
    if (key == VK_PRIOR || key == VK_NEXT) {
        const int count = (int)vs::visibleItems(g_store, g_ui.tab).size();
        const int page = vs::tabRowsVisible();
        g_ui.scroll += (key == VK_PRIOR) ? -page : page;
        if (g_ui.scroll < 0) g_ui.scroll = 0;
        if (count > page && g_ui.scroll > count - page) g_ui.scroll = count - page;
        if (count <= page) g_ui.scroll = 0;
        g_ui.touch();
        return;
    }
    if (key == VK_RETURN) {
        // Select: a conversation opens from the list, and the reply box in one.
        if (g_ui.detail) openComposer();
        else {
            g_ui.detail = true;
            g_ui.detailScroll = 0;
            g_ui.touch();
        }
    }
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL isUp) {
    if (isUp || wasDown) return;
    if (key >= 0xC000 && key <= 0xC013) return;  // pad buttons: read through getPadState
    if (!g_screenActive) return;
    // The key that chose the tile on the home screen (Space) is Select to the
    // game and to us; the app is up now, so it must not also act inside it.
    if (vs::nowMs() - g_activeSinceMs < 300) return;
    handleKey((int)key);
}

void onPhoneSelect(const char*, const char* json, void*) {
    // ViceHook removes a text-card page when the player selects any phone item.
    // Do not call phoneScreenShow(0) while the card owns the screen: ViceHook
    // treats that as an explicit request to remove the card page too.
    if (g_cardOnPhone) {
        vlog("phone item selected; releasing card page " + std::to_string(g_cardOnPhone));
        g_cardOnPhone = 0;
    }

    const char* id = json ? strstr(json, "\"focused\":") : nullptr;
    const bool home = json && strstr(json, "\"home\":true") != nullptr;
    if (!id || !home) {
        // Selecting another app or leaving the home screen gives the phone
        // back to the game. Do not leave our tile logically selected.
        g_selected = false;
        g_ui.touch();
        return;
    }
    char* end = nullptr;
    const unsigned long v = strtoul(id + 10, &end, 10);
    g_selected = (uint32_t)v == appId();
    g_ui.touch();
}

void onPhoneCard(const char*, const char* json, void*) {
    // ViceHook has put the text card's own layer on the phone. Leave it alone
    // until the phone closes or the player chooses another phone item.
    const char* id = json ? strstr(json, "\"id\":") : nullptr;
    if (!id) return;
    g_cardOnPhone = atoi(id + 5);
    if (g_cardOnPhone <= 0) {
        g_cardOnPhone = 0;
        return;
    }

    // A card opened on the phone has been read. Close any temporary editor so
    // returning from the card lands on the notification list.
    closeComposer();
    closeSettings();
    // Displaying an incoming card is not an explicit read action. M / X in the app
    // controls the unread state instead of silently consuming it here.
    g_ui.touch();
    vlog("the phone is open on card " + std::to_string(g_cardOnPhone));
}

// ---- the menu -------------------------------------------------------------

void addItem(int page, int kind, const char* label, const char* options, int value,
             VhMenuCallback cb) {
    VhMenuItem it{};
    it.size = sizeof(VhMenuItem);
    it.kind = kind;
    it.label = label;
    it.options = options;
    it.value = value;
    it.callback = cb;
    menuItemAdd(page, &it);
}

void loadConfig() {
    g_cfg.pollMs = configGetInt("general", "poll_ms", 1500);
    if (g_cfg.pollMs < 250) g_cfg.pollMs = 250;
    if (g_cfg.pollMs > 60000) g_cfg.pollMs = 60000;
    g_pollMs.store(g_cfg.pollMs);
    g_cfg.maxItems = configGetInt("general", "max_items", 60);
    if (g_cfg.maxItems < 10) g_cfg.maxItems = 10;
    if (g_cfg.maxItems > 300) g_cfg.maxItems = 300;
    g_cfg.popups = configGetBool("general", "popups", TRUE) != FALSE;
    g_cfg.badge = configGetBool("general", "badge", TRUE) != FALSE;
    g_cfg.openPhone = configGetBool("general", "open_phone", TRUE) != FALSE;
    g_cfg.replyMode = configGetInt("reply", "mode", 0);
    if (g_cfg.replyMode < 0 || g_cfg.replyMode > 3) g_cfg.replyMode = 0;
    g_cfg.source = configGetInt("filter", "source", 0);
    if (g_cfg.source < 0 || g_cfg.source > 2) g_cfg.source = 0;
    g_cfg.whatsapp = configGetBool("filter", "whatsapp", TRUE) != FALSE;
    g_cfg.instagram = configGetBool("filter", "instagram", TRUE) != FALSE;
    g_cfg.other = configGetBool("filter", "other", TRUE) != FALSE;

    vs::FilterCfg f;
    f.source = g_cfg.source;
    f.whatsapp = g_cfg.whatsapp;
    f.instagram = g_cfg.instagram;
    f.other = g_cfg.other;
    f.maxItems = g_cfg.maxItems;
    f.dump = configGetInt("debug", "dump", 0) != 0;
    g_store.configure(f);
    g_reply.configure(g_cfg.replyMode);

    const uint64_t icon = iconSetting();
    if (icon != g_icon) {
        g_icon = icon;
        if (!phoneAppAdd(appId(), g_icon))
            showNotification("GTAndroid Link: this game build can't add a phone app");
    }

    if (g_itemPopups >= 0) menuItemSet(g_page, g_itemPopups, g_cfg.popups ? 1 : 0);
    if (g_itemOpenPhone >= 0) menuItemSet(g_page, g_itemOpenPhone, g_cfg.openPhone ? 1 : 0);
    if (g_itemReply >= 0) menuItemSet(g_page, g_itemReply, g_cfg.replyMode);
    if (g_itemSource >= 0) menuItemSet(g_page, g_itemSource, g_cfg.source);
    if (g_itemBadge >= 0) menuItemSet(g_page, g_itemBadge, g_cfg.badge ? 1 : 0);
    g_lastUnread = g_store.unread();
    phoneAppBadge(appId(), g_cfg.badge && g_lastUnread > 0 ? TRUE : FALSE);
}

void cbMarkRead(int, int, int, void*) {
    const bool changed = g_store.markAllRead();
    if (changed) refreshBadge();
    g_ui.status = changed ? "All read" : "No unread notifications";
    g_ui.statusUntil = vs::nowSec() + 3;
    g_ui.touch();
}

void cbTest(int, int, int, void*) {
    g_store.addTest();
    g_ui.touch();
}

void cbTestCard(int, int, int, void*) {
    vs::Notif n;
    n.app = "Test";
    n.title = "Brian";
    n.body = "The boat is ready. This is the game's own text-message card.";
    n.created = vs::nowSec();
    const int layer = vs::buildCardLayer(g_store, n, 0);
    const int id = hudTextCard("GTAndroid Link", "Brian: The boat is ready.", kStockPicture, 10.0f,
                               layer);
    if (!id) {
        if (layer) layerFree(layer);
        showNotification("GTAndroid Link: this build can't show the text-message card");
        return;
    }
    Card c;
    c.notif = n;
    c.id = id;
    c.layer = layer;
    c.sender = "GTAndroid Link";
    c.text = "Brian: The boat is ready.";
    g_cards.insert(g_cards.begin(), c);
}

void cbPopups(int, int, int value, void*) { setPopups(value != 0); }

void cbOpenPhone(int, int, int value, void*) { setOpenPhone(value != 0); }

void cbReplyMode(int, int, int value, void*) { setReplyMode(value); }

void cbSource(int, int, int value, void*) { setSource(value); }

void cbBadge(int, int, int value, void*) { setBadge(value != 0); }

void cbStatus(int, int, int, void*) {
    const vs::LinkStatus st = g_store.status();
    const int id = hudTextCard("GTAndroid Link", st.detail.c_str(), 0, 6.0f, 0);
    if (!id) showNotification(st.detail.c_str());
    vlog("status: " + st.detail);
}

DWORD WINAPI pollThread(void*) {
    while (g_run) {
        g_pollBusy.store(true);
        g_store.poll();
        g_pollBusy.store(false);
        g_polls.fetch_add(1);
        if (!g_run) break;
        const DWORD interval = (DWORD)g_pollMs.load();
        if (g_pollWake) WaitForSingleObject(g_pollWake, interval);
        else Sleep(interval);
    }
    return 0;
}

// ---- the text-message cards ------------------------------------------------

void freeCard(std::vector<Card>::iterator it) {
    if (it->layer) layerFree(it->layer);
    g_cards.erase(it);
}

void placeCards() {
    // The queue: the newest card is the one the game keeps up.
    for (const auto& n : g_store.takePopups()) {
        if (!g_cfg.popups) continue;
        Card c;
        c.notif = n;
        c.sender = vs::utf8Prefix(vs::singleLine(n.app.empty() ? "Notification" : n.app), 255);
        std::string text = vs::singleLine(n.title);
        if (!n.body.empty()) text += text.empty() ? n.body : ": " + vs::singleLine(n.body);
        c.text = vs::utf8Prefix(text, 255);
        if (c.text.empty()) continue;
        g_cards.insert(g_cards.begin(), c);
        vlog("notification: " + c.sender + " - " + c.text);
    }
    while (g_cards.size() > 3) {
        // Keep the notification page alive for as long as it is on the phone.
        const auto oldest = std::find_if(g_cards.rbegin(), g_cards.rend(),
                                         [](const Card& c) { return c.id != g_cardOnPhone; });
        if (oldest == g_cards.rend()) break;
        freeCard(oldest.base() - 1);
    }

    for (size_t i = 0; i < g_cards.size();) {
        Card& c = g_cards[i];
        if (c.id > 0) {
            // The card is up: gone already? Then its page goes too.
            const int state = hudTextCardStatus(c.id);
            if (state == 6 && c.id != g_cardOnPhone) {
                freeCard(g_cards.begin() + (long)i);
                continue;
            }
            ++i;
            continue;
        }
        if (c.tries >= 8) {
            // The game will not take the card (the HUD may not be ready for
            // it); the corner message says it arrived anyway.
            vlog("the game refused the text-message card, using the corner message");
            showNotification((c.sender + ": " + c.text).c_str());
            freeCard(g_cards.begin() + (long)i);
            continue;
        }
        ++c.tries;
        // The page is the whole conversation, as the app shows it.
        if (!c.layer) c.layer = vs::buildCardLayer(g_store, c.notif, 0);
        c.id = hudTextCard(c.sender.c_str(), c.text.c_str(), kStockPicture, 10.0f, c.layer);
        if (c.id > 0 && g_cfg.openPhone) {
            // Like one of the game's own texts: the phone comes up in the
            // player's hand with the message on it (general open_phone=0 off).
            vlog("card " + std::to_string(c.id) + " is up; opening the phone");
            for (int f = 0; f < 3; ++f) {
                PAD::SET_CONTROL_VALUE_NEXT_FRAME(0, vs::joaat("INPUT_PHONE"), 1.0f);
                WAIT(0);
            }
        }
        ++i;
    }
}

void scriptMain() {
    vs::nameThisThread("the phone app");
    vs::setStage("starting: reading the settings and adding the tile");
    vlog("GTAndroid Link " GTAL_VERSION " starting");
    loadConfig();  // adds the tile with the configured icon

    vs::setStage("starting: the phone events and the ViceMenu page");
    eventSubscribe(g_module, "phone_select", onPhoneSelect, nullptr);
    eventSubscribe(g_module, "phone_card", onPhoneCard, nullptr);
    phoneFocusedApp();  // starts looking at the phone
    phoneScreenOpen();

    g_page = menuPageAdd(g_module, "GTAndroid Link");
    if (g_page > 0) {
        addItem(g_page, VH_ITEM_INFO, "Open the phone and choose GTAndroid Link", nullptr, 0, nullptr);
        addItem(g_page, VH_ITEM_ACTION, "Status", nullptr, 0, cbStatus);
        addItem(g_page, VH_ITEM_ACTION, "Mark all read", nullptr, 0, cbMarkRead);
        addItem(g_page, VH_ITEM_ACTION, "Test text-message card", nullptr, 0, cbTestCard);
        addItem(g_page, VH_ITEM_ACTION, "Test notification", nullptr, 0, cbTest);

        VhMenuItem it{};

        it.size = sizeof(VhMenuItem);
        it.kind = VH_ITEM_TOGGLE;
        it.label = "Notification cards";
        it.value = g_cfg.popups ? 1 : 0;
        it.callback = cbPopups;
        g_itemPopups = menuItemAdd(g_page, &it);

        it = VhMenuItem{};
        it.size = sizeof(VhMenuItem);
        it.kind = VH_ITEM_TOGGLE;
        it.label = "Open the phone for a card";
        it.value = g_cfg.openPhone ? 1 : 0;
        it.callback = cbOpenPhone;
        g_itemOpenPhone = menuItemAdd(g_page, &it);

        it = VhMenuItem{};
        it.size = sizeof(VhMenuItem);
        it.kind = VH_ITEM_CHOICE;
        it.label = "Reply mode";
        it.options = "Auto\nToast only\nClipboard only\nOff";
        it.value = g_cfg.replyMode;
        it.callback = cbReplyMode;
        g_itemReply = menuItemAdd(g_page, &it);

        it = VhMenuItem{};
        it.size = sizeof(VhMenuItem);
        it.kind = VH_ITEM_CHOICE;
        it.label = "Notifications from";
        it.options = "Social apps only\nAll phone apps\nAll Windows toasts";
        it.value = g_cfg.source;
        it.callback = cbSource;
        g_itemSource = menuItemAdd(g_page, &it);

        it = VhMenuItem{};
        it.size = sizeof(VhMenuItem);
        it.kind = VH_ITEM_TOGGLE;
        it.label = "Red dot on the tile";
        it.value = g_cfg.badge ? 1 : 0;
        it.callback = cbBadge;
        g_itemBadge = menuItemAdd(g_page, &it);
    }

    const int nameLayer = vs::buildNameLayer();
    int screenLayer = 0;
    uint64_t recorded = 0;
    uint64_t shownVersion = 0;
    uint64_t observedStoreVersion = g_store.version();
    uint64_t cardVersion = observedStoreVersion;
    int recordedCaret = -1;
    int shown = 0;

    g_pollWake = CreateEventW(nullptr, FALSE, FALSE, nullptr);  // auto-reset: manual refresh wakes the worker
    if (!g_pollWake) vlog("could not create the poll wake event; refresh will wait for the next interval");
    g_pollThread = CreateThread(nullptr, 0, pollThread, nullptr, 0, nullptr);

    int lastVersion = configVersion();
    for (;;) {
        vs::setStage("waiting for the settings file to change");
        const int version = configVersion();
        if (version != lastVersion) {
            lastVersion = version;
            loadConfig();
        }

        // Store changes happen on the polling worker. Redraw even when the
        // unread count stays the same, such as a refresh that replaces/removes
        // an item without changing the badge count.
        const uint64_t storeVersion = g_store.version();
        if (storeVersion != observedStoreVersion) {
            observedStoreVersion = storeVersion;
            g_ui.touch();
        }

        vs::setStage("placing the game's own text-message cards");
        placeCards();
        if (g_refreshPending) {
            if (g_polls.load() > g_refreshAfterPolls) refreshDone();
            else if (vs::nowMs() - g_refreshAskedMs > 12000) {
                g_refreshPending = false;
                g_ui.status = "Refresh timed out";
                g_ui.statusUntil = vs::nowSec() + 4;
                g_ui.touch();
            }
        }
        // The phone is open on a card and more arrived: its page shows them.
        if (g_cardOnPhone && observedStoreVersion != cardVersion) {
            cardVersion = observedStoreVersion;
            for (auto& c : g_cards)
                if (c.id == g_cardOnPhone && c.layer) vs::buildCardLayer(g_store, c.notif, c.layer);
        }

        vs::setStage("updating the tile's red dot");
        const size_t unread = g_store.unread();
        if (unread != g_lastUnread) {
            g_lastUnread = unread;
            if (g_cfg.badge) phoneAppBadge(appId(), unread > 0 ? TRUE : FALSE);
            else phoneAppBadge(appId(), FALSE);
            g_ui.touch();
        }

        vs::ReplyResult r;
        if (g_reply.take(r)) {
            switch (r.kind) {
                case vs::ReplyResult::Sent:
                    g_ui.status = "Sent";
                    if (g_pendingReply) g_store.markReplied(g_pendingReply);
                    break;
                case vs::ReplyResult::Copied:
                    g_ui.status = "Copied to the clipboard";
                    break;
                case vs::ReplyResult::Off:
                    g_ui.status = "Reply is off";
                    break;
                default:
                    g_ui.status = r.detail;
                    break;
            }
            g_pendingReply = 0;
            g_ui.statusUntil = vs::nowSec() + 5;
            g_ui.touch();
        }
        if (!g_ui.status.empty() && vs::nowSec() > g_ui.statusUntil) {
            g_ui.status.clear();
            g_ui.touch();
        }

        const vs::LinkStatus st = g_store.status();
        if (g_store.ready() &&
            (st.state != g_lastState ||
             (st.state != vs::LinkState::Connected && vs::nowMs() - g_lastStatusLog > 60000))) {
            g_lastState = st.state;
            g_lastStatusLog = vs::nowMs();
            vlog("status: " + st.detail);
        }

        const uint32_t focusedApp = phoneFocusedApp();
        static uint32_t previousFocusedApp = 0;
        if (focusedApp != previousFocusedApp) {
            previousFocusedApp = focusedApp;
            if (focusedApp != appId()) g_selected = false;
        }
        const bool focus = focusedApp == appId() && phoneScreenOpen();
        vs::setStage("asking the phone what it is showing");
        if (!focus) {
            g_selected = false;
            if (g_ui.composer) closeComposer();
            if (g_ui.settings) closeSettings();
            if (g_cardOnPhone) {
                // The phone closed: the page of the card it was showing goes.
                for (size_t i = 0; i < g_cards.size();)
                    if (g_cards[i].id == g_cardOnPhone)
                        freeCard(g_cards.begin() + (long)i);
                    else
                        ++i;
                g_cardOnPhone = 0;
            }
        }
        // The app takes the input while it is up, and for as long as the button
        // that closed it is still down (closeApp).
        bool takeInput = focus && g_selected;
        if (g_holdUntilRelease) {
            VhPad held{};
            const BOOL haveHeld = getPadState(&held);
            const WORD down = haveHeld ? (WORD)(held.buttons & kPadHoldMask) : 0;
            if (!down && !keyIsDown(VK_BACK) && !keyIsDown(VK_ESCAPE) && !keyIsDown(VK_SPACE))
                g_holdUntilRelease = false;
            else takeInput = true;
        }
        const bool wasActive = g_screenActive;
        g_screenActive = focus && g_selected;
        if (g_screenActive && !wasActive) g_activeSinceMs = vs::nowMs();
        if (g_ui.settings && !g_screenActive) {
            // The phone went away while the sheet was open.
            closeSettings();
        }
        if (takeInput && !g_owner)
            g_owner = inputOwnerPush(g_module, "GTAndroidLink",
                                     VH_BLOCK_KEYBOARD | VH_BLOCK_MOUSE | VH_BLOCK_PAD_NAV);
        if (!takeInput && g_owner) {
            inputOwnerPop(g_owner);
            g_owner = 0;
        }

        // The pad: read it on the script thread, keep it from the game while
        // the app is up, and act on the buttons that went down this frame.
        VhPad pad{};
        vs::setStage("reading the pad");
        const BOOL havePad = getPadState(&pad);
        g_padKind = havePad ? getPadKind() : 0;
        g_ui.padKind = g_padKind;
        if (takeInput) {
            holdGamePad(g_module, "GTAndroidLink", kPadHoldMask);
            if (havePad) {
                // The press that chose the tile is not a press inside the app.
                const WORD pressed =
                    (g_screenActive && !wasActive) ? 0 : (WORD)(pad.buttons & ~g_padPrev);
                if (pressed) {
                    g_lastInputPad = true;
                    handlePad(pressed);
                }
            }
        }
        g_padPrev = havePad ? pad.buttons : 0;

        // The mouse: the wheel scrolls, the left button confirms, the right
        // one goes back, as the game's own apps take it.
        VhMouse mouse{};
        mouse.size = sizeof(VhMouse);
        vs::setStage("reading the mouse");
        if (getMouseState(&mouse)) {
            const int wheel = mouse.wheel - g_mouseWheelPrev;
            g_mouseWheelPrev = mouse.wheel;
            const uint32_t pressed = mouse.buttons & ~g_mousePrev;
            g_mousePrev = mouse.buttons;
            if (g_screenActive) {
                if (g_ui.settings) {
                    if (wheel > 0) handleSettingsKey(VK_UP);
                    else if (wheel < 0) handleSettingsKey(VK_DOWN);
                    if ((pressed & 1) && mouse.inside &&
                        mouse.x >= 0.036f && mouse.x <= 0.964f) {
                        constexpr float kSettingsTop = 0.150f;
                        constexpr float kSettingsStep = 0.108f;
                        constexpr float kSettingsHeight = 0.096f;
                        if (mouse.y >= kSettingsTop &&
                            mouse.y < kSettingsTop + kSettingsStep * kSettingRows) {
                            const int row = (int)((mouse.y - kSettingsTop) / kSettingsStep);
                            const float rowTop = kSettingsTop + row * kSettingsStep;
                            // The visual rows are shorter than their pitch. Ignore
                            // the gaps so a click between rows cannot trigger one.
                            if (row >= 0 && row < kSettingRows &&
                                mouse.y < rowTop + kSettingsHeight) {
                                g_ui.setRow = row;
                                g_ui.touch();
                                activateSetting(row);
                            }
                        }
                    }
                } else {
                    if (wheel > 0) moveSelection(-1);
                    else if (wheel < 0) moveSelection(1);
                    if ((pressed & 1) && mouse.inside) {
                        // A click acts on what is under it, not on whatever the
                        // selection happened to be: pick the tab or the row at
                        // the pointer first, then confirm it the usual way.
                        constexpr float kTabY = 0.140f;
                        constexpr float kTabH = 0.062f;
                        constexpr float kListTop = 0.218f;
                        constexpr float kRowPitch = 0.152f;  // as ui.cpp draws them
                        constexpr float kRowH = 0.146f;
                        constexpr int kRows = 4;
                        constexpr int kTabs = 4;
                        const float gap = 0.014f;
                        bool acted = false;
                        if (mouse.y >= kTabY && mouse.y < kTabY + kTabH &&
                            mouse.x >= 0.062f && mouse.x <= 0.930f) {
                            const float tabW =
                                (0.930f - 0.062f - gap * (float)(kTabs - 1)) / (float)kTabs;
                            const int tab = (int)((mouse.x - 0.062f) / (tabW + gap));
                            if (tab >= 0 && tab < kTabs) {
                                g_ui.tab = tab;
                                g_ui.selected = 0;
                                g_ui.scroll = 0;
                                g_ui.touch();
                                acted = true;
                            }
                        }
                        if (!acted && mouse.y >= kListTop &&
                            mouse.y < kListTop + (float)(kRows - 1) * kRowPitch + kRowH) {
                            const int row = (int)((mouse.y - kListTop) / kRowPitch);
                            const float rowTop = kListTop + (float)row * kRowPitch;
                            if (row >= 0 && row < kRows && mouse.y < rowTop + kRowH) {
                                const int count = (int)vs::visibleItems(g_store, g_ui.tab).size();
                                const int index = g_ui.scroll + row;
                                if (index < count) {
                                    g_ui.selected = index;
                                    vs::ensureVisible(g_ui, count);
                                    g_ui.touch();
                                    acted = true;
                                }
                            }
                        }
                        handleKey(VK_RETURN);   // click: confirm
                    }
                }
                if (pressed & 2) handleKey(VK_BACK);  // right click: back
            }
        }

        // The mirrors the settings sheet shows.
        g_ui.popups = g_cfg.popups;
        g_ui.badge = g_cfg.badge;
        g_ui.openPhone = g_cfg.openPhone;
        g_ui.source = g_cfg.source;
        g_ui.replyMode = g_cfg.replyMode;

        int staleLayer = 0;
        vs::setStage("building the phone screen");
        if (g_screenActive) {
            const int caret = (int)((vs::nowMs() / 400) % 2);
            if (recorded != g_ui.version || recordedCaret != caret) {
                const int nl = vs::buildScreenLayer(g_store, g_ui, caret);
                if (nl >= 0) {
                    staleLayer = screenLayer;
                    screenLayer = nl;
                    recorded = g_ui.version;
                    recordedCaret = caret;
                }
            }
        }

        int show = 0;
        vs::setStage("showing the phone screen");
        if (focus && g_selected && screenLayer && !g_cardOnPhone) show = screenLayer;
        else if (focus && !g_selected && nameLayer && !g_cardOnPhone) show = nameLayer;
        // hudTextCard temporarily owns this plugin's phone layer. Calling
        // phoneScreenShow(0) here would also tear down the notification page.
        // Leave the layer alone; ViceHook restores the layer that was there
        // before the card when the player selects an item or closes the phone.
        if (!g_cardOnPhone &&
            (show != shown || (show == screenLayer && show && shownVersion != recorded))) {
            phoneScreenShow(show);
            shown = show;
            shownVersion = recorded;
        }
        if (staleLayer && staleLayer != show) layerFree(staleLayer);

        WAIT(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        // Where this plugin's own code lies, so a crash note can say how far
        // into the plugin a fault was.
        const IMAGE_DOS_HEADER* dos = (const IMAGE_DOS_HEADER*)module;
        const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)((const BYTE*)module + dos->e_lfanew);
        g_moduleBase = (uintptr_t)module;
        g_moduleSize = nt->OptionalHeader.SizeOfImage;
        g_crashHandler = AddVectoredExceptionHandler(1, crashNote);
        scriptRegister(module, scriptMain);
        keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        g_run = false;
        if (g_pollWake) SetEvent(g_pollWake);
        if (g_pollThread) {
            WaitForSingleObject(g_pollThread, 5000);
            CloseHandle(g_pollThread);
            g_pollThread = nullptr;
        }
        if (g_pollWake) {
            CloseHandle(g_pollWake);
            g_pollWake = nullptr;
        }
        g_reply.stop();
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
        if (g_crashHandler) {
            RemoveVectoredExceptionHandler(g_crashHandler);
            g_crashHandler = nullptr;
        }
    }
    return TRUE;
}
