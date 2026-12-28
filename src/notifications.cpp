#include "notifications.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#include "main.h"
#include "util.hpp"

using namespace vs;

// Windows ships SQLite as winsqlite3.dll. We load it by name so the plugin
// has no bundled database engine.
//
// wpndatabase.db keeps a toast's text and kind in Notification (Payload/Type),
// and its app identity/class in NotificationHandler (PrimaryId/HandlerType).
// SecondaryId is optional across Windows database schemas. Older readers look
// for Text1..N columns in Notification; those are read too when present.
namespace {

struct Sqlite {
    HMODULE lib = nullptr;
    int (*open_v2)(const char*, void**, int, const char*) = nullptr;
    int (*close_v2)(void*) = nullptr;
    int (*prepare_v2)(void*, const char*, int, void**, const char**) = nullptr;
    int (*step)(void*) = nullptr;
    int (*finalize)(void*) = nullptr;
    int (*column_count)(void*) = nullptr;
    const char* (*column_name)(void*, int) = nullptr;
    const unsigned char* (*column_text)(void*, int) = nullptr;
    const void* (*column_blob)(void*, int) = nullptr;
    int (*column_bytes)(void*, int) = nullptr;
    long long (*column_int64)(void*, int) = nullptr;
    int (*column_type)(void*, int) = nullptr;
    const char* (*errmsg)(void*) = nullptr;
    int (*busy_timeout)(void*, int) = nullptr;
};

Sqlite g_sql;
bool g_sqlTried = false;
bool g_dumped = false;
bool g_loggedPath = false;
bool g_loggedSchema = false;

constexpr int kSqliteOk = 0;
constexpr int kSqliteRow = 100;
constexpr int kSqliteDone = 101;
constexpr int kSqliteOpenReadonly = 0x00000001;
constexpr int kSqliteInteger = 1;
constexpr int kSqliteFloat = 2;
constexpr int kSqliteText = 3;
constexpr int kSqliteBlob = 4;

bool loadSqlite() {
    if (g_sqlTried) return g_sql.lib != nullptr;
    g_sqlTried = true;

    HMODULE lib = LoadLibraryExW(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!lib) lib = LoadLibraryW(L"winsqlite3.dll");
    if (!lib) lib = LoadLibraryW(L"sqlite3.dll");
    if (!lib) return false;

    g_sql.lib = lib;
    g_sql.open_v2 = reinterpret_cast<int (*)(const char*, void**, int, const char*)>(
        GetProcAddress(lib, "sqlite3_open_v2"));
    g_sql.close_v2 = reinterpret_cast<int (*)(void*)>(GetProcAddress(lib, "sqlite3_close_v2"));
    if (!g_sql.close_v2)
        g_sql.close_v2 = reinterpret_cast<int (*)(void*)>(GetProcAddress(lib, "sqlite3_close"));
    g_sql.prepare_v2 = reinterpret_cast<int (*)(void*, const char*, int, void**, const char**)>(
        GetProcAddress(lib, "sqlite3_prepare_v2"));
    g_sql.step = reinterpret_cast<int (*)(void*)>(GetProcAddress(lib, "sqlite3_step"));
    g_sql.finalize = reinterpret_cast<int (*)(void*)>(GetProcAddress(lib, "sqlite3_finalize"));
    g_sql.column_count = reinterpret_cast<int (*)(void*)>(GetProcAddress(lib, "sqlite3_column_count"));
    g_sql.column_name =
        reinterpret_cast<const char* (*)(void*, int)>(GetProcAddress(lib, "sqlite3_column_name"));
    g_sql.column_text = reinterpret_cast<const unsigned char* (*)(void*, int)>(
        GetProcAddress(lib, "sqlite3_column_text"));
    g_sql.column_blob =
        reinterpret_cast<const void* (*)(void*, int)>(GetProcAddress(lib, "sqlite3_column_blob"));
    g_sql.column_bytes = reinterpret_cast<int (*)(void*, int)>(GetProcAddress(lib, "sqlite3_column_bytes"));
    g_sql.column_int64 = reinterpret_cast<long long (*)(void*, int)>(
        GetProcAddress(lib, "sqlite3_column_int64"));
    g_sql.column_type = reinterpret_cast<int (*)(void*, int)>(GetProcAddress(lib, "sqlite3_column_type"));
    g_sql.errmsg = reinterpret_cast<const char* (*)(void*)>(GetProcAddress(lib, "sqlite3_errmsg"));
    g_sql.busy_timeout = reinterpret_cast<int (*)(void*, int)>(GetProcAddress(lib, "sqlite3_busy_timeout"));

    return g_sql.open_v2 && g_sql.close_v2 && g_sql.prepare_v2 && g_sql.step && g_sql.finalize &&
           g_sql.column_text && g_sql.column_int64 && g_sql.column_type;
}

std::string colText(void* st, int i) {
    if (!g_sql.column_text) return std::string();
    const unsigned char* p = g_sql.column_text(st, i);
    return p ? std::string(reinterpret_cast<const char*>(p)) : std::string();
}

// A payload can be stored as text or as a blob of UTF-16 XML.
std::string colAnyText(void* st, int i) {
    const int t = g_sql.column_type ? g_sql.column_type(st, i) : kSqliteText;
    if (t != kSqliteBlob || !g_sql.column_blob || !g_sql.column_bytes) return colText(st, i);
    const void* p = g_sql.column_blob(st, i);
    const int n = g_sql.column_bytes(st, i);
    if (!p || n <= 0) return std::string();
    const unsigned char* b = static_cast<const unsigned char*>(p);
    bool utf16 = false;
    if (n >= 4) {
        int zeros = 0, marks = 0;
        for (int k = 0; k + 1 < n; k += 2) {
            if (b[k + 1] == 0) ++zeros;
            if (b[k] == '<' || b[k] == '>' || b[k] == '/') ++marks;
        }
        utf16 = zeros * 2 > n / 2 && marks > 0;
    }
    if (utf16) {
        std::wstring w((size_t)(n / 2), L'\0');
        memcpy(w.data(), p, (size_t)(n / 2) * sizeof(wchar_t));
        return wideToUtf8(w);
    }
    return std::string(static_cast<const char*>(p), (size_t)n);
}

struct Schema {
    std::vector<std::string> names;
    int rowid = -1, id = -1, handler = -1, notificationType = -1, primary = -1, secondary = -1;
    int payload = -1, arrival = -1, time = -1, expiry = -1;
    std::vector<int> texts;

    int find(const char* want) const {
        std::string w = toLower(want);
        for (size_t i = 0; i < names.size(); ++i)
            if (names[i] == w) return (int)i;
        return -1;
    }
};

bool readSchema(void* st, Schema& out) {
    const int n = g_sql.column_count(st);
    if (n <= 0) return false;
    for (int i = 0; i < n; ++i) {
        const char* name = g_sql.column_name(st, i);
        out.names.push_back(toLower(name ? name : ""));
    }

    out.rowid = out.find("n_rowid");
    if (out.rowid < 0) out.rowid = out.find("__rowid__");
    out.id = out.find("id");
    if (out.id < 0) out.id = out.find("notificationid");
    out.primary = out.find("h_primary");
    if (out.primary < 0) out.primary = out.find("primaryid");
    out.secondary = out.find("h_secondary");
    if (out.secondary < 0) out.secondary = out.find("secondaryid");
    out.handler = out.find("h_type");
    if (out.handler < 0) out.handler = out.find("handlertype");
    // HandlerType describes the owning app (for example app:desktop or
    // app:immersive). The toast/tile/badge kind is Notification.Type.
    out.notificationType = out.find("n_type");
    if (out.notificationType < 0) out.notificationType = out.find("type");
    out.payload = out.find("payload");
    out.expiry = out.find("expirytime");
    out.arrival = out.find("arrivaltime");
    if (out.arrival < 0) out.arrival = out.find("timecreated");
    if (out.arrival < 0) out.arrival = out.find("created");
    if (out.arrival < 0) out.arrival = out.find("timestamp");
    if (out.arrival < 0) out.arrival = out.find("time");
    for (int i = 1; i <= 12; ++i) {
        char name[16];
        snprintf(name, sizeof(name), "text%d", i);
        int idx = out.find(name);
        if (idx >= 0) out.texts.push_back(idx);
    }
    if (out.texts.empty()) {
        for (const char* n : {"title", "body", "message"}) {
            int idx = out.find(n);
            if (idx >= 0) out.texts.push_back(idx);
        }
    }
    return !out.names.empty();
}

int64_t normalizeTime(int64_t v) {
    if (v <= 0) return 0;
    if (v > 100000000000000000LL) return (v - 116444736000000000LL) / 10000000LL;  // FILETIME
    if (v > 1000000000000LL) return v / 1000LL;                                    // milliseconds
    if (v > 1000000LL) return v;                                                     // seconds
    return 0;
}

// What a notification says, as one number. Rows are replaced in place when an
// app updates one, which changes the row id but not the words, and an id that
// does not read as a number falls back to the row id: either way the same
// message arrived twice. The words plus the arrival time tell them apart.
uint64_t fingerprintOf(const Notif& n) {
    uint64_t h = 1469598103934665603ull;
    const std::string parts = n.app + "\x1f" + n.title + "\x1f" + n.body + "\x1f" +
                              std::to_string((long long)n.created);
    for (unsigned char c : parts) {
        h ^= (uint64_t)c;
        h *= 1099511628211ull;
    }
    return h;
}

std::string appName(const std::string& primary, const std::string& secondary, const std::string& text) {
    std::string hay = toLower(primary + " " + secondary + " " + text);
    if (hay.find("whatsapp") != std::string::npos) return "WhatsApp";
    if (hay.find("instagram") != std::string::npos) return "Instagram";
    if (hay.find("telegram") != std::string::npos) return "Telegram";
    if (hay.find("yourphone") != std::string::npos || hay.find("crossdevice") != std::string::npos ||
        hay.find("phonelink") != std::string::npos)
        return "Phone Link";
    // A desktop app's app id: keep the part before "!", without the package hash.
    std::string p = primary;
    size_t bang = p.find('!');
    if (bang != std::string::npos) p = p.substr(0, bang);
    size_t under = p.find("_8wekyb3d8bbwe");
    if (under != std::string::npos) p = p.substr(0, under);
    size_t dot = p.find('.');
    if (dot != std::string::npos && p.size() - dot < 24) p = p.substr(dot + 1);
    if (p.empty()) return "Notification";
    return p;
}

std::wstring dbPath() {
    return localAppData() + L"\\Microsoft\\Windows\\Notifications\\wpndatabase.db";
}

bool looksLikePhoneLink(const std::string& primary, const std::string& secondary) {
    const std::string hay = toLower(primary + " " + secondary);
    return hay.find("yourphone") != std::string::npos || hay.find("crossdevice") != std::string::npos ||
           hay.find("phonelink") != std::string::npos || hay.find("phonenumber") != std::string::npos;
}

// A known messaging app named anywhere in a toast's row: its handler ids, its
// package name, or the toast's own words. "Messages" and its kin are left
// out on purpose - the word is too common to trust outside a line of its own.
std::string knownAppIn(const std::string& hay) {
    const std::string h = toLower(hay);
    if (h.find("whatsapp") != std::string::npos) return "WhatsApp";
    if (h.find("instagram") != std::string::npos) return "Instagram";
    if (h.find("telegram") != std::string::npos) return "Telegram";
    return std::string();
}

// Newer Phone Link builds lead every mirrored toast with the phone's own
// name (the one the player gave the phone), where older ones lead with the
// phone app's name. The name most phone toasts start with, once several
// different toasts share it, is the phone's: remembered here. Only the poll
// worker touches it, and it holds pollMutex_, so no lock of its own.
std::string g_phoneNameLine;
std::map<std::string, int> g_firstLineCounts;

// The apps a phone's notification shade is for. Phone Link mirrors every app
// on the phone, and a system update or a finished download is noise in a
// game, so [filter] source=0 keeps to these.
bool isSocialApp(const std::string& app) {
    static const char* const kSocial[] = {
        "whatsapp", "instagram", "telegram", "messages", "sms", "mms", "messenger",
        "facebook", "snapchat", "tiktok", "discord", "twitter", "signal", "line",
        "viber", "wechat", "weixin", "threema", "slack", "gmail", "outlook", "mail",
        "teams", "zoom", "meet", "duo", "rcs", "chat",
    };
    const std::string hay = toLower(app);
    for (const char* s : kSocial)
        if (hay.find(s) != std::string::npos) return true;
    return false;
}

// The phone app's name from the first line of a Phone Link toast, which is
// where the phone puts it ("WhatsApp", "Messages", ...). The handler's id is
// Phone Link's for every app on the phone, so it cannot tell them apart.
// Known names get their proper spelling; anything else is shown as the phone
// spelled it, with its first letter capitalised.
std::string appFromLine(const std::string& line) {
    const std::string low = toLower(trim(line));
    if (low.find("whatsapp") != std::string::npos) return "WhatsApp";
    if (low.find("instagram") != std::string::npos) return "Instagram";
    if (low.find("telegram") != std::string::npos) return "Telegram";
    if (low.find("messages") != std::string::npos || low == "sms" || low == "mms" ||
        low.find("rcs") != std::string::npos)
        return "Messages";
    std::string out = singleLine(trim(line));
    if (out.size() > 24) out = utf8Prefix(out, 24);
    if (!out.empty() && out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 'a' + 'A');
    return out.empty() ? std::string("Phone Link") : out;
}

void* prepareAny(void* db, const char* const* queries, int count, std::string& used) {
    for (int i = 0; i < count; ++i) {
        void* st = nullptr;
        if (g_sql.prepare_v2(db, queries[i], -1, &st, nullptr) == kSqliteOk && st) {
            used = queries[i];
            return st;
        }
        if (st) g_sql.finalize(st);
    }
    return nullptr;
}

}  // namespace

namespace vs {

void Store::configure(const FilterCfg& cfg) {
    std::lock_guard<std::mutex> lock(m_);
    cfg_ = cfg;
}

std::vector<Notif> Store::snapshot() const {
    std::lock_guard<std::mutex> lock(m_);
    return items_;
}

size_t Store::unread() const {
    std::lock_guard<std::mutex> lock(m_);
    size_t n = 0;
    for (const auto& i : items_)
        if (i.unread) ++n;
    return n;
}

bool Store::markAllRead() {
    // Read means gone, the way a phone's shade takes what was read away with
    // it: the whole list goes, not only its unread mark.
    std::lock_guard<std::mutex> lock(m_);
    if (items_.empty()) return false;
    for (const auto& n : items_) gone_.insert(n.id);
    items_.clear();
    popups_.clear();
    ++version_;
    return true;
}

bool Store::markRead(int64_t id) {
    // Takes the one notification off the list, read as gone. The id is
    // remembered as one not to list again, so a later read of the same
    // database row does not put it back.
    std::lock_guard<std::mutex> lock(m_);
    for (auto it = items_.begin(); it != items_.end(); ++it) {
        if (it->id == id) {
            items_.erase(it);
            gone_.insert(id);
            popups_.erase(std::remove_if(popups_.begin(), popups_.end(),
                                         [id](const Notif& n) { return n.id == id; }),
                          popups_.end());
            ++version_;
            return true;
        }
    }
    return false;
}

void Store::markReplied(int64_t id) {
    std::lock_guard<std::mutex> lock(m_);
    for (auto& i : items_) {
        if (i.id == id) {
            if (!i.replied || i.unread) ++version_;
            i.replied = true;
            i.unread = false;  // an answered notification counts as read
            break;
        }
    }
}

void Store::addTest() {
    Notif n;
    n.id = -(int64_t)nowMs();
    n.app = "Test";
    n.title = "GTAndroid Link";
    n.body = "This is how a notification looks in the phone.";
    n.created = nowSec();
    n.seen = n.created;
    n.unread = true;
    {
        std::lock_guard<std::mutex> lock(m_);
        items_.insert(items_.begin(), n);
        ++version_;
    }
}

std::vector<Notif> Store::takePopups() {
    std::lock_guard<std::mutex> lock(m_);
    std::vector<Notif> out;
    out.swap(popups_);
    return out;
}

uint64_t Store::version() const {
    std::lock_guard<std::mutex> lock(m_);
    return version_;
}

bool Store::ready() const {
    std::lock_guard<std::mutex> lock(m_);
    return ready_;
}

std::string Store::lastError() const {
    std::lock_guard<std::mutex> lock(m_);
    return error_;
}

LinkStatus Store::status() const {
    std::lock_guard<std::mutex> lock(m_);
    if (!dbOk_)
        return {LinkState::NoWindows,
                error_.empty() ? "The Windows notification database could not be read" : error_};
    if (!phoneLinkProcess_)
        return {LinkState::NoWindows, "Phone Link is not running on Windows (PhoneExperienceHost.exe)"};
    if (!phoneLinkHandler_ && !phoneLinkSeen_)
        return {LinkState::NoPhone,
                "Phone Link is running, but no Android phone is linked to it (no Phone Link handler was found)"};
    if (!phoneLinkSeen_)
        return {LinkState::Connected, "Connected - waiting for the first notification from the phone"};
    return {LinkState::Connected, "Connected"};
}

void Store::setError(const std::string& error) {
    std::lock_guard<std::mutex> lock(m_);
    error_ = error;
    dbOk_ = false;
    const int64_t now = nowMs();
    if (error != lastError_ || now - lastErrorLog_ > 60000) {
        lastError_ = error;
        lastErrorLog_ = now;
        vlog("error: " + error);
    }
}

bool Store::poll() {
    // The notification database reader owns process-wide SQLite function
    // pointers and one-time logging flags. Serialize every refresh, even if a
    // future caller accidentally bypasses the poll worker.
    std::lock_guard<std::mutex> pollLock(pollMutex_);
    nameThisThread("reading the notification database");
    if (!loadSqlite()) {
        setError("winsqlite3.dll was not found");
        return false;
    }

    FilterCfg cfg;
    {
        std::lock_guard<std::mutex> lock(m_);
        cfg = cfg_;
    }

    bool foundPhoneLink = false;
    bool foundPhoneLinkHandler = false;
    bool scanPhoneLinkHandler = false;
    {
        std::lock_guard<std::mutex> lock(m_);
        scanPhoneLinkHandler = !phoneLinkHandler_;
    }

    const std::wstring live = dbPath();
    std::wstring use = live;
    const std::wstring dir = tempDir() + L"GTAndroidLink";
    CreateDirectoryW(dir.c_str(), nullptr);
    const std::wstring tmp = dir + L"\\wpndatabase.db";
    bool copied = copyDatabase(live, tmp);
    if (copied) {
        // The write-ahead log is where the newest changes live, dismissals
        // included. If it could not be taken along, the copy is an older
        // picture of the list and reading it puts dismissed notifications
        // back. The live file is read instead, where SQLite applies the log.
        const DWORD srcLog = GetFileAttributesW((live + L"-wal").c_str());
        const DWORD dstLog = GetFileAttributesW((tmp + L"-wal").c_str());
        if (srcLog != INVALID_FILE_ATTRIBUTES && dstLog == INVALID_FILE_ATTRIBUTES) {
            vlog("the notification log could not be copied, reading it in place");
            copied = false;
        }
    }
    if (copied) use = tmp;

    void* db = nullptr;
    const std::string path = wideToUtf8(use);
    int rc = g_sql.open_v2(path.c_str(), &db, kSqliteOpenReadonly, nullptr);
    if (rc != kSqliteOk && copied) {
        // A read-only connection can't always use a WAL copy; our copy is ours to open.
        if (db) {
            g_sql.close_v2(db);
            db = nullptr;
        }
        rc = g_sql.open_v2(path.c_str(), &db, 0, nullptr);
    }
    if (rc != kSqliteOk || !db) {
        std::string why = db && g_sql.errmsg ? g_sql.errmsg(db) : std::string();
        if (db) g_sql.close_v2(db);
        setError("can't open " + path + (why.empty() ? "" : ": " + why));
        return false;
    }
    if (g_sql.busy_timeout) g_sql.busy_timeout(db, 250);
    if (!g_loggedPath) {
        g_loggedPath = true;
        vlog("reading " + std::string(copied ? "a copy of " : "") + path);
    }

    // The toast text is in Notification.Payload; the app id and the handler
    // type are in NotificationHandler. Some builds name the columns differently,
    // so the query is tried in the shapes the Windows versions use.
    static const char* const kQueries[] = {
        // Some Windows schemas have a SecondaryId; the common schema does not.
        "SELECT n.rowid AS n_rowid, n.*, n.Type AS n_type, h.PrimaryId AS h_primary, h.SecondaryId AS h_secondary, "
        "h.HandlerType AS h_type "
        "FROM Notification n LEFT JOIN NotificationHandler h ON h.RecordId = n.HandlerId "
        "ORDER BY n.rowid DESC LIMIT 200",
        "SELECT n.rowid AS n_rowid, n.*, n.Type AS n_type, h.PrimaryId AS h_primary, "
        "h.HandlerType AS h_type "
        "FROM Notification n LEFT JOIN NotificationHandler h ON h.RecordId = n.HandlerId "
        "ORDER BY n.rowid DESC LIMIT 200",
        "SELECT n.rowid AS n_rowid, n.*, n.Type AS n_type, h.PrimaryId AS h_primary, h.SecondaryId AS h_secondary, "
        "h.Type AS h_type "
        "FROM Notification n LEFT JOIN NotificationHandler h ON h.RecordId = n.HandlerId "
        "ORDER BY n.rowid DESC LIMIT 200",
        "SELECT n.rowid AS n_rowid, n.*, n.Type AS n_type, h.PrimaryId AS h_primary, "
        "h.Type AS h_type "
        "FROM Notification n LEFT JOIN NotificationHandler h ON h.RecordId = n.HandlerId "
        "ORDER BY n.rowid DESC LIMIT 200",
        "SELECT rowid AS __rowid__, * FROM Notification ORDER BY rowid DESC LIMIT 200",
        "SELECT * FROM Notification ORDER BY Id DESC LIMIT 200",
        "SELECT * FROM Notification LIMIT 200",
    };
    std::string usedQuery;
    void* st = prepareAny(db, kQueries, (int)(sizeof(kQueries) / sizeof(kQueries[0])), usedQuery);
    if (!st) {
        std::string why = g_sql.errmsg ? g_sql.errmsg(db) : std::string();
        std::string tables;
        void* tst = nullptr;
        if (g_sql.prepare_v2(db, "SELECT name FROM sqlite_master WHERE type='table' ORDER BY name", -1,
                             &tst, nullptr) == kSqliteOk) {
            while (g_sql.step(tst) == kSqliteRow) {
                if (!tables.empty()) tables += ", ";
                tables += colText(tst, 0);
            }
            g_sql.finalize(tst);
        }
        g_sql.close_v2(db);
        setError("can't query notifications: " + (why.empty() ? "unknown error" : why) +
                 (tables.empty() ? "" : " (tables: " + tables + ")"));
        return false;
    }

    Schema schema;
    if (!readSchema(st, schema)) {
        g_sql.finalize(st);
        g_sql.close_v2(db);
        setError("the Notification table has no columns");
        return false;
    }

    if (!g_loggedSchema) {
        g_loggedSchema = true;
        std::string cols;
        for (const auto& n : schema.names) {
            if (!cols.empty()) cols += ",";
            cols += n;
        }
        vlog("schema: " + cols);
    }

    const bool dump = cfg.dump && !g_dumped;
    int rawLogged = 0;

    std::vector<Notif> found;
    while (g_sql.step(st) == kSqliteRow) {
        const int64_t rowid = schema.rowid >= 0 ? g_sql.column_int64(st, schema.rowid) : 0;
        int64_t id = rowid;
        if (schema.id >= 0) {
            int64_t v = g_sql.column_int64(st, schema.id);
            if (v > 0) id = v;
        }

        const std::string handlerType = schema.handler >= 0 ? trim(colText(st, schema.handler)) : "";
        const std::string notificationType =
            schema.notificationType >= 0 ? trim(colText(st, schema.notificationType)) : "";
        const std::string primary = schema.primary >= 0 ? trim(colText(st, schema.primary)) : "";
        const std::string secondary = schema.secondary >= 0 ? trim(colText(st, schema.secondary)) : "";
        const std::string payload = schema.payload >= 0 ? colAnyText(st, schema.payload) : "";

        std::vector<std::string> lines = xmlTexts(payload);
        if (lines.empty()) {
            for (int idx : schema.texts) {
                std::string t = trim(colText(st, idx));
                if (!t.empty()) lines.push_back(t);
            }
        }

        if (dump && rawLogged < 5) {
            ++rawLogged;
            vlogf("row id=%lld type=%s handlerType=%s primary=%s payload=%s", (long long)id,
                  notificationType.c_str(), handlerType.c_str(), primary.c_str(),
                  utf8Prefix(payload, 160).c_str());
        }

        // HandlerType identifies the source app class, not the notification
        // kind. For example, desktop apps use "app:desktop" for their toasts.
        // Notification.Type is the field that distinguishes toast/tile/badge.
        if (!notificationType.empty() && !containsI(notificationType, "toast")) continue;
        if (lines.empty()) continue;

        // A toast that Windows has expired is one the player has already been
        // shown and lost; the database keeps it until Windows cleans up, so
        // reading it again is what put months-old messages back on the phone.
        if (schema.expiry >= 0) {
            const int64_t expires = normalizeTime(g_sql.column_int64(st, schema.expiry));
            if (expires > 0 && expires < nowSec() - 60) continue;
        }

        const bool phoneLink = looksLikePhoneLink(primary, secondary) ||
                               containsI(payload, "yourphone") || containsI(payload, "crossdevice");
        if (phoneLink) {
            foundPhoneLink = true;
            if (g_phoneNameLine.empty() && !lines.empty()) ++g_firstLineCounts[trim(lines[0])];
        }

        // The phone app behind a toast. A known app's name ("WhatsApp" and
        // the rest) is looked for anywhere in the row first, so a toast from
        // Windows' own WhatsApp lands in its tab whatever shape the phone's
        // mirrored toasts come in. Then the phone's toast shapes: some
        // Windows builds lead with the phone app's own name, newer ones with
        // the phone's own name (the same one the handler's PrimaryId
        // carries); either way that first line is not the sender, and the
        // sender starts on the second line.
        std::string app = knownAppIn(primary + " " + secondary + " " + payload);
        const std::string first0 = trim(lines.empty() ? std::string() : lines[0]);
        const bool firstIsPhoneLine = phoneLink && lines.size() >= 2 && !first0.empty() &&
                                      (containsI(primary, first0) ||
                                       (!g_phoneNameLine.empty() && first0 == g_phoneNameLine) ||
                                       (!app.empty() && containsI(first0, app)));
        size_t firstLine = firstIsPhoneLine ? 1 : 0;
        if (app.empty()) {
            if (phoneLink && firstLine) {
                app = "Phone Link";  // the sender follows; nothing named the app
            } else if (phoneLink && lines.size() >= 2) {
                // An older toast: the app's own name first, where the phone
                // puts it.
                app = appFromLine(lines[0]);
                firstLine = 1;
            } else {
                app = appName(primary, secondary, payload);
            }
        }

        // What is shown. source 0: the social and messaging apps only, which
        // is what a phone's shade is for. The app is named from the toast,
        // and a toast whose words name one of these apps counts as well.
        // source 1: every app Phone Link mirrors - and the social apps from
        // Windows itself too, so a WhatsApp answered on the PC, which keeps
        // the phone quiet, is not lost. source 2: every Windows toast. The
        // per-app switches still apply.
        const bool social = isSocialApp(app) || isSocialApp(payload);
        if (cfg.source == 0 && !social) {
            if (dump && rawLogged < 10) {
                ++rawLogged;
                vlog("kept off the phone: " + app);
            }
            continue;
        }
        if (cfg.source == 1 && !phoneLink && !social) continue;

        if (app == "WhatsApp" && !cfg.whatsapp) continue;
        if (app == "Instagram" && !cfg.instagram) continue;
        if (app != "WhatsApp" && app != "Instagram" && !cfg.other) continue;

        Notif n;
        n.id = id;
        n.app = app;
        n.source = primary;
        n.created = schema.arrival >= 0 ? normalizeTime(g_sql.column_int64(st, schema.arrival)) : 0;

        // Phone Link toasts carry the phone app's name as the first line
        // ("WhatsApp", "Messages", ...), then the sender, then the message.
        // Keep the phone app as the category and the next line as the sender.
        std::string first = lines[firstLine];
        std::string rest;
        for (size_t i = firstLine + 1; i < lines.size(); ++i) {
            if (!rest.empty()) rest += ' ';
            rest += lines[i];
        }
        const bool firstIsCategory =
            !firstLine && lines.size() >= 2 && (containsI(first, app) || containsI(app, first));
        if (firstIsCategory) {
            n.title = lines[1];
            for (size_t i = 2; i < lines.size(); ++i) {
                if (!n.body.empty()) n.body += ' ';
                n.body += lines[i];
            }
        } else {
            n.title = first;
            n.body = rest;
        }
        n.title = singleLine(n.title);
        n.body = singleLine(n.body);
        found.push_back(n);
    }
    g_sql.finalize(st);

    // Learn the phone's own name, the line its toasts most often start with:
    // once several different toasts share it, it is the phone's name and not
    // an app's (a known app is named by its row anyway, so mistaking one
    // changes no label but the first line it occupies).
    if (g_phoneNameLine.empty()) {
        std::string best;
        int bestN = 0;
        for (const auto& kv : g_firstLineCounts)
            if (kv.second > bestN) {
                best = kv.first;
                bestN = kv.second;
            }
        if (bestN >= 3) {
            g_phoneNameLine = best;
            vlog("phone toasts start with the phone's own name: " + best);
        }
        g_firstLineCounts.clear();
    }

    // Phone Link's own handler in the database proves the phone is linked, even
    // before the first notification arrives.
    if (scanPhoneLinkHandler) {
        void* hst = nullptr;
        if (g_sql.prepare_v2(db, "SELECT * FROM NotificationHandler LIMIT 200", -1, &hst, nullptr) ==
            kSqliteOk) {
            const int cols = g_sql.column_count(hst);
            while (g_sql.step(hst) == kSqliteRow && !foundPhoneLinkHandler) {
                for (int i = 0; i < cols; ++i) {
                    const std::string v = colAnyText(hst, i);
                    if (containsI(v, "yourphone") || containsI(v, "crossdevice") ||
                        containsI(v, "phonelink") || containsI(v, "phonenumber")) {
                        foundPhoneLinkHandler = true;
                        break;
                    }
                }
            }
            g_sql.finalize(hst);
        }
    }

    g_sql.close_v2(db);
    if (dump) g_dumped = true;

    const bool phoneLinkProcess = phoneLinkRunning();

    // Merge into the store.
    setStage("merging the database rows into the list");
    std::vector<Notif> added;
    {
        std::lock_guard<std::mutex> lock(m_);
        phoneLinkSeen_ = phoneLinkSeen_ || foundPhoneLink;
        phoneLinkHandler_ = phoneLinkHandler_ || foundPhoneLinkHandler;
        phoneLinkProcess_ = phoneLinkProcess;
        for (auto& n : found) {
            if (gone_.find(n.id) != gone_.end()) continue;  // decided gone already
            if (!seen_.insert(n.id).second) continue;
            if (!footprints_.insert(fingerprintOf(n)).second) continue;  // same message already
            n.seen = nowSec();
            n.unread = !first_;
            items_.push_back(n);
            if (!first_) added.push_back(n);
        }

        if (!added.empty()) {
            std::stable_sort(items_.begin(), items_.end(),
                             [](const Notif& a, const Notif& b) { return a.id > b.id; });
            for (const auto& n : added) popups_.push_back(n);
        }

        // What the database holds right now. A notification leaves this set
        // when the phone dismisses it, or when it is cleared in Phone Link, and
        // it has to leave the list with it.
        //
        // The key cannot be "below the newest row still in the database": when
        // the phone dismisses the newest notification, the newest surviving row
        // is older than it, so the dismissed one would look like one that has
        // not been written yet and would never go. Instead an id is remembered
        // once it has actually been seen in the database, and only such a
        // remembered id is removed when it stops being there. A test
        // notification, or one that is filtered out of the list, was never in
        // that set and is never pruned by this.
        std::unordered_set<int64_t> live;
        live.reserve(found.size() * 2 + 8);
        int64_t oldest = 0;
        for (const auto& n : found) {
            live.insert(n.id);
            if (n.id > 0 && (oldest == 0 || n.id < oldest)) oldest = n.id;
        }
        for (int64_t id : live) dbSeen_.insert(id);

        // The query stops at 200 rows, so when it comes back full the oldest
        // rows may be missing and anything at or below them may still be in
        // the database. Only rows above that cut are judged.
        const bool wholeTable = found.size() < 200;
        const bool readWasReal = !found.empty();  // an empty read proves nothing
        const size_t before = items_.size();
        std::vector<int64_t> removed;
        items_.erase(std::remove_if(items_.begin(), items_.end(),
                                    [&](const Notif& n) {
                                        if (!readWasReal) return false;
                                        if (n.id <= 0) return false;
                                        if (dbSeen_.find(n.id) == dbSeen_.end()) return false;
                                        if (live.find(n.id) != live.end()) return false;
                                        if (!wholeTable && oldest > 0 && n.id <= oldest) return false;
                                        removed.push_back(n.id);
                                        return true;
                                    }),
                     items_.end());
        // Remembered as gone for as long as the game runs. Without this a later
        // read that still holds the row puts the notification back, which is
        // what made the list fill with the same old ones over and over.
        for (int64_t id : removed) gone_.insert(id);
        if (items_.size() != before) {
            std::unordered_set<int64_t> kept;
            kept.reserve(items_.size() * 2 + 8);
            for (const auto& n : items_) kept.insert(n.id);
            seen_ = kept;
            popups_.erase(std::remove_if(popups_.begin(), popups_.end(),
                                         [&](const Notif& n) {
                                             return n.id > 0 && kept.find(n.id) == kept.end();
                                         }),
                          popups_.end());
            ++version_;
        }

        if ((int)items_.size() > cfg.maxItems && cfg.maxItems > 0) {
            const size_t keep = (size_t)cfg.maxItems;
            items_.erase(items_.begin() + (std::min)(keep, items_.size()), items_.end());
        }

        if (dbSeen_.size() > 4000) {
            std::unordered_set<int64_t> keep;
            for (const auto& n : items_) keep.insert(n.id);
            dbSeen_.swap(keep);
        }
        if (seen_.size() > 4000) {
            std::unordered_set<int64_t> keep;
            for (const auto& n : items_) keep.insert(n.id);
            seen_.swap(keep);
        }
        first_ = false;
        ready_ = true;
        dbOk_ = true;
        error_.clear();
        if (!added.empty()) ++version_;
    }
    return !added.empty();
}

}  // namespace vs
