// Best-effort reply through the Windows notification itself.
//
// Windows has no API that lets one program answer another program's toast, so
// this drives the toast's own Reply box with UI Automation. When no toast is
// on screen it can open the notification centre for a moment (optional) or
// fall back to putting the text on the clipboard.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace vs {

struct ReplyResult {
    enum Kind { Sent = 0, Copied = 1, NoToast = 2, Failed = 3, Off = 4 };
    int kind = Failed;
    std::string detail;
};

class Replier {
public:
    // mode: 0 auto, 1 toast only, 2 clipboard only, 3 off
    void configure(int mode, bool openCenter);
    void send(const std::string& app, const std::string& title, const std::string& body,
              const std::wstring& text);
    bool take(ReplyResult& out);
    void stop();
    void push(const ReplyResult& r);

private:
    std::mutex m_;
    int mode_ = 0;
    std::atomic<bool> center_{false};
    std::vector<ReplyResult> results_;
    HANDLE thread_ = nullptr;
    std::atomic<bool> busy_{false};
    std::atomic<bool> run_{true};
};

}  // namespace vs
