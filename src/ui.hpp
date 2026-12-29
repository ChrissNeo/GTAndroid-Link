// The GTAndroid Link app on the in-game phone.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "notifications.hpp"

namespace vs {

struct UiState {
    int tab = 0;         // 0 all, 1 WhatsApp, 2 Instagram, 3 other
    int selected = 0;    // index into the visible list
    int scroll = 0;      // first visible row
    bool composer = false;
    std::string draft;
    int64_t replyTo = 0;
    std::string status;
    int64_t statusUntil = 0;
    uint64_t version = 1;

    // One notification opened as a thread of its own, with Enter.
    bool detail = false;
    int detailScroll = 0;

    // The settings sheet opened with S (or R3 on a pad).
    bool settings = false;
    int setRow = 0;

    // Mirrors of the settings, for the sheet to show.
    bool popups = true;
    bool badge = true;
    bool openPhone = true;
    int source = 1;
    int replyMode = 0;

    // The on-screen keyboard a pad uses to write a reply.
    bool padKb = false;
    int kbRow = 0;
    int kbCol = 0;
    int padKind = 0;  // 0 none, VH_PAD_XBOX, VH_PAD_PLAYSTATION, VH_PAD_OTHER

    void touch() { ++version; }
};

// The label under the tile on the phone's home screen.
int buildNameLayer();

// The app's screen, as a layer for phoneScreenShow. Returns -1 when the layer
// could not be made.
int buildScreenLayer(const Store& store, UiState& ui, int caretPhase);

// The page the phone shows when it is opened on a notification card: the whole
// conversation the notification belongs to, newest at the bottom. LAYER 0 makes
// a new layer; a layer's number records that one again.
int buildCardLayer(const Store& store, const Notif& n, int layer);

std::vector<Notif> visibleItems(const Store& store, int tab);
std::vector<Notif> conversationItems(const Store& store, const Notif& selected);
const wchar_t* tabName(int tab);
int tabRowsVisible();

// How many lines the message of one notification wraps to in the thread view.
int detailLineCount(const Notif& n);
void ensureVisible(UiState& ui, int count);

// The on-screen keyboard: three rows of letters and a row of actions.
int kbRowCount();
int kbRowCols(int row);
std::string kbKey(int row, int col);

}  // namespace vs
