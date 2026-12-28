// Reads Windows' notification database (the one Phone Link's mirrored
// notifications land in) and keeps the newest ones for the in-game phone.
#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

namespace vs {

struct Notif {
    int64_t id = 0;
    std::string app;     // WhatsApp, Instagram, Phone Link, ...
    std::string title;   // sender or first line
    std::string body;    // message text
    std::string source;  // the notification's app id, for the log
    int64_t created = 0; // unix seconds, when Windows got it
    int64_t seen = 0;    // unix seconds, when this mod first saw it
    bool unread = false;
    bool replied = false;
};

struct FilterCfg {
    // 0: only Phone Link's own notifications (ids with YourPhone/CrossDevice)
    // 1: those, plus toasts whose text names WhatsApp or Instagram (default)
    // 2: every Windows toast
    int source = 1;
    bool whatsapp = true;
    bool instagram = true;
    bool other = true;
    int maxItems = 60;
    // [debug] dump, handed over with the rest so the worker never reads the
    // plugin's INI itself.
    bool dump = false;
};

// What the link to the phone looks like right now.
enum class LinkState {
    Connected = 0,   // Phone Link is linked and the database is read
    NoPhone = 1,     // Phone Link runs, but no phone is linked to it
    NoWindows = 2,   // Phone Link is not running, or the database can't be read
};

struct LinkStatus {
    LinkState state = LinkState::NoWindows;
    std::string detail;
};

class Store {
public:
    void configure(const FilterCfg& cfg);

    // Reads the database. Call from a worker thread. True when the list changed.
    bool poll();

    std::vector<Notif> snapshot() const;
    size_t unread() const;
    // Read means gone, the way a phone's shade takes what was read away with
    // it: both take their notifications off the list, so nothing read stays on
    // the phone as a permanent card. False when there was nothing to take.
    bool markAllRead();
    bool markRead(int64_t id);
    void markReplied(int64_t id);
    void addTest();

    // The notifications that arrived since the last call, for the game's own
    // text-message card.
    std::vector<Notif> takePopups();

    uint64_t version() const;
    bool ready() const;
    std::string lastError() const;
    LinkStatus status() const;

private:
    void setError(const std::string& error);

    mutable std::mutex m_;
    std::mutex pollMutex_;
    FilterCfg cfg_;
    std::vector<Notif> items_;  // newest first
    std::unordered_set<int64_t> seen_;
    std::unordered_set<int64_t> dbSeen_;  // ids actually read out of the database
    std::unordered_set<int64_t> gone_;    // dropped ones that must not come back
    std::unordered_set<uint64_t> footprints_;  // what the listed ones say
    std::vector<Notif> popups_;
    uint64_t version_ = 1;
    bool first_ = true;
    bool ready_ = false;
    bool dbOk_ = false;
    bool phoneLinkHandler_ = false;  // Phone Link's own handler is in the database
    bool phoneLinkSeen_ = false;     // a notification from the phone was read
    bool phoneLinkProcess_ = false;  // PhoneExperienceHost.exe is running
    std::string error_;
    std::string lastError_;
    int64_t lastErrorLog_ = 0;
};

}  // namespace vs
