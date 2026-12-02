#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <commctrl.h>
#include <direct.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <sstream>
#include <string>
#include <vector>

#include "services.cpp"

using namespace std;

namespace ehc {
namespace win32 {

struct Services {
    AuthenticationService& auth;
    PatientService& patients;
    DoctorService& doctors;
    AppointmentService& appointments;
    RecordService& records;
    PrescriptionService& prescriptions;
    BillingService& billing;
    ReportService& reports;
    DataService& data;

    Services(AuthenticationService& a, PatientService& p, DoctorService& d,
             AppointmentService& ap, RecordService& r, PrescriptionService& rx,
             BillingService& b, ReportService& rep, DataService& dat)
        : auth(a), patients(p), doctors(d), appointments(ap), records(r), prescriptions(rx),
          billing(b), reports(rep), data(dat) {}
};

// ---------------------------------------------------------------------------
// Control IDs
// ---------------------------------------------------------------------------
enum ControlId {
    ID_SETUP_USER = 1001,
    ID_SETUP_PW1,
    ID_SETUP_PW2,
    ID_SETUP_BTN,

    ID_LOGIN_USER = 1020,
    ID_LOGIN_PW,
    ID_LOGIN_BTN,
    ID_LOGIN_ABOUT,

    ID_TOP_PW = 1040,
    ID_TOP_ABOUT,
    ID_TOP_LOGOUT,
    ID_MAIN_TABS,

    // Patients tab
    ID_PAT_SEARCH = 1100,
    ID_PAT_BTN_SEARCH_NAME,
    ID_PAT_BTN_FIND_ID,
    ID_PAT_BTN_SORT,
    ID_PAT_BTN_REFRESH,
    ID_PAT_BTN_ADD,
    ID_PAT_LIST,

    // Doctors tab
    ID_DOC_SEARCH = 1120,
    ID_DOC_BTN_SEARCH_NAME,
    ID_DOC_BTN_SEARCH_SPEC,
    ID_DOC_BTN_FIND_ID,
    ID_DOC_BTN_REFRESH,
    ID_DOC_BTN_ADD,
    ID_DOC_LIST,

    // Appointments tab
    ID_APPT_BTN_REFRESH = 1140,
    ID_APPT_BTN_BOOK,
    ID_APPT_BTN_CANCEL,
    ID_APPT_LIST,

    // Records tab
    ID_REC_FILTER = 1160,
    ID_REC_BTN_REFRESH,
    ID_REC_BTN_ADD,
    ID_REC_LIST,

    // Prescriptions tab
    ID_RX_FILTER = 1180,
    ID_RX_BTN_REFRESH,
    ID_RX_BTN_ADD,
    ID_RX_LIST,

    // Billing tab
    ID_BILL_FILTER = 1200,
    ID_BILL_BTN_REFRESH,
    ID_BILL_BTN_ADD,
    ID_BILL_LIST,

    // Admin / Reports tab
    ID_ADM_REPORT_TEXT = 1220,
    ID_ADM_BTN_REPORT,
    ID_ADM_USER_NAME,
    ID_ADM_USER_PW,
    ID_ADM_USER_ROLE,
    ID_ADM_USER_PID,
    ID_ADM_BTN_CREATE_USER,
    ID_ADM_DATA_LOC,
    ID_ADM_BTN_BACKUP,

    // Modal form controls
    ID_DLG_OK = 2001,
    ID_DLG_CANCEL = 2002,
    ID_DLG_FIELD_BASE = 2100
};

// ---------------------------------------------------------------------------
// Utility helpers
// ---------------------------------------------------------------------------
string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

string getText(HWND hwnd) {
    int len = GetWindowTextLengthA(hwnd);
    if (len <= 0) return "";
    vector<char> buf(static_cast<size_t>(len) + 1, '\0');
    GetWindowTextA(hwnd, &buf[0], len + 1);
    return string(&buf[0]);
}

bool parseIntText(const string& raw, int& out) {
    string t = trim(raw);
    if (t.empty()) return false;
    char* end = NULL;
    long v = strtol(t.c_str(), &end, 10);
    if (*end != '\0' || v < -2147483647L || v > 2147483647L) return false;
    out = static_cast<int>(v);
    return true;
}

bool parseDoubleText(const string& raw, double& out) {
    string t = trim(raw);
    if (t.empty()) return false;
    char* end = NULL;
    double v = strtod(t.c_str(), &end);
    if (*end != '\0') return false;
    out = v;
    return true;
}

bool parseDateText(const string& raw, Date& out) {
    string norm = raw;
    for (size_t i = 0; i < norm.size(); ++i) {
        if (norm[i] == '/' || norm[i] == '-') norm[i] = ' ';
    }
    istringstream in(norm);
    int d = 0, m = 0, y = 0;
    string extra;
    if ((in >> d >> m >> y) && !(in >> extra)) {
        out = Date(d, m, y);
        return true;
    }
    return false;
}

string roleLabel(Role r) {
    if (r == ROLE_ADMIN) return "Administrator";
    if (r == ROLE_DOCTOR) return "Doctor";
    return "Patient";
}

bool ensureDirExists(const string& dir) {
    if (dir.empty() || dir == ".") return true;
    int rc = _mkdir(dir.c_str());
    return rc == 0 || errno == EEXIST;
}

void setFont(HWND hwnd, HFONT font) {
    SendMessageA(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
}

HWND makeLabel(HWND parent, HINSTANCE inst, HFONT font, const char* text,
               int x, int y, int w, int h, int id = 0) {
    HWND wnd = CreateWindowExA(0, "STATIC", text, WS_CHILD | WS_VISIBLE,
                               x, y, w, h, parent,
                               reinterpret_cast<HMENU>(static_cast<LONG_PTR>(id)), inst, NULL);
    setFont(wnd, font);
    return wnd;
}

HWND makeEdit(HWND parent, HINSTANCE inst, HFONT font, int id, int x, int y, int w, int h,
              DWORD extraStyle = 0, const char* initial = "") {
    HWND wnd = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", initial,
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | extraStyle,
                               x, y, w, h, parent,
                               reinterpret_cast<HMENU>(static_cast<LONG_PTR>(id)), inst, NULL);
    setFont(wnd, font);
    return wnd;
}

HWND makeButton(HWND parent, HINSTANCE inst, HFONT font, int id, const char* text,
                int x, int y, int w, int h, bool isDefault = false) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | (isDefault ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON);
    HWND wnd = CreateWindowExA(0, "BUTTON", text, style,
                               x, y, w, h, parent,
                               reinterpret_cast<HMENU>(static_cast<LONG_PTR>(id)), inst, NULL);
    setFont(wnd, font);
    return wnd;
}

HWND makeListView(HWND parent, HINSTANCE inst, HFONT font, int id,
                  int x, int y, int w, int h, const char** cols, const int* widths, int colCount) {
    HWND lv = CreateWindowExA(
        WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<LONG_PTR>(id)), inst, NULL);
    setFont(lv, font);
    SendMessageA(lv, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    for (int i = 0; i < colCount; ++i) {
        LVCOLUMNA col;
        memset(&col, 0, sizeof(col));
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.cx = widths[i];
        col.pszText = const_cast<char*>(cols[i]);
        col.iSubItem = i;
        SendMessageA(lv, LVM_INSERTCOLUMNA, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&col));
    }
    return lv;
}

void addListRow(HWND lv, int rowIdx, const vector<string>& cells) {
    if (cells.empty()) return;
    LVITEMA item;
    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = rowIdx;
    item.iSubItem = 0;
    item.pszText = const_cast<char*>(cells[0].c_str());
    SendMessageA(lv, LVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&item));
    for (size_t c = 1; c < cells.size(); ++c) {
        LVITEMA sub;
        memset(&sub, 0, sizeof(sub));
        sub.iSubItem = static_cast<int>(c);
        sub.pszText = const_cast<char*>(cells[c].c_str());
        SendMessageA(lv, LVM_SETITEMTEXTA, static_cast<WPARAM>(rowIdx), reinterpret_cast<LPARAM>(&sub));
    }
}

string getSelectedFirstCol(HWND lv) {
    int idx = static_cast<int>(
        SendMessageA(lv, LVM_GETNEXTITEM, static_cast<WPARAM>(-1), LVNI_SELECTED));
    if (idx < 0) return "";
    char buf[64];
    memset(buf, 0, sizeof(buf));
    LVITEMA item;
    memset(&item, 0, sizeof(item));
    item.iSubItem = 0;
    item.pszText = buf;
    item.cchTextMax = sizeof(buf) - 1;
    SendMessageA(lv, LVM_GETITEMTEXTA, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&item));
    return string(buf);
}

// ---------------------------------------------------------------------------
// Generic modal form dialog (no .rc file required)
// ---------------------------------------------------------------------------
struct FormField {
    string label;
    string initial;
    bool password;
    bool readOnly;

    FormField(const string& l, const string& init = "", bool pw = false, bool ro = false)
        : label(l), initial(init), password(pw), readOnly(ro) {}
};

struct ModalFormState {
    const vector<FormField>* fields;
    vector<HWND> edits;
    vector<string> values;
    HFONT font;
    bool accepted;
    bool done;

    ModalFormState(const vector<FormField>* f, HFONT fnt)
        : fields(f), font(fnt), accepted(false), done(false) {}
};

LRESULT CALLBACK modalFormProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    ModalFormState* st = reinterpret_cast<ModalFormState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCTA* cs = reinterpret_cast<CREATESTRUCTA*>(lp);
            st = reinterpret_cast<ModalFormState*>(cs->lpCreateParams);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            HINSTANCE inst = cs->hInstance;

            int y = 16;
            for (size_t i = 0; i < st->fields->size(); ++i) {
                const FormField& f = (*st->fields)[i];
                makeLabel(hwnd, inst, st->font, f.label.c_str(), 16, y + 3, 145, 22);
                DWORD style = 0;
                if (f.password) style |= ES_PASSWORD;
                if (f.readOnly) style |= ES_READONLY;
                HWND ed = makeEdit(hwnd, inst, st->font, ID_DLG_FIELD_BASE + static_cast<int>(i),
                                   168, y, 250, 24, style, f.initial.c_str());
                st->edits.push_back(ed);
                y += 32;
            }
            makeButton(hwnd, inst, st->font, ID_DLG_CANCEL, "Cancel", 232, y + 10, 88, 28);
            makeButton(hwnd, inst, st->font, ID_DLG_OK, "Save", 330, y + 10, 88, 28, true);
            if (!st->edits.empty()) SetFocus(st->edits[0]);
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if ((id == ID_DLG_OK || id == IDOK) && st) {
                st->values.clear();
                for (size_t i = 0; i < st->edits.size(); ++i)
                    st->values.push_back(getText(st->edits[i]));
                st->accepted = true;
                st->done = true;
                return 0;
            }
            if ((id == ID_DLG_CANCEL || id == IDCANCEL) && st) {
                st->accepted = false;
                st->done = true;
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            if (st) {
                st->accepted = false;
                st->done = true;
            }
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

bool runModalForm(HWND parent, HINSTANCE inst, HFONT font, const char* title,
                  const vector<FormField>& fields, vector<string>& outValues) {
    static const char* const kDlgClass = "EHC_ModalFormClass";
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = modalFormProc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = kDlgClass;
        RegisterClassA(&wc);
        registered = true;
    }

    int clientW = 438;
    int clientH = 68 + static_cast<int>(fields.size()) * 32;
    RECT rc = {0, 0, clientW, clientH};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRect(&rc, style, FALSE);
    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;

    RECT prc;
    GetWindowRect(parent, &prc);
    int x = prc.left + (prc.right - prc.left - winW) / 2;
    int y = prc.top + (prc.bottom - prc.top - winH) / 2;

    ModalFormState state(&fields, font);
    EnableWindow(parent, FALSE);
    HWND dlg = CreateWindowExA(WS_EX_DLGMODALFRAME, kDlgClass, title, style,
                               x, y, winW, winH, parent, NULL, inst, &state);
    ShowWindow(dlg, SW_SHOW);
    UpdateWindow(dlg);

    MSG msg;
    while (!state.done && GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            state.accepted = false;
            state.done = true;
            break;
        }
        if (!IsDialogMessageA(dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    DestroyWindow(dlg);
    EnableWindow(parent, TRUE);
    SetActiveWindow(parent);

    if (state.accepted) outValues = state.values;
    return state.accepted;
}

// ---------------------------------------------------------------------------
// Main Application Window
// ---------------------------------------------------------------------------
class MainWindow {
public:
    MainWindow(HINSTANCE inst, const Services& services)
        : inst_(inst),
          s_(services),
          hwnd_(NULL),
          font_(NULL),
          titleFont_(NULL),
          setupPanel_(NULL),
          loginPanel_(NULL),
          dashPanel_(NULL),
          tabCtrl_(NULL),
          setupUser_(NULL),
          setupPw1_(NULL),
          setupPw2_(NULL),
          loginUser_(NULL),
          loginPw_(NULL),
          bannerLabel_(NULL),
          patSearch_(NULL),
          patList_(NULL),
          docSearch_(NULL),
          docList_(NULL),
          apptList_(NULL),
          recFilter_(NULL),
          recList_(NULL),
          rxFilter_(NULL),
          rxList_(NULL),
          billFilter_(NULL),
          billList_(NULL),
          admReportText_(NULL),
          admUserName_(NULL),
          admUserPw_(NULL),
          admUserRole_(NULL),
          admUserPid_(NULL),
          admDataLoc_(NULL) {}

    ~MainWindow() {
        if (font_) DeleteObject(font_);
        if (titleFont_) DeleteObject(titleFont_);
    }

    bool create() {
        INITCOMMONCONTROLSEX icc;
        memset(&icc, 0, sizeof(icc));
        icc.dwSize = sizeof(icc);
        icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_TAB_CLASSES;
        InitCommonControlsEx(&icc);

        font_ = CreateFontA(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
        titleFont_ = CreateFontA(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");

        static const char* const kMainClass = "EHC_MainWindowClass";
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = MainWindow::wndProc;
        wc.hInstance = inst_;
        wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = kMainClass;
        if (!RegisterClassA(&wc)) return false;

        hwnd_ = CreateWindowExA(0, kMainClass, "E-Healthcare Management System",
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1080, 700,
                                NULL, NULL, inst_, this);
        return hwnd_ != NULL;
    }

    int runMessageLoop() {
        ShowWindow(hwnd_, SW_SHOW);
        UpdateWindow(hwnd_);

        MSG msg;
        while (GetMessageA(&msg, NULL, 0, 0) > 0) {
            if (!IsDialogMessageA(hwnd_, &msg)) {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        }
        return static_cast<int>(msg.wParam);
    }

private:
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        MainWindow* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
        if (msg == WM_CREATE) {
            CREATESTRUCTA* cs = reinterpret_cast<CREATESTRUCTA*>(lp);
            self = reinterpret_cast<MainWindow*>(cs->lpCreateParams);
            self->hwnd_ = hwnd;
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->onCreate();
            return 0;
        }
        if (!self) return DefWindowProcA(hwnd, msg, wp, lp);
        return self->handleMessage(msg, wp, lp);
    }

    static LRESULT CALLBACK panelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        MainWindow* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
        if (msg == WM_COMMAND || msg == WM_NOTIFY) {
            if (self) return self->handleMessage(msg, wp, lp);
        }
        return DefWindowProcA(hwnd, msg, wp, lp);
    }

    void ensurePanelClass() {
        static bool registered = false;
        if (registered) return;
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = MainWindow::panelProc;
        wc.hInstance = inst_;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = "EHC_PanelClass";
        RegisterClassA(&wc);
        registered = true;
    }

    HWND makePanel(HWND parent, int x, int y, int w, int h, bool visible = true) {
        ensurePanelClass();
        DWORD style = WS_CHILD | WS_CLIPCHILDREN | (visible ? WS_VISIBLE : 0);
        HWND p = CreateWindowExA(0, "EHC_PanelClass", "", style, x, y, w, h, parent, NULL, inst_, NULL);
        SetWindowLongPtrA(p, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        return p;
    }

    void onCreate() {
        buildSetupPanel();
        buildLoginPanel();

        Result<bool> needs = s_.auth.needsInitialSetup();
        if (!needs) {
            showError("Startup Error", needs.error());
            showPanel(loginPanel_);
        } else if (needs.value()) {
            showPanel(setupPanel_);
        } else {
            showPanel(loginPanel_);
        }
    }

    void showError(const char* title, const string& msg) {
        MessageBoxA(hwnd_, msg.c_str(), title, MB_OK | MB_ICONERROR);
    }

    void showInfo(const char* title, const string& msg) {
        MessageBoxA(hwnd_, msg.c_str(), title, MB_OK | MB_ICONINFORMATION);
    }

    void showPanel(HWND target) {
        if (setupPanel_) ShowWindow(setupPanel_, target == setupPanel_ ? SW_SHOW : SW_HIDE);
        if (loginPanel_) ShowWindow(loginPanel_, target == loginPanel_ ? SW_SHOW : SW_HIDE);
        if (dashPanel_) ShowWindow(dashPanel_, target == dashPanel_ ? SW_SHOW : SW_HIDE);
        layoutChildren();
    }

    void buildSetupPanel() {
        setupPanel_ = makePanel(hwnd_, 0, 0, 1060, 660, false);
        int cx = 310, cy = 140;
        HWND t = makeLabel(setupPanel_, inst_, titleFont_, "First-Time Administrator Setup",
                           cx, cy, 440, 32);
        (void)t;
        makeLabel(setupPanel_, inst_, font_,
                  "No user accounts exist yet. Create the administrator account to begin.",
                  cx, cy + 38, 460, 24);
        makeLabel(setupPanel_, inst_, font_, "Admin Username:", cx, cy + 84, 140, 24);
        setupUser_ = makeEdit(setupPanel_, inst_, font_, ID_SETUP_USER, cx + 150, cy + 80, 280, 26);

        makeLabel(setupPanel_, inst_, font_, "Password:", cx, cy + 122, 140, 24);
        setupPw1_ = makeEdit(setupPanel_, inst_, font_, ID_SETUP_PW1, cx + 150, cy + 118, 280, 26,
                             ES_PASSWORD);

        makeLabel(setupPanel_, inst_, font_, "Repeat Password:", cx, cy + 160, 140, 24);
        setupPw2_ = makeEdit(setupPanel_, inst_, font_, ID_SETUP_PW2, cx + 150, cy + 156, 280, 26,
                             ES_PASSWORD);

        makeButton(setupPanel_, inst_, font_, ID_SETUP_BTN, "Create Administrator Account",
                   cx + 150, cy + 204, 280, 32, true);
    }

    void buildLoginPanel() {
        loginPanel_ = makePanel(hwnd_, 0, 0, 1060, 660, false);
        int cx = 320, cy = 160;
        makeLabel(loginPanel_, inst_, titleFont_, "E-Healthcare Management System", cx, cy, 440, 32);
        makeLabel(loginPanel_, inst_, font_,
                  "Sign in with your Administrator, Doctor, or Patient account.",
                  cx, cy + 38, 440, 24);

        makeLabel(loginPanel_, inst_, font_, "Username:", cx, cy + 86, 120, 24);
        loginUser_ = makeEdit(loginPanel_, inst_, font_, ID_LOGIN_USER, cx + 130, cy + 82, 270, 26);

        makeLabel(loginPanel_, inst_, font_, "Password:", cx, cy + 124, 120, 24);
        loginPw_ = makeEdit(loginPanel_, inst_, font_, ID_LOGIN_PW, cx + 130, cy + 120, 270, 26,
                            ES_PASSWORD);

        makeButton(loginPanel_, inst_, font_, ID_LOGIN_ABOUT, "About Project", cx + 130, cy + 168, 125, 30);
        makeButton(loginPanel_, inst_, font_, ID_LOGIN_BTN, "Login", cx + 275, cy + 168, 125, 30, true);
    }

    void buildDashboard() {
        if (dashPanel_) {
            DestroyWindow(dashPanel_);
            dashPanel_ = NULL;
        }
        tabPages_.clear();
        patSearch_ = patList_ = docSearch_ = docList_ = apptList_ = NULL;
        recFilter_ = recList_ = rxFilter_ = rxList_ = billFilter_ = billList_ = NULL;
        admReportText_ = admUserName_ = admUserPw_ = admUserRole_ = admUserPid_ = admDataLoc_ = NULL;

        RECT rc;
        GetClientRect(hwnd_, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;
        dashPanel_ = makePanel(hwnd_, 0, 0, w, h, true);

        string banner = "Signed in as: " + session_.username + " (" + roleLabel(session_.role) + ")";
        if (session_.isPatient()) banner += "  |  Patient ID: " + toStr(session_.linkedPatientId);
        bannerLabel_ = makeLabel(dashPanel_, inst_, font_, banner.c_str(), 14, 14, 540, 24);

        makeButton(dashPanel_, inst_, font_, ID_TOP_PW, "Change Password", w - 340, 10, 140, 28);
        makeButton(dashPanel_, inst_, font_, ID_TOP_ABOUT, "About", w - 190, 10, 82, 28);
        makeButton(dashPanel_, inst_, font_, ID_TOP_LOGOUT, "Logout", w - 98, 10, 84, 28);

        tabCtrl_ = CreateWindowExA(0, WC_TABCONTROLA, "",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS,
                                   12, 46, w - 24, h - 58, dashPanel_,
                                   reinterpret_cast<HMENU>(static_cast<LONG_PTR>(ID_MAIN_TABS)),
                                   inst_, NULL);
        setFont(tabCtrl_, font_);

        if (isAllowed(session_.role, PERM_VIEW_PATIENTS)) addTabPage("Patients", buildPatientsTab());
        if (isAllowed(session_.role, PERM_VIEW_DOCTORS)) addTabPage("Doctors", buildDoctorsTab());
        if (isAllowed(session_.role, PERM_VIEW_APPOINTMENTS))
            addTabPage("Appointments", buildAppointmentsTab());
        if (isAllowed(session_.role, PERM_VIEW_RECORDS))
            addTabPage("Medical Records", buildRecordsTab());
        if (isAllowed(session_.role, PERM_VIEW_PRESCRIPTIONS))
            addTabPage("Prescriptions", buildPrescriptionsTab());
        if (isAllowed(session_.role, PERM_VIEW_BILLS)) addTabPage("Billing", buildBillingTab());
        if (isAllowed(session_.role, PERM_VIEW_REPORTS) || isAllowed(session_.role, PERM_MANAGE_USERS))
            addTabPage("Reports & Admin", buildAdminTab());

        selectTab(0);
        showPanel(dashPanel_);
    }

    void addTabPage(const char* title, HWND page) {
        int idx = static_cast<int>(tabPages_.size());
        TCITEMA ti;
        memset(&ti, 0, sizeof(ti));
        ti.mask = TCIF_TEXT;
        ti.pszText = const_cast<char*>(title);
        SendMessageA(tabCtrl_, TCM_INSERTITEMA, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(&ti));
        tabPages_.push_back(page);
    }

    void selectTab(int idx) {
        if (idx < 0 || idx >= static_cast<int>(tabPages_.size())) return;
        SendMessageA(tabCtrl_, TCM_SETCURSEL, static_cast<WPARAM>(idx), 0);
        for (int i = 0; i < static_cast<int>(tabPages_.size()); ++i)
            ShowWindow(tabPages_[i], i == idx ? SW_SHOW : SW_HIDE);
        layoutChildren();
    }

    HWND buildPatientsTab() {
        HWND p = makePanel(dashPanel_, 20, 80, 1020, 560, false);
        makeLabel(p, inst_, font_, "Search:", 10, 14, 55, 22);
        patSearch_ = makeEdit(p, inst_, font_, ID_PAT_SEARCH, 68, 10, 180, 26);
        makeButton(p, inst_, font_, ID_PAT_BTN_SEARCH_NAME, "Search Name", 256, 10, 110, 26);
        makeButton(p, inst_, font_, ID_PAT_BTN_FIND_ID, "Find ID", 374, 10, 80, 26);
        makeButton(p, inst_, font_, ID_PAT_BTN_SORT, "Sort by ID", 462, 10, 90, 26);
        makeButton(p, inst_, font_, ID_PAT_BTN_REFRESH, "Refresh", 560, 10, 80, 26);
        if (isAllowed(session_.role, PERM_ADD_PATIENT))
            makeButton(p, inst_, font_, ID_PAT_BTN_ADD, "+ Register Patient", 840, 10, 150, 26);

        static const char* cols[] = {"ID", "Name", "Age", "Gender", "Phone", "Email", "Blood",
                                     "Health Issue", "Emergency"};
        static const int widths[] = {55, 140, 45, 70, 105, 155, 55, 165, 115};
        patList_ = makeListView(p, inst_, font_, ID_PAT_LIST, 10, 46, 980, 500, cols, widths, 9);
        loadPatients(s_.patients.list(session_));
        return p;
    }

    HWND buildDoctorsTab() {
        HWND p = makePanel(dashPanel_, 20, 80, 1020, 560, false);
        makeLabel(p, inst_, font_, "Search:", 10, 14, 55, 22);
        docSearch_ = makeEdit(p, inst_, font_, ID_DOC_SEARCH, 68, 10, 170, 26);
        makeButton(p, inst_, font_, ID_DOC_BTN_SEARCH_NAME, "Search Name", 246, 10, 105, 26);
        makeButton(p, inst_, font_, ID_DOC_BTN_SEARCH_SPEC, "Search Spec.", 359, 10, 105, 26);
        makeButton(p, inst_, font_, ID_DOC_BTN_FIND_ID, "Find ID", 472, 10, 75, 26);
        makeButton(p, inst_, font_, ID_DOC_BTN_REFRESH, "Refresh", 555, 10, 75, 26);
        if (isAllowed(session_.role, PERM_ADD_DOCTOR))
            makeButton(p, inst_, font_, ID_DOC_BTN_ADD, "+ Register Doctor", 840, 10, 150, 26);

        static const char* cols[] = {"ID", "Name", "Age", "Gender", "Phone", "Email",
                                     "Specialization", "Fee (Rs.)"};
        static const int widths[] = {55, 150, 45, 75, 110, 165, 165, 95};
        docList_ = makeListView(p, inst_, font_, ID_DOC_LIST, 10, 46, 980, 500, cols, widths, 8);
        loadDoctors(s_.doctors.list(session_));
        return p;
    }

    HWND buildAppointmentsTab() {
        HWND p = makePanel(dashPanel_, 20, 80, 1020, 560, false);
        makeButton(p, inst_, font_, ID_APPT_BTN_REFRESH, "Refresh", 10, 10, 90, 26);
        if (isAllowed(session_.role, PERM_BOOK_APPOINTMENT))
            makeButton(p, inst_, font_, ID_APPT_BTN_BOOK, "+ Book Appointment", 110, 10, 155, 26);
        if (isAllowed(session_.role, PERM_CANCEL_APPOINTMENT))
            makeButton(p, inst_, font_, ID_APPT_BTN_CANCEL, "Cancel Selected", 275, 10, 130, 26);

        static const char* cols[] = {"ID", "Patient ID", "Doctor ID", "Date", "Time", "Reason", "Status"};
        static const int widths[] = {65, 85, 85, 105, 80, 350, 100};
        apptList_ = makeListView(p, inst_, font_, ID_APPT_LIST, 10, 46, 980, 500, cols, widths, 7);
        loadAppointments();
        return p;
    }

    HWND buildRecordsTab() {
        HWND p = makePanel(dashPanel_, 20, 80, 1020, 560, false);
        int x = 10;
        if (!session_.isPatient()) {
            makeLabel(p, inst_, font_, "Patient ID (0=All):", x, 14, 130, 22);
            recFilter_ = makeEdit(p, inst_, font_, ID_REC_FILTER, x + 135, 10, 80, 26, 0, "0");
            x += 225;
        }
        makeButton(p, inst_, font_, ID_REC_BTN_REFRESH, "Refresh", x, 10, 90, 26);
        if (isAllowed(session_.role, PERM_ADD_RECORD))
            makeButton(p, inst_, font_, ID_REC_BTN_ADD, "+ Add Medical Record", 830, 10, 160, 26);

        static const char* cols[] = {"ID", "Patient", "Doctor", "Date", "Diagnosis", "Treatment",
                                     "Test Result", "Notes"};
        static const int widths[] = {55, 65, 65, 95, 175, 175, 150, 175};
        recList_ = makeListView(p, inst_, font_, ID_REC_LIST, 10, 46, 980, 500, cols, widths, 8);
        loadRecords();
        return p;
    }

    HWND buildPrescriptionsTab() {
        HWND p = makePanel(dashPanel_, 20, 80, 1020, 560, false);
        int x = 10;
        if (!session_.isPatient()) {
            makeLabel(p, inst_, font_, "Patient ID (0=All):", x, 14, 130, 22);
            rxFilter_ = makeEdit(p, inst_, font_, ID_RX_FILTER, x + 135, 10, 80, 26, 0, "0");
            x += 225;
        }
        makeButton(p, inst_, font_, ID_RX_BTN_REFRESH, "Refresh", x, 10, 90, 26);
        if (isAllowed(session_.role, PERM_CREATE_PRESCRIPTION))
            makeButton(p, inst_, font_, ID_RX_BTN_ADD, "+ Create Prescription", 830, 10, 160, 26);

        static const char* cols[] = {"ID", "Patient", "Doctor", "Date", "Medicine", "Dosage",
                                     "Frequency", "Days", "Instructions"};
        static const int widths[] = {55, 65, 65, 95, 150, 100, 110, 55, 250};
        rxList_ = makeListView(p, inst_, font_, ID_RX_LIST, 10, 46, 980, 500, cols, widths, 9);
        loadPrescriptions();
        return p;
    }

    HWND buildBillingTab() {
        HWND p = makePanel(dashPanel_, 20, 80, 1020, 560, false);
        int x = 10;
        if (!session_.isPatient()) {
            makeLabel(p, inst_, font_, "Patient ID (0=All):", x, 14, 130, 22);
            billFilter_ = makeEdit(p, inst_, font_, ID_BILL_FILTER, x + 135, 10, 80, 26, 0, "0");
            x += 225;
        }
        makeButton(p, inst_, font_, ID_BILL_BTN_REFRESH, "Refresh", x, 10, 90, 26);
        if (isAllowed(session_.role, PERM_GENERATE_BILL))
            makeButton(p, inst_, font_, ID_BILL_BTN_ADD, "+ Generate Bill", 845, 10, 145, 26);

        static const char* cols[] = {"ID", "Patient", "Consult", "Medicine", "Tests", "Room",
                                     "Discount", "Tax %", "Total (Rs.)", "Status"};
        static const int widths[] = {55, 65, 90, 90, 85, 85, 85, 65, 115, 85};
        billList_ = makeListView(p, inst_, font_, ID_BILL_LIST, 10, 46, 980, 500, cols, widths, 10);
        loadBills();
        return p;
    }

    HWND buildAdminTab() {
        HWND p = makePanel(dashPanel_, 20, 80, 1020, 560, false);

        if (isAllowed(session_.role, PERM_VIEW_REPORTS)) {
            makeLabel(p, inst_, titleFont_, "System Report", 16, 12, 220, 28);
            makeButton(p, inst_, font_, ID_ADM_BTN_REPORT, "Refresh Report", 250, 14, 130, 26);
            admReportText_ = CreateWindowExA(
                WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                16, 48, 440, 210, p,
                reinterpret_cast<HMENU>(static_cast<LONG_PTR>(ID_ADM_REPORT_TEXT)), inst_, NULL);
            setFont(admReportText_, font_);
            refreshReport();
        }

        if (isAllowed(session_.role, PERM_MANAGE_USERS)) {
            int ux = 490;
            makeLabel(p, inst_, titleFont_, "Create User Account", ux, 12, 260, 28);
            makeLabel(p, inst_, font_, "Username:", ux, 54, 120, 22);
            admUserName_ = makeEdit(p, inst_, font_, ID_ADM_USER_NAME, ux + 125, 50, 240, 26);
            makeLabel(p, inst_, font_, "Password:", ux, 90, 120, 22);
            admUserPw_ = makeEdit(p, inst_, font_, ID_ADM_USER_PW, ux + 125, 86, 240, 26, ES_PASSWORD);
            makeLabel(p, inst_, font_, "Role:", ux, 126, 120, 22);
            admUserRole_ = CreateWindowExA(
                0, "COMBOBOX", "",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                ux + 125, 122, 240, 120, p,
                reinterpret_cast<HMENU>(static_cast<LONG_PTR>(ID_ADM_USER_ROLE)), inst_, NULL);
            setFont(admUserRole_, font_);
            SendMessageA(admUserRole_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("ADMIN"));
            SendMessageA(admUserRole_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("DOCTOR"));
            SendMessageA(admUserRole_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("PATIENT"));
            SendMessageA(admUserRole_, CB_SETCURSEL, 1, 0);

            makeLabel(p, inst_, font_, "Patient ID (if Patient):", ux, 162, 120, 22);
            admUserPid_ = makeEdit(p, inst_, font_, ID_ADM_USER_PID, ux + 125, 158, 240, 26, 0, "0");
            makeButton(p, inst_, font_, ID_ADM_BTN_CREATE_USER, "Create User Account",
                       ux + 125, 198, 240, 30);
        }

        if (isAllowed(session_.role, PERM_MANAGE_DATA)) {
            makeLabel(p, inst_, titleFont_, "Data & Backups", 16, 284, 240, 28);
            Result<string> loc = s_.data.location(session_);
            string locText = "Data folder: " + (loc ? loc.value() : loc.error());
            admDataLoc_ = makeLabel(p, inst_, font_, locText.c_str(), 16, 322, 600, 24);
            makeButton(p, inst_, font_, ID_ADM_BTN_BACKUP, "Create Backup Now", 16, 356, 180, 30);
        }
        return p;
    }

    // --------------------------------------------------------- Data loaders
    void loadPatients(const Result<vector<Patient> >& res) {
        if (!patList_) return;
        if (!res) {
            showError("Patients", res.error());
            return;
        }
        SendMessageA(patList_, LVM_DELETEALLITEMS, 0, 0);
        for (size_t i = 0; i < res.value().size(); ++i) {
            const Patient& p = res.value()[i];
            vector<string> row;
            row.push_back(toStr(p.id()));
            row.push_back(p.name());
            row.push_back(toStr(p.age()));
            row.push_back(p.gender());
            row.push_back(p.phone());
            row.push_back(p.email());
            row.push_back(p.bloodGroup());
            row.push_back(p.problem());
            row.push_back(p.emergencyContact());
            addListRow(patList_, static_cast<int>(i), row);
        }
    }

    void loadDoctors(const Result<vector<Doctor> >& res) {
        if (!docList_) return;
        if (!res) {
            showError("Doctors", res.error());
            return;
        }
        SendMessageA(docList_, LVM_DELETEALLITEMS, 0, 0);
        for (size_t i = 0; i < res.value().size(); ++i) {
            const Doctor& d = res.value()[i];
            vector<string> row;
            row.push_back(toStr(d.id()));
            row.push_back(d.name());
            row.push_back(toStr(d.age()));
            row.push_back(d.gender());
            row.push_back(d.phone());
            row.push_back(d.email());
            row.push_back(d.specialization());
            row.push_back(formatMoney(d.consultationFee()));
            addListRow(docList_, static_cast<int>(i), row);
        }
    }

    void loadAppointments() {
        if (!apptList_) return;
        Result<vector<Appointment> > res = s_.appointments.list(session_);
        if (!res) {
            showError("Appointments", res.error());
            return;
        }
        SendMessageA(apptList_, LVM_DELETEALLITEMS, 0, 0);
        for (size_t i = 0; i < res.value().size(); ++i) {
            const Appointment& a = res.value()[i];
            string hh = (a.hour() < 10 ? "0" : "") + toStr(a.hour()) + ":00";
            vector<string> row;
            row.push_back(toStr(a.id()));
            row.push_back(toStr(a.patientId()));
            row.push_back(toStr(a.doctorId()));
            row.push_back(a.date().toString());
            row.push_back(hh);
            row.push_back(a.reason());
            row.push_back(a.isCancelled() ? "CANCELLED" : "BOOKED");
            addListRow(apptList_, static_cast<int>(i), row);
        }
    }

    int readFilterId(HWND edit) {
        if (session_.isPatient()) return session_.linkedPatientId;
        if (!edit) return 0;
        int id = 0;
        if (!parseIntText(getText(edit), id) || id < 0) return 0;
        return id;
    }

    void loadRecords() {
        if (!recList_) return;
        Result<vector<MedicalRecord> > res = s_.records.list(session_, readFilterId(recFilter_));
        if (!res) {
            showError("Medical Records", res.error());
            return;
        }
        SendMessageA(recList_, LVM_DELETEALLITEMS, 0, 0);
        for (size_t i = 0; i < res.value().size(); ++i) {
            const MedicalRecord& r = res.value()[i];
            vector<string> row;
            row.push_back(toStr(r.id()));
            row.push_back(toStr(r.patientId()));
            row.push_back(toStr(r.doctorId()));
            row.push_back(r.visitDate().toString());
            row.push_back(r.diagnosis());
            row.push_back(r.treatment());
            row.push_back(r.testResult());
            row.push_back(r.notes());
            addListRow(recList_, static_cast<int>(i), row);
        }
    }

    void loadPrescriptions() {
        if (!rxList_) return;
        Result<vector<Prescription> > res =
            s_.prescriptions.list(session_, readFilterId(rxFilter_));
        if (!res) {
            showError("Prescriptions", res.error());
            return;
        }
        SendMessageA(rxList_, LVM_DELETEALLITEMS, 0, 0);
        for (size_t i = 0; i < res.value().size(); ++i) {
            const Prescription& rx = res.value()[i];
            vector<string> row;
            row.push_back(toStr(rx.id()));
            row.push_back(toStr(rx.patientId()));
            row.push_back(toStr(rx.doctorId()));
            row.push_back(rx.date().toString());
            row.push_back(rx.medicine().name());
            row.push_back(rx.medicine().dosage());
            row.push_back(rx.medicine().frequency());
            row.push_back(toStr(rx.medicine().durationDays()));
            row.push_back(rx.instructions());
            addListRow(rxList_, static_cast<int>(i), row);
        }
    }

    void loadBills() {
        if (!billList_) return;
        Result<vector<Bill> > res = s_.billing.list(session_, readFilterId(billFilter_));
        if (!res) {
            showError("Billing", res.error());
            return;
        }
        SendMessageA(billList_, LVM_DELETEALLITEMS, 0, 0);
        for (size_t i = 0; i < res.value().size(); ++i) {
            const Bill& b = res.value()[i];
            vector<string> row;
            row.push_back(toStr(b.id()));
            row.push_back(toStr(b.patientId()));
            row.push_back(formatMoney(b.consultation()));
            row.push_back(formatMoney(b.medicineCharge()));
            row.push_back(formatMoney(b.testCharge()));
            row.push_back(formatMoney(b.roomCharge()));
            row.push_back(formatMoney(b.discount()));
            row.push_back(formatMoney(b.tax()));
            row.push_back(formatMoney(b.total()));
            row.push_back(b.status() == BILL_PAID ? "PAID" : "UNPAID");
            addListRow(billList_, static_cast<int>(i), row);
        }
    }

    void refreshReport() {
        if (!admReportText_) return;
        Result<SystemReport> r = s_.reports.generate(session_);
        if (!r) {
            SetWindowTextA(admReportText_, ("Error: " + r.error()).c_str());
            return;
        }
        const SystemReport& rep = r.value();
        string txt = "Patients      : " + toStr(rep.patients) + "\r\n" +
                     "Doctors       : " + toStr(rep.doctors) + "\r\n" +
                     "Appointments  : " + toStr(rep.appointments) + "\r\n" +
                     "Records       : " + toStr(rep.records) + "\r\n" +
                     "Prescriptions : " + toStr(rep.prescriptions) + "\r\n" +
                     "Bills         : " + toStr(rep.bills) + "\r\n" +
                     "Total Billed  : Rs. " + formatMoney(rep.totalBillValue) + "\r\n";
        SetWindowTextA(admReportText_, txt.c_str());
    }

    // --------------------------------------------------------- Actions / Dialogs
    void onSetupSubmit() {
        string u = trim(getText(setupUser_));
        string p1 = getText(setupPw1_);
        string p2 = getText(setupPw2_);
        if (p1 != p2) {
            showError("Setup", "The passwords do not match.");
            return;
        }
        Status st = s_.auth.createInitialAdmin(u, p1);
        if (!st) {
            showError("Setup Error", st.message);
            return;
        }
        SetWindowTextA(setupPw1_, "");
        SetWindowTextA(setupPw2_, "");
        showInfo("Setup Complete", "Administrator account created. Please log in.");
        showPanel(loginPanel_);
        SetFocus(loginUser_);
    }

    void onLoginSubmit() {
        string u = trim(getText(loginUser_));
        string p = getText(loginPw_);
        Result<Session> res = s_.auth.login(u, p);
        if (!res) {
            showError("Login Failed", res.error());
            return;
        }
        SetWindowTextA(loginPw_, "");
        session_ = res.value();
        buildDashboard();
    }

    void onLogout() {
        session_ = Session();
        showPanel(loginPanel_);
        if (dashPanel_) {
            DestroyWindow(dashPanel_);
            dashPanel_ = NULL;
        }
        tabPages_.clear();
        SetFocus(loginUser_);
    }

    void onAbout() {
        showInfo("About E-Healthcare Management System",
                 "E-Healthcare Management System (Win32 Native Desktop GUI)\n\n"
                 "Features:\n"
                 "- Role-based logins (Administrator, Doctor, Patient)\n"
                 "- Patient & Doctor registries with search\n"
                 "- Appointment booking & cancellation\n"
                 "- Medical records, prescriptions, billing, and reports\n"
                 "- Persistent .dat storage & backups");
    }

    void onChangePassword() {
        vector<FormField> fields;
        fields.push_back(FormField("Current Password:", "", true));
        fields.push_back(FormField("New Password:", "", true));
        fields.push_back(FormField("Repeat New Password:", "", true));
        vector<string> vals;
        if (!runModalForm(hwnd_, inst_, font_, "Change Password", fields, vals)) return;
        if (vals[1] != vals[2]) {
            showError("Change Password", "New passwords do not match.");
            return;
        }
        Status st = s_.auth.changeOwnPassword(session_, vals[0], vals[1]);
        if (!st) showError("Change Password", st.message);
        else showInfo("Change Password", "Password updated.");
    }

    void onAddPatient() {
        vector<FormField> fields;
        fields.push_back(FormField("Patient ID:"));
        fields.push_back(FormField("Full Name:"));
        fields.push_back(FormField("Age:"));
        fields.push_back(FormField("Gender:"));
        fields.push_back(FormField("Phone:"));
        fields.push_back(FormField("Email:"));
        fields.push_back(FormField("Blood Group:"));
        fields.push_back(FormField("Health Issue:"));
        fields.push_back(FormField("Emergency Phone:"));
        vector<string> v;
        if (!runModalForm(hwnd_, inst_, font_, "Register Patient", fields, v)) return;

        int id = 0, age = 0;
        if (!parseIntText(v[0], id) || !parseIntText(v[2], age)) {
            showError("Register Patient", "Patient ID and Age must be whole numbers.");
            return;
        }
        Patient p(id, trim(v[1]), age, trim(v[3]), trim(v[4]), trim(v[5]),
                  trim(v[6]), trim(v[7]), trim(v[8]));
        Status st = s_.patients.add(session_, p);
        if (!st) showError("Register Patient", st.message);
        else loadPatients(s_.patients.list(session_));
    }

    void onAddDoctor() {
        vector<FormField> fields;
        fields.push_back(FormField("Doctor ID:"));
        fields.push_back(FormField("Full Name:"));
        fields.push_back(FormField("Age:"));
        fields.push_back(FormField("Gender:"));
        fields.push_back(FormField("Phone:"));
        fields.push_back(FormField("Email:"));
        fields.push_back(FormField("Specialization:"));
        fields.push_back(FormField("Consultation Fee:"));
        vector<string> v;
        if (!runModalForm(hwnd_, inst_, font_, "Register Doctor", fields, v)) return;

        int id = 0, age = 0;
        double fee = 0.0;
        if (!parseIntText(v[0], id) || !parseIntText(v[2], age) || !parseDoubleText(v[7], fee)) {
            showError("Register Doctor", "Doctor ID, Age, and Fee must be numeric.");
            return;
        }
        Doctor d(id, trim(v[1]), age, trim(v[3]), trim(v[4]), trim(v[5]), trim(v[6]), fee);
        Status st = s_.doctors.add(session_, d);
        if (!st) showError("Register Doctor", st.message);
        else loadDoctors(s_.doctors.list(session_));
    }

    void onBookAppointment() {
        vector<FormField> fields;
        fields.push_back(FormField("Appointment ID:"));
        fields.push_back(FormField("Patient ID:",
                                   session_.isPatient() ? toStr(session_.linkedPatientId) : "",
                                   false, session_.isPatient()));
        fields.push_back(FormField("Doctor ID:"));
        fields.push_back(FormField("Date (DD/MM/YYYY):"));
        fields.push_back(FormField("Hour (0-23):"));
        fields.push_back(FormField("Reason:"));
        vector<string> v;
        if (!runModalForm(hwnd_, inst_, font_, "Book Appointment", fields, v)) return;

        int id = 0, pid = 0, did = 0, hr = 0;
        Date dt;
        if (!parseIntText(v[0], id) || !parseIntText(v[1], pid) ||
            !parseIntText(v[2], did) || !parseDateText(v[3], dt) || !parseIntText(v[4], hr)) {
            showError("Book Appointment",
                      "Check IDs, Hour (0-23), and Date (DD/MM/YYYY or DD MM YYYY).");
            return;
        }
        Appointment a(id, pid, did, dt, hr, trim(v[5]));
        Status st = s_.appointments.book(session_, a);
        if (!st) showError("Book Appointment", st.message);
        else loadAppointments();
    }

    void onCancelAppointment() {
        string sel = getSelectedFirstCol(apptList_);
        int id = 0;
        if (!parseIntText(sel, id)) {
            showError("Cancel Appointment", "Please select an appointment row first.");
            return;
        }
        Status st = s_.appointments.cancel(session_, id);
        if (!st) showError("Cancel Appointment", st.message);
        else loadAppointments();
    }

    void onAddRecord() {
        vector<FormField> fields;
        fields.push_back(FormField("Record ID:"));
        fields.push_back(FormField("Patient ID:"));
        fields.push_back(FormField("Doctor ID:"));
        fields.push_back(FormField("Visit Date (DD/MM/YYYY):"));
        fields.push_back(FormField("Diagnosis:"));
        fields.push_back(FormField("Treatment:"));
        fields.push_back(FormField("Test Result:"));
        fields.push_back(FormField("Notes:"));
        vector<string> v;
        if (!runModalForm(hwnd_, inst_, font_, "Add Medical Record", fields, v)) return;

        int id = 0, pid = 0, did = 0;
        Date dt;
        if (!parseIntText(v[0], id) || !parseIntText(v[1], pid) ||
            !parseIntText(v[2], did) || !parseDateText(v[3], dt)) {
            showError("Add Medical Record", "Check IDs and Date (DD/MM/YYYY).");
            return;
        }
        MedicalRecord r(id, pid, did, dt, trim(v[4]), trim(v[5]), trim(v[6]), trim(v[7]));
        Status st = s_.records.add(session_, r);
        if (!st) showError("Add Medical Record", st.message);
        else loadRecords();
    }

    void onAddPrescription() {
        vector<FormField> fields;
        fields.push_back(FormField("Prescription ID:"));
        fields.push_back(FormField("Patient ID:"));
        fields.push_back(FormField("Doctor ID:"));
        fields.push_back(FormField("Date (DD/MM/YYYY):"));
        fields.push_back(FormField("Medicine Name:"));
        fields.push_back(FormField("Dosage:"));
        fields.push_back(FormField("Frequency:"));
        fields.push_back(FormField("Duration (days):"));
        fields.push_back(FormField("Instructions:"));
        vector<string> v;
        if (!runModalForm(hwnd_, inst_, font_, "Create Prescription", fields, v)) return;

        int id = 0, pid = 0, did = 0, days = 0;
        Date dt;
        if (!parseIntText(v[0], id) || !parseIntText(v[1], pid) ||
            !parseIntText(v[2], did) || !parseDateText(v[3], dt) || !parseIntText(v[7], days)) {
            showError("Create Prescription", "Check IDs, Duration, and Date (DD/MM/YYYY).");
            return;
        }
        Prescription rx(id, pid, did, dt,
                        Medicine(trim(v[4]), trim(v[5]), trim(v[6]), days), trim(v[8]));
        Status st = s_.prescriptions.create(session_, rx);
        if (!st) showError("Create Prescription", st.message);
        else loadPrescriptions();
    }

    void onGenerateBill() {
        vector<FormField> fields;
        fields.push_back(FormField("Bill ID:"));
        fields.push_back(FormField("Patient ID:"));
        fields.push_back(FormField("Consultation Fee:", "0"));
        fields.push_back(FormField("Medicine Charge:", "0"));
        fields.push_back(FormField("Test Charge:", "0"));
        fields.push_back(FormField("Room Charge:", "0"));
        fields.push_back(FormField("Discount:", "0"));
        fields.push_back(FormField("Tax (%):", "0"));
        vector<string> v;
        if (!runModalForm(hwnd_, inst_, font_, "Generate Bill", fields, v)) return;

        int id = 0, pid = 0;
        double c = 0, m = 0, t = 0, r = 0, d = 0, tx = 0;
        if (!parseIntText(v[0], id) || !parseIntText(v[1], pid) ||
            !parseDoubleText(v[2], c) || !parseDoubleText(v[3], m) ||
            !parseDoubleText(v[4], t) || !parseDoubleText(v[5], r) ||
            !parseDoubleText(v[6], d) || !parseDoubleText(v[7], tx)) {
            showError("Generate Bill", "All fields must be valid numbers.");
            return;
        }
        Result<Bill> res = s_.billing.generate(session_, Bill(id, pid, c, m, t, r, d, tx));
        if (!res) showError("Generate Bill", res.error());
        else loadBills();
    }

    void onCreateUser() {
        string u = trim(getText(admUserName_));
        string pw = getText(admUserPw_);
        int roleIdx = static_cast<int>(SendMessageA(admUserRole_, CB_GETCURSEL, 0, 0));
        Role role = ROLE_DOCTOR;
        if (roleIdx == 0) role = ROLE_ADMIN;
        else if (roleIdx == 2) role = ROLE_PATIENT;

        int pid = 0;
        if (role == ROLE_PATIENT && !parseIntText(getText(admUserPid_), pid)) {
            showError("Create User", "Patient ID must be a whole number.");
            return;
        }
        Status st = s_.auth.addUser(session_, u, pw, role, pid);
        if (!st) {
            showError("Create User", st.message);
            return;
        }
        SetWindowTextA(admUserName_, "");
        SetWindowTextA(admUserPw_, "");
        showInfo("User Created", "Account created for " + u + ".");
    }

    void layoutChildren() {
        RECT rc;
        GetClientRect(hwnd_, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;
        if (setupPanel_) MoveWindow(setupPanel_, 0, 0, w, h, TRUE);
        if (loginPanel_) MoveWindow(loginPanel_, 0, 0, w, h, TRUE);
        if (dashPanel_) {
            MoveWindow(dashPanel_, 0, 0, w, h, TRUE);
            HWND pwBtn = GetDlgItem(dashPanel_, ID_TOP_PW);
            HWND abBtn = GetDlgItem(dashPanel_, ID_TOP_ABOUT);
            HWND loBtn = GetDlgItem(dashPanel_, ID_TOP_LOGOUT);
            if (pwBtn) MoveWindow(pwBtn, w - 340, 10, 140, 28, TRUE);
            if (abBtn) MoveWindow(abBtn, w - 190, 10, 82, 28, TRUE);
            if (loBtn) MoveWindow(loBtn, w - 98, 10, 84, 28, TRUE);
            if (tabCtrl_) {
                MoveWindow(tabCtrl_, 12, 46, w - 24, h - 58, TRUE);
                RECT tr = {12, 46, w - 12, h - 12};
                SendMessageA(tabCtrl_, TCM_ADJUSTRECT, FALSE, reinterpret_cast<LPARAM>(&tr));
                int pw = tr.right - tr.left;
                int ph = tr.bottom - tr.top;
                for (size_t i = 0; i < tabPages_.size(); ++i) {
                    MoveWindow(tabPages_[i], tr.left, tr.top, pw, ph, TRUE);
                }
                if (patList_) MoveWindow(patList_, 10, 46, pw - 20, ph - 56, TRUE);
                if (docList_) MoveWindow(docList_, 10, 46, pw - 20, ph - 56, TRUE);
                if (apptList_) MoveWindow(apptList_, 10, 46, pw - 20, ph - 56, TRUE);
                if (recList_) MoveWindow(recList_, 10, 46, pw - 20, ph - 56, TRUE);
                if (rxList_) MoveWindow(rxList_, 10, 46, pw - 20, ph - 56, TRUE);
                if (billList_) MoveWindow(billList_, 10, 46, pw - 20, ph - 56, TRUE);
            }
        }
    }

    LRESULT handleMessage(UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
            case WM_SIZE:
                layoutChildren();
                return 0;
            case WM_NOTIFY: {
                NMHDR* hdr = reinterpret_cast<NMHDR*>(lp);
                if (hdr && hdr->idFrom == ID_MAIN_TABS && hdr->code == TCN_SELCHANGE) {
                    int sel = static_cast<int>(SendMessageA(tabCtrl_, TCM_GETCURSEL, 0, 0));
                    selectTab(sel);
                    return 0;
                }
                break;
            }
            case WM_COMMAND: {
                int id = LOWORD(wp);
                if (id == IDOK) {
                    if (setupPanel_ && IsWindowVisible(setupPanel_)) { onSetupSubmit(); return 0; }
                    if (loginPanel_ && IsWindowVisible(loginPanel_)) { onLoginSubmit(); return 0; }
                }
                if (id == ID_SETUP_BTN) { onSetupSubmit(); return 0; }
                if (id == ID_LOGIN_BTN) { onLoginSubmit(); return 0; }
                if (id == ID_LOGIN_ABOUT || id == ID_TOP_ABOUT) { onAbout(); return 0; }
                if (id == ID_TOP_PW) { onChangePassword(); return 0; }
                if (id == ID_TOP_LOGOUT) { onLogout(); return 0; }

                if (id == ID_PAT_BTN_REFRESH) {
                    loadPatients(s_.patients.list(session_));
                    return 0;
                }
                if (id == ID_PAT_BTN_SORT) {
                    loadPatients(s_.patients.sortedById(session_));
                    return 0;
                }
                if (id == ID_PAT_BTN_SEARCH_NAME) {
                    loadPatients(s_.patients.searchByName(session_, trim(getText(patSearch_))));
                    return 0;
                }
                if (id == ID_PAT_BTN_FIND_ID) {
                    int pid = 0;
                    if (!parseIntText(getText(patSearch_), pid)) {
                        showError("Find Patient", "Enter a numeric Patient ID.");
                        return 0;
                    }
                    Result<Found<Patient> > r = s_.patients.findById(session_, pid);
                    if (!r) showError("Find Patient", r.error());
                    else if (!r.value()) showInfo("Find Patient", "Patient not found.");
                    else {
                        vector<Patient> one(1, r.value().item);
                        loadPatients(Result<vector<Patient> >::success(one));
                    }
                    return 0;
                }
                if (id == ID_PAT_BTN_ADD) { onAddPatient(); return 0; }

                if (id == ID_DOC_BTN_REFRESH) {
                    loadDoctors(s_.doctors.list(session_));
                    return 0;
                }
                if (id == ID_DOC_BTN_SEARCH_NAME) {
                    loadDoctors(s_.doctors.searchByName(session_, trim(getText(docSearch_))));
                    return 0;
                }
                if (id == ID_DOC_BTN_SEARCH_SPEC) {
                    loadDoctors(
                        s_.doctors.searchBySpecialization(session_, trim(getText(docSearch_))));
                    return 0;
                }
                if (id == ID_DOC_BTN_FIND_ID) {
                    int did = 0;
                    if (!parseIntText(getText(docSearch_), did)) {
                        showError("Find Doctor", "Enter a numeric Doctor ID.");
                        return 0;
                    }
                    Result<Found<Doctor> > r = s_.doctors.findById(session_, did);
                    if (!r) showError("Find Doctor", r.error());
                    else if (!r.value()) showInfo("Find Doctor", "Doctor not found.");
                    else {
                        vector<Doctor> one(1, r.value().item);
                        loadDoctors(Result<vector<Doctor> >::success(one));
                    }
                    return 0;
                }
                if (id == ID_DOC_BTN_ADD) { onAddDoctor(); return 0; }

                if (id == ID_APPT_BTN_REFRESH) { loadAppointments(); return 0; }
                if (id == ID_APPT_BTN_BOOK) { onBookAppointment(); return 0; }
                if (id == ID_APPT_BTN_CANCEL) { onCancelAppointment(); return 0; }

                if (id == ID_REC_BTN_REFRESH) { loadRecords(); return 0; }
                if (id == ID_REC_BTN_ADD) { onAddRecord(); return 0; }

                if (id == ID_RX_BTN_REFRESH) { loadPrescriptions(); return 0; }
                if (id == ID_RX_BTN_ADD) { onAddPrescription(); return 0; }

                if (id == ID_BILL_BTN_REFRESH) { loadBills(); return 0; }
                if (id == ID_BILL_BTN_ADD) { onGenerateBill(); return 0; }

                if (id == ID_ADM_BTN_REPORT) { refreshReport(); return 0; }
                if (id == ID_ADM_BTN_CREATE_USER) { onCreateUser(); return 0; }
                if (id == ID_ADM_BTN_BACKUP) {
                    Result<string> b = s_.data.createBackup(session_);
                    if (!b) showError("Backup", b.error());
                    else showInfo("Backup Complete", "Backup created with prefix:\n" + b.value());
                    return 0;
                }
                break;
            }
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcA(hwnd_, msg, wp, lp);
    }

    HINSTANCE inst_;
    const Services& s_;
    HWND hwnd_;
    HFONT font_;
    HFONT titleFont_;

    HWND setupPanel_;
    HWND loginPanel_;
    HWND dashPanel_;
    HWND tabCtrl_;
    vector<HWND> tabPages_;

    HWND setupUser_;
    HWND setupPw1_;
    HWND setupPw2_;
    HWND loginUser_;
    HWND loginPw_;
    HWND bannerLabel_;

    HWND patSearch_;
    HWND patList_;
    HWND docSearch_;
    HWND docList_;
    HWND apptList_;
    HWND recFilter_;
    HWND recList_;
    HWND rxFilter_;
    HWND rxList_;
    HWND billFilter_;
    HWND billList_;

    HWND admReportText_;
    HWND admUserName_;
    HWND admUserPw_;
    HWND admUserRole_;
    HWND admUserPid_;
    HWND admDataLoc_;

    Session session_;
};

}  // namespace win32
}  // namespace ehc

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    string dataDir = "data";
    const char* env = getenv("EHEALTHCARE_DATA_DIR");
    if (env && *env) dataDir = env;

    for (int i = 1; i < __argc; ++i) {
        if (strcmp(__argv[i], "--data-dir") == 0 && i + 1 < __argc) {
            dataDir = __argv[++i];
        } else if (strcmp(__argv[i], "--help") == 0 || strcmp(__argv[i], "-h") == 0) {
            MessageBoxA(NULL,
                        "Usage: ehealthcare [--data-dir <folder>]\n\n"
                        "  --data-dir <folder>  Folder that holds the .dat files.\n"
                        "                       Defaults to EHEALTHCARE_DATA_DIR or \"data\".",
                        "E-Healthcare Usage", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
    }

    try {
        if (!ehc::win32::ensureDirExists(dataDir)) {
            MessageBoxA(NULL, ("Cannot create data folder: " + dataDir).c_str(),
                        "Startup Error", MB_OK | MB_ICONERROR);
            return 1;
        }

        ehc::FileStorage storage(dataDir);
        ehc::Status initStatus = storage.initialize();
        if (!initStatus) {
            MessageBoxA(NULL, ("Cannot start: " + initStatus.message).c_str(),
                        "Startup Error", MB_OK | MB_ICONERROR);
            return 1;
        }

        ehc::AuthenticationService auth(storage.users(), storage.patients(), ehc::PasswordHasher());
        ehc::PatientService patients(storage.patients());
        ehc::DoctorService doctors(storage.doctors());
        ehc::AppointmentService appointments(storage.appointments(), storage.patients(),
                                             storage.doctors());
        ehc::RecordService records(storage.records(), storage.patients(), storage.doctors());
        ehc::PrescriptionService prescriptions(storage.prescriptions(), storage.patients(),
                                               storage.doctors());
        ehc::BillingService billing(storage.bills(), storage.patients());
        ehc::ReportService reports(storage.patients(), storage.doctors(), storage.appointments(),
                                   storage.records(), storage.prescriptions(), storage.bills());
        ehc::DataService data(storage);

        ehc::win32::Services services(auth, patients, doctors, appointments, records, prescriptions,
                                      billing, reports, data);
        ehc::win32::MainWindow win(inst, services);
        if (!win.create()) {
            MessageBoxA(NULL, "Failed to create application window.",
                        "Startup Error", MB_OK | MB_ICONERROR);
            return 1;
        }
        return win.runMessageLoop();
    } catch (const exception& e) {
        MessageBoxA(NULL, e.what(), "Unexpected Error", MB_OK | MB_ICONERROR);
        return 1;
    } catch (...) {
        MessageBoxA(NULL, "Unknown fatal error.", "Fatal Error", MB_OK | MB_ICONERROR);
        return 1;
    }
}
