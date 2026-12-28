// Best-effort reply through the Windows notification itself.
//
// Windows has no API that lets one program answer another program's toast, so
// this drives the toast's own Reply box with UI Automation. Everything is
// scoped to the one notification that matches the text: the reply box and the
// Send button are looked for inside that notification's own container, so no
// other control of the toast or the notification centre (the Do-not-disturb
// button among them) is ever touched. In the notification centre the box is
// hidden until the notification's Reply button is clicked; that is tried first.
// When no toast is on screen, the notification centre is opened through the
// taskbar's own button with UI Automation, read, and closed again; the text goes
// on the clipboard only when that finds nothing too. This never presses Win+N,
// Enter or Esc, because those keys go to the game.
#include "reply.hpp"

#include <algorithm>
#include <uiautomation.h>

#include "util.hpp"

namespace vs {

namespace {

struct Ctx {
    Replier* self = nullptr;
    std::string app, title, body;
    std::wstring text;
    bool allowCenter = true;  // reply mode 1 (toast only) leaves the centre alone
    bool loggedNames = false;  // what the windows held is said once per send
};

struct Ua {
    IUIAutomation* auto_ = nullptr;
    IUIAutomationElement* root = nullptr;
    IUIAutomationCondition* all = nullptr;
    IUIAutomationCondition* editCond = nullptr;
    IUIAutomationCondition* buttonCond = nullptr;

    bool init() {
        HRESULT hr = CoCreateInstance(CLSID_CUIAutomation8, nullptr, CLSCTX_INPROC_SERVER,
                                      IID_PPV_ARGS(&auto_));
        if (FAILED(hr) || !auto_) return false;
        do {
            hr = auto_->GetRootElement(&root);
            if (FAILED(hr) || !root) break;
            hr = auto_->CreateTrueCondition(&all);
            if (FAILED(hr) || !all) break;
            VARIANT v{};
            v.vt = VT_I4;
            v.lVal = UIA_EditControlTypeId;
            hr = auto_->CreatePropertyCondition(UIA_ControlTypePropertyId, v, &editCond);
            if (FAILED(hr) || !editCond) break;
            v.lVal = UIA_ButtonControlTypeId;
            hr = auto_->CreatePropertyCondition(UIA_ControlTypePropertyId, v, &buttonCond);
            if (FAILED(hr) || !buttonCond) break;
            return true;
        } while (false);
        release();
        return false;
    }
    void release() {
        if (buttonCond) buttonCond->Release(), buttonCond = nullptr;
        if (editCond) editCond->Release(), editCond = nullptr;
        if (all) all->Release(), all = nullptr;
        if (root) root->Release(), root = nullptr;
        if (auto_) auto_->Release(), auto_ = nullptr;
    }
    // How many elements a container has of a kind (edits or buttons).
    int count(IUIAutomationElement* container, IUIAutomationCondition* cond) {
        if (!container || !cond) return 0;
        IUIAutomationElementArray* arr = nullptr;
        if (FAILED(container->FindAll(TreeScope_Descendants, cond, &arr)) || !arr) return 0;
        int n = 0;
        arr->get_Length(&n);
        arr->Release();
        return n;
    }
    // The first element of a kind in a container, with its place in the array.
    IUIAutomationElement* firstOf(IUIAutomationElement* container, IUIAutomationCondition* cond,
                                  IUIAutomationElementArray** outArr = nullptr) {
        if (!container || !cond) return nullptr;
        IUIAutomationElementArray* arr = nullptr;
        if (FAILED(container->FindAll(TreeScope_Descendants, cond, &arr)) || !arr) return nullptr;
        IUIAutomationElement* e = nullptr;
        arr->GetElement(0, &e);
        if (!e || !outArr) arr->Release();
        else *outArr = arr;
        return e;
    }
    IUIAutomationElement* parent(IUIAutomationElement* e) {
        IUIAutomationTreeWalker* walker = nullptr;
        if (FAILED(auto_->get_ControlViewWalker(&walker)) || !walker) return nullptr;
        IUIAutomationElement* p = nullptr;
        walker->GetParentElement(e, &p);
        walker->Release();
        return p;
    }
};

std::wstring elemName(IUIAutomationElement* e) {
    BSTR b = nullptr;
    if (SUCCEEDED(e->get_CurrentName(&b)) && b) {
        std::wstring s(b, SysStringLen(b));
        SysFreeString(b);
        return s;
    }
    return std::wstring();
}

std::wstring elemClass(IUIAutomationElement* e) {
    BSTR b = nullptr;
    if (SUCCEEDED(e->get_CurrentClassName(&b)) && b) {
        std::wstring s(b, SysStringLen(b));
        SysFreeString(b);
        return s;
    }
    return std::wstring();
}

bool isWindowCandidate(IUIAutomationElement* w) {
    const std::wstring cls = elemClass(w);
    // Toasts and the notification centre live in windows of these classes:
    // CoreWindow covers the toast host and Windows 10's centre, and Windows 11
    // keeps its centre in an XAML island of Explorer's (XamlExplorerHost-
    // IslandWindow). Leaving that one out meant the centre was never searched,
    // which is where a notification is once its toast is gone - and so no
    // reply box was ever found after the first seconds.
    return cls.find(L"CoreWindow") != std::wstring::npos ||
           cls.find(L"ShellExperienceHost") != std::wstring::npos ||
           cls.find(L"ExplorerHost") != std::wstring::npos;
}

bool buttonsOf(IUIAutomationElement* container, IUIAutomationCondition* cond,
               IUIAutomationElementArray** arr);
bool isNamed(const std::wstring& name, const wchar_t* const* names, int count);
const wchar_t* const* sendNames();
extern const int kSendNames;

// Whitespace folded, so a body the toast wrapped differently still matches.
std::wstring squeeze(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t c : s)
        if (c != L' ' && c != L'\t' && c != L'\r' && c != L'\n') out.push_back(c);
    return out;
}

bool matchesText(const std::wstring& text, const std::wstring& title, const std::wstring& body) {
    // The centre and a toast name a notification by its parts, but a long
    // one is cut with an ellipsis, so a full prefix can stop matching before
    // the cut: try shorter and shorter prefixes, and the sender's name
    // squeezed of its spaces too, before saying the notification is not here.
    if (title.size() >= 2) {
        if (containsIW(text, title) || containsIW(squeeze(text), squeeze(title))) return true;
    }
    if (body.size() >= 6) {
        for (size_t take : {28u, 18u, 12u, 8u}) {
            if (take > body.size()) continue;
            const std::wstring prefix = body.substr(0, take);
            if (containsIW(text, prefix) || containsIW(squeeze(text), squeeze(prefix))) return true;
        }
    }
    return false;
}

bool hasSendButton(Ua& ua, IUIAutomationElement* container) {
    IUIAutomationElementArray* arr = nullptr;
    bool found = false;
    if (buttonsOf(container, ua.buttonCond, &arr)) {
        int n = 0;
        arr->get_Length(&n);
        for (int i = 0; i < n && !found; ++i) {
            IUIAutomationElement* b = nullptr;
            if (FAILED(arr->GetElement(i, &b)) || !b) continue;
            found = isNamed(elemName(b), sendNames(), kSendNames);
            b->Release();
        }
        arr->Release();
    }
    return found;
}

const wchar_t* const* sendNames() {
    static const wchar_t* const kNames[] = {
        L"Send", L"Send reply", L"Send message", L"Enviar", L"Invia", L"Invier",
        L"Senden", L"Envoyer", L"Trimite", L"Odosl",
        L"\x041E\x0442\x043F\x0440\x0430\x0432\x0438\x0442\x044C",  // Отправить
        L"\x53D1\x9001"                                              // 发送
    };
    return kNames;
}
inline constexpr int kSendNames = 12;

const wchar_t* const* replyNames() {
    static const wchar_t* const kNames[] = {
        L"Reply", L"Reply to", L"Antworten", L"Responder", L"R\x103spunde",  // Răspunde
        L"R\x233pondre",                                                      // Répondre
        L"Rispondi", L"Odpov\x11B\x100", L"V\x1E1b\x1EDF", L"Besvar",
        L"\x041E\x0442\x0432\x0435\x0442\x0438\x0442\x044C",  // Ответить
        L"\x56DE\x590D", L"\x56DE\x8986"                      // 回复, 回覆
    };
    return kNames;
}
constexpr int kReplyNames = 13;

bool isNamed(const std::wstring& name, const wchar_t* const* names, int count) {
    for (int i = 0; i < count; ++i)
        if (containsIW(name, names[i])) return true;
    return false;
}

// Every button of a container, with the array that holds them.
bool buttonsOf(IUIAutomationElement* container, IUIAutomationCondition* cond,
               IUIAutomationElementArray** arr) {
    if (!container || !cond) return false;
    return SUCCEEDED(container->FindAll(TreeScope_Descendants, cond, arr)) && *arr != nullptr;
}

// The deepest ancestor of the anchor (itself included) that holds at least one
// edit: that is the notification's own item, where its Reply box and Send
// button live. The buttons outside it - the centre's Do-not-disturb tile, the
// quick actions - are never touched.
IUIAutomationElement* containerWithEdit(Ua& ua, IUIAutomationElement* anchor) {
    IUIAutomationElement* node = anchor;
    for (int level = 0; node && level < 12; ++level) {
        if (ua.count(node, ua.editCond) > 0) return node;
        IUIAutomationElement* p = ua.parent(node);
        if (node != anchor) node->Release();
        node = p;
    }
    if (node && node != anchor) node->Release();
    return nullptr;
}

// The deepest ancestor that holds a Reply button, when the box is not expanded
// yet: the notification centre hides it until that button is clicked.
IUIAutomationElement* containerWithReplyButton(Ua& ua, IUIAutomationElement* anchor,
                                               IUIAutomationElement** replyButton) {
    IUIAutomationElement* node = anchor;
    for (int level = 0; node && level < 12; ++level) {
        IUIAutomationElementArray* arr = nullptr;
        if (buttonsOf(node, ua.buttonCond, &arr)) {
            int n = 0;
            arr->get_Length(&n);
            for (int i = 0; i < n && !*replyButton; ++i) {
                IUIAutomationElement* b = nullptr;
                if (SUCCEEDED(arr->GetElement(i, &b)) && b) {
                    if (isNamed(elemName(b), replyNames(), kReplyNames))
                        *replyButton = b;
                    else
                        b->Release();
                }
            }
            arr->Release();
            if (*replyButton) return node;
        }
        IUIAutomationElement* p = ua.parent(node);
        if (node != anchor) node->Release();
        node = p;
    }
    if (node && node != anchor) node->Release();
    return nullptr;
}

bool setEditValue(IUIAutomationElement* edit, const std::wstring& value) {
    IUnknown* unk = nullptr;
    if (FAILED(edit->GetCurrentPattern(UIA_ValuePatternId, &unk)) || !unk) return false;
    IUIAutomationValuePattern* vp = nullptr;
    HRESULT hr = unk->QueryInterface(IID_IUIAutomationValuePattern, (void**)&vp);
    unk->Release();
    if (FAILED(hr) || !vp) return false;
    BSTR b = SysAllocString(value.c_str());
    hr = vp->SetValue(b);
    SysFreeString(b);
    vp->Release();
    return SUCCEEDED(hr);
}

bool invokeButton(IUIAutomationElement* button) {
    IUnknown* unk = nullptr;
    if (FAILED(button->GetCurrentPattern(UIA_InvokePatternId, &unk)) || !unk) return false;
    IUIAutomationInvokePattern* ip = nullptr;
    HRESULT hr = unk->QueryInterface(IID_IUIAutomationInvokePattern, (void**)&ip);
    unk->Release();
    if (FAILED(hr) || !ip) return false;
    hr = ip->Invoke();
    ip->Release();
    return SUCCEEDED(hr);
}

// Types the text into the notification's own Reply box and presses its Send.
//
// Nothing here presses a key on the keyboard. A keystroke goes to whichever
// window Windows has in front, which while the game runs is the game, not the
// notification: an Enter meant for a Send button opens the game's phone menu
// instead, and the reply never leaves. UI Automation acts on the control
// itself, in its own process, so it works with the game in front.
bool answerInContainer(Ua& ua, IUIAutomationElement* container, const std::wstring& text) {
    IUIAutomationElement* edit = ua.firstOf(container, ua.editCond);
    if (!edit) return false;
    const bool typed = setEditValue(edit, text);
    edit->Release();
    if (!typed) return false;

    // The Send button of the same notification only, found by name.
    IUIAutomationElementArray* arr = nullptr;
    bool sent = false;
    if (buttonsOf(container, ua.buttonCond, &arr)) {
        int n = 0;
        arr->get_Length(&n);
        for (int i = 0; i < n; ++i) {
            IUIAutomationElement* b = nullptr;
            if (FAILED(arr->GetElement(i, &b)) || !b) continue;
            if (isNamed(elemName(b), sendNames(), kSendNames)) sent = invokeButton(b);
            b->Release();
            if (sent) break;
        }
        arr->Release();
    }
    return sent;
}

// Finds the notification whose text matches in a window and answers it. When
// nothing matches, it says what the window held, once per send, so a report
// names what the reply box was looked for in.
bool replyInWindow(Ua& ua, IUIAutomationElement* w, Ctx& ctx) {
    IUIAutomationElementArray* all = nullptr;
    if (FAILED(w->FindAll(TreeScope_Descendants, ua.all, &all)) || !all) return false;
    int n = 0;
    all->get_Length(&n);

    std::wstring titleW = utf8ToWide(ctx.title);
    if (titleW.empty() || containsIW(titleW, utf8ToWide(ctx.app))) titleW.clear();
    const std::wstring bodyW = utf8ToWide(ctx.body);
    if (titleW.empty() && bodyW.empty()) {
        all->Release();
        return false;
    }

    IUIAutomationElement* anchor = nullptr;
    std::vector<std::wstring> whatIsThere;  // named elements, for the log
    for (int i = 0; i < n && !anchor; ++i) {
        IUIAutomationElement* e = nullptr;
        if (FAILED(all->GetElement(i, &e)) || !e) continue;
        const std::wstring name = elemName(e);
        if (!name.empty() && matchesText(name, titleW, bodyW)) {
            anchor = e;
        } else {
            if (!name.empty() && whatIsThere.size() < 8) whatIsThere.push_back(name);
            e->Release();
        }
    }
    all->Release();
    if (!anchor) {
        // The centre names its notifications its own way on each Windows
        // build; one line of what it held says that way in the log, and the
        // next report can name why a match was missed.
        if (!ctx.loggedNames) {
            ctx.loggedNames = true;
            std::string names;
            for (const auto& nm : whatIsThere) {
                if (!names.empty()) names += " | ";
                names += utf8Prefix(wideToUtf8(nm), 60);
            }
            vlog("reply: a " + wideToUtf8(elemClass(w)) + " window with " + std::to_string(n) +
                 " elements held: " + (names.empty() ? std::string("(nothing named)") : names));
        }
    }
    if (!anchor) {
        // The words did not match, but if the window holds exactly one reply box
        // it can only be this notification's: use it rather than give up.
        IUIAutomationElementArray* edits = nullptr;
        if (SUCCEEDED(w->FindAll(TreeScope_Descendants, ua.editCond, &edits)) && edits) {
            int ne = 0;
            edits->get_Length(&ne);
            if (ne == 1) {
                IUIAutomationElement* edit = nullptr;
                if (SUCCEEDED(edits->GetElement(0, &edit)) && edit) {
                    IUIAutomationElement* box = containerWithEdit(ua, edit);
                    edit->Release();
                    if (box && hasSendButton(ua, box)) {
                        vlog("reply: no text match, answering in the only reply box on screen");
                        const bool ok = answerInContainer(ua, box, ctx.text);
                        box->Release();
                        if (ok) return true;
                    } else if (box) {
                        box->Release();
                    }
                }
            }
            edits->Release();
        }
        vlogf("reply: no notification matched %d elements", n);
        return false;
    }

    // Expanded: the box is already in the notification's item.
    IUIAutomationElement* container = containerWithEdit(ua, anchor);
    if (container) {
        const bool ok = answerInContainer(ua, container, ctx.text);
        container->Release();
        if (ok) return true;
        vlog("reply: found the notification but could not answer in it");
    }

    // Collapsed (the notification centre): click the item's own Reply button,
    // then answer in the item that has the box now.
    IUIAutomationElement* replyButton = nullptr;
    IUIAutomationElement* holder = containerWithReplyButton(ua, anchor, &replyButton);
    if (holder && replyButton && invokeButton(replyButton)) {
        replyButton->Release();
        replyButton = nullptr;
        holder->Release();
        holder = nullptr;
        Sleep(700);  // the box is made in the item; the old elements are stale
        IUIAutomationElementArray* all2 = nullptr;
        if (SUCCEEDED(w->FindAll(TreeScope_Descendants, ua.all, &all2)) && all2) {
            int n2 = 0;
            all2->get_Length(&n2);
            IUIAutomationElement* anchor2 = nullptr;
            for (int i = 0; i < n2 && !anchor2; ++i) {
                IUIAutomationElement* e = nullptr;
                if (FAILED(all2->GetElement(i, &e)) || !e) continue;
                const std::wstring name = elemName(e);
                if (!name.empty() && matchesText(name, titleW, bodyW))
                    anchor2 = e;
                else
                    e->Release();
            }
            all2->Release();
            if (anchor2) {
                IUIAutomationElement* container2 = containerWithEdit(ua, anchor2);
                anchor2->Release();
                if (container2) {
                    const bool ok = answerInContainer(ua, container2, ctx.text);
                    container2->Release();
                    if (ok) return true;
                }
            }
        }
    }
    if (replyButton) replyButton->Release();
    if (holder) holder->Release();
    return false;
}

// The taskbar's own Notification center button, at the clock end of it.
// Invoking it through UI Automation opens the centre the way Win+N does, but
// without a keystroke, which would go to the game in front. Invoking it again
// closes the centre. Windows 11 calls it "Notification center" and Windows 10
// called the pane "Action center"; the AutomationId names it on both.
IUIAutomationElement* notificationCenterButton(Ua& ua) {
    IUIAutomationElementArray* windows = nullptr;
    if (FAILED(ua.root->FindAll(TreeScope_Children, ua.all, &windows)) || !windows) return nullptr;
    int n = 0;
    windows->get_Length(&n);
    IUIAutomationElement* found = nullptr;
    for (int i = 0; i < n && !found; ++i) {
        IUIAutomationElement* w = nullptr;
        if (FAILED(windows->GetElement(i, &w)) || !w) continue;
        // The taskbar is Shell_TrayWnd on both Windows 10 and 11.
        if (_wcsicmp(elemClass(w).c_str(), L"Shell_TrayWnd") == 0) {
            IUIAutomationElementArray* buttons = nullptr;
            if (SUCCEEDED(w->FindAll(TreeScope_Descendants, ua.buttonCond, &buttons)) && buttons) {
                int m = 0;
                buttons->get_Length(&m);
                for (int j = 0; j < m && !found; ++j) {
                    IUIAutomationElement* b = nullptr;
                    if (FAILED(buttons->GetElement(j, &b)) || !b) continue;
                    BSTR id = nullptr;
                    bool hit = false;
                    if (SUCCEEDED(b->get_CurrentAutomationId(&id)) && id) {
                        hit = _wcsicmp(id, L"NotificationCenterButton") == 0 ||
                              _wcsicmp(id, L"ActionCenterButton") == 0 ||
                              _wcsicmp(id, L"SystemClockButton") == 0 ||
                              _wcsicmp(id, L"SystemNotificationCenterButton") == 0;
                        SysFreeString(id);
                    }
                    if (!hit) {
                        // Windows 11's clock button carries another id on some
                        // builds; its name still says what it opens.
                        const std::wstring name = elemName(b);
                        hit = containsIW(name, L"notific");
                    }
                    if (hit) found = b;  // kept for the caller, who releases it
                    else b->Release();
                }
                buttons->Release();
            }
        }
        w->Release();
    }
    windows->Release();
    return found;
}

bool replyOnce(Ua& ua, Ctx& ctx) {
    IUIAutomationElementArray* windows = nullptr;
    if (FAILED(ua.root->FindAll(TreeScope_Children, ua.all, &windows)) || !windows) return false;

    int n = 0;
    windows->get_Length(&n);
    bool sent = false;
    for (int i = 0; i < n && !sent; ++i) {
        IUIAutomationElement* w = nullptr;
        if (FAILED(windows->GetElement(i, &w)) || !w) continue;
        if (!isWindowCandidate(w)) {
            w->Release();
            continue;
        }
        sent = replyInWindow(ua, w, ctx);
        w->Release();
    }
    windows->Release();
    return sent;
}

DWORD WINAPI replyThread(void* p) {
    Ctx* ctx = static_cast<Ctx*>(p);
    nameThisThread("replying through UI Automation");
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    ReplyResult r;
    r.kind = ReplyResult::Failed;
    r.detail = "UI Automation not available";

    Ua ua;
    if (ua.init()) {
        vlog("reply: looking for the notification from " + ctx->app);
        // A toast animates in, and the reply box of a collapsed notification
        // is made a moment after its Reply button is pressed, so look a few
        // times before giving up on the notification being there at all.
        for (int attempt = 0; attempt < 4 && r.kind != ReplyResult::Sent; ++attempt) {
            if (attempt > 0) Sleep(250);
            if (replyOnce(ua, *ctx)) {
                r.kind = ReplyResult::Sent;
                r.detail = "Sent";
            }
        }

        // A toast is on screen for a few seconds. By the time the player has
        // read it on the phone and typed an answer it is usually gone, which is
        // why a reply so often ended on the clipboard. The notification centre
        // still holds it: open it through the taskbar's own button, which needs
        // no keystroke (Win+N would go to the game in front), and look there.
        // The button toggles, so the centre is closed again afterwards.
        if (r.kind != ReplyResult::Sent && ctx->allowCenter) {
            IUIAutomationElement* centre = notificationCenterButton(ua);
            const bool opened = centre && invokeButton(centre);
            vlog(opened ? "reply: opened the notification centre"
                        : "reply: the taskbar's notification centre button was not found");
            if (opened) Sleep(900);
            for (int attempt = 0; attempt < 4 && r.kind != ReplyResult::Sent; ++attempt) {
                if (attempt > 0) Sleep(300);
                if (replyOnce(ua, *ctx)) {
                    r.kind = ReplyResult::Sent;
                    r.detail = "Sent";
                }
            }
            if (opened) {
                Sleep(400);
                invokeButton(centre);  // the same button closes the centre
            }
            if (centre) centre->Release();
        }
        ua.release();
        if (r.kind != ReplyResult::Sent)
            vlog("reply: no reply was sent to " + ctx->app);
    }

    if (r.kind != ReplyResult::Sent) {
        if (setClipboardText(ctx->text)) {
            r.kind = ReplyResult::NoToast;
            r.detail = "No reply box found - copied to the clipboard";
        } else {
            r.kind = ReplyResult::Failed;
            r.detail = "No reply box found, and the clipboard was busy";
        }
    }

    if (SUCCEEDED(hr)) CoUninitialize();
    ctx->self->push(r);
    delete ctx;
    return 0;
}

}  // namespace

void Replier::configure(int mode) {
    std::lock_guard<std::mutex> lock(m_);
    mode_ = mode;
}

void Replier::push(const ReplyResult& r) {
    std::lock_guard<std::mutex> lock(m_);
    results_.push_back(r);
    busy_ = false;
}

void Replier::send(const std::string& app, const std::string& title, const std::string& body,
                   const std::wstring& text) {
    if (text.empty()) return;
    bool allowCenter = true;
    {
        std::lock_guard<std::mutex> lock(m_);
        allowCenter = mode_ == 0;  // Auto looks in the centre; toast-only does not
        if (mode_ == 3) {
            results_.push_back({ReplyResult::Off, "Reply is off"});
            return;
        }
        if (mode_ == 2) {
            if (setClipboardText(text))
                results_.push_back({ReplyResult::Copied, "Copied to the clipboard"});
            else
                results_.push_back({ReplyResult::Failed, "The clipboard was busy"});
            return;
        }
    }
    if (busy_.exchange(true)) {
        std::lock_guard<std::mutex> lock(m_);
        results_.push_back({ReplyResult::Failed, "A reply is already being sent"});
        return;
    }

    Ctx* ctx = new Ctx;
    ctx->self = this;
    ctx->app = app;
    ctx->title = title;
    ctx->body = body;
    ctx->text = text;
    ctx->allowCenter = allowCenter;

    HANDLE h = CreateThread(nullptr, 0, replyThread, ctx, 0, nullptr);
    if (!h) {
        busy_ = false;
        delete ctx;
        std::lock_guard<std::mutex> lock(m_);
        results_.push_back({ReplyResult::Failed, "Could not start the reply thread"});
        return;
    }
    std::lock_guard<std::mutex> lock(m_);
    if (thread_) CloseHandle(thread_);
    thread_ = h;
}

bool Replier::take(ReplyResult& out) {
    std::lock_guard<std::mutex> lock(m_);
    if (results_.empty()) return false;
    out = results_.front();
    results_.erase(results_.begin());
    return true;
}

void Replier::stop() {
    run_ = false;
    HANDLE h = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_);
        h = thread_;
        thread_ = nullptr;
    }
    if (h) {
        WaitForSingleObject(h, 3000);
        CloseHandle(h);
    }
}

}  // namespace vs
