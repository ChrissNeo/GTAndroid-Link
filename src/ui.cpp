#include "ui.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "main.h"
#include "util.hpp"

namespace vs {

namespace {

constexpr uint32_t kBg = 0x0A0E14FF;
constexpr uint32_t kBgTop = 0x101826FF;
constexpr uint32_t kCard = 0x161D28FF;
constexpr uint32_t kCardSelected = 0x1F2B3AFF;
constexpr uint32_t kText = 0xF4F7FAFF;
constexpr uint32_t kDim = 0x8E9AAAFF;
constexpr uint32_t kFaint = 0x5A6577FF;
constexpr uint32_t kGreen = 0x2ED573FF;
constexpr uint32_t kPink = 0xE1306CFF;
constexpr uint32_t kBlue = 0x3DA9FCFF;
constexpr uint32_t kGrey = 0x97A2B3FF;
constexpr uint32_t kAmber = 0xF5B942FF;
constexpr uint32_t kRed = 0xFF5C5CFF;
constexpr uint32_t kBarOff = 0x2A3441FF;
constexpr uint32_t kAccent = 0x2ED573FF;

constexpr float kListTop = 0.172f;
constexpr float kListBottom = 0.788f;
constexpr float kRowH = 0.104f;
constexpr int kRows = 5;

const char* const kKbLetters[3] = {"abcdefghij", "klmnopqrst", "uvwxyz"};
const char* const kKbActions[4] = {"space", "backspace", "send", "close"};

uint32_t appColor(const std::string& app) {
    if (app == "WhatsApp") return kGreen;
    if (app == "Instagram") return kPink;
    if (app == "Telegram") return kBlue;
    if (app == "Test") return kAmber;
    return kGrey;
}

void text(const std::string& s, float x, float y, float size, uint32_t color, int align = 0,
          int font = 0) {
    drawTextFont(s.c_str(), x, y, size, color, align, font);
}

// A rounded box: the body with the corners cut by two side boxes, the three
// never overlapping (they would blend twice).
void rounded(float x, float y, float w, float h, uint32_t rgba, float r) {
    if (r <= 0.0f || r * 2.0f >= h) {
        drawRect(x, y, w, h, rgba);
        return;
    }
    drawRect(x + r, y, w - 2.0f * r, h, rgba);
    const float c = r * 0.6f;
    drawRect(x, y + c, r, h - 2.0f * c, rgba);
    drawRect(x + w - r, y + c, r, h - 2.0f * c, rgba);
}

void card(float y, bool selected) {
    rounded(0.042f, y, 0.916f, kRowH - 0.008f, selected ? kCardSelected : kCard, 0.014f);
}

const char* stateLabel(LinkState state) {
    switch (state) {
        case LinkState::Connected: return "Connected";
        case LinkState::NoPhone: return "No phone";
        default: return "No Windows link";
    }
}

uint32_t stateColor(LinkState state) {
    switch (state) {
        case LinkState::Connected: return kGreen;
        case LinkState::NoPhone: return kAmber;
        default: return kRed;
    }
}

void drawSignal(LinkState state, float xRight, float base) {
    const uint32_t on = stateColor(state);
    const int lit = state == LinkState::Connected ? 4 : state == LinkState::NoPhone ? 2 : 1;
    for (int i = 0; i < 4; ++i) {
        const float h = 0.010f + (float)i * 0.007f;
        drawRect(xRight + (float)i * 0.013f, base - h, 0.009f, h, i < lit ? on : kBarOff);
    }
}

const char* sourceName(int source) {
    switch (source) {
        case 0: return "Phone Link only";
        case 2: return "All Windows toasts";
        default: return "Phone Link + apps";
    }
}

const char* replyName(int mode) {
    switch (mode) {
        case 1: return "Toast only";
        case 2: return "Clipboard only";
        case 3: return "Off";
        default: return "Auto";
    }
}

void drawKeyboard(const UiState& ui) {
    rounded(0.026f, 0.686f, 0.948f, 0.226f, 0x0D1420F2, 0.018f);

    constexpr float cw = 0.086f, ch = 0.044f, gap = 0.008f;
    for (int row = 0; row < 3; ++row) {
        const int n = kbRowCols(row);
        const float total = (float)n * cw + (float)(n - 1) * gap;
        const float x0 = 0.5f - total / 2.0f;
        const float y = 0.700f + (float)row * 0.052f;
        for (int i = 0; i < n; ++i) {
            const float x = x0 + (float)i * (cw + gap);
            const bool focus = row == ui.kbRow && i == ui.kbCol;
            rounded(x, y, cw, ch, focus ? 0x1E5A3CFF : 0x1A2432FF, 0.009f);
            const std::string key(1, kKbLetters[row][i]);
            text(key, x + cw / 2.0f, y + 0.011f, 0.020f, focus ? 0xFFFFFFFF : kDim, 1);
        }
    }

    constexpr float aw = 0.205f, ag = 0.012f;
    const float ax = 0.5f - (4.0f * aw + 3.0f * ag) / 2.0f;
    for (int i = 0; i < 4; ++i) {
        const float x = ax + (float)i * (aw + ag);
        const bool focus = ui.kbRow == 3 && i == ui.kbCol;
        rounded(x, 0.856f, aw, ch, focus ? 0x1E5A3CFF : 0x1A2432FF, 0.009f);
        text(kKbActions[i], x + aw / 2.0f, 0.866f, 0.016f, focus ? 0xFFFFFFFF : kDim, 1);
    }
}

}  // namespace

int tabRowsVisible() { return kRows; }

const wchar_t* tabName(int tab) {
    switch (tab) {
        case 1: return L"WhatsApp";
        case 2: return L"Instagram";
        case 3: return L"Other";
        default: return L"All";
    }
}

int kbRowCount() { return 4; }

int kbRowCols(int row) {
    if (row < 3) return (int)strlen(kKbLetters[row]);
    return 4;
}

std::string kbKey(int row, int col) {
    if (row < 3) return std::string(1, kKbLetters[row][col]);
    return kKbActions[col];
}

std::vector<Notif> visibleItems(const Store& store, int tab) {
    std::vector<Notif> out;
    for (const auto& n : store.snapshot()) {
        if (tab == 1 && n.app != "WhatsApp") continue;
        if (tab == 2 && n.app != "Instagram") continue;
        if (tab == 3 && (n.app == "WhatsApp" || n.app == "Instagram")) continue;
        out.push_back(n);
    }
    return out;
}

void ensureVisible(UiState& ui, int count) {
    if (count <= 0) return;
    if (ui.selected >= count) ui.selected = count - 1;
    if (ui.selected < 0) ui.selected = 0;
    if (ui.selected < ui.scroll) ui.scroll = ui.selected;
    if (ui.selected >= ui.scroll + kRows) ui.scroll = ui.selected - kRows + 1;
    if (ui.scroll < 0) ui.scroll = 0;
    if (count <= kRows) ui.scroll = 0;
    if (ui.scroll > count - kRows && count > kRows) ui.scroll = count - kRows;
    if (ui.scroll < 0) ui.scroll = 0;
}

int buildNameLayer() {
    const int layer = layerBegin(0);
    if (layer < 0) return -1;
    const float w = 0.12f + 0.027f * 14.0f;
    const float x = 0.5f - w / 2.0f;
    drawRect(x + 0.02f, 0.850f, w - 0.04f, 0.055f, 0x2A5CAADC);
    drawRect(x, 0.862f, 0.02f, 0.031f, 0x2A5CAADC);
    drawRect(x + w - 0.02f, 0.862f, 0.02f, 0.031f, 0x2A5CAADC);
    drawText("GTAndroid Link", 0.5f, 0.864f, 0.025f, 0xFFFFFFFF, 1);
    layerEnd();
    return layer;
}

int buildCardLayer(const Notif& n) {
    const int layer = layerBegin(0);
    if (layer < 0) return -1;
    const uint32_t accent = appColor(n.app);

    drawGradient(0.0f, 0.0f, 1.0f, 1.0f, kBgTop, kBg, 0, 0.0f, 0.0f);
    drawRect(0.0f, 0.0f, 1.0f, 0.008f, accent);

    text(n.app, 0.075f, 0.075f, 0.030f, accent, 0, 2);
    text("GTAndroid Link", 0.925f, 0.085f, 0.017f, kFaint, 2);

    drawRect(0.075f, 0.150f, 0.850f, 0.002f, 0xFFFFFF10);

    const std::string sender = truncateToWidth(n.title.empty() ? n.app : n.title, 0.82f, 0.055f, 2);
    text(sender, 0.075f, 0.185f, 0.055f, kText, 0, 2);

    // The message, wrapped to the width a line at a time.
    float y = 0.290f;
    int lines = 0;
    std::vector<std::string> words;
    {
        size_t pos = 0;
        std::string rest = n.body;
        while (pos < rest.size()) {
            const size_t sp = rest.find(' ', pos);
            const std::string word = rest.substr(pos, sp == std::string::npos ? sp : sp - pos);
            if (!word.empty()) words.push_back(word);
            if (sp == std::string::npos) break;
            pos = sp + 1;
        }
    }
    std::string cur;
    for (const auto& word : words) {
        const std::string tryCur = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && getTextWidth(tryCur.c_str(), 0.032f) > 0.85f) {
            text(cur, 0.075f, y, 0.032f, kDim);
            y += 0.048f;
            if (++lines >= 8) { cur.clear(); break; }
            cur = word;
        } else if (getTextWidth(tryCur.c_str(), 0.032f) > 0.85f) {
            cur = truncateToWidth(word, 0.85f, 0.032f, 0);
        } else {
            cur = tryCur;
        }
    }
    if (!cur.empty() && lines < 9) text(cur, 0.075f, y, 0.032f, kDim);

    const std::string when = n.created > 0 ? relativeText(n.created) : std::string();
    if (!when.empty()) text(when, 0.075f, 0.870f, 0.022f, kFaint);
    text("Press the phone key to put it away", 0.925f, 0.870f, 0.020f, kFaint, 2);

    layerEnd();
    return layer;
}

int buildScreenLayer(const Store& store, UiState& ui, int caretPhase) {
    const int layer = layerBegin(0);
    if (layer < 0) return -1;

    drawGradient(0.0f, 0.0f, 1.0f, 1.0f, kBgTop, kBg, 0, 0.0f, 0.0f);
    drawRect(0.0f, 0.0f, 1.0f, 0.006f, kAccent);

    // Header: the app name, and the link status on the right.
    text("GTAndroid Link", 0.048f, 0.024f, 0.042f, kText, 0, 2);
    const LinkStatus link = store.status();
    const uint32_t stateCol = stateColor(link.state);
    text(stateLabel(link.state), 0.928f, 0.034f, 0.017f, stateCol, 2);
    drawRect(0.848f, 0.037f, 0.009f, 0.009f, stateCol);  // the coloured dot
    drawSignal(link.state, 0.862f, 0.072f);
    if (link.state != LinkState::Connected) {
        const std::string detail = truncateToWidth(link.detail, 0.75f, 0.014f, 0);
        if (!detail.empty()) text(detail, 0.048f, 0.070f, 0.014f, kRed);
    }

    // Tabs.
    const float tabW = 0.220f;
    const float tabY = 0.104f;
    for (int i = 0; i < 4; ++i) {
        const float x = 0.042f + i * (tabW + 0.008f);
        const bool on = i == ui.tab;
        rounded(x, tabY, tabW, 0.042f, on ? 0x1C5238FF : 0x131B27FF, 0.012f);
        std::string name = wideToUtf8(tabName(i));
        text(name, x + tabW / 2.0f, tabY + 0.012f, 0.018f, on ? 0xFFFFFFFF : kDim, 1);
    }

    // List.
    const std::vector<Notif> items = visibleItems(store, ui.tab);
    const int count = (int)items.size();
    clipBegin(0.0f, kListTop, 1.0f, kListBottom - kListTop);
    if (items.empty()) {
        if (!store.ready()) {
            text("Waiting for Windows notifications", 0.5f, 0.400f, 0.028f, kText, 1, 2);
            text("The status line above says why", 0.5f, 0.452f, 0.018f, kDim, 1);
            text("GTAndroidLink.log has the details", 0.5f, 0.482f, 0.018f, kDim, 1);
        } else {
            text("No notifications yet", 0.5f, 0.410f, 0.030f, kText, 1, 2);
            text("Link your phone in Phone Link and let it", 0.5f, 0.462f, 0.018f, kDim, 1);
            text("show notification banners. They land here.", 0.5f, 0.492f, 0.018f, kDim, 1);
        }
    }
    for (int i = 0; i < count; ++i) {
        const int row = i - ui.scroll;
        if (row < -1 || row > kRows) continue;
        const float y = kListTop + row * kRowH + 0.004f;
        const bool sel = i == ui.selected;
        const Notif& n = items[i];
        const uint32_t accent = appColor(n.app);
        card(y, sel);

        if (sel || n.unread) drawRect(0.052f, y + 0.012f, 0.004f, kRowH - 0.032f, accent);

        // The category and the time.
        const std::string cat = truncateToWidth(n.app, 0.40f, 0.014f, 0);
        text(cat, 0.064f, y + 0.009f, 0.014f, accent, 0, 2);
        const std::string when = n.created > 0 ? relativeText(n.created) : std::string();
        if (!when.empty()) text(when, 0.938f, y + 0.010f, 0.014f, kFaint, 2);
        if (n.unread) drawRect(0.900f, y + 0.011f, 0.010f, 0.010f, accent);

        // The sender, then the message.
        const std::string sender = truncateToWidth(n.title, 0.62f, 0.024f, 2);
        text(sender, 0.064f, y + 0.030f, 0.024f, kText, 0, 2);
        const std::string body = truncateToWidth(n.body, 0.86f, 0.017f, 0);
        if (!body.empty()) text(body, 0.064f, y + 0.061f, 0.017f, kDim);
        if (n.replied) text("replied", 0.938f, y + 0.062f, 0.013f, kGreen, 2);
    }
    clipEnd();

    // The scroll bar, when the list is longer than the screen.
    if (count > kRows) {
        const float trackTop = kListTop + 0.004f;
        const float trackH = kListBottom - kListTop - 0.008f;
        drawRect(0.970f, trackTop, 0.006f, trackH, 0xFFFFFF0C);
        const float knobH = trackH * (float)kRows / (float)count;
        const float knobY = trackTop + (float)ui.scroll / (float)(count - kRows) *
                                             (trackH - knobH);
        drawRect(0.970f, knobY, 0.006f, knobH, 0xFFFFFF30);
    }

    // Composer, with the on-screen keyboard when a pad opened it.
    if (ui.composer) {
        std::string replyLabel = "Reply";
        for (const auto& n : items) {
            if (n.id == ui.replyTo) {
                replyLabel = "Reply to " + truncateToWidth(n.title, 0.42f, 0.015f, 2);
                break;
            }
        }
        if (ui.padKb) {
            rounded(0.026f, 0.636f, 0.948f, 0.048f, 0x101826F2, 0.010f);
            text(replyLabel, 0.042f, 0.648f, 0.016f, kDim);
            const std::string shown = truncateToWidth(ui.draft, 0.83f, 0.022f, 0);
            text(shown, 0.042f, 0.668f, 0.022f, kText, 0, 2);
            const float tw = getTextWidth(shown.c_str(), 0.022f);
            if (caretPhase == 0) drawRect(0.042f + tw + 0.004f, 0.670f, 0.002f, 0.024f, 0xFFFFFFFF);
            drawKeyboard(ui);
        } else {
            rounded(0.026f, 0.796f, 0.948f, 0.124f, 0x101826F2, 0.014f);
            text(replyLabel, 0.042f, 0.806f, 0.016f, kDim);
            const std::string shown = truncateToWidth(ui.draft, 0.83f, 0.024f, 0);
            text(shown, 0.042f, 0.830f, 0.024f, kText, 0, 2);
            const float tw = getTextWidth(shown.c_str(), 0.024f);
            if (caretPhase == 0) drawRect(0.042f + tw + 0.004f, 0.832f, 0.002f, 0.026f, 0xFFFFFFFF);
            text("Enter send   Esc cancel   Ctrl+V paste", 0.042f, 0.882f, 0.014f, kFaint);
        }
    }

    // The settings sheet.
    if (ui.settings) {
        drawRect(0.0f, 0.0f, 1.0f, 1.0f, 0x05070CD9);
        text("Settings", 0.048f, 0.036f, 0.042f, kText, 0, 2);
        drawRect(0.048f, 0.092f, 0.904f, 0.002f, 0xFFFFFF14);

        struct Row {
            const char* label;
            const char* value;
            bool action;
        };
        const Row rows[] = {
            {"Notification cards", ui.popups ? "On" : "Off", false},
            {"Open the phone for a card", ui.openPhone ? "On" : "Off", false},
            {"Red dot on the tile", ui.badge ? "On" : "Off", false},
            {"Notifications from", sourceName(ui.source), false},
            {"Reply mode", replyName(ui.replyMode), false},
            {"Mark all read", "", true},
            {"Read the database again", "", true},
        };
        constexpr int kRowN = 7;
        float y = 0.130f;
        for (int i = 0; i < kRowN; ++i) {
            const bool sel = i == ui.setRow;
            rounded(0.036f, y, 0.928f, 0.082f, sel ? 0x1C5238FF : kCard, 0.012f);
            text(rows[i].label, 0.056f, y + 0.026f, 0.022f, sel ? 0xFFFFFFFF : kText, 0, 2);
            if (rows[i].label[0] && rows[i].value && rows[i].value[0])
                text(rows[i].value, 0.944f, y + 0.028f, 0.020f, sel ? 0xFFFFFFFF : kDim, 2, 2);
            else
                text(">", 0.944f, y + 0.026f, 0.022f, kFaint, 2, 2);
            y += 0.094f;
        }

        text("Enter change    Esc close", 0.048f, 0.930f, 0.016f, kFaint);
    }

    // Unread pill, bottom left above the hints.
    const size_t unread = store.unread();
    if (unread > 0 && !ui.settings) {
        char label[48];
        snprintf(label, sizeof(label), "%u new", (unsigned)unread);
        const float w = 0.020f + (float)strlen(label) * 0.0115f;
        rounded(0.958f - w, 0.058f, w, 0.032f, 0x1B5E3FFF, 0.014f);
        text(label, 0.958f - w / 2.0f, 0.065f, 0.015f, 0xDFFFE9FF, 1);
    }

    // Status and hints.
    if (!ui.status.empty()) {
        uint32_t color = kDim;
        if (ui.status.find("Sent") != std::string::npos) color = kGreen;
        else if (ui.status.find("copied") != std::string::npos) color = kAmber;
        else if (ui.status.find("No reply") != std::string::npos) color = kAmber;
        else if (ui.status.find("Failed") != std::string::npos) color = kRed;
        text(ui.status, 0.048f, 0.912f, 0.016f, color);
    }

    if (!ui.settings) {
        if (ui.composer && ui.padKb) {
            text("D-pad move   A type   B backspace   Y space   X send", 0.048f, 0.940f, 0.014f,
                 kFaint);
        } else if (!ui.composer) {
            text("Up/Down select   Enter reply   M read   S settings   Esc back", 0.048f, 0.940f,
                 0.014f, kFaint);
            if (ui.padKind != 0) {
                if (ui.padKind == VH_PAD_PLAYSTATION)
                    text("Cross select   Circle back   Square read   Triangle refresh   R3 settings",
                         0.048f, 0.962f, 0.013f, kFaint);
                else
                    text("A select   B back   X read   Y refresh   R3 settings   LB/RB tabs",
                         0.048f, 0.962f, 0.013f, kFaint);
            }
        }
    }

    layerEnd();
    return layer;
}

}  // namespace vs
