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
constexpr uint32_t kGlass = 0x2C1C40FF;
constexpr uint32_t kGlassUnread = 0x3B2557FF;
constexpr uint32_t kGlassSelected = 0x4C2E70FF;
constexpr uint32_t kHairline = 0x6A5580FF;
constexpr uint32_t kText = 0xFFFFFFFF;
constexpr uint32_t kDim = 0xC9C2D0FF;
constexpr uint32_t kFaint = 0x8C8394FF;
constexpr uint32_t kGreen = 0x2ED573FF;
constexpr uint32_t kPink = 0xC77DFFFF;
constexpr uint32_t kBlue = 0x3DA9FCFF;
constexpr uint32_t kGrey = 0xB9A7C9FF;
constexpr uint32_t kAmber = 0xFFB03AFF;
constexpr uint32_t kRed = 0xFF5C6CFF;
constexpr uint32_t kAccent = 0xFF2E88FF;
constexpr uint32_t kTabOff = 0x2C1C40FF;
constexpr uint32_t kTabOn = 0xFF2E88FF;

// Kept as the names the rest of the file draws with.
constexpr uint32_t kCard = kGlass;
constexpr uint32_t kCardUnread = kGlassUnread;
constexpr uint32_t kCardSelected = kGlassSelected;
// A read card is visibly darker than an unread one, not a shade apart.
constexpr uint32_t kCardRead = 0x21132FFF;

// The phone screen is 512 x 1024, and a text size of 0.03 is 30 pixels. Every
// number below is a fraction of that screen, so the layout is the same at any
// window size. Sizes are deliberately large: the phone is drawn well below its
// 512 x 1024 size on screen, so a 0.02 text ends up a few pixels tall and
// cannot be read. Message text is 0.027, senders 0.040, the title 0.048.
constexpr float kMargin = 0.062f;
constexpr float kRight = 0.910f;  // the phone crops the outermost strip of the layer
constexpr float kListTop = 0.218f;
constexpr float kRowPitch = 0.152f;
constexpr float kRowH = 0.146f;
constexpr int kRows = 4;
constexpr float kListBottom = kListTop + (float)(kRows - 1) * kRowPitch + kRowH;

// The settings sheet. main.cpp hit-tests mouse clicks against these three, so
// they are shared as one set of numbers here and there.
constexpr float kSettingsTop = 0.150f;
constexpr float kSettingsStep = 0.108f;
constexpr float kSettingsHeight = 0.096f;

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

// Measured widths come back a little short of what the game actually draws, so
// text laid out by them ran off the right edge. Everything measured for layout
// carries a margin: text that only just fits is treated as not fitting.
constexpr float kWidthSafety = 1.08f;

float widthOf(const std::string& s, float size, int font) {
    if (s.empty()) return 0.0f;
    const float w =
        font == 0 ? getTextWidth(s.c_str(), size) : getTextWidthFont(s.c_str(), size, font);
    size_t chars = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++chars;
    }
    const float estimate = (float)chars * size * 0.62f;
    return (std::max)(w * kWidthSafety, estimate);
}

// Text broken at its spaces into at most MAXLINES lines, each no wider than
// WIDTH. The last line is cut with an ellipsis when the text did not fit.
std::vector<std::string> wrapToWidth(const std::string& s, float width, float size, int font,
                                     int maxLines) {
    std::vector<std::string> lines;
    std::string cur;
    size_t pos = 0;
    while (pos <= s.size() && (int)lines.size() < maxLines) {
        const size_t sp = s.find(' ', pos);
        const std::string word = s.substr(pos, sp == std::string::npos ? sp : sp - pos);
        if (!word.empty()) {
            const std::string tryCur = cur.empty() ? word : cur + " " + word;
            if (widthOf(tryCur, size, font) <= width) {
                cur = tryCur;
            } else if (!cur.empty()) {
                lines.push_back(cur);
                cur = word;
            } else {
                lines.push_back(truncateToWidth(word, width, size, font));
                cur.clear();
            }
        }
        if (sp == std::string::npos) break;
        pos = sp + 1;
    }
    if (!cur.empty() && (int)lines.size() < maxLines) lines.push_back(cur);
    if (lines.empty()) return lines;
    // More text than there is room for: the last line says so.
    size_t used = 0;
    for (const auto& l : lines) used += l.size() + 1;
    if (used < s.size() + 1) {
        std::string& last = lines.back();
        last = truncateToWidth(last + " \xE2\x80\xA6", width, size, font);
    }
    return lines;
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

const char* sourceName(int source) {
    switch (source) {
        case 1: return "All phone apps";
        case 2: return "All Windows toasts";
        default: return "Social apps only";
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

// The first character of a name as one whole UTF-8 sequence. Cutting a name
// after its first byte would hand the game's text renderer an incomplete
// character (an accented letter, a Chinese app name), which it may not survive.
std::string firstGlyph(const std::string& s) {
    if (s.empty()) return "?";
    const unsigned char c = (unsigned char)s[0];
    if (c < 0x20 || c == 0x7F) return "?";
    size_t n = 1;
    if (c >= 0xF0) n = 4;
    else if (c >= 0xE0) n = 3;
    else if (c >= 0xC0) n = 2;
    if (n > s.size()) return "?";
    return s.substr(0, n);
}

// The on-screen keyboard a pad uses. The panel covers the lower part of the
// screen on purpose: the draft and the keys are what the player is looking
// at, and the list behind is already read.
void drawKeyboard(const UiState& ui) {
    constexpr float panelX = 0.030f;
    constexpr float panelW = 1.0f - 2.0f * panelX;
    constexpr float panelY = 0.545f;
    constexpr float panelH = 0.330f;
    box(panelX, panelY, panelW, panelH, 0x0D1420F2, 0.020f);

    constexpr float ch = 0.062f;
    constexpr float gap = 0.010f;
    const float inner = panelW - 0.024f;
    const float cw = (inner - 9.0f * gap) / 10.0f;  // ten letters in the widest row

    for (int row = 0; row < 3; ++row) {
        const int n = kbRowCols(row);
        const float total = (float)n * cw + (float)(n - 1) * gap;
        const float x0 = 0.5f - total / 2.0f;
        const float y = 0.560f + (float)row * 0.074f;
        for (int i = 0; i < n; ++i) {
            const float x = x0 + (float)i * (cw + gap);
            const bool focus = row == ui.kbRow && i == ui.kbCol;
            box(x, y, cw, ch, focus ? kTabOn : 0x1A2432FF, 0.012f);
            const std::string key(1, kKbLetters[row][i]);
            textIn(key, x + cw / 2.0f, y, ch, 0.026f, focus ? 0xFFFFFFFF : kText, 1, 2);
        }
    }

    constexpr float aw = 0.212f;
    constexpr float ag = 0.012f;
    const float ax = 0.5f - (4.0f * aw + 3.0f * ag) / 2.0f;
    const float ay = 0.790f;
    for (int i = 0; i < 4; ++i) {
        const float x = ax + (float)i * (aw + ag);
        const bool focus = ui.kbRow == 3 && ui.kbCol == i;
        box(x, ay, aw, ch, focus ? kTabOn : 0x1A2432FF, 0.012f);
        textIn(kKbActions[i], x + aw / 2.0f, ay, ch, 0.024f, focus ? 0xFFFFFFFF : kText, 1);
    }
}

// The header: the app's name, and under it one line saying how the link
// stands. Each part of that line is placed after the part before it has been
// measured, so a label can never land on another. There are no signal bars:
// at the size the phone is drawn on screen they were a smudge over the text.
void drawHeader(const Store& store) {
    text("GTAndroid Link", kMargin, 0.022f, 0.044f, kText, 0, 2);

    const LinkStatus link = store.status();
    const std::string label = stateLabel(link.state);
    const uint32_t stateCol = stateColor(link.state);

    // Two fixed columns: the state, then what it means beside it. The second
    // used to start wherever the first was measured to end, so a measurement
    // that came back short put the two on top of each other. The line sits
    // below the title with room for the title's descenders.
    constexpr float dot = 0.013f;
    constexpr float restX = kMargin + 0.250f;
    const float stateX = kMargin + dot + 0.010f;
    drawRect(kMargin, 0.090f, dot, dot, stateCol);
    text(truncateToWidth(label, restX - stateX - 0.010f, 0.024f, 0), stateX, 0.084f, 0.024f,
         stateCol);

    std::string rest;
    const uint32_t restCol = kDim;
    if (link.state == LinkState::Connected) {
        const size_t unread = store.unread();
        rest = unread > 0 ? plural(unread, "new", "new")
                          : std::string("all caught up");
        if (unread > 0) rest = plural(unread, "new notification", "new notifications");
    } else {
        rest = link.detail.empty() ? std::string("Phone Link is not running") : link.detail;
    }
    text(truncateToWidth(rest, kRight - restX, 0.024f, 0), restX, 0.084f, 0.024f, restCol);
}

void drawTabs(int active) {
    constexpr int kTabCount = 4;
    constexpr float gap = 0.010f;
    constexpr float tabY = 0.140f;
    constexpr float tabH = 0.062f;
    const float tabW = (kRight - kMargin - gap * (float)(kTabCount - 1)) / (float)kTabCount;
    for (int i = 0; i < kTabCount; ++i) {
        const float x = kMargin + (float)i * (tabW + gap);
        const bool on = i == active;
        box(x, tabY, tabW, tabH, on ? kTabOn : kTabOff, tabH / 2.0f);
        const std::string name = wideToUtf8(tabName(i));
        textIn(truncateToWidth(name, tabW - 0.018f, 0.027f, 2), x + tabW / 2.0f, tabY, tabH,
               0.027f, on ? 0xFFFFFFFF : kDim, 1, 2);
    }
}

// One notification. The type is large on purpose: the phone is drawn well
// below its own 512 x 1024 size, so small text there is not text any more.
void drawRow(const Notif& n, float y, bool selected) {
    const uint32_t accent = appColor(n.app);
    // Read and unread are further apart than a shade of fill: a read card is
    // visibly darker and its text dimmer, so marking one read shows at once.
    box(kMargin, y, kRight - kMargin, kRowH,
        selected ? kCardSelected : (n.unread ? kCardUnread : kCardRead), 0.024f);
    outline(kMargin, y, kRight - kMargin, kRowH, selected ? 0xFF2E8888 : kHairline, 0.024f,
            0.002f);

    if (n.unread || selected)
        drawRect(kMargin + 0.008f, y + 0.020f, 0.004f, kRowH - 0.040f, accent);

    // A round badge with the app's first letter, the way a phone app shows who
    // a message is from. The game has no picture of these apps, and the release
    // file carries no textures, so it is drawn here.
    constexpr float avatar = 0.046f;
    const float avatarX = kMargin + 0.022f;
    const float avatarY = y + 0.014f;
    box(avatarX, avatarY, avatar, avatar, n.unread ? accent : kGrey, avatar / 2.0f);
    const std::string initial = firstGlyph(n.app);
    textIn(initial, avatarX + avatar / 2.0f, avatarY, avatar, 0.028f, 0x12081AFF, 1, 2);

    constexpr float left = 0.146f;
    constexpr float right = kRight;

    // Top line: the app on the left, the time on the right, and for a read
    // notification a small green "Read" between them. Each has a room of its
    // own, so none of them can be pushed into another.
    constexpr float timeRoom = 0.100f;
    const std::string when = n.created > 0 ? relativeText(n.created) : std::string();
    float catRight = right - timeRoom;
    if (!when.empty())
        textRight(truncateToWidth(when, timeRoom, 0.022f, 0), right, y + 0.008f, 0.028f, 0.022f,
                  0xD8D2E4FF);
    if (!n.unread)
        catRight = textRight("Read", catRight - 0.010f, y + 0.008f, 0.028f, 0.020f, kGreen) -
                   0.010f;
    const std::string cat = truncateToWidth(n.app, catRight - left, 0.022f, 2);
    text(cat, left, y + 0.008f, 0.022f, n.unread ? accent : kFaint, 0, 2);

    // The sender, one line, with room for the replied mark when there is one.
    float senderRight = right;
    if (n.replied) {
        senderRight = textRight("replied", right, y + 0.034f, 0.030f, 0.020f, kGreen) - 0.012f;
    }
    const std::string sender =
        truncateToWidth(n.title.empty() ? n.app : n.title, senderRight - left, 0.034f, 2);
    text(sender, left, y + 0.034f, 0.034f, n.unread ? kText : 0xB6ACC4FF, 0, 2);

    // The message over two lines below the sender, broken at its spaces. The
    // lines are sized so the second one ends inside the card, not under the
    // next one.
    const std::vector<std::string> lines = wrapToWidth(n.body, right - left, 0.026f, 0, 2);
    float lineY = y + 0.076f;
    for (const auto& line : lines) {
        text(line, left, lineY, 0.026f, n.unread ? 0xEFEAF6FF : 0x9C92A8FF);
        lineY += 0.029f;
    }
}

// One notification opened as a thread: who sent it, the message in a bubble the
// way a phone app shows it, and the reply when there is one. A long message
// scrolls here instead of being cut off in the list.
void drawDetail(const Store& store, const UiState& ui) {
    const std::vector<Notif> inbox = visibleItems(store, ui.tab);
    if (inbox.empty()) return;
    const int at = (std::max)(0, (std::min)(ui.selected, (int)inbox.size() - 1));
    const Notif& selected = inbox[(size_t)at];
    const std::vector<Notif> messages = conversationItems(store, selected);
    if (messages.empty()) return;
    const uint32_t accent = appColor(selected.app);
    constexpr float avatar = 0.052f;
    box(kMargin, 0.130f, avatar, avatar, accent, avatar / 2.0f);
    textIn(firstGlyph(selected.title.empty() ? selected.app : selected.title),
           kMargin + avatar / 2.0f, 0.130f, avatar, 0.030f, 0x12081AFF, 1, 2);
    const float nameX = kMargin + avatar + 0.016f;
    const std::string name = selected.title.empty() ? selected.app : selected.title;
    text(truncateToWidth(name, kRight - nameX, 0.034f, 2), nameX, 0.130f, 0.034f, kText, 0, 2);
    text(truncateToWidth(selected.app, kRight - nameX, 0.022f, 0),
         nameX, 0.170f, 0.022f, kDim, 0, 2);
    drawRect(kMargin, 0.208f, kRight - kMargin, 0.002f, kHairline);

    // Newest messages sit at the bottom, as in a normal SMS conversation.
    constexpr float top = 0.232f;
    constexpr float bottom = 0.900f;
    constexpr float bubbleW = 0.790f;
    constexpr int maxLines = 3;
    float y = bottom;
    int skipped = 0;
    const int end = (std::max)(0, (int)messages.size() - ui.detailScroll);
    for (int i = end - 1; i >= 0; --i) {
        const Notif& msg = messages[(size_t)i];
        const std::vector<std::string> lines = wrapToWidth(msg.body, bubbleW - 0.050f, 0.025f, 0, 400);
        const int shown = (std::min)((int)lines.size(), maxLines);
        const float bubbleH = 0.034f + (float)shown * 0.032f;
        const float blockH = bubbleH + 0.034f;
        if (y - blockH < top) { ++skipped; continue; }
        y -= blockH;
        const float x = kMargin + 0.006f;
        box(x, y + 0.020f, bubbleW, bubbleH, 0xEFEAF6FF, 0.018f);
        const std::string stamp = msg.created > 0 ? relativeText(msg.created) : std::string();
        text(stamp, x + 0.018f, y, 0.020f, kFaint, 0, 2);
        clipBegin(x + 0.016f, y + 0.029f, bubbleW - 0.032f, bubbleH - 0.034f);
        float ty = y + 0.034f;
        for (int j = (int)lines.size() - shown; j < (int)lines.size(); ++j) {
            text(lines[(size_t)j], x + 0.026f, ty, 0.025f, 0x1A1026FF);
            ty += 0.032f;
        }
        clipEnd();
        y -= 0.006f;
    }
    if (skipped > 0)
        textIn(std::to_string(skipped) + " older message(s) above", 0.5f, top, 0.040f, 0.022f, kDim, 1, 2);
    else if (ui.detailScroll > 0)
        textIn("Newer messages below", 0.5f, bottom, 0.040f, 0.020f, kDim, 1, 2);
}
void drawEmpty(const Store& store) {
    const float cx = 0.5f;
    const char* title = store.ready() ? "No notifications" : "Waiting for Windows";
    textIn(title, cx, 0.400f, 0.060f, 0.040f, kText, 1, 2);
    const char* lines[] = {
        store.ready() ? "Link your phone in Windows Phone Link" : "Phone Link sends notifications",
        store.ready() ? "and let it show banners." : "to Windows, and they are read",
        store.ready() ? "" : "from there.",
        store.ready() ? "" : "GTAndroidLink.log says what is missing.",
    };
    float y = 0.480f;
    for (const char* line : lines) {
        if (!*line) continue;
        textIn(truncateToWidth(line, kRight - kMargin, 0.026f, 0), cx, y, 0.040f, 0.026f, kDim, 1);
        y += 0.044f;
    }
}

}  // namespace

int tabRowsVisible() { return kRows; }

int detailLineCount(const Notif& n) {
    return (int)wrapToWidth(n.body, 0.740f, 0.025f, 0, 400).size();
}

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

namespace {
bool sameConversation(const Notif& a, const Notif& b) {
    return toLower(a.app) == toLower(b.app) &&
           toLower(singleLine(a.title)) == toLower(singleLine(b.title));
}
}

std::vector<Notif> visibleItems(const Store& store, int tab) {
    std::vector<Notif> out;
    for (const auto& n : store.snapshot()) {
        if (tab == 1 && n.app != "WhatsApp") continue;
        if (tab == 2 && n.app != "Instagram") continue;
        if (tab == 3 && (n.app == "WhatsApp" || n.app == "Instagram")) continue;
        auto found = std::find_if(out.begin(), out.end(), [&](const Notif& item) {
            return sameConversation(item, n);
        });
        if (found == out.end()) out.push_back(n);
        else {
            const bool unread = found->unread || n.unread;
            if (n.created > found->created || (n.created == found->created && n.id > found->id))
                *found = n;
            found->unread = unread;
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Notif& a, const Notif& b) {
        return a.created != b.created ? a.created > b.created : a.id > b.id;
    });
    return out;
}

std::vector<Notif> conversationItems(const Store& store, const Notif& selected) {
    std::vector<Notif> out;
    for (const auto& n : store.snapshot())
        if (sameConversation(n, selected)) out.push_back(n);
    std::stable_sort(out.begin(), out.end(), [](const Notif& a, const Notif& b) {
        return a.created != b.created ? a.created < b.created : a.id < b.id;
    });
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
    // The game draws a plain label under each of its own tiles and nothing at
    // all under a plugin's. Ours is drawn the way theirs are: white text in the
    // game's UI font, no box, so the tile reads as one of the phone's apps.
    textIn("GTAndroid Link", 0.5f, 0.846f, 0.040f, 0.030f, 0xFFFFFFFF, 1, 0);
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
    text(n.app, 0.075f, 0.062f, 0.034f, accent, 0, 2);
    const std::string when = n.created > 0 ? relativeText(n.created) : std::string();
    if (!when.empty()) textRight(when, 0.925f, 0.062f, 0.040f, 0.024f, kFaint);

    drawRect(0.075f, 0.140f, 0.850f, 0.002f, 0xFFFFFF14);

    const std::string sender =
        truncateToWidth(n.title.empty() ? n.app : n.title, 0.850f, 0.060f, 2);
    text(sender, 0.075f, 0.180f, 0.060f, kText, 0, 2);

    // The message, wrapped a word at a time to the width of the card, eight
    // lines at most; the last line gets an ellipsis if there was more.
    float y = 0.280f;
    constexpr float lineH = 0.056f;
    constexpr float size = 0.036f;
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

    if (n.replied) text("Replied", 0.075f, 0.862f, 0.026f, kGreen);
    text("Phone key: put it away", 0.925f, 0.862f, 0.024f, kFaint, 2);

    layerEnd();
    return layer;
}

int buildScreenLayer(const Store& store, UiState& ui, int caretPhase) {
    const int layer = layerBegin(0);
    if (layer < 0) return -1;

    drawGradient(0.0f, 0.0f, 1.0f, 1.0f, kBgTop, kBg, 0, 0.0f, 0.0f);
    drawGradient(0.0f, 0.0f, 1.0f, 0.300f, 0xFF2E8844, 0xFF2E8800, 0, 0.0f, 0.0f);
    drawGradient(0.0f, 0.0f, 1.0f, 0.070f, 0xFF4FA82E, 0xFF2E8800, 0, 0.0f, 0.0f);
    drawRect(0.0f, 0.118f, 1.0f, 0.0015f, kHairline);

    if (!ui.settings && !ui.detail) {
        drawHeader(store);
        drawTabs(ui.tab);
    }

    // The list.
    const std::vector<Notif> items = visibleItems(store, ui.tab);
    const int count = (int)items.size();
    if (ui.detail) {
        drawDetail(store, ui);
    } else {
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
    if (!ui.detail && count > kRows) {
        const float trackH = kListBottom - kListTop;
        box(0.944f, kListTop, 0.005f, trackH, 0xFFFFFF0C, 0.0025f);
        const float knobH = trackH * (float)kRows / (float)count;
        const float knobY = kListTop + (float)ui.scroll / (float)(count - kRows) * (trackH - knobH);
        box(0.944f, knobY, 0.005f, knobH, 0xFFFFFF38, 0.0025f);
    }
    }

    // The composer: a draft line under the keyboard with a pad, or a panel with
    // the keys' hints with a keyboard.
    if (ui.composer) {
        std::string who = "Reply";
        for (const auto& n : items) {
            if (n.id == ui.replyTo) {
                who = "Reply to " + truncateToWidth(n.title.empty() ? n.app : n.title, 0.34f,
                                                    0.024f, 2);
                break;
            }
        }
        if (ui.padKb) {
            box(0.030f, 0.470f, 1.0f - 0.060f, 0.058f, 0x101826F2, 0.016f);
            textIn(who, 0.046f, 0.470f, 0.058f, 0.024f, kDim, 0, 2);
            const float whoW = (std::min)(widthOf(who, 0.024f, 2), 0.40f);
            const float draftX = 0.046f + whoW + 0.016f;
            const std::string shown = truncateToWidth(ui.draft, 0.500f - draftX, 0.032f, 0);
            textIn(shown, draftX, 0.470f, 0.058f, 0.032f, kText, 0, 2);
            if (caretPhase == 0) {
                const float tw = widthOf(shown, 0.032f, 0);
                drawRect(draftX + tw + 0.004f, 0.486f, 0.003f, 0.028f, 0xFFFFFFFF);
            }
            drawKeyboard(ui);
        } else {
            box(kMargin, 0.858f, kRight - kMargin, 0.094f, 0x101826F2, 0.016f);
            textIn(who, kMargin + 0.018f, 0.858f, 0.030f, 0.024f, kDim, 0, 2);
            const std::string shown =
                truncateToWidth(ui.draft, kRight - kMargin - 0.036f, 0.032f, 0);
            text(shown, kMargin + 0.018f, 0.896f, 0.032f, kText, 0, 2);
            if (caretPhase == 0) {
                const float tw = widthOf(shown, 0.032f, 0);
                drawRect(kMargin + 0.018f + tw + 0.004f, 0.900f, 0.003f, 0.028f, 0xFFFFFFFF);
            }
        }
    }

    // The settings sheet: a solid panel per row and large type, so a row reads
    // whether or not it is the one the player is on. The selected row is the
    // one filled with the accent, and its text is dark for the same reason.
    if (ui.settings) {
        // Opaque: the header behind a see-through sheet read as its own ghost
        // text over the title.
        drawRect(0.0f, 0.0f, 1.0f, 1.0f, 0x0A0612FF);
        text("Settings", kMargin, 0.052f, 0.044f, kText, 0, 2);
        drawRect(kMargin, 0.112f, kRight - kMargin, 0.002f, kHairline);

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
            box(0.036f, y, 0.908f, kSettingsHeight, sel ? kAccent : 0x1A1226F7, 0.020f);
            outline(0.036f, y, 0.908f, kSettingsHeight, sel ? 0xFF6EAEFF : kHairline, 0.020f,
                    0.002f);
            const std::string value = rows[i].value ? rows[i].value : "";
            constexpr float valueRight = 0.944f - 0.020f;
            constexpr float labelX = kMargin + 0.016f;
            const float labelRoom =
                (std::max)(0.060f, valueRight - 0.150f - labelX);  // leave the value room
            textIn(truncateToWidth(rows[i].label, labelRoom, 0.030f, 2), labelX, y,
                   kSettingsHeight, 0.030f, sel ? 0x120A18FF : kText, 0, 2);
            if (!value.empty()) {
                textRight(truncateToWidth(value, 0.140f, 0.028f, 2), valueRight, y,
                          kSettingsHeight, 0.028f, sel ? 0x120A18FF : kDim, 2);
            } else {
                textIn(">", valueRight, y, kSettingsHeight, 0.030f,
                       sel ? 0x120A18FF : kAccent, 2, 2);
            }
        }
    }

    // A status line of its own, below the list and above the composer, so it
    // is never drawn over either.
    float statusY = 0.824f;
    if (ui.composer && ui.padKb) statusY = 0.430f;
    if (!ui.status.empty()) {
        uint32_t color = kDim;
        if (ui.status.find("Sent") != std::string::npos) color = kGreen;
        else if (ui.status.find("opied") != std::string::npos) color = kAmber;
        else if (ui.status.find("No reply") != std::string::npos) color = kAmber;
        else if (ui.status.find("Failed") != std::string::npos) color = kRed;
        else if (ui.status.find("Marked") != std::string::npos ||
                 ui.status.find("read") != std::string::npos)
            color = kGreen;
        const std::string shown = truncateToWidth(ui.status, kRight - kMargin, 0.024f, 0);
        text(shown, kMargin, statusY, 0.024f, color);
    }

    // One line of hints: what the buttons do here.
    const float hintY = 0.918f;
    const char* hintText = "Up/Down select   Enter reply   M read   S settings   Backspace back";
    if (ui.settings) hintText = "Enter change   Backspace close";
    else if (ui.detail) hintText = "Up/Down scroll   Enter reply   Esc back";
    else if (ui.composer && ui.padKb) hintText = "D-pad move   A type   B back   Y space   X send";
    else if (ui.composer) hintText = "Enter send   Esc cancel   Backspace delete   Ctrl+V paste";
    else if (ui.padKind != 0)
        hintText = ui.padKind == VH_PAD_PLAYSTATION
                       ? "Cross reply   Circle back   Square read   Triangle settings"
                       : "A reply   B back   X read   Y settings   LB/RB tabs";
    text(truncateToWidth(hintText, kRight - kMargin, 0.022f, 0), kMargin, hintY, 0.022f, kDim);

    layerEnd();
    return layer;
}

}  // namespace vs
