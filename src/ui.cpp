#include "ui.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "main.h"
#include "util.hpp"

namespace vs {

namespace {

// The palette: a deep plum ground, glass panels and one hot accent, so the
// app sits in the same world as the game's own phone rather than looking like
// a desktop dialog. Surfaces are white at a low alpha over the gradient, which
// is why they still read as one material from the top of the screen to the
// bottom.
constexpr uint32_t kBg = 0x0B0710FF;
constexpr uint32_t kBgTop = 0x2A1236FF;
constexpr uint32_t kGlass = 0xFFFFFF0DFF;
constexpr uint32_t kGlassUnread = 0xFFFFFF17;
constexpr uint32_t kGlassSelected = 0xFFFFFF22;
constexpr uint32_t kHairline = 0xFFFFFF1A;
constexpr uint32_t kText = 0xFFFFFFFF;
constexpr uint32_t kDim = 0xC9C2D0FF;
constexpr uint32_t kFaint = 0x8C8394FF;
constexpr uint32_t kGreen = 0x2ED573FF;
constexpr uint32_t kPink = 0xC77DFFFF;
constexpr uint32_t kBlue = 0x3DA9FCFF;
constexpr uint32_t kGrey = 0xB9A7C9FF;
constexpr uint32_t kAmber = 0xFFB03AFF;
constexpr uint32_t kRed = 0xFF5C6CFF;
constexpr uint32_t kBarOff = 0xFFFFFF26;
constexpr uint32_t kAccent = 0xFF2E88FF;
constexpr uint32_t kTabOff = 0xFFFFFF10;
constexpr uint32_t kTabOn = 0xFF2E88FF;

// Kept as the names the rest of the file draws with.
constexpr uint32_t kCard = kGlass;
constexpr uint32_t kCardUnread = kGlassUnread;
constexpr uint32_t kCardSelected = kGlassSelected;

// The phone screen is 512 x 1024, and a text size of 0.03 is 30 pixels. Every
// number below is a fraction of that screen, so the layout is the same at any
// window size: a 0.045 margin is 23 pixels in from the edge, a row pitch of
// 0.1208 is one of five rows between the tabs and the hint bar.
constexpr float kMargin = 0.045f;
constexpr float kRight = 1.0f - kMargin;  // 0.955
constexpr float kListTop = 0.182f;
constexpr float kRowPitch = 0.1208f;
constexpr float kRowH = 0.1088f;
constexpr int kRows = 5;
constexpr float kListBottom = kListTop + (float)(kRows - 1) * kRowPitch + kRowH;

// The settings sheet. main.cpp hit-tests mouse clicks against these three, so
// they are shared as one set of numbers here and there.
constexpr float kSettingsTop = 0.130f;
constexpr float kSettingsStep = 0.094f;
constexpr float kSettingsHeight = 0.082f;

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

float widthOf(const std::string& s, float size, int font) {
    if (s.empty()) return 0.0f;
    return font == 0 ? getTextWidth(s.c_str(), size) : getTextWidthFont(s.c_str(), size, font);
}

// A filled box with rounded corners: one gradient call from a colour to
// itself, which is what RADIUS on drawGradient is for. A radius of half the
// height gives a pill.
void box(float x, float y, float w, float h, uint32_t rgba, float r) {
    if (w <= 0.0f || h <= 0.0f) return;
    if (r > h / 2.0f) r = h / 2.0f;
    if (r > w / 2.0f) r = w / 2.0f;
    drawGradient(x, y, w, h, rgba, rgba, 0, r, 0.0f);
}

// The same box, outlined instead of filled. LINE is drawn inside the box.
void outline(float x, float y, float w, float h, uint32_t rgba, float r, float line) {
    if (w <= 0.0f || h <= 0.0f || line <= 0.0f) return;
    if (r > h / 2.0f) r = h / 2.0f;
    if (r > w / 2.0f) r = w / 2.0f;
    drawGradient(x, y, w, h, rgba, rgba, 0, r, line);
}

// Draws a text as tall as SIZE in a box that starts at TOP and is H high,
// so the letters sit centred in their own line rather than against its top
// edge. drawText places the top of the text, not a baseline.
void textIn(const std::string& s, float x, float top, float h, float size, uint32_t color,
            int align = 0, int font = 0) {
    if (s.empty()) return;
    const float inner = h - size * 1.18f;
    text(s, x, top + (inner > 0.0f ? inner * 0.5f : 0.0f) + size * 0.06f, size, color, align,
         font);
}

// A right-aligned text that keeps a column of its own: returns the x its
// left edge landed on, so the caller can stop anything else there.
float textRight(const std::string& s, float right, float top, float h, float size, uint32_t color,
                int font = 0) {
    const float w = widthOf(s, size, font);
    textIn(s, right - w, top, h, size, color, 0, font);
    return right - w;
}

const char* stateLabel(LinkState state) {
    switch (state) {
        case LinkState::Connected: return "Connected";
        case LinkState::NoPhone: return "No phone";
        default: return "No link";
    }
}

uint32_t stateColor(LinkState state) {
    switch (state) {
        case LinkState::Connected: return kGreen;
        case LinkState::NoPhone: return kAmber;
        default: return kRed;
    }
}

// Four bars, lit by how good the link is. Drawn inside a strip of WIDTH that
// the caller has already kept clear, so it can never sit on a text.
void drawSignal(LinkState state, float x, float width, float bottom) {
    const uint32_t on = stateColor(state);
    const int lit = state == LinkState::Connected ? 4 : state == LinkState::NoPhone ? 2 : 1;
    const float gap = width * 0.12f;
    const float barW = (width - gap * 3.0f) / 4.0f;
    for (int i = 0; i < 4; ++i) {
        const float h = 0.008f + (float)i * 0.005f;
        drawRect(x + (float)i * (barW + gap), bottom - h, barW, h, i < lit ? on : kBarOff);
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

std::string plural(size_t n, const char* one, const char* many) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%u %s", (unsigned)n, n == 1 ? one : many);
    return std::string(buf);
}

// The on-screen keyboard a pad uses. The panel covers the lower part of the
// screen on purpose: the draft and the keys are what the player is looking
// at, and the list behind is already read.
void drawKeyboard(const UiState& ui) {
    constexpr float panelX = 0.030f;
    constexpr float panelW = 1.0f - 2.0f * panelX;
    constexpr float panelY = 0.700f;
    constexpr float panelH = 0.232f;
    box(panelX, panelY, panelW, panelH, 0x0D1420F2, 0.020f);

    constexpr float ch = 0.046f;
    constexpr float gap = 0.008f;
    const float inner = panelW - 0.024f;
    const float cw = (inner - 9.0f * gap) / 10.0f;  // ten letters in the widest row

    for (int row = 0; row < 3; ++row) {
        const int n = kbRowCols(row);
        const float total = (float)n * cw + (float)(n - 1) * gap;
        const float x0 = 0.5f - total / 2.0f;
        const float y = 0.712f + (float)row * 0.052f;
        for (int i = 0; i < n; ++i) {
            const float x = x0 + (float)i * (cw + gap);
            const bool focus = row == ui.kbRow && i == ui.kbCol;
            box(x, y, cw, ch, focus ? kTabOn : 0x1A2432FF, 0.010f);
            const std::string key(1, kKbLetters[row][i]);
            textIn(key, x + cw / 2.0f, y, ch, 0.020f, focus ? 0xFFFFFFFF : kDim, 1, 2);
        }
    }

    constexpr float aw = 0.212f;
    constexpr float ag = 0.012f;
    const float ax = 0.5f - (4.0f * aw + 3.0f * ag) / 2.0f;
    const float ay = 0.868f;
    for (int i = 0; i < 4; ++i) {
        const float x = ax + (float)i * (aw + ag);
        const bool focus = ui.kbRow == 3 && ui.kbCol == i;
        box(x, ay, aw, ch, focus ? kTabOn : 0x1A2432FF, 0.010f);
        textIn(kKbActions[i], x + aw / 2.0f, ay, ch, 0.015f, focus ? 0xFFFFFFFF : kDim, 1);
    }
}

// The header: the app's name on the left, and a status pill on the right that
// is measured before it is drawn, so the label, the dot and the bars never
// land on the name or on each other.
void drawHeader(const Store& store) {
    text("GTAndroid Link", kMargin, 0.028f, 0.036f, kText, 0, 2);

    const LinkStatus link = store.status();
    const std::string label = stateLabel(link.state);
    const uint32_t stateCol = stateColor(link.state);

    const float labelW = (std::min)(widthOf(label, 0.014f, 0), 0.170f);
    constexpr float pad = 0.012f;
    constexpr float dot = 0.009f;
    constexpr float signalW = 0.050f;
    const float chipW = pad + dot + 0.007f + labelW + 0.012f + signalW + pad;
    const float chipX = kRight - chipW;
    constexpr float chipY = 0.040f;
    constexpr float chipH = 0.044f;

    box(chipX, chipY, chipW, chipH, 0xFFFFFF10, chipH / 2.0f);
    drawRect(chipX + pad, chipY + (chipH - dot) / 2.0f, dot, dot, stateCol);
    const std::string shown = truncateToWidth(label, 0.170f, 0.014f, 0);
    textIn(shown, chipX + pad + dot + 0.007f, chipY, chipH, 0.014f, stateCol);
    drawSignal(link.state, chipX + chipW - pad - signalW, signalW, chipY + chipH - 0.011f);

    // Under the name: what the app is doing, or why it isn't. The room left of
    // the pill is what this line may use.
    std::string sub;
    uint32_t subCol = kDim;
    if (link.state == LinkState::Connected) {
        const size_t unread = store.unread();
        sub = unread > 0 ? plural(unread, "new notification", "new notifications")
                         : std::string("All caught up");
    } else {
        sub = link.detail.empty() ? std::string("Windows Phone Link is not running") : link.detail;
        subCol = kRed;
    }
    const float room = chipX - 0.020f - kMargin;
    sub = truncateToWidth(sub, room > 0.05f ? room : 0.05f, 0.015f, 0);
    text(sub, kMargin, 0.078f, 0.015f, subCol);
}

void drawTabs(int active) {
    constexpr int kTabCount = 4;
    constexpr float gap = 0.008f;
    constexpr float tabY = 0.116f;
    constexpr float tabH = 0.046f;
    const float tabW = (kRight - kMargin - gap * (float)(kTabCount - 1)) / (float)kTabCount;
    for (int i = 0; i < kTabCount; ++i) {
        const float x = kMargin + (float)i * (tabW + gap);
        const bool on = i == active;
        box(x, tabY, tabW, tabH, on ? kTabOn : kTabOff, tabH / 2.0f);
        const std::string name = wideToUtf8(tabName(i));
        textIn(truncateToWidth(name, tabW - 0.020f, 0.016f, 2), x + tabW / 2.0f, tabY, tabH,
               0.016f, on ? 0xFFFFFFFF : kDim, 1, 2);
    }
}

void drawRow(const Notif& n, float y, bool selected) {
    const uint32_t accent = appColor(n.app);
    box(kMargin, y, kRight - kMargin, kRowH,
        selected ? kCardSelected : (n.unread ? kCardUnread : kCard), 0.022f);
    outline(kMargin, y, kRight - kMargin, kRowH,
            selected ? 0xFF2E8866 : kHairline, 0.022f, 0.0015f);

    // The colour of the app, on the edge of the card, for an unread one or the
    // one the player is on.
    if (n.unread || selected)
        drawRect(kMargin + 0.011f, y + 0.016f, 0.004f, kRowH - 0.032f, accent);

    constexpr float left = 0.072f;
    constexpr float right = 0.938f;

    // Top line: the app on the left, then the red dot and the time on the
    // right, each in a space measured so they cannot meet.
    const std::string when = n.created > 0 ? relativeText(n.created) : std::string();
    float timeLeft = right;
    if (!when.empty()) timeLeft = textRight(when, right, y + 0.012f, 0.017f, 0.013f, kFaint);

    float catRight = timeLeft - 0.010f;
    if (n.unread) {
        constexpr float dot = 0.008f;
        const float dotX = timeLeft - 0.012f - dot;
        drawRect(dotX, y + 0.017f, dot, dot, accent);
        catRight = dotX - 0.010f;
    }
    const std::string cat = truncateToWidth(n.app, (std::max)(0.06f, catRight - left), 0.013f, 2);
    text(cat, left, y + 0.012f, 0.013f, accent, 0, 2);

    // The sender, then one line of the message.
    const std::string sender =
        truncateToWidth(n.title.empty() ? n.app : n.title, right - left, 0.022f, 2);
    text(sender, left, y + 0.039f, 0.022f, n.unread ? kText : 0xC9D3DFFF, 0, 2);

    float bodyRight = right;
    if (n.replied) {
        const std::string tag = "replied";
        bodyRight = textRight(tag, right, y + 0.078f, 0.016f, 0.012f, kGreen) - 0.012f;
    }
    const std::string body =
        truncateToWidth(n.body, (std::max)(0.06f, bodyRight - left), 0.015f, 0);
    text(body, left, y + 0.078f, 0.015f, n.unread ? kDim : kFaint);
}

void drawEmpty(const Store& store) {
    const float cx = 0.5f;
    if (!store.ready()) {
        textIn("Waiting for Windows", cx, 0.380f, 0.036f, 0.030f, kText, 1, 2);
        textIn("Phone Link sends notifications to Windows, and", cx, 0.452f, 0.026f, 0.016f,
               kDim, 1);
        textIn("they are read from there. The status line above", cx, 0.484f, 0.026f, 0.016f,
               kDim, 1);
        textIn("says what is missing; GTAndroidLink.log says why.", cx, 0.516f, 0.026f, 0.016f,
               kDim, 1);
    } else {
        textIn("No notifications", cx, 0.380f, 0.036f, 0.030f, kText, 1, 2);
        textIn("Link your phone in Windows Phone Link and let it", cx, 0.452f, 0.026f, 0.016f,
               kDim, 1);
        textIn("show notification banners. They land here.", cx, 0.484f, 0.026f, 0.016f, kDim, 1);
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
    const std::string name = "GTAndroid Link";
    const float w = (std::max)(0.42f, widthOf(name, 0.030f, 2) + 0.10f);
    const float x = 0.5f - w / 2.0f;
    box(x, 0.846f, w, 0.062f, 0x140A1AE6, 0.020f);
    outline(x, 0.846f, w, 0.062f, 0xFF2E8888, 0.020f, 0.0015f);
    textIn(name, 0.5f, 0.846f, 0.062f, 0.030f, 0xFFFFFFFF, 1, 2);
    layerEnd();
    return layer;
}

int buildCardLayer(const Notif& n) {
    const int layer = layerBegin(0);
    if (layer < 0) return -1;
    const uint32_t accent = appColor(n.app);

    drawGradient(0.0f, 0.0f, 1.0f, 1.0f, kBgTop, kBg, 0, 0.0f, 0.0f);
    drawGradient(0.0f, 0.0f, 1.0f, 0.300f, 0xFF2E8838, 0xFF2E8800, 0, 0.0f, 0.0f);
    drawRect(0.0f, 0.0f, 1.0f, 0.006f, accent);

    // The app, its accent, and the time on the right, all measured.
    text(n.app, 0.075f, 0.062f, 0.028f, accent, 0, 2);
    const std::string when = n.created > 0 ? relativeText(n.created) : std::string();
    if (!when.empty()) textRight(when, 0.925f, 0.062f, 0.034f, 0.018f, kFaint);

    drawRect(0.075f, 0.140f, 0.850f, 0.002f, 0xFFFFFF14);

    const std::string sender =
        truncateToWidth(n.title.empty() ? n.app : n.title, 0.850f, 0.050f, 2);
    text(sender, 0.075f, 0.180f, 0.050f, kText, 0, 2);

    // The message, wrapped a word at a time to the width of the card, eight
    // lines at most; the last line gets an ellipsis if there was more.
    float y = 0.280f;
    constexpr float lineH = 0.046f;
    constexpr float size = 0.030f;
    constexpr float wrapW = 0.850f;
    int lines = 0;
    std::vector<std::string> words;
    {
        size_t pos = 0;
        const std::string rest = n.body;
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
        if (getTextWidth(tryCur.c_str(), size) <= wrapW) {
            cur = tryCur;
            continue;
        }
        if (!cur.empty()) {
            text(cur, 0.075f, y, size, kDim);
            y += lineH;
            if (++lines >= 8) {
                cur.clear();
                break;
            }
            cur = word;
            if (getTextWidth(cur.c_str(), size) > wrapW) cur = truncateToWidth(cur, wrapW, size, 0);
        } else {
            cur = truncateToWidth(word, wrapW, size, 0);
        }
    }
    if (!cur.empty() && lines < 8) text(cur, 0.075f, y, size, kDim);

    if (n.replied) text("Replied", 0.075f, 0.868f, 0.020f, kGreen);
    text("Phone key: put it away", 0.925f, 0.868f, 0.018f, kFaint, 2);

    layerEnd();
    return layer;
}

int buildScreenLayer(const Store& store, UiState& ui, int caretPhase) {
    const int layer = layerBegin(0);
    if (layer < 0) return -1;

    drawGradient(0.0f, 0.0f, 1.0f, 1.0f, kBgTop, kBg, 0, 0.0f, 0.0f);
    drawGradient(0.0f, 0.0f, 1.0f, 0.300f, 0xFF2E8844, 0xFF2E8800, 0, 0.0f, 0.0f);
    drawGradient(0.0f, 0.0f, 1.0f, 0.070f, 0xFF4FA82E, 0xFF2E8800, 0, 0.0f, 0.0f);
    drawRect(0.0f, 0.104f, 1.0f, 0.0015f, kHairline);

    drawHeader(store);
    drawTabs(ui.tab);

    // The list.
    const std::vector<Notif> items = visibleItems(store, ui.tab);
    const int count = (int)items.size();
    clipBegin(0.0f, kListTop, 1.0f, kListBottom - kListTop);
    if (items.empty()) {
        drawEmpty(store);
    } else {
        // The first row is drawn from a negative offset while it scrolls out.
        for (int i = (std::max)(0, ui.scroll); i < count; ++i) {
            const int row = i - ui.scroll;
            if (row >= kRows) break;
            const float y = kListTop + (float)row * kRowPitch;
            drawRow(items[(size_t)i], y, i == ui.selected);
        }
    }
    clipEnd();

    // The scroll bar, when there is more than a screen of rows.
    if (count > kRows) {
        const float trackH = kListBottom - kListTop;
        box(0.968f, kListTop, 0.005f, trackH, 0xFFFFFF0C, 0.0025f);
        const float knobH = trackH * (float)kRows / (float)count;
        const float knobY = kListTop + (float)ui.scroll / (float)(count - kRows) * (trackH - knobH);
        box(0.968f, knobY, 0.005f, knobH, 0xFFFFFF38, 0.0025f);
    }

    // The composer: a draft line under the keyboard with a pad, or a panel with
    // the keys' hints with a keyboard.
    if (ui.composer) {
        std::string who = "Reply";
        for (const auto& n : items) {
            if (n.id == ui.replyTo) {
                who = "Reply to " + truncateToWidth(n.title.empty() ? n.app : n.title, 0.40f,
                                                    0.015f, 2);
                break;
            }
        }
        if (ui.padKb) {
            box(0.030f, 0.644f, 1.0f - 0.060f, 0.056f, 0x101826F2, 0.014f);
            textIn(who, 0.046f, 0.644f, 0.056f, 0.015f, kFaint, 0, 2);
            const float whoW = (std::min)(widthOf(who, 0.015f, 2), 0.44f);
            const float draftX = 0.046f + whoW + 0.014f;
            const std::string shown =
                truncateToWidth(ui.draft, 0.966f - draftX - 0.010f, 0.022f, 0);
            textIn(shown, draftX, 0.644f, 0.056f, 0.022f, kText, 0, 2);
            if (caretPhase == 0) {
                const float tw = widthOf(shown, 0.022f, 0);
                drawRect(draftX + tw + 0.004f, 0.657f, 0.002f, 0.024f, 0xFFFFFFFF);
            }
            drawKeyboard(ui);
        } else {
            box(kMargin, 0.806f, kRight - kMargin, 0.106f, 0x101826F2, 0.016f);
            textIn(who, kMargin + 0.016f, 0.806f, 0.034f, 0.015f, kFaint, 0, 2);
            const std::string shown =
                truncateToWidth(ui.draft, kRight - kMargin - 0.032f, 0.024f, 0);
            text(shown, kMargin + 0.016f, 0.842f, 0.024f, kText, 0, 2);
            if (caretPhase == 0) {
                const float tw = widthOf(shown, 0.024f, 0);
                drawRect(kMargin + 0.016f + tw + 0.004f, 0.845f, 0.002f, 0.026f, 0xFFFFFFFF);
            }
        }
    }

    // The settings sheet.
    if (ui.settings) {
        drawRect(0.0f, 0.0f, 1.0f, 1.0f, 0x05070CE0);
        text("Settings", kMargin, 0.036f, 0.036f, kText, 0, 2);
        drawRect(kMargin, 0.092f, kRight - kMargin, 0.0015f, 0xFFFFFF14);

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
        for (int i = 0; i < kRowN; ++i) {
            const bool sel = i == ui.setRow;
            const float y = kSettingsTop + (float)i * kSettingsStep;
            box(0.036f, y, 0.928f, kSettingsHeight, sel ? 0xFF2E8899 : kCard, 0.018f);
            outline(0.036f, y, 0.928f, kSettingsHeight, sel ? 0xFF2E88AA : kHairline, 0.018f,
                    0.0015f);
            textIn(rows[i].label, kMargin + 0.014f, y, kSettingsHeight, 0.021f,
                   sel ? 0xFFFFFFFF : kText, 0, 2);
            const std::string value = rows[i].value ? rows[i].value : "";
            if (!value.empty()) {
                textRight(value, 0.944f - 0.014f, y, kSettingsHeight, 0.019f,
                          sel ? 0xFFFFFFFF : kDim, 2);
            } else {
                textIn("\xE2\x80\xBA", 0.944f - 0.014f, y, kSettingsHeight, 0.021f,
                       sel ? kAccent : kFaint, 2, 2);
            }
        }
    }

    // A status line of its own, below the list and above the composer, so it
    // is never drawn over either.
    float statusY = 0.786f;
    if (ui.composer && ui.padKb) statusY = 0.622f;
    if (!ui.status.empty()) {
        uint32_t color = kDim;
        if (ui.status.find("Sent") != std::string::npos) color = kGreen;
        else if (ui.status.find("opied") != std::string::npos) color = kAmber;
        else if (ui.status.find("No reply") != std::string::npos) color = kAmber;
        else if (ui.status.find("Failed") != std::string::npos) color = kRed;
        else if (ui.status.find("Marked") != std::string::npos ||
                 ui.status.find("read") != std::string::npos)
            color = kGreen;
        const std::string shown = truncateToWidth(ui.status, kRight - kMargin, 0.015f, 0);
        text(shown, kMargin, statusY, 0.015f, color);
    }

    // The hints, one line for the keyboard and one for a pad.
    const float hintY = 0.948f;
    auto hint = [&](const char* s, float y) {
        text(truncateToWidth(s, kRight - kMargin, 0.013f, 0), kMargin, y, 0.013f, kFaint);
    };
    if (ui.settings) {
        hint("Enter change   Esc close", hintY);
    } else if (ui.composer && ui.padKb) {
        hint("D-pad move   A type   B backspace   Y space   X send", hintY);
    } else if (ui.composer) {
        hint("Enter send   Esc cancel   Ctrl+V paste", hintY);
    } else if (ui.padKind != 0) {
        if (ui.padKind == VH_PAD_PLAYSTATION)
            hint("Cross reply   Circle back   Square read   Triangle refresh   R3 settings", 0.924f);
        else
            hint("A reply   B back   X read   Y refresh   R3 settings   LB/RB tabs", 0.924f);
        hint("Arrow keys and Enter work too", hintY);
    } else {
        hint("Up/Down select   Enter reply   M read   S settings   Esc back", hintY);
    }

    layerEnd();
    return layer;
}

}  // namespace vs
