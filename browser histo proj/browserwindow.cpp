// Owner: Shared team - Windows interface
#include <windows.h>
#include <dwmapi.h>
#include "BrowserHistory.h"
#pragma comment(lib, "dwmapi.lib")

static constexpr COLORREF background = RGB(4, 45, 47);
static constexpr COLORREF surface = RGB(4, 29, 31);
static constexpr COLORREF header = RGB(8, 59, 60);
static constexpr COLORREF accent = RGB(48, 232, 210);
static constexpr COLORREF edge = RGB(46, 122, 121);
static constexpr COLORREF textColor = RGB(239, 245, 238);

static void paintBox(HDC dc, RECT rect, COLORREF fill, COLORREF border) {
    HBRUSH brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, fill);
    FillRect(dc, &rect, brush);
    SetDCBrushColor(dc, border);
    FrameRect(dc, &rect, brush);
}

static string readField(HWND dialog, int id) {
    HWND field = GetDlgItem(dialog, id);
    wstring wide(GetWindowTextLengthW(field) + 1, L'\0');
    int length = GetWindowTextW(field, &wide[0], static_cast<int>(wide.size())); // FIX
    int bytes = WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, nullptr, 0, nullptr, nullptr);
    string value(bytes, '\0');
    if (bytes) WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, &value[0], bytes, nullptr, nullptr); // FIX
    return value;
}

static wstring displayText(const string& text) {
    int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    wstring value(length, L'\0');
    if (length) MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &value[0], length); // FIX
    if (length) value.pop_back();
    return value;
}

struct WindowState {
    HistoryList& history;
    HistoryFile& file;
    bool dirty = false;
    HBRUSH backdrop = CreateSolidBrush(background);
    HBRUSH panel = CreateSolidBrush(surface);
    HBRUSH heading = CreateSolidBrush(header);
    ~WindowState() {
        DeleteObject(backdrop);
        DeleteObject(panel);
        DeleteObject(heading);
    }
};

static void drawControl(const DRAWITEMSTRUCT& item) {
    HDC dc = item.hDC;
    RECT rect = item.rcItem;
    int saved = SaveDC(dc);
    SelectObject(dc, reinterpret_cast<HFONT>(SendMessage(item.hwndItem, WM_GETFONT, 0, 0)));
    SetBkMode(dc, TRANSPARENT);
    const UINT rowFlags = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
    if (item.CtlID == ID_PAGES) {
        bool selected = (item.itemState & ODS_SELECTED) != 0;
        paintBox(dc, rect, selected ? RGB(0, 0, 0) : surface, selected ? accent : RGB(15, 65, 66));
        const Node* page = reinterpret_cast<const Node*>(item.itemData);
        if (item.itemID != static_cast<UINT>(-1) && page) {
            RECT left = rect, right = rect;
            left.right = right.left = (rect.left + rect.right) / 2;
            left.left += 8;
            left.right -= 6;
            right.left += 8;
            right.right -= 6;
            SetTextColor(dc, selected ? accent : textColor);
            DrawTextW(dc, displayText(page->title).c_str(), -1, &left, rowFlags);
            DrawTextW(dc, displayText(page->url).c_str(), -1, &right, rowFlags);
            if (selected) {
                RECT stripe = rect;
                stripe.right = stripe.left + 4;
                SetDCBrushColor(dc, accent);
                FillRect(dc, &stripe, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            }
        }
    }
    else {
        bool primary = item.CtlID == ID_VISIT || item.CtlID == ID_RUN;
        bool disabled = (item.itemState & ODS_DISABLED) != 0;
        COLORREF fill = primary ? RGB(0, 0, 0) : surface;
        if (item.itemState & ODS_SELECTED) fill = header;
        paintBox(dc, rect, fill, disabled ? RGB(40, 79, 80) : primary ? accent : edge);
        SetTextColor(dc, disabled ? RGB(119, 153, 153) : primary ? accent : textColor);
        wchar_t label[64]{};
        GetWindowTextW(item.hwndItem, label, 64);
        const wchar_t* caption = item.CtlID == ID_BACK ? L"\u2190  &Back" :
            item.CtlID == ID_FORWARD ? L"&Forward  \u2192" : label;
        UINT flags = DT_SINGLELINE | DT_VCENTER | DT_CENTER;
        if (item.itemState & ODS_NOACCEL) flags |= DT_HIDEPREFIX;
        DrawTextW(dc, caption, -1, &rect, flags);
    }
    if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT)) {
        InflateRect(&rect, -3, -3);
        DrawFocusRect(dc, &rect);
    }
    RestoreDC(dc, saved);
}

static void refresh(HWND dialog, HistoryList& history) {
    HWND list = GetDlgItem(dialog, ID_PAGES);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    Node* page = history.getCurrent();
    while (page && page->prev) page = page->prev; // Find the first visible entry.
    while (page) {
        wstring row = displayText(page->title + "   |   " + page->url);
        LRESULT index = SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(row.c_str()));
        if (index >= 0) SendMessageW(list, LB_SETITEMDATA, index, reinterpret_cast<LPARAM>(page));
        page = page->next; // Display the next newer visit.
    }
    SendMessage(list, LB_SETCURSEL, history.getBackCount(), 0);
    EnableWindow(GetDlgItem(dialog, ID_BACK), history.canGoBack());
    EnableWindow(GetDlgItem(dialog, ID_FORWARD), history.canGoForward());
    EnableWindow(GetDlgItem(dialog, ID_DELETE), !history.isEmpty());
    EnableWindow(GetDlgItem(dialog, ID_CLEAR), !history.isEmpty());
}

static bool visitPage(HWND dialog, HistoryList& history) {
    string url = readField(dialog, ID_URL);
    if (url.find_first_not_of(" \t\r\n") == string::npos) {
        MessageBoxW(dialog, L"Enter a URL to visit.", L"Browser History", MB_OK | MB_ICONINFORMATION);
        SetFocus(GetDlgItem(dialog, ID_URL));
        return false;
    }
    string title = readField(dialog, ID_TITLE);
    if (title.find_first_not_of(" \t\r\n") == string::npos) title = url;
    history.visit(url, title);
    SetDlgItemTextW(dialog, ID_URL, L"");
    SetDlgItemTextW(dialog, ID_TITLE, L"");
    SetFocus(GetDlgItem(dialog, ID_URL));
    return true;
}

static void styleCaption(HWND dialog) {
    const COLORREF caption = RGB(3, 36, 38);
    DwmSetWindowAttribute(dialog, 35, &caption, sizeof(caption)); // Windows 11 caption color
    DwmSetWindowAttribute(dialog, 36, &textColor, sizeof(textColor));
    DwmSetWindowAttribute(dialog, 34, &edge, sizeof(edge));
}

static INT_PTR paintWindow(UINT message, WPARAM w, LPARAM l, WindowState* state) {
    if (message == WM_DRAWITEM) {
        drawControl(*reinterpret_cast<DRAWITEMSTRUCT*>(l));
        return TRUE;
    }
    if (message == WM_CTLCOLORDLG) return reinterpret_cast<INT_PTR>(state->backdrop);
    if (message == WM_CTLCOLORSTATIC || message == WM_CTLCOLOREDIT || message == WM_CTLCOLORLISTBOX) {
        int id = GetDlgCtrlID(reinterpret_cast<HWND>(l));
        bool band = id == ID_HISTORY_LABEL || id == ID_TITLE_COLUMN || id == ID_URL_COLUMN;
        bool panel = message != WM_CTLCOLORSTATIC || id == ID_RESULT;
        HDC dc = reinterpret_cast<HDC>(w);
        SetTextColor(dc, textColor);
        SetBkColor(dc, band ? header : panel ? surface : background);
        return reinterpret_cast<INT_PTR>(band ? state->heading : panel ? state->panel : state->backdrop);
    }
    return FALSE;
}

static void refreshAndSave(HWND dialog, WindowState& state) {
    HistoryList& history = state.history;
    refresh(dialog, history);
    state.dirty = !state.file.save(history);
    if (state.dirty) MessageBoxW(dialog, L"Saving failed. Check disk space and permissions.",
        L"Browser History", MB_ICONWARNING);
}

static void showToolStatus(HWND dialog, const HistoryList& history) {
    string status = "History tools    |    " + to_string(history.getSize()) + "/" +
        to_string(history.getCapacity()) + " visits    |    Undo steps: " + to_string(history.getUndoCount());
    SetWindowTextW(dialog, displayText(status).c_str());
}

static void showResult(HWND dialog, const string& result) {
    string lines;
    for (char ch : result) {
        if (ch == '\n') lines += '\r';
        lines += ch;
    }
    SetDlgItemTextW(dialog, ID_RESULT, displayText(lines).c_str());
}

static void selectTool(HWND dialog, const Tool& tool) {
    bool needsInput = *tool.prompt != '\0';
    string hint = needsInput ? tool.prompt : "No input needed.";
    if (tool.action == Action::Deduplicate) hint = "Keep the newest visit to each exact URL.";
    SetDlgItemTextW(dialog, ID_HINT, displayText(hint).c_str());
    SetDlgItemTextW(dialog, ID_ARGUMENT, L"");
    EnableWindow(GetDlgItem(dialog, ID_ARGUMENT), needsInput);
    SetDlgItemTextW(dialog, ID_RESULT, L"");
}

static INT_PTR CALLBACK handleTools(HWND dialog, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_INITDIALOG) {
        auto* state = reinterpret_cast<WindowState*>(l);
        SetWindowLongPtrW(dialog, DWLP_USER, l);
        styleCaption(dialog);
        showToolStatus(dialog, state->history);
        int selected = 0;
        for (int i = 0; i < toolCount; ++i) {
            wstring label = displayText(tools[i].label);
            SendDlgItemMessageW(dialog, ID_ACTION, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
            if (tools[i].action == Action::Statistics) selected = i;
        }
        SendDlgItemMessageW(dialog, ID_ACTION, CB_SETCURSEL, selected, 0);
        selectTool(dialog, tools[selected]);
        showResult(dialog, state->history.statistics());
        return TRUE;
    }

    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(dialog, DWLP_USER));
    if (!state) return FALSE;
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(w) == IDCANCEL)) {
        EndDialog(dialog, 0);
        return TRUE;
    }
    if (message != WM_COMMAND) return paintWindow(message, w, l, state);
    int index = static_cast<int>(SendDlgItemMessageW(dialog, ID_ACTION, CB_GETCURSEL, 0, 0));
    if (index < 0 || index >= toolCount) return FALSE;
    const Tool& tool = tools[index];
    if (LOWORD(w) == ID_ACTION && HIWORD(w) == CBN_SELCHANGE) {
        selectTool(dialog, tool);
        return TRUE;
    }
    if (LOWORD(w) != ID_RUN && LOWORD(w) != IDOK) return FALSE;
    string argument = readField(dialog, ID_ARGUMENT);
    if (tool.confirm) {
        string question = tool.label;
        if (!argument.empty()) question += ": " + argument;
        question += "?\nThis can remove saved visits and clear the undo stack.";
        if (MessageBoxW(dialog, displayText(question).c_str(), L"History tools",
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return TRUE;
    }
    string result;
    if (runTool(state->history, tool, argument, result)) {
        refreshAndSave(GetParent(dialog), *state);
        showToolStatus(dialog, state->history);
    }
    showResult(dialog, result);
    return TRUE;
}

static INT_PTR handleAction(HWND dialog, WPARAM w, WindowState& state) {
    HistoryList& history = state.history;
    int id = LOWORD(w);
    switch (id) {
    case ID_TOOLS:
        if (DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(ID_TOOLS_WINDOW),
            dialog, handleTools, reinterpret_cast<LPARAM>(&state)) == -1)
            MessageBoxW(dialog, L"Could not open history tools.", L"Browser History", MB_ICONERROR);
        return TRUE;
    case IDOK:
    case ID_VISIT:
        if (!visitPage(dialog, history)) return TRUE;
        break;
    case ID_BACK:
        if (!history.back()) return TRUE;
        break;
    case ID_FORWARD:
        if (!history.forward()) return TRUE;
        break;
    case ID_DELETE:
        if (!history.deleteCurrentPage()) return TRUE;
        break;
    case ID_CLEAR:
        if (MessageBoxW(dialog, L"Clear all saved pages?", L"Browser History",
            MB_YESNO | MB_DEFBUTTON2) != IDYES) return TRUE;
        history.clearHistory();
        break;
    case ID_PAGES: {
        if (HIWORD(w) != LBN_SELCHANGE) return FALSE;
        int index = static_cast<int>(SendDlgItemMessage(dialog, ID_PAGES, LB_GETCURSEL, 0, 0));
        if (index == LB_ERR) return TRUE;
        int delta = index - history.getBackCount();
        if (delta < 0) history.goBack(-delta);
        else history.goForward(delta);
        break;
    }
    default:
        return FALSE;
    }
    refreshAndSave(dialog, state);
    return TRUE;
}


static INT_PTR CALLBACK handleWindow(HWND dialog, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_MEASUREITEM) {
        auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(l);
        if (item->CtlID == ID_PAGES) {
            RECT unit{ 0, 0, 0, 19 };
            MapDialogRect(dialog, &unit);
            item->itemHeight = unit.bottom;
            return TRUE;
        }
    }
    if (message == WM_INITDIALOG) {
        auto* state = reinterpret_cast<WindowState*>(l);
        SetWindowLongPtrW(dialog, DWLP_USER, l);
        HICON icon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(ID_APP_ICON));
        SendMessageW(dialog, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
        SendMessageW(dialog, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
        refresh(dialog, state->history);
        styleCaption(dialog);
        return TRUE;
    }
    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(dialog, DWLP_USER));
    if (!state) return FALSE;
    if (message == WM_CLOSE || (message == WM_COMMAND && LOWORD(w) == IDCANCEL)) {
        if (state->dirty && !state->file.save(state->history) &&
            MessageBoxW(dialog, L"Saving failed. Close and lose unsaved changes?", L"Browser History",
                MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES) return TRUE;
        EndDialog(dialog, 0);
        return TRUE;
    }
    if (message != WM_COMMAND) return paintWindow(message, w, l, state);
    return handleAction(dialog, w, *state);
}

int runBrowserWindow(HistoryList& history, HistoryFile& file) {
    WindowState state{ history, file };
    if (DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(ID_HISTORY_WINDOW),
        nullptr, handleWindow, reinterpret_cast<LPARAM>(&state)) == -1) {
        MessageBoxW(nullptr, L"Could not open the history window.", L"Browser History", MB_ICONERROR);
        return 1;
    }
    return 0;
}
