#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <cwctype>
#include <fstream>
#include <cstdio>
#include "Models.h"
#include "QuestionBank.h"
#include "Storage.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

using namespace CodeQuiz;

// -------------------- constants / IDs --------------------
#define IDC_NAV_DASH      101
#define IDC_NAV_QUIZ      102
#define IDC_NAV_RESULTS   103
#define IDC_NAV_ATTEMPTS  104
#define IDC_NAV_REPORT    105
#define IDC_NAV_DELETE    106
#define IDC_NAV_LOGOUT    107

#define IDC_LOGIN_NAME    201
#define IDC_LOGIN_CODE    202
#define IDC_LOGIN_BTN     203

#define IDC_SUBJECT_BASE  300
#define IDC_START_QUIZ    310

#define IDC_ANS_BASE      400
#define IDC_PREV          410
#define IDC_NEXT          411
#define IDC_EXIT_EXAM     412

#define IDC_REVIEW        500
#define IDC_RES_ALL       501
#define IDC_RES_PRINT     502
#define IDC_RES_EXCEL     503
#define IDC_RES_RESTART   504

#define IDC_ATT_COMBO     600
#define IDC_ATT_DELETE    601
#define IDC_ATT_EXCEL     602
#define IDC_ATT_TRY       603

#define IDC_REP_COMBO     700
#define IDC_REP_CALC      701
#define IDC_REP_EXPORT    702

#define TIMER_QUIZ        1
#define TIMER_RESTART     2

static const int WIN_W = 800;
static const int WIN_H = 500;
static const int SIDE_W = 184;

// colors
static COLORREF C_PRIMARY = RGB(29, 78, 216);
static COLORREF C_NAVY    = RGB(20, 36, 92);
static COLORREF C_BACK    = RGB(244, 247, 255);
static COLORREF C_SOFT    = RGB(227, 235, 255);
static COLORREF C_BORDER  = RGB(199, 212, 242);
static COLORREF C_GREENBG = RGB(220, 245, 229);
static COLORREF C_GREEN   = RGB(21, 128, 61);
static COLORREF C_REDBG   = RGB(253, 228, 228);
static COLORREF C_RED     = RGB(185, 28, 28);
static COLORREF C_SIDEBG  = RGB(11, 27, 77);
static COLORREF C_SIDECARD= RGB(24, 45, 108);
static COLORREF C_SIDEHOV = RGB(30, 52, 130);
static COLORREF C_SIDETXT = RGB(188, 202, 236);
static COLORREF C_ACCENT  = RGB(37, 99, 235);
static COLORREF C_LIGHT   = RGB(96, 165, 250);
static COLORREF C_WHITE   = RGB(255,255,255);

// -------------------- app state --------------------
enum Page { PAGE_LOGIN, PAGE_DASH, PAGE_QUIZ, PAGE_RESULTS, PAGE_ATTEMPTS, PAGE_REPORT, PAGE_RESTART };

struct BtnStyle {
    COLORREF bg;
    COLORREF fg;
    COLORREF border;
    int borderSize;
    bool center;
    int fontSize;
    bool bold;
};

static HINSTANCE g_hInst = NULL;
static HWND g_hMain = NULL;
static HWND g_hSide = NULL;
static HWND g_hContent = NULL;
static HWND g_hLoginPanel = NULL;
static HWND MakePanel(HWND parent, int x,int y,int w,int h, COLORREF bg);
static void TrackLayout(HWND hwnd, HWND parent, int x,int y,int w,int h, int fontSize, bool bold, bool isButton);
static HFONT g_hFont = NULL;
static HFONT g_hFontSmall = NULL;
static HFONT g_hFontBig = NULL;
static HFONT g_hFontTitle = NULL;
static HFONT g_hFontBtn = NULL;
static HFONT g_hFontNav = NULL;
static HFONT g_hFontNavBold = NULL;
static HFONT g_hFontIcon = NULL;

static Page g_page = PAGE_LOGIN;
static std::wstring g_studentName;
static std::wstring g_studentCode;
static std::wstring g_selectedSubject = L"C++";
static std::wstring g_quizSubject;
static std::vector<Question> g_questions;
static std::vector<int> g_answers;
static int g_current = 0;
static int g_seconds = 0;
static int g_attemptNumber = 0;
static bool g_finished = false;
static Attempt g_lastAttempt;
static bool g_hasLastAttempt = false;
static int g_restartTicks = 0;

static const wchar_t* SUBJECTS[6] = { L"C++", L"Python", L"Java", L"HTML", L"SQL", L"JavaScript" };

static HWND g_navBtns[7] = {};
static HWND g_userLabel = NULL;
static HWND g_signedLabel = NULL;
static HWND g_timeLabel = NULL;
static HWND g_restartBar = NULL;
static HWND g_reportCombo = NULL;
static HWND g_reportSummary = NULL;
static HWND g_attemptsCombo = NULL;
static HWND g_attemptsGrid = NULL;
static HWND g_lblCount = NULL;
static HWND g_lblBestScore = NULL;
static HWND g_lblBestTime = NULL;
static HWND g_loginName = NULL;
static HWND g_loginCode = NULL;

static std::map<HWND, BtnStyle> g_btnStyles;
static std::map<HWND, COLORREF> g_staticColors;
static std::map<HWND, COLORREF> g_staticBgs;
static std::map<HWND, HFONT> g_staticFonts;
static std::map<HWND, bool> g_staticCenter;

struct LayoutItem {
    HWND hwnd;
    RECT base;
    int baseFontSize;
    bool bold;
    bool isButton;
    bool isStatic;
};
static std::vector<LayoutItem> g_contentLayout;
static std::vector<LayoutItem> g_loginLayout;
static int g_contentBaseW = 830;
static int g_contentBaseH = 604;
static int g_loginBaseW = 800;
static int g_loginBaseH = 500;

static std::wstring FormatTime(int total) {
    wchar_t buf[16]; swprintf(buf, 16, L"%02d:%02d", total / 60, total % 60); return buf;
}
static std::wstring ToW(int v) { wchar_t b[32]; swprintf(b,32,L"%d",v); return b; }

static HFONT MakeFont(int size, bool bold, const wchar_t* face=L"Segoe UI") {
    return CreateFontW(-MulDiv(size, GetDeviceCaps(GetDC(NULL), LOGPIXELSY), 72), 0,0,0,
        bold?FW_BOLD:FW_NORMAL, FALSE,FALSE,FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH|FF_DONTCARE, face);
}

static void SetStaticStyle(HWND h, COLORREF fg, COLORREF bg=C_BACK, HFONT font=NULL, bool center=true) {
    g_staticColors[h]=fg; g_staticBgs[h]=bg; g_staticCenter[h]=center; if(font) g_staticFonts[h]=font;
}

static HWND MakeStatic(HWND parent, const std::wstring& text, int x,int y,int w,int h, int size, bool bold, COLORREF fg, COLORREF bg=C_BACK, bool center=true, DWORD extra=0) {
    HWND hCtl = CreateWindowW(L"STATIC", text.c_str(), WS_CHILD|WS_VISIBLE|SS_NOPREFIX|(center?SS_CENTER:SS_LEFT)|extra,
        x,y,w,h, parent, NULL, g_hInst, NULL);
    HFONT f = MakeFont(size,bold);
    SendMessage(hCtl, WM_SETFONT, (WPARAM)f, TRUE);
    SetStaticStyle(hCtl, fg, bg, f, center);
    TrackLayout(hCtl, parent, x,y,w,h, size, bold, false);
    return hCtl;
}

static HWND MakeButton(HWND parent, const std::wstring& text, int x,int y,int w,int h, int id, COLORREF bg, COLORREF fg, COLORREF border, int borderSize=1, int fontSize=10, bool bold=true) {
    HWND hBtn = CreateWindowW(L"BUTTON", text.c_str(), WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
        x,y,w,h, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
    BtnStyle s; s.bg=bg; s.fg=fg; s.border=border; s.borderSize=borderSize; s.center=true; s.fontSize=fontSize; s.bold=bold;
    g_btnStyles[hBtn]=s;
    TrackLayout(hBtn, parent, x,y,w,h, fontSize, bold, true);
    return hBtn;
}

static void SetBtnStyle(HWND hBtn, COLORREF bg, COLORREF fg, COLORREF border, int borderSize=1) {
    BtnStyle s = g_btnStyles[hBtn]; s.bg=bg; s.fg=fg; s.border=border; s.borderSize=borderSize; g_btnStyles[hBtn]=s;
    InvalidateRect(hBtn, NULL, TRUE);
}

static bool IsDescendantOf(HWND child, HWND parent) {
    if (!parent) return false;
    HWND cur = child;
    while (cur) {
        if (cur == parent) return true;
        cur = GetParent(cur);
    }
    return false;
}

static void TrackLayout(HWND hwnd, HWND parent, int x,int y,int w,int h, int fontSize, bool bold, bool isButton) {
    LayoutItem it;
    it.hwnd = hwnd;
    it.base.left = x; it.base.top = y; it.base.right = x+w; it.base.bottom = y+h;
    it.baseFontSize = fontSize;
    it.bold = bold;
    it.isButton = isButton;
    it.isStatic = !isButton;
    if (IsDescendantOf(parent, g_hContent) || parent == g_hContent) g_contentLayout.push_back(it);
    else if (IsDescendantOf(parent, g_hLoginPanel) || parent == g_hLoginPanel) g_loginLayout.push_back(it);
}

static HWND MakeEdit(HWND parent, int x,int y,int w,int h, int id, bool password=false) {
    DWORD style = WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL|WS_BORDER;
    if (password) style |= ES_PASSWORD;
    HWND e = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", style, x,y,w,h, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
    SendMessage(e, WM_SETFONT, (WPARAM)MakeFont(12,false), TRUE);
    TrackLayout(e, parent, x,y,w,h, 12, false, false);
    return e;
}

static HWND MakeCombo(HWND parent, int x,int y,int w,int h, int id) {
    HWND c = CreateWindowW(L"COMBOBOX", L"", WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,
        x,y,w,h, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
    SendMessage(c, WM_SETFONT, (WPARAM)MakeFont(11,false), TRUE);
    TrackLayout(c, parent, x,y,w,h, 11, false, false);
    return c;
}

static std::wstring GetText(HWND h) {
    int len = GetWindowTextLengthW(h);
    std::wstring s(len, L'\0');
    GetWindowTextW(h, &s[0], len+1);
    return s;
}
static std::wstring Trim(const std::wstring& s) {
    size_t a=0; while(a<s.size() && iswspace(s[a])) a++;
    size_t b=s.size(); while(b>a && iswspace(s[b-1])) b--;
    return s.substr(a,b-a);
}

static void EraseStylesFor(HWND h) {
    g_btnStyles.erase(h);
    g_staticColors.erase(h);
    g_staticBgs.erase(h);
    g_staticFonts.erase(h);
    g_staticCenter.erase(h);
}

static void ClearChildren(HWND parent) {
    if (!parent) return;
    HWND child = GetWindow(parent, GW_CHILD);
    std::vector<HWND> kids;
    while (child) { kids.push_back(child); child = GetWindow(child, GW_HWNDNEXT); }
    for (size_t i=0;i<kids.size();i++) {
        // erase styles for grandchildren won't happen, but we only nest one level (panels)
        // also erase for this child
        // if child itself is a container panel, clear its children too
        ClearChildren(kids[i]);
        EraseStylesFor(kids[i]);
        DestroyWindow(kids[i]);
    }
}

static void ApplyLayout(std::vector<LayoutItem>& items, int baseW, int baseH, int curW, int curH) {
    if (baseW <= 0 || baseH <= 0 || curW <= 0 || curH <= 0) return;
    double sx = (double)curW / (double)baseW;
    double sy = (double)curH / (double)baseH;
    double sf = sx < sy ? sx : sy;
    if (sf < 0.6) sf = 0.6;
    if (sf > 2.2) sf = 2.2;
    for (size_t i=0;i<items.size();i++) {
        LayoutItem& it = items[i];
        if (!it.hwnd || !IsWindow(it.hwnd)) continue;
        int x = (int)(it.base.left * sx);
        int y = (int)(it.base.top * sy);
        int w = (int)((it.base.right - it.base.left) * sx);
        int h = (int)((it.base.bottom - it.base.top) * sy);
        if (w < 20) w = 20;
        if (h < 16) h = 16;
        MoveWindow(it.hwnd, x, y, w, h, TRUE);

        // scale font
        if (it.baseFontSize > 0) {
            int newSize = (int)(it.baseFontSize * sf);
            if (newSize < 7) newSize = 7;
            HFONT f = MakeFont(newSize, it.bold);
            SendMessage(it.hwnd, WM_SETFONT, (WPARAM)f, TRUE);
            if (it.isButton) {
                std::map<HWND,BtnStyle>::iterator bs = g_btnStyles.find(it.hwnd);
                if (bs != g_btnStyles.end()) { bs->second.fontSize = newSize; bs->second.bold = it.bold; }
                InvalidateRect(it.hwnd, NULL, TRUE);
            } else {
                g_staticFonts[it.hwnd] = f;
                InvalidateRect(it.hwnd, NULL, TRUE);
            }
        } else {
            InvalidateRect(it.hwnd, NULL, TRUE);
        }
    }
}

static void LayoutContent() {
    if (!g_hContent) return;
    RECT rc; GetClientRect(g_hContent, &rc);
    ApplyLayout(g_contentLayout, g_contentBaseW, g_contentBaseH, rc.right-rc.left, rc.bottom-rc.top);
}
static void LayoutLogin() {
    if (!g_hLoginPanel) return;
    RECT rc; GetClientRect(g_hLoginPanel, &rc);
    ApplyLayout(g_loginLayout, g_loginBaseW, g_loginBaseH, rc.right-rc.left, rc.bottom-rc.top);
    // also resize brand panel to full height of login panel
    // brand is the first child panel of loginPanel; easier handle via stored layout not needed
}

static void ClearContent() {
    KillTimer(g_hMain, TIMER_QUIZ);
    KillTimer(g_hMain, TIMER_RESTART);
    g_timeLabel = NULL;
    g_restartBar = NULL;
    g_reportCombo = NULL;
    g_reportSummary = NULL;
    g_attemptsCombo = NULL;
    g_attemptsGrid = NULL;
    g_lblCount = NULL; g_lblBestScore = NULL; g_lblBestTime = NULL;
    ClearChildren(g_hContent);
    g_contentLayout.clear();
}

static void FillRectColor(HDC hdc, RECT rc, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(hdc, &rc, b);
    DeleteObject(b);
}

static void DrawRoundRect(HDC hdc, RECT rc, COLORREF fill, COLORREF border, int radius=10) {
    HBRUSH b = CreateSolidBrush(fill);
    HPEN p = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ ob = SelectObject(hdc,b);
    HGDIOBJ op = SelectObject(hdc,p);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    SelectObject(hdc, ob); SelectObject(hdc, op);
    DeleteObject(b); DeleteObject(p);
}

static bool Confirm(const std::wstring& msg) {
    return MessageBoxW(g_hMain, msg.c_str(), L"CodeQuiz", MB_YESNO | MB_ICONQUESTION) == IDYES;
}
static void Info(const std::wstring& msg) {
    MessageBoxW(g_hMain, msg.c_str(), L"CodeQuiz", MB_OK | MB_ICONINFORMATION);
}

static bool ExamActive() { return !g_questions.empty() && !g_finished; }

static int CountCorrect() {
    int n=0; for(size_t i=0;i<g_questions.size();i++) if(g_answers[i]==g_questions[i].Correct) n++; return n;
}
static int CountAnswered() {
    int n=0; for(size_t i=0;i<g_answers.size();i++) if(g_answers[i]!=-1) n++; return n;
}

static void LayoutSidebar();
static void ShowLogin();
static void ShowDashboard();
static void ShowQuiz();
static void ShowResults();
static void ShowAttempts();
static void ShowReport();
static void ShowRestart();
static void StartQuiz(const std::wstring& subject);
static void FinishQuiz();
static void FillAttempts();
static void FillReport();

static void SetNavActive(int active) {
    for (int i=0;i<7;i++) {
        bool on = (i == active);
        if (g_navBtns[i]) {
            SetBtnStyle(g_navBtns[i], on?C_ACCENT:C_SIDEBG, on?C_WHITE:C_SIDETXT, on?C_ACCENT:C_SIDEBG, 0);
            EnableWindow(g_navBtns[i], !ExamActive() || i == 1);
        }
    }
}

static void OpenPage(int navIndex) {
    ClearContent();
    SetNavActive(navIndex);
}

static void OnNavigate(int index) {
    switch(index) {
    case 0: ShowDashboard(); break;
    case 1:
        if (g_questions.empty()) Info(L"Choose a subject and press Start Quiz first.");
        else ShowQuiz();
        break;
    case 2:
        if (!g_finished) Info(L"Finish a quiz first to see the results.");
        else ShowResults();
        break;
    case 3: ShowAttempts(); break;
    case 4: ShowReport(); break;
    case 5: /* delete account handled by command */ break;
    case 6: /* logout */ break;
    }
}

static void DoLogout() {
    if (!Confirm(L"Do you want to log out?")) return;
    KillTimer(g_hMain, TIMER_QUIZ);
    KillTimer(g_hMain, TIMER_RESTART);
    g_questions.clear(); g_answers.clear();
    g_hasLastAttempt = false; g_finished = false;
    g_selectedSubject = SUBJECTS[0];
    g_studentName.clear(); g_studentCode.clear();
    ShowLogin();
}

static void DoDeleteAccount() {
    std::wstring msg = L"Permanently delete the account for " + g_studentName + L" (Code: " + g_studentCode + L") and ALL quiz attempts?\r\n\r\nThis action cannot be undone.";
    if (!Confirm(msg)) return;
    if (!Confirm(L"Final confirmation: delete this account and remove it from the class report and Excel file?")) return;
    KillTimer(g_hMain, TIMER_QUIZ);
    KillTimer(g_hMain, TIMER_RESTART);
    if (!Storage::DeleteAccount(g_studentCode)) {
        Info(L"The account could not be deleted. Please try again.");
        return;
    }
    g_studentName.clear(); g_studentCode.clear();
    g_questions.clear(); g_answers.clear();
    g_hasLastAttempt = false; g_finished = false;
    g_selectedSubject = SUBJECTS[0];
    Info(L"Your account and all associated attempts have been deleted.");
    ShowLogin();
}

static void CreateSidebar() {
    g_hSide = MakePanel(g_hMain, 0,0,SIDE_W,WIN_H, C_SIDEBG);

    // logo block
    HWND logo = MakeStatic(g_hSide, L"</>", 14, 20, 44, 44, 12, true, C_WHITE, C_ACCENT, true);
    MakeStatic(g_hSide, L"CodeQuiz", 64, 20, 118, 26, 13, true, C_WHITE, C_SIDEBG, false);
    MakeStatic(g_hSide, L"Programming Quiz", 64, 44, 118, 20, 8, false, C_SIDETXT, C_SIDEBG, false);

    // nav buttons
    const wchar_t* names[7] = { L"Dashboard", L"Quiz", L"Results", L"Attempts", L"Report", L"Delete Account", L"Logout" };
    int ids[7] = { IDC_NAV_DASH, IDC_NAV_QUIZ, IDC_NAV_RESULTS, IDC_NAV_ATTEMPTS, IDC_NAV_REPORT, IDC_NAV_DELETE, IDC_NAV_LOGOUT };
    for (int i=0;i<7;i++) {
        int top = (i==6) ? (WIN_H - 50) : (92 + i*42);
        g_navBtns[i] = MakeButton(g_hSide, names[i], 12, top, 160, 38, ids[i], C_SIDEBG, C_SIDETXT, C_SIDEBG, 0, 10, false);
    }

    // user card labels
    g_signedLabel = MakeStatic(g_hSide, L"SIGNED IN AS", 12, WIN_H-130+5, 160, 16, 8, true, C_SIDETXT, C_SIDECARD, true);
    g_userLabel = MakeStatic(g_hSide, L"", 16, WIN_H-130+24, 152, 44, 9, true, C_WHITE, C_SIDECARD, true);
}

static void ShowLogin() {
    g_page = PAGE_LOGIN;
    if (g_hSide) ShowWindow(g_hSide, SW_HIDE);
    if (g_hContent) ShowWindow(g_hContent, SW_HIDE);
    if (g_hLoginPanel) { ClearChildren(g_hLoginPanel); EraseStylesFor(g_hLoginPanel); DestroyWindow(g_hLoginPanel); g_hLoginPanel = NULL; g_loginLayout.clear(); }

    RECT rc; GetClientRect(g_hMain, &rc);
    int ww = rc.right - rc.left; if (ww <= 0) ww = WIN_W;
    int hh = rc.bottom - rc.top; if (hh <= 0) hh = WIN_H;
    g_hLoginPanel = MakePanel(g_hMain, 0,0, ww, hh, C_WHITE);

    // left brand panel
    HWND brand = MakePanel(g_hLoginPanel, 0,0, 340, hh, C_SIDEBG);
    MakeStatic(brand, L"</>", 38, 60, 64, 64, 18, true, C_WHITE, C_ACCENT, true);
    MakeStatic(brand, L"CodeQuiz", 34, 136, 290, 48, 26, true, C_WHITE, C_SIDEBG, false);
    MakeStatic(brand, L"Test your programming knowledge and challenge yourself!", 38, 188, 280, 56, 11, false, C_SIDETXT, C_SIDEBG, false);
    MakeStatic(brand, L"6 subjects, 15 questions each", 38, 272, 290, 26, 10, true, C_WHITE, C_SIDEBG, false);
    MakeStatic(brand, L"Timer and instant feedback", 38, 302, 290, 26, 10, true, C_WHITE, C_SIDEBG, false);
    MakeStatic(brand, L"Every result is saved to Excel", 38, 332, 290, 26, 10, true, C_WHITE, C_SIDEBG, false);

    // right form
    MakeStatic(g_hLoginPanel, L"Student Login", 378, 64, 340, 44, 20, true, C_NAVY, C_WHITE, false);
    MakeStatic(g_hLoginPanel, L"Enter your name and code to start the quiz.", 380, 110, 360, 26, 10, false, RGB(66,82,127), C_WHITE, false);
    MakeStatic(g_hLoginPanel, L"Student name", 378, 166, 340, 24, 10, true, C_NAVY, C_WHITE, false);
    g_loginName = MakeEdit(g_hLoginPanel, 380, 194, 300, 32, IDC_LOGIN_NAME);
    MakeStatic(g_hLoginPanel, L"Student code", 378, 246, 340, 24, 10, true, C_NAVY, C_WHITE, false);
    g_loginCode = MakeEdit(g_hLoginPanel, 380, 274, 300, 32, IDC_LOGIN_CODE);
    MakeButton(g_hLoginPanel, L"Login", 380, 336, 300, 48, IDC_LOGIN_BTN, C_PRIMARY, C_WHITE, C_PRIMARY, 1, 11, true);
    LayoutLogin();
    SetFocus(g_loginName);
}

static void DoLogin() {
    std::wstring name = Trim(GetText(g_loginName));
    std::wstring code = Trim(GetText(g_loginCode));

    bool nameOk = name.size() >= 3;
    for (size_t i=0;i<name.size();i++) if (!iswalpha(name[i]) && name[i] != L' ') { nameOk = false; break; }
    if (!nameOk) {
        Info(L"Enter your name (at least 3 letters, letters and spaces only).");
        SetFocus(g_loginName);
        return;
    }

    bool codeOk = code.size() >= 3 && code.size() <= 10 && code[0] != L'0';
    for (size_t i=0;i<code.size();i++) if (code[i] < L'0' || code[i] > L'9') { codeOk = false; break; }
    if (!codeOk) {
        Info(L"Enter your code (3 to 10 digits, not starting with 0).");
        SetFocus(g_loginCode);
        return;
    }

    if (!Storage::Login(code, name)) return;

    g_studentName = name;
    g_studentCode = code;
    std::wstring info = name + L"\r\nCode: " + code;
    SetWindowTextW(g_userLabel, info.c_str());

    if (g_hLoginPanel) { ClearChildren(g_hLoginPanel); EraseStylesFor(g_hLoginPanel); DestroyWindow(g_hLoginPanel); g_hLoginPanel = NULL; g_loginLayout.clear(); }
    ShowWindow(g_hSide, SW_SHOW);
    ShowWindow(g_hContent, SW_SHOW);
    ShowDashboard();
}

static void ShowDashboard() {
    g_page = PAGE_DASH;
    OpenPage(0);

    std::wstring title = L"Welcome, " + g_studentName;
    MakeStatic(g_hContent, title, 28, 24, 610, 52, 20, true, C_NAVY, C_BACK, false);
    MakeStatic(g_hContent, L"Test your programming knowledge and challenge yourself!", 32, 78, 600, 26, 11, false, C_NAVY, C_BACK, false);
    MakeStatic(g_hContent, L"Choose a Subject", 30, 136, 300, 32, 13, true, C_NAVY, C_BACK, false);

    const wchar_t* badges[6] = { L"C++", L"Py", L"Jv", L"H", L"DB", L"JS" };
    for (int i=0;i<6;i++) {
        std::wstring text = std::wstring(L"  ") + SUBJECTS[i] + L"\r\n  15 Questions";
        int x = 32 + (i % 3) * 260;
        int y = 180 + (i / 3) * 120;
        bool selected = (g_selectedSubject == SUBJECTS[i]);
        HWND b = MakeButton(g_hContent, text, x, y, 246, 104, IDC_SUBJECT_BASE + i,
            selected?C_SOFT:C_WHITE, C_NAVY, selected?C_PRIMARY:C_BORDER, selected?2:1, 11, true);
        // store badge char in window text still ok; we draw normally
        (void)badges;
    }

    MakeButton(g_hContent, L"Start Quiz", 305, 440, 220, 48, IDC_START_QUIZ, C_PRIMARY, C_WHITE, C_PRIMARY, 1, 12, true);
    LayoutContent();
}

static void SelectSubject(int index) {
    if (index < 0 || index > 5) return;
    g_selectedSubject = SUBJECTS[index];
    // refresh dashboard
    if (g_page == PAGE_DASH) ShowDashboard();
}

static void StartQuiz(const std::wstring& subject) {
    g_quizSubject = subject;
    g_questions = QuestionBank::Get(subject);
    g_answers.assign(g_questions.size(), -1);
    g_current = 0;
    g_seconds = 0;
    g_finished = false;
    g_attemptNumber = (int)Storage::LoadStudent(g_studentCode, subject).size() + 1;
    ShowQuiz();
}

static void ShowQuiz() {
    g_page = PAGE_QUIZ;
    OpenPage(1);

    if (g_questions.empty()) { Info(L"No questions loaded."); ShowDashboard(); return; }
    Question& q = g_questions[g_current];
    int chosen = g_answers[g_current];
    bool reveal = g_finished || chosen != -1;

    // top bar
    MakeStatic(g_hContent, g_quizSubject + L" Quiz", 28, 16, 160, 52, 12, true, C_NAVY, C_WHITE, false, SS_CENTERIMAGE);
    MakeStatic(g_hContent, L"Attempt " + ToW(g_attemptNumber), 196, 16, 90, 52, 10, false, C_NAVY, C_WHITE, false, SS_CENTERIMAGE);
    g_timeLabel = MakeStatic(g_hContent, L"Time " + FormatTime(g_seconds), 290, 16, 120, 52, 11, true, C_PRIMARY, C_WHITE, false, SS_CENTERIMAGE);
    MakeStatic(g_hContent, L"Question " + ToW(g_current+1) + L" of " + ToW((int)g_questions.size()), 414, 16, 150, 52, 10, false, C_NAVY, C_WHITE, false, SS_CENTERIMAGE);

    std::wstring exitText = g_finished ? L"Close" : L"Exit Exam";
    MakeButton(g_hContent, exitText, 690, 24, 112, 36, IDC_EXIT_EXAM, C_WHITE, C_RED, C_RED, 1, 10, true);

    // prompt
    HWND prompt = CreateWindowW(L"STATIC", q.Prompt.c_str(), WS_CHILD|WS_VISIBLE|SS_CENTER|SS_NOPREFIX,
        28, 80, 774, 110, g_hContent, NULL, g_hInst, NULL);
    HFONT fPrompt = MakeFont(15,true);
    SendMessage(prompt, WM_SETFONT, (WPARAM)fPrompt, TRUE);
    SetStaticStyle(prompt, C_NAVY, C_SOFT, fPrompt, true);
    TrackLayout(prompt, g_hContent, 28, 80, 774, 110, 15, true, false);

    // answers
    const wchar_t* letters[4] = { L"A", L"B", L"C", L"D" };
    for (int i=0;i<4;i++) {
        std::wstring text = std::wstring(letters[i]) + L"     " + q.Options[i];
        COLORREF bg=C_WHITE, fg=C_NAVY, border=C_BORDER; int bsize=1;
        if (reveal && i == q.Correct) {
            text = text + L"    \x2713";
            bg=C_GREENBG; fg=C_GREEN; border=C_GREEN; bsize=2;
        } else if (reveal && i == chosen) {
            text = text + L"    \x2717";
            bg=C_REDBG; fg=C_RED; border=C_RED; bsize=2;
        }
        HWND b = MakeButton(g_hContent, text, 28 + (i%2)*394, 204 + (i/2)*84, 380, 70, IDC_ANS_BASE+i, bg, fg, border, bsize, 10, true);
        // left align look: owner-draw will center; acceptable
    }

    // feedback
    if (reveal) {
        bool right = (chosen == q.Correct);
        std::wstring message;
        if (right) message = L"Correct! " + q.Explanation;
        else {
            std::wstring start = (chosen == -1) ? L"Not answered." : L"Wrong.";
            message = start + L" The correct answer is " + letters[q.Correct] + L": " + q.Explanation;
        }
        HWND fb = CreateWindowW(L"STATIC", message.c_str(), WS_CHILD|WS_VISIBLE|SS_CENTER|SS_NOPREFIX,
            28, 378, 774, 52, g_hContent, NULL, g_hInst, NULL);
        HFONT ffb = MakeFont(10,true);
        SendMessage(fb, WM_SETFONT, (WPARAM)ffb, TRUE);
        SetStaticStyle(fb, right?C_GREEN:C_RED, right?C_GREENBG:C_REDBG, ffb, true);
        TrackLayout(fb, g_hContent, 28, 378, 774, 52, 10, true, false);
    } else {
        MakeStatic(g_hContent, L"Choose an answer to move to the next question.", 28, 378, 774, 52, 10, false, C_NAVY, C_BACK, true);
    }

    // counters
    int correct = CountCorrect();
    int wrong = CountAnswered() - correct;
    MakeStatic(g_hContent, L"Correct: " + ToW(correct), 270, 444, 140, 30, 11, true, C_GREEN, C_BACK, true);
    MakeStatic(g_hContent, L"Wrong: " + ToW(wrong), 430, 444, 140, 30, 11, true, C_RED, C_BACK, true);

    // prev/next
    HWND prev = MakeButton(g_hContent, L"\x2190 Previous", 28, 534, 150, 46, IDC_PREV, C_WHITE, C_PRIMARY, C_PRIMARY, 1, 10, true);
    EnableWindow(prev, g_current > 0);

    std::wstring nextText = L"Next Question \x2192";
    if (g_current == (int)g_questions.size() - 1) {
        if (g_finished) nextText = L"Back to Results";
        else nextText = L"Finish";
    }
    HWND next = MakeButton(g_hContent, nextText, 612, 534, 190, 46, IDC_NEXT, C_PRIMARY, C_WHITE, C_PRIMARY, 1, 10, true);
    if (!reveal) {
        SetBtnStyle(next, C_SOFT, C_NAVY, C_BORDER, 1);
        EnableWindow(next, FALSE);
    }

    LayoutContent();
    if (!g_finished) SetTimer(g_hMain, TIMER_QUIZ, 1000, NULL);
}

static void ShowResults() {
    g_page = PAGE_RESULTS;
    OpenPage(2);
    if (!g_hasLastAttempt) { Info(L"No result to show."); ShowDashboard(); return; }

    int percent = g_lastAttempt.Percent();
    std::wstring feedback = L"Keep practicing and try again.";
    if (percent >= 85) feedback = L"Excellent work!";
    else if (percent >= 65) feedback = L"Very good!";
    else if (percent >= 50) feedback = L"Good, but review your mistakes.";

    MakeStatic(g_hContent, L"Quiz Completed!", 0, 134, 830, 48, 22, true, C_NAVY, C_BACK, true);
    MakeStatic(g_hContent, g_quizSubject + L" - Attempt " + ToW(g_attemptNumber) + L" - " + feedback,
        0, 184, 830, 28, 11, false, C_NAVY, C_BACK, true);
    MakeStatic(g_hContent, L"Student: " + g_studentName + L"   |   Code: " + g_studentCode + L"   |   Total percentage: " + ToW(Storage::TotalPercent(g_studentCode)) + L"%",
        0, 410, 830, 30, 11, true, C_PRIMARY, C_BACK, true);

    auto card = [&](int x, const wchar_t* title, const std::wstring& value, COLORREF color) {
        MakeStatic(g_hContent, title, x, 228, 183, 26, 10, true, color, C_WHITE, true);
        MakeStatic(g_hContent, value, x, 258, 183, 56, 20, true, C_NAVY, C_WHITE, true);
    };
    card(28, L"Correct", ToW(g_lastAttempt.Correct), C_GREEN);
    card(225, L"Incorrect", ToW(g_lastAttempt.Total - g_lastAttempt.Correct), C_RED);
    card(422, L"Time", FormatTime(g_lastAttempt.Seconds), C_PRIMARY);
    card(619, L"Score", ToW(percent) + L"%", C_NAVY);

    MakeButton(g_hContent, L"Review Your Answers \x2192", 285, 350, 260, 46, IDC_REVIEW, C_WHITE, C_PRIMARY, C_PRIMARY, 1, 10, true);

    MakeButton(g_hContent, L"All Attempts", 52, 520, 170, 48, IDC_RES_ALL, C_WHITE, C_PRIMARY, C_PRIMARY, 1, 10, true);
    MakeButton(g_hContent, L"Print Result", 237, 520, 170, 48, IDC_RES_PRINT, C_WHITE, C_PRIMARY, C_PRIMARY, 1, 10, true);
    MakeButton(g_hContent, L"Open Excel", 422, 520, 170, 48, IDC_RES_EXCEL, C_WHITE, C_PRIMARY, C_PRIMARY, 1, 10, true);
    MakeButton(g_hContent, L"Clear & Restart", 607, 520, 170, 48, IDC_RES_RESTART, C_PRIMARY, C_WHITE, C_PRIMARY, 1, 10, true);
    LayoutContent();
}

static void ShowRestart() {
    g_page = PAGE_RESTART;
    OpenPage(0);
    MakeStatic(g_hContent, L"Restarting Quiz...", 0, 270, 830, 46, 20, true, C_NAVY, C_BACK, true);
    MakeStatic(g_hContent, L"Get ready to try again!", 0, 320, 830, 28, 11, false, C_NAVY, C_BACK, true);
    g_restartBar = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD|WS_VISIBLE,
        255, 368, 320, 20, g_hContent, NULL, g_hInst, NULL);
    SendMessage(g_restartBar, PBM_SETRANGE, 0, MAKELPARAM(0,100));
    SendMessage(g_restartBar, PBM_SETPOS, 0, 0);
    TrackLayout(g_restartBar, g_hContent, 255, 368, 320, 20, 0, false, false);
    g_restartTicks = 0;
    LayoutContent();
    SetTimer(g_hMain, TIMER_RESTART, 150, NULL);
}

static HWND CreateList(HWND parent, int x,int y,int w,int h, int id) {
    HWND lv = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD|WS_VISIBLE|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,
        x,y,w,h, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);
    SendMessage(lv, WM_SETFONT, (WPARAM)MakeFont(10,false), TRUE);
    TrackLayout(lv, parent, x,y,w,h, 10, false, false);
    return lv;
}
static void AddColumn(HWND lv, int idx, const wchar_t* text, int width) {
    LVCOLUMNW col; ZeroMemory(&col,sizeof(col));
    col.mask = LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;
    col.pszText = (LPWSTR)text; col.cx = width; col.iSubItem = idx;
    ListView_InsertColumn(lv, idx, &col);
}
static void ClearList(HWND lv) { ListView_DeleteAllItems(lv); }
static void AddRow(HWND lv, int row, const std::vector<std::wstring>& cols) {
    LVITEMW it; ZeroMemory(&it,sizeof(it));
    it.mask = LVIF_TEXT; it.iItem = row; it.pszText = (LPWSTR)cols[0].c_str();
    ListView_InsertItem(lv, &it);
    for (size_t i=1;i<cols.size();i++) {
        ListView_SetItemText(lv, row, (int)i, (LPWSTR)cols[i].c_str());
    }
}

static void ShowAttempts() {
    g_page = PAGE_ATTEMPTS;
    OpenPage(3);
    MakeStatic(g_hContent, L"My Attempts", 24, 20, 300, 44, 20, true, C_NAVY, C_BACK, false);

    g_attemptsCombo = MakeCombo(g_hContent, 622, 28, 180, 200, IDC_ATT_COMBO);
    for (int i=0;i<6;i++) SendMessageW(g_attemptsCombo, CB_ADDSTRING, 0, (LPARAM)SUBJECTS[i]);
    // select current subject
    int sel = 0; for(int i=0;i<6;i++) if(g_selectedSubject==SUBJECTS[i]) sel=i;
    SendMessageW(g_attemptsCombo, CB_SETCURSEL, sel, 0);

    g_lblCount = MakeStatic(g_hContent, L"Attempts: 0", 28, 78, 248, 96, 11, true, C_NAVY, C_WHITE, true);
    g_lblBestScore = MakeStatic(g_hContent, L"Best Score: -", 291, 78, 248, 96, 11, true, C_GREEN, C_WHITE, true);
    g_lblBestTime = MakeStatic(g_hContent, L"Best Time: -", 554, 78, 248, 96, 11, true, C_PRIMARY, C_WHITE, true);

    g_attemptsGrid = CreateList(g_hContent, 28, 190, 774, 326, 9001);
    AddColumn(g_attemptsGrid, 0, L"Attempt", 90);
    AddColumn(g_attemptsGrid, 1, L"Date", 210);
    AddColumn(g_attemptsGrid, 2, L"Degree", 150);
    AddColumn(g_attemptsGrid, 3, L"Score", 150);
    AddColumn(g_attemptsGrid, 4, L"Time", 150);

    MakeButton(g_hContent, L"Delete History", 28, 534, 170, 46, IDC_ATT_DELETE, C_WHITE, C_PRIMARY, C_PRIMARY, 1, 10, true);
    MakeButton(g_hContent, L"Open Excel", 224, 534, 170, 46, IDC_ATT_EXCEL, C_WHITE, C_PRIMARY, C_PRIMARY, 1, 10, true);
    MakeButton(g_hContent, L"Try Again", 632, 534, 170, 46, IDC_ATT_TRY, C_PRIMARY, C_WHITE, C_PRIMARY, 1, 10, true);

    FillAttempts();
    LayoutContent();
}

static void FillAttempts() {
    if (!g_attemptsGrid) return;
    std::vector<Attempt> list = Storage::LoadStudent(g_studentCode, g_selectedSubject);
    ClearList(g_attemptsGrid);
    int bestScore = 0; int bestTime = 0x7fffffff; bool any=false;
    for (size_t i=0;i<list.size();i++) {
        Attempt& a = list[i];
        std::vector<std::wstring> row;
        row.push_back(ToW((int)i+1));
        row.push_back(a.Date);
        row.push_back(ToW(a.Correct) + L" / " + ToW(a.Total));
        row.push_back(ToW(a.Percent()) + L"%");
        row.push_back(FormatTime(a.Seconds));
        AddRow(g_attemptsGrid, (int)i, row);
        if (a.Percent() > bestScore) bestScore = a.Percent();
        if (a.Seconds < bestTime) bestTime = a.Seconds;
        any = true;
    }
    if (g_lblCount) SetWindowTextW(g_lblCount, (L"Attempts\r\n" + ToW((int)list.size())).c_str());
    if (g_lblBestScore) SetWindowTextW(g_lblBestScore, (L"Best Score\r\n" + (any? (ToW(bestScore)+L"%") : std::wstring(L"-"))).c_str());
    if (g_lblBestTime) SetWindowTextW(g_lblBestTime, (L"Best Time\r\n" + (any? FormatTime(bestTime) : std::wstring(L"-"))).c_str());
}

static void ShowReport() {
    g_page = PAGE_REPORT;
    OpenPage(4);
    MakeStatic(g_hContent, L"Class Report", 24, 20, 400, 44, 20, true, C_NAVY, C_BACK, false);

    MakeStatic(g_hContent, L"Subject", 28, 84, 70, 32, 11, true, C_NAVY, C_BACK, false);
    g_reportCombo = MakeCombo(g_hContent, 100, 86, 200, 260, IDC_REP_COMBO);
    SendMessageW(g_reportCombo, CB_ADDSTRING, 0, (LPARAM)L"All");
    for (int i=0;i<6;i++) SendMessageW(g_reportCombo, CB_ADDSTRING, 0, (LPARAM)SUBJECTS[i]);
    SendMessageW(g_reportCombo, CB_SETCURSEL, 0, 0);

    MakeButton(g_hContent, L"Calculate", 320, 82, 150, 38, IDC_REP_CALC, C_PRIMARY, C_WHITE, C_PRIMARY, 1, 10, true);
    g_reportSummary = MakeStatic(g_hContent, L"", 490, 82, 312, 38, 10, true, C_PRIMARY, C_BACK, false);

    HWND grid = CreateList(g_hContent, 28, 136, 774, 382, 9002);
    AddColumn(grid, 0, L"Code", 100);
    AddColumn(grid, 1, L"Name", 220);
    AddColumn(grid, 2, L"Exams", 90);
    AddColumn(grid, 3, L"Correct", 100);
    AddColumn(grid, 4, L"Total", 100);
    AddColumn(grid, 5, L"Percentage", 120);
    // store as attemptsGrid? no, separate
    // we'll find it by id
    (void)grid;

    MakeStatic(g_hContent, L"Export makes an Excel file with the chosen subject only (All = every subject).", 28, 534, 580, 46, 10, false, C_NAVY, C_BACK, false);
    MakeButton(g_hContent, L"Export to Excel", 612, 534, 190, 46, IDC_REP_EXPORT, C_PRIMARY, C_WHITE, C_PRIMARY, 1, 10, true);

    FillReport();
    LayoutContent();
}

static std::wstring GetComboSel(HWND combo) {
    int sel = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (sel < 0) return L"";
    int len = (int)SendMessageW(combo, CB_GETLBTEXTLEN, sel, 0);
    std::wstring s(len, L'\0');
    SendMessageW(combo, CB_GETLBTEXT, sel, (LPARAM)&s[0]);
    return s;
}

static void FillReport() {
    HWND grid = GetDlgItem(g_hContent, 9002);
    if (!grid || !g_reportCombo) return;
    std::wstring subject = GetComboSel(g_reportCombo);
    if (subject.empty()) subject = L"All";
    std::vector<StudentRow> rows = Storage::Report(subject);
    ClearList(grid);

    int correct = 0; int total = 0; int shown = 0;
    int rowIndex = 0;
    for (size_t i=0;i<rows.size();i++) {
        StudentRow& r = rows[i];
        if (subject != L"All" && r.Exams == 0) continue;
        shown++;
        std::wstring percent = L"-";
        if (r.Total > 0) percent = ToW(r.Percent()) + L"%";
        std::vector<std::wstring> cells;
        cells.push_back(r.Code); cells.push_back(r.Name); cells.push_back(ToW(r.Exams));
        cells.push_back(ToW(r.Correct)); cells.push_back(ToW(r.Total)); cells.push_back(percent);
        AddRow(grid, rowIndex++, cells);
        correct += r.Correct; total += r.Total;
    }
    int average = 0; if (total > 0) average = (correct * 100) / total;
    std::wstring summary = subject + L": " + ToW(shown) + L" students - average " + ToW(average) + L"%";
    if (g_reportSummary) SetWindowTextW(g_reportSummary, summary.c_str());
}

static bool TryStart(const std::wstring& file, const std::wstring& args) {
    HINSTANCE h = ShellExecuteW(NULL, L"open", file.c_str(), args.empty()?NULL:args.c_str(), NULL, SW_SHOWNORMAL);
    return ((INT_PTR)h > 32);
}

static std::wstring FindProgram(const std::wstring& exeName) {
    const wchar_t* roots[] = {
        L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\",
        L"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\App Paths\\"
    };
    HKEY hRoots[] = { HKEY_LOCAL_MACHINE, HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER };
    // try HKLM paths first two, then HKCU
    struct R { HKEY root; const wchar_t* prefix; } tries[] = {
        {HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\"},
        {HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\App Paths\\"},
        {HKEY_CURRENT_USER,  L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\"}
    };
    for (int i=0;i<3;i++) {
        std::wstring keyPath = std::wstring(tries[i].prefix) + exeName;
        HKEY hKey;
        if (RegOpenKeyExW(tries[i].root, keyPath.c_str(), 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            wchar_t buf[MAX_PATH]; DWORD size = sizeof(buf); DWORD type=0;
            if (RegQueryValueExW(hKey, L"", NULL, &type, (LPBYTE)buf, &size) == ERROR_SUCCESS) {
                std::wstring path = buf;
                // trim quotes
                if (!path.empty() && path[0]==L'"') path = path.substr(1);
                if (!path.empty() && path.back()==L'"') path.pop_back();
                RegCloseKey(hKey);
                DWORD attr = GetFileAttributesW(path.c_str());
                if (attr != INVALID_FILE_ATTRIBUTES) return path;
            } else {
                RegCloseKey(hKey);
            }
        }
    }
    return L"";
}

static void OpenFile(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) {
        Info(L"The Excel file is not created yet.");
        return;
    }
    if (TryStart(path, L"")) return;

    std::wstring quoted = L"\"" + path + L"\"";
    const wchar_t* programs[] = { L"excel.exe", L"soffice.exe", L"et.exe", L"wps.exe" };
    for (int i=0;i<4;i++) {
        std::wstring prog = FindProgram(programs[i]);
        if (!prog.empty() && TryStart(prog, quoted)) return;
    }

    // no program for .xlsx on this computer: show the file in its folder
    TryStart(L"explorer.exe", L"/select," + quoted);
    Info(std::wstring(L"The Excel file is ready, but no program that opens .xlsx files was found on this computer.\r\n\r\n")
        + L"Its folder is now open with the file selected:\r\n" + path + L"\r\n\r\n"
        + L"Install Microsoft Excel, LibreOffice or WPS Office, or upload the file to Google Sheets (sheets.google.com > File > Import).");
}

static void PrintResult() {
    if (!g_hasLastAttempt) { Info(L"No result to print."); return; }
    // simple GDI print
    PRINTDLGW pd; ZeroMemory(&pd, sizeof(pd));
    pd.lStructSize = sizeof(pd);
    pd.hwndOwner = g_hMain;
    pd.Flags = PD_RETURNDC | PD_NOSELECTION;
    if (!PrintDlgW(&pd)) return;
    HDC hdc = pd.hDC;

    DOCINFOW di; ZeroMemory(&di, sizeof(di));
    di.cbSize = sizeof(di);
    di.lpszDocName = L"CodeQuiz Result";
    if (StartDocW(hdc, &di) > 0) {
        StartPage(hdc);
        HFONT titleFont = CreateFontW(-MulDiv(20, GetDeviceCaps(hdc, LOGPIXELSY), 72),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        HFONT bodyFont = CreateFontW(-MulDiv(14, GetDeviceCaps(hdc, LOGPIXELSY), 72),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, titleFont);
        TextOutW(hdc, 100, 100, L"CodeQuiz - Exam Result", 22);

        std::wstring report = L"Student: " + g_lastAttempt.Name + L"\r\n"
            + L"Code: " + g_lastAttempt.Code + L"\r\n"
            + L"Subject: " + g_lastAttempt.Subject + L"\r\n"
            + L"Date: " + g_lastAttempt.Date + L"\r\n\r\n"
            + L"Degree: " + ToW(g_lastAttempt.Correct) + L" / " + ToW(g_lastAttempt.Total) + L"\r\n"
            + L"Percentage: " + ToW(g_lastAttempt.Percent()) + L"%\r\n"
            + L"Time: " + FormatTime(g_lastAttempt.Seconds);

        SelectObject(hdc, bodyFont);
        RECT r; r.left=100; r.top=170; r.right=2000; r.bottom=2000;
        DrawTextW(hdc, report.c_str(), (int)report.size(), &r, DT_LEFT|DT_TOP|DT_NOPREFIX);
        DeleteObject(titleFont); DeleteObject(bodyFont);
        EndPage(hdc);
        EndDoc(hdc);
    }
    DeleteDC(hdc);
}

static void OnCommand(HWND hwnd, int id, int code, HWND src) {
    // combo change
    if (code == CBN_SELCHANGE) {
        if (id == IDC_ATT_COMBO) {
            g_selectedSubject = GetComboSel(g_attemptsCombo);
            FillAttempts();
            return;
        }
        if (id == IDC_REP_COMBO) {
            FillReport();
            return;
        }
    }
    if (code != BN_CLICKED && code != 1) {
        // for buttons BN_CLICKED is 0
    }

    switch (id) {
    case IDC_NAV_DASH: if(!ExamActive()) ShowDashboard(); else ShowQuiz(); break;
    case IDC_NAV_QUIZ:
        if (ExamActive()) { ShowQuiz(); break; }
        if (g_questions.empty()) Info(L"Choose a subject and press Start Quiz first.");
        else ShowQuiz();
        break;
    case IDC_NAV_RESULTS:
        if (ExamActive()) { ShowQuiz(); break; }
        if (!g_finished) Info(L"Finish a quiz first to see the results.");
        else ShowResults();
        break;
    case IDC_NAV_ATTEMPTS: if(!ExamActive()) ShowAttempts(); break;
    case IDC_NAV_REPORT: if(!ExamActive()) ShowReport(); break;
    case IDC_NAV_DELETE: if(!ExamActive()) DoDeleteAccount(); break;
    case IDC_NAV_LOGOUT: if(!ExamActive()) DoLogout(); break;

    case IDC_LOGIN_BTN: DoLogin(); break;

    case IDC_START_QUIZ: StartQuiz(g_selectedSubject); break;

    case IDC_EXIT_EXAM:
        if (g_finished) { ShowResults(); return; }
        KillTimer(g_hMain, TIMER_QUIZ);
        if (!Confirm(L"Exit the exam? It will not be saved.")) { SetTimer(g_hMain, TIMER_QUIZ, 1000, NULL); return; }
        g_questions.clear(); g_answers.clear(); g_finished=false;
        ShowDashboard();
        break;

    case IDC_PREV:
        if (g_current > 0) { g_current--; ShowQuiz(); }
        break;
    case IDC_NEXT:
        if (!g_finished && g_answers[g_current] == -1) return;
        if (g_current < (int)g_questions.size() - 1) { g_current++; ShowQuiz(); }
        else if (g_finished) { ShowResults(); }
        else { FinishQuiz(); }
        break;

    case IDC_REVIEW:
        g_current = 0; ShowQuiz(); break;
    case IDC_RES_ALL:
        g_selectedSubject = g_quizSubject; ShowAttempts(); break;
    case IDC_RES_PRINT:
        PrintResult(); break;
    case IDC_RES_EXCEL:
        OpenFile(Storage::ExcelFile()); break;
    case IDC_RES_RESTART:
        g_questions.clear(); g_answers.clear(); g_finished=false;
        ShowRestart(); break;

    case IDC_ATT_DELETE:
        if (Confirm(L"Delete all " + g_selectedSubject + L" attempts?")) {
            Storage::DeleteHistory(g_studentCode, g_selectedSubject);
            FillAttempts();
        }
        break;
    case IDC_ATT_EXCEL:
        OpenFile(Storage::ExcelFile()); break;
    case IDC_ATT_TRY:
        StartQuiz(g_selectedSubject); break;

    case IDC_REP_CALC:
        FillReport(); break;
    case IDC_REP_EXPORT: {
        FillReport();
        std::wstring subject = GetComboSel(g_reportCombo);
        if (subject.empty()) subject = L"All";
        bool any = false;
        std::vector<StudentRow> rows = Storage::Report(subject);
        for (size_t i=0;i<rows.size();i++) if (rows[i].Exams > 0) { any=true; break; }
        if (!any) { Info(L"There are no results for " + subject + L" yet."); break; }
        if (!Storage::ExportExcel(subject)) break;
        OpenFile(Storage::ExcelFile(subject));
        break; }

    default:
        if (id >= IDC_SUBJECT_BASE && id < IDC_SUBJECT_BASE + 6) {
            SelectSubject(id - IDC_SUBJECT_BASE);
        } else if (id >= IDC_ANS_BASE && id < IDC_ANS_BASE + 4) {
            if (g_finished || g_answers[g_current] != -1) return;
            g_answers[g_current] = id - IDC_ANS_BASE;
            ShowQuiz();
        }
        break;
    }
}

static HBRUSH g_hbrBack = NULL;
static HBRUSH g_hbrSide = NULL;
static HBRUSH g_hbrWhite = NULL;
static HBRUSH g_hbrAccent = NULL;
static HBRUSH g_hbrSoft = NULL;
static HBRUSH g_hbrSideCard = NULL;
static HBRUSH g_hbrGreenBg = NULL;
static HBRUSH g_hbrRedBg = NULL;

static LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COMMAND:
    case WM_DRAWITEM:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN:
        return SendMessageW(GetParent(hwnd), msg, wParam, lParam);
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        COLORREF bg = C_BACK;
        std::map<HWND,COLORREF>::iterator ib = g_staticBgs.find(hwnd);
        if (ib != g_staticBgs.end()) bg = ib->second;
        FillRectColor(hdc, rc, bg);
        return 1;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        COLORREF bg = C_BACK;
        std::map<HWND,COLORREF>::iterator ib = g_staticBgs.find(hwnd);
        if (ib != g_staticBgs.end()) bg = ib->second;
        FillRectColor(hdc, rc, bg);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static HWND MakePanel(HWND parent, int x,int y,int w,int h, COLORREF bg) {
    HWND p = CreateWindowExW(0, L"CodeQuizPanel", L"", WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,
        x,y,w,h, parent, NULL, g_hInst, NULL);
    if (p) {
        g_staticColors[p] = bg; g_staticBgs[p] = bg;
        TrackLayout(p, parent, x,y,w,h, 0, false, false);
    }
    return p;
}

static HBRUSH BrushForColor(COLORREF c) {
    // simple cache for known colors
    if (c == C_BACK) { if(!g_hbrBack) g_hbrBack=CreateSolidBrush(c); return g_hbrBack; }
    if (c == C_SIDEBG) { if(!g_hbrSide) g_hbrSide=CreateSolidBrush(c); return g_hbrSide; }
    if (c == C_WHITE) { if(!g_hbrWhite) g_hbrWhite=CreateSolidBrush(c); return g_hbrWhite; }
    if (c == C_ACCENT) { if(!g_hbrAccent) g_hbrAccent=CreateSolidBrush(c); return g_hbrAccent; }
    if (c == C_SOFT) { if(!g_hbrSoft) g_hbrSoft=CreateSolidBrush(c); return g_hbrSoft; }
    if (c == C_SIDECARD) { if(!g_hbrSideCard) g_hbrSideCard=CreateSolidBrush(c); return g_hbrSideCard; }
    if (c == C_GREENBG) { if(!g_hbrGreenBg) g_hbrGreenBg=CreateSolidBrush(c); return g_hbrGreenBg; }
    if (c == C_REDBG) { if(!g_hbrRedBg) g_hbrRedBg=CreateSolidBrush(c); return g_hbrRedBg; }
    return CreateSolidBrush(c); // fallback (small leak acceptable for rare colors)
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_hMain = hwnd;
        INITCOMMONCONTROLSEX icc; icc.dwSize=sizeof(icc); icc.dwICC=ICC_WIN95_CLASSES|ICC_PROGRESS_CLASS|ICC_STANDARD_CLASSES;
        InitCommonControlsEx(&icc);
        g_hFont = MakeFont(10,false);
        g_hbrBack = CreateSolidBrush(C_BACK);

        g_hContent = MakePanel(hwnd, SIDE_W, 0, WIN_W-SIDE_W, WIN_H, C_BACK);

        CreateSidebar();
        ShowLogin();
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm = (MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x = 760;
        mm->ptMinTrackSize.y = 480;
        return 0;
    }
    case WM_SIZE: {
        int w = LOWORD(lParam);
        int h = HIWORD(lParam);
        if (g_hSide) MoveWindow(g_hSide, 0, 0, SIDE_W, h, TRUE);
        if (g_hContent) {
            MoveWindow(g_hContent, SIDE_W, 0, w - SIDE_W, h, TRUE);
            LayoutContent();
        }
        if (g_hLoginPanel) {
            MoveWindow(g_hLoginPanel, 0, 0, w, h, TRUE);
            LayoutLogin();
        }
        // reposition logout button and user card on resize
        if (g_navBtns[6]) MoveWindow(g_navBtns[6], 12, h - 50, 160, 38, TRUE);
        if (g_signedLabel) MoveWindow(g_signedLabel, 12, h - 130 + 5, 160, 16, TRUE);
        if (g_userLabel) MoveWindow(g_userLabel, 16, h - 130 + 24, 152, 44, TRUE);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hCtl = (HWND)lParam;
        std::map<HWND,COLORREF>::iterator it = g_staticColors.find(hCtl);
        if (it != g_staticColors.end()) {
            SetTextColor(hdc, it->second);
            COLORREF bg = C_BACK;
            std::map<HWND,COLORREF>::iterator ib = g_staticBgs.find(hCtl);
            if (ib != g_staticBgs.end()) bg = ib->second;
            SetBkColor(hdc, bg);
            return (LRESULT)BrushForColor(bg);
        }
        SetBkColor(hdc, C_BACK);
        return (LRESULT)BrushForColor(C_BACK);
    }
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, C_WHITE);
        return (LRESULT)BrushForColor(C_WHITE);
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
        if (dis->CtlType == ODT_BUTTON) {
            BtnStyle s; s.bg=C_WHITE; s.fg=C_NAVY; s.border=C_BORDER; s.borderSize=1; s.center=true; s.fontSize=10; s.bold=true;
            std::map<HWND,BtnStyle>::iterator it = g_btnStyles.find(dis->hwndItem);
            if (it != g_btnStyles.end()) s = it->second;

            HDC hdc = dis->hDC;
            RECT rc = dis->rcItem;
            // fill
            HBRUSH b = CreateSolidBrush(s.bg);
            FillRect(hdc, &rc, b);
            DeleteObject(b);
            // border
            if (s.borderSize > 0) {
                HPEN p = CreatePen(PS_SOLID, s.borderSize, s.border);
                HGDIOBJ op = SelectObject(hdc, p);
                HGDIOBJ ob = SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
                SelectObject(hdc, op); SelectObject(hdc, ob);
                DeleteObject(p);
            }
            // text
            wchar_t text[512]; GetWindowTextW(dis->hwndItem, text, 512);
            HFONT f = MakeFont(s.fontSize, s.bold);
            HGDIOBJ of = SelectObject(hdc, f);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, s.fg);
            RECT tr = rc; tr.left += 10; tr.right -= 10; tr.top += 4; tr.bottom -= 4;
            RECT calc = tr;
            DrawTextW(hdc, text, -1, &calc, DT_CENTER|DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
            int textH = calc.bottom - calc.top;
            int boxH = tr.bottom - tr.top;
            if (textH < boxH) {
                int offset = (boxH - textH) / 2;
                tr.top += offset;
                tr.bottom = tr.top + textH;
            }
            DrawTextW(hdc, text, -1, &tr, DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);
            SelectObject(hdc, of);
            DeleteObject(f);

            if (dis->itemState & ODS_FOCUS) {
                RECT fr = rc; InflateRect(&fr, -4, -4);
                DrawFocusRect(hdc, &fr);
            }
            return TRUE;
        }
        break;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        HWND src = (HWND)lParam;
        OnCommand(hwnd, id, code, src);
        return 0;
    }
    case WM_TIMER: {
        if (wParam == TIMER_QUIZ) {
            g_seconds++;
            if (g_timeLabel) {
                std::wstring t = L"Time " + FormatTime(g_seconds);
                SetWindowTextW(g_timeLabel, t.c_str());
            }
        } else if (wParam == TIMER_RESTART) {
            g_restartTicks += 10;
            if (g_restartBar) SendMessage(g_restartBar, PBM_SETPOS, g_restartTicks, 0);
            if (g_restartTicks >= 100) {
                KillTimer(g_hMain, TIMER_RESTART);
                StartQuiz(g_quizSubject);
            }
        }
        return 0;
    }
    case WM_CLOSE: {
        if (ExamActive()) {
            if (!Confirm(L"The exam is not finished. Close the program?")) return 0;
        }
        DestroyWindow(hwnd);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        FillRectColor(hdc, rc, C_BACK);
        return 1;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void FinishQuiz() {
    // must have answered all
    if (CountAnswered() < (int)g_questions.size()) return;

    KillTimer(g_hMain, TIMER_QUIZ);
    g_finished = true;

    Attempt a;
    a.Code = g_studentCode;
    a.Name = g_studentName;
    a.Subject = g_quizSubject;
    a.Date = Storage::NowString();
    a.Correct = CountCorrect();
    a.Total = (int)g_questions.size();
    a.Seconds = g_seconds;
    Storage::SaveResult(a);
    g_lastAttempt = a;
    g_hasLastAttempt = true;

    ShowResults();
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    g_hInst = hInstance;

    INITCOMMONCONTROLSEX icc; icc.dwSize=sizeof(icc); icc.dwICC=ICC_WIN95_CLASSES|ICC_STANDARD_CLASSES|ICC_PROGRESS_CLASS;
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wcPanel; ZeroMemory(&wcPanel, sizeof(wcPanel));
    wcPanel.cbSize = sizeof(wcPanel);
    wcPanel.lpfnWndProc = PanelProc;
    wcPanel.hInstance = hInstance;
    wcPanel.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcPanel.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    wcPanel.lpszClassName = L"CodeQuizPanel";
    RegisterClassExW(&wcPanel);

    WNDCLASSEXW wc; ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(C_BACK);
    wc.lpszClassName = L"CodeQuizWin32";
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassExW(&wc);

    // compute window size so client area is WIN_W x WIN_H
    RECT r = {0,0,WIN_W,WIN_H};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = r.right - r.left;
    int wh = r.bottom - r.top;

    g_hMain = CreateWindowExW(0, L"CodeQuizWin32", L"CodeQuiz - Programming Quiz Application",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, ww, wh,
        NULL, NULL, hInstance, NULL);

    ShowWindow(g_hMain, nCmdShow);
    UpdateWindow(g_hMain);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        // allow Enter on login
        if (g_page == PAGE_LOGIN && msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) {
            DoLogin();
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
  