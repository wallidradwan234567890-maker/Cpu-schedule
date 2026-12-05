#ifndef UNICODE
#define UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef _UNICODE
#define _UNICODE
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <queue>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <ctime>

#pragma comment(lib, "comctl32.lib")

enum ControlIds {
    ID_LBL_NAME = 100,
    ID_EDIT_NAME = 101,
    ID_LBL_ARRIVAL = 102,
    ID_EDIT_ARRIVAL = 103,
    ID_LBL_BURST = 104,
    ID_EDIT_BURST = 105,
    ID_LBL_PRIO = 106,
    ID_EDIT_PRIO = 107,
    ID_BTN_ADD = 108,
    ID_BTN_CLEAR = 109,
    ID_LBL_ALGO = 110,
    ID_COMBO_ALGO = 111,
    ID_LBL_QUANTUM = 112,
    ID_EDIT_QUANTUM = 113,
    ID_BTN_RUN = 114,
    ID_BTN_COMPARE_ALL = 115,
    ID_LIST_PROCS = 116,
    ID_GANTT_CANVAS = 117,
    ID_LBL_BEST_ALGO = 118,
    ID_LIST_COMPARE = 119,
    ID_BTN_ENTER_SYSTEM = 120,
    ID_BTN_AI_WORKLOAD = 121,
    ID_BTN_AI_QUANTUM = 122,
    ID_AI_PANEL_CANVAS = 123,
    ID_BTN_DEL_ROW = 124,
    ID_BTN_CLEAR_COL = 125,
    ID_COMBO_COL = 126,
    ID_POPUP_EDIT = 501,
    ID_POPUP_OK = 502,
    ID_POPUP_EMPTY = 503,
    ID_TIMER_SPLASH = 1
};

struct Process {
    int order = 0;
    std::wstring name;
    int arrival = 0;
    int burst = 1;
    int priority = 1;
    int remaining = 1;
    int firstStart = -1;
    int completion = 0;
    int turnaround = 0;
    int waiting = 0;
    int response = 0;
};

struct GanttBlock {
    std::wstring label;
    int start = 0;
    int end = 0;
    COLORREF color = RGB(56, 189, 248);
};

struct AlgoResult {
    int algoIndex = 0;
    std::wstring algoName;
    double avgWt = 0.0;
    double avgTat = 0.0;
    double avgRt = 0.0;
    std::vector<Process> procs;
    std::vector<GanttBlock> gantt;
};

struct FloatingHeart {
    double x = 0.0;
    double y = 0.0;
    double speedY = 1.5;
    double swayPhase = 0.0;
    int size = 14;
    COLORREF color = RGB(244, 63, 94);
};

struct CellEditContext {
    int row = -1;
    int col = -1;
    std::wstring initialText;
    std::wstring resultText;
    bool confirmed = false;
};

// حالة شاشة الفيديو الافتتاحية
static bool g_showSplash = true;
static int g_splashTick = 0;
static const int SPLASH_MAX_TICKS = 175;
static std::vector<FloatingHeart> g_hearts;
static HWND g_hBtnEnter = nullptr;

// عناصر الواجهة الرئيسية
static HWND g_hEditName = nullptr;
static HWND g_hEditArrival = nullptr;
static HWND g_hEditBurst = nullptr;
static HWND g_hEditPrio = nullptr;
static HWND g_hComboAlgo = nullptr;
static HWND g_hComboCol = nullptr;
static HWND g_hEditQuantum = nullptr;
static HWND g_hListProcs = nullptr;
static HWND g_hGanttCanvas = nullptr;
static HWND g_hAiPanelCanvas = nullptr;
static HWND g_hLblBestAlgo = nullptr;
static HWND g_hListCompare = nullptr;

static HFONT g_hFontMain = nullptr;
static HFONT g_hFontBold = nullptr;
static HFONT g_hFontLabel = nullptr;
static HFONT g_hFontSmall = nullptr;
static HFONT g_hFontHero = nullptr;
static HFONT g_hFontSubHero = nullptr;

static HBRUSH g_hBrushMainBg = nullptr;
static HBRUSH g_hBrushSidebar = nullptr;
static HBRUSH g_hBrushBest = nullptr;

static std::vector<Process> g_procs;
static std::vector<Process> g_displayProcs;
static std::vector<GanttBlock> g_gantt;
static std::vector<AlgoResult> g_compareResults;
static int g_bestAlgoIdxInCompare = -1;

// نصوص تحليل الذكاء الاصطناعي
static std::wstring g_aiHeadline = L"AI Workload Advisor: Ready to analyze your CPU processes.";
static std::wstring g_aiLine1 = L"• Add processes manually or click 'AI Auto-Fill' to generate a smart test workload.";
static std::wstring g_aiLine2 = L"• Double-click any table cell to edit/clear it, or click 'Compare All 6 _Best'.";

static int MaxInt(int a, int b) {
    return (a > b) ? a : b;
}

static COLORREF LerpColor(COLORREF c1, COLORREF c2, double alpha) {
    if (alpha < 0.0) alpha = 0.0;
    if (alpha > 1.0) alpha = 1.0;
    int r = static_cast<int>(GetRValue(c1) + (GetRValue(c2) - GetRValue(c1)) * alpha);
    int g = static_cast<int>(GetGValue(c1) + (GetGValue(c2) - GetGValue(c1)) * alpha);
    int b = static_cast<int>(GetBValue(c1) + (GetBValue(c2) - GetBValue(c1)) * alpha);
    return RGB(r, g, b);
}

static COLORREF GetProcessColor(const std::wstring& label) {
    if (label == L"IDLE") return RGB(71, 85, 105);
    static const COLORREF palette[] = {
        RGB(56, 189, 248),
        RGB(52, 211, 153),
        RGB(251, 191, 36),
        RGB(167, 139, 250),
        RGB(244, 114, 182),
        RGB(45, 212, 191),
        RGB(251, 146, 60)
    };
    unsigned int hash = 0;
    for (wchar_t c : label) {
        hash = hash * 31u + static_cast<unsigned int>(c);
    }
    return palette[hash % (sizeof(palette) / sizeof(palette[0]))];
}

static std::wstring FormatFloat(double val) {
    std::wostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    return oss.str();
}

static void InitFloatingHearts() {
    g_hearts.clear();
    const COLORREF heartPalette[] = {
        RGB(244, 63, 94),
        RGB(236, 72, 153),
        RGB(251, 113, 133),
        RGB(192, 132, 252),
        RGB(56, 189, 248)
    };
    for (int i = 0; i < 28; ++i) {
        FloatingHeart fh;
        fh.x = 50.0 + (i * 59) % 1200;
        fh.y = 40.0 + (i * 89) % 720;
        fh.speedY = 1.2 + (i % 5) * 0.4;
        fh.swayPhase = i * 0.65;
        fh.size = 9 + (i % 4) * 3;
        fh.color = heartPalette[i % 5];
        g_hearts.push_back(fh);
    }
}

static int ComputeRecommendedQuantum() {
    if (g_procs.empty()) return 4;
    std::vector<int> bursts;
    bursts.reserve(g_procs.size());
    for (const auto& p : g_procs) bursts.push_back(p.burst);
    std::sort(bursts.begin(), bursts.end());
    size_t idx = static_cast<size_t>(bursts.size() * 0.8);
    if (idx >= bursts.size()) idx = bursts.size() - 1;
    return MaxInt(2, bursts[idx]);
}

static void UpdateAiAnalysis(const AlgoResult* selectedRes = nullptr) {
    if (g_procs.empty()) {
        g_aiHeadline = L"AI Workload Advisor: Waiting for process data...";
        g_aiLine1 = L"• Add processes or use 'AI Auto-Fill' to let AI evaluate burst variance & arrival patterns.";
        g_aiLine2 = L"• AI will detect Convoy Effect, Priority Starvation, and compute optimal RR Quantum.";
        if (g_hAiPanelCanvas) InvalidateRect(g_hAiPanelCanvas, nullptr, TRUE);
        return;
    }

    int minBurst = INT_MAX, maxBurst = 0;
    int minArr = INT_MAX, maxArr = 0;
    int minPrio = INT_MAX, maxPrio = 0;
    double sumBurst = 0.0;

    for (const auto& p : g_procs) {
        if (p.burst < minBurst) minBurst = p.burst;
        if (p.burst > maxBurst) maxBurst = p.burst;
        if (p.arrival < minArr) minArr = p.arrival;
        if (p.arrival > maxArr) maxArr = p.arrival;
        if (p.priority < minPrio) minPrio = p.priority;
        if (p.priority > maxPrio) maxPrio = p.priority;
        sumBurst += p.burst;
    }

    double avgBurst = sumBurst / g_procs.size();
    int optQ = ComputeRecommendedQuantum();
    bool highBurstVariance = (maxBurst >= minBurst * 3 && g_procs.size() >= 2);
    bool staggeredArrivals = (maxArr > minArr);
    bool widePriorityGap = (maxPrio - minPrio >= 3);

    if (!g_compareResults.empty() && g_bestAlgoIdxInCompare >= 0) {
        const auto& best = g_compareResults[g_bestAlgoIdxInCompare];
        g_aiHeadline = L"AI Insight: " + best.algoName + L" wins with Avg WT = " + FormatFloat(best.avgWt) +
            L" & Avg RT = " + FormatFloat(best.avgRt);

        if (best.algoIndex == 2) {
            g_aiLine1 = L"• Reason: High burst spread (" + std::to_wstring(minBurst) + L" to " + std::to_wstring(maxBurst) +
                L") + staggered arrivals; SRTF preempts long jobs to eliminate Convoy Effect.";
        }
        else if (best.algoIndex == 1) {
            g_aiLine1 = L"• Reason: Short jobs are prioritized first (avg burst " + FormatFloat(avgBurst) +
                L"), minimizing queue waiting time without preemption overhead.";
        }
        else if (best.algoIndex == 3 || best.algoIndex == 4) {
            g_aiLine1 = L"• Reason: Distinct priority levels (" + std::to_wstring(minPrio) + L".." + std::to_wstring(maxPrio) +
                L") allow critical tasks to finish early.";
        }
        else if (best.algoIndex == 5) {
            g_aiLine1 = L"• Reason: Balanced time-slicing gives fast initial response across interactive tasks.";
        }
        else {
            g_aiLine1 = L"• Reason: Uniform burst lengths (" + FormatFloat(avgBurst) +
                L" avg) make FCFS efficient with zero context-switch overhead.";
        }
    }
    else if (selectedRes != nullptr) {
        g_aiHeadline = L"AI Evaluation (" + selectedRes->algoName + L"): Avg WT = " + FormatFloat(selectedRes->avgWt) +
            L" | Suggested RR Quantum = " + std::to_wstring(optQ);
        g_aiLine1 = highBurstVariance
            ? L"• Pattern Detected: Large burst variance (" + std::to_wstring(minBurst) + L" vs " + std::to_wstring(maxBurst) + L") — SJF/SRTF will outperform FCFS."
            : L"• Pattern Detected: Balanced burst durations (" + FormatFloat(avgBurst) + L" avg) across " + std::to_wstring(g_procs.size()) + L" processes.";
    }
    else {
        g_aiHeadline = L"AI Live Scan (" + std::to_wstring(g_procs.size()) + L" processes): Suggested RR Quantum = " + std::to_wstring(optQ);
        g_aiLine1 = highBurstVariance
            ? L"• Burst Alert: Wide burst gap (" + std::to_wstring(minBurst) + L" to " + std::to_wstring(maxBurst) + L") — watch out for Convoy Effect in FCFS."
            : L"• Workload Profile: Steady burst lengths (avg " + FormatFloat(avgBurst) + L"), " + (staggeredArrivals ? L"staggered arrivals." : L"simultaneous arrivals.");
    }

    if (widePriorityGap) {
        g_aiLine2 = L"• Risk Warning: Priority gap (" + std::to_wstring(minPrio) + L" to " + std::to_wstring(maxPrio) +
            L") may cause Starvation for low-priority tasks; Optimal RR Quantum = " + std::to_wstring(optQ) + L".";
    }
    else {
        g_aiLine2 = L"• AI Recommendation: Optimal RR Quantum is " + std::to_wstring(optQ) +
            L" (covers ~80% of bursts). Click 'Compare All 6 _Best' to verify.";
    }

    if (g_hAiPanelCanvas) InvalidateRect(g_hAiPanelCanvas, nullptr, TRUE);
}

static void AppendGantt(std::vector<GanttBlock>& gantt, const std::wstring& label, int start, int end) {
    if (end <= start) return;
    if (!gantt.empty() && gantt.back().label == label && gantt.back().end == start) {
        gantt.back().end = end;
        return;
    }
    gantt.push_back({ label, start, end, GetProcessColor(label) });
}

static void ResetMetrics(std::vector<Process>& procs) {
    for (auto& p : procs) {
        p.remaining = p.burst;
        p.firstStart = -1;
        p.completion = 0;
        p.turnaround = 0;
        p.waiting = 0;
        p.response = 0;
    }
}

static void RefreshInputList(const std::vector<Process>& listToShow) {
    ListView_DeleteAllItems(g_hListProcs);
    for (int i = 0; i < static_cast<int>(listToShow.size()); ++i) {
        const auto& p = listToShow[i];
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.iSubItem = 0;
        item.pszText = const_cast<LPWSTR>(p.name.c_str());
        int idx = ListView_InsertItem(g_hListProcs, &item);

        std::wstring arrStr = std::to_wstring(p.arrival);
        std::wstring burStr = std::to_wstring(p.burst);
        std::wstring prioStr = std::to_wstring(p.priority);
        std::wstring wtStr = std::to_wstring(p.waiting);
        std::wstring tatStr = std::to_wstring(p.turnaround);
        std::wstring rtStr = std::to_wstring(p.response);

        ListView_SetItemText(g_hListProcs, idx, 1, arrStr.data());
        ListView_SetItemText(g_hListProcs, idx, 2, burStr.data());
        ListView_SetItemText(g_hListProcs, idx, 3, prioStr.data());
        ListView_SetItemText(g_hListProcs, idx, 4, wtStr.data());
        ListView_SetItemText(g_hListProcs, idx, 5, tatStr.data());
        ListView_SetItemText(g_hListProcs, idx, 6, rtStr.data());
    }
}

static void SetTableCellValue(int rowIdx, int colIdx, const std::wstring& newValue) {
    if (rowIdx < 0 || rowIdx >= static_cast<int>(g_displayProcs.size())) return;
    if (colIdx < 0 || colIdx > 6) return;

    ListView_SetItemText(g_hListProcs, rowIdx, colIdx, const_cast<LPWSTR>(newValue.c_str()));

    Process& dispP = g_displayProcs[rowIdx];
    int val = newValue.empty() ? 0 : _wtoi(newValue.c_str());

    if (colIdx == 0) {
        if (!newValue.empty()) dispP.name = newValue;
    }
    else if (colIdx == 1) {
        dispP.arrival = MaxInt(0, val);
    }
    else if (colIdx == 2) {
        dispP.burst = MaxInt(1, val);
        dispP.remaining = dispP.burst;
    }
    else if (colIdx == 3) {
        dispP.priority = MaxInt(1, val);
    }
    else if (colIdx == 4) {
        dispP.waiting = val;
    }
    else if (colIdx == 5) {
        dispP.turnaround = val;
    }
    else if (colIdx == 6) {
        dispP.response = val;
    }

    if (colIdx >= 0 && colIdx <= 3) {
        for (auto& p : g_procs) {
            if (p.order == dispP.order) {
                p.name = dispP.name;
                p.arrival = dispP.arrival;
                p.burst = dispP.burst;
                p.priority = dispP.priority;
                p.remaining = dispP.burst;
                break;
            }
        }
        UpdateAiAnalysis(nullptr);
    }
}

static void HandleDeleteSelectedRow(HWND hwnd) {
    int sel = ListView_GetNextItem(g_hListProcs, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= static_cast<int>(g_displayProcs.size())) {
        MessageBoxW(hwnd, L"Select a row in the process table first.", L"No Selection", MB_ICONINFORMATION | MB_OK);
        return;
    }

    int targetOrder = g_displayProcs[sel].order;
    std::wstring targetName = g_displayProcs[sel].name;
    g_displayProcs.erase(g_displayProcs.begin() + sel);

    for (auto it = g_procs.begin(); it != g_procs.end(); ++it) {
        if (it->order == targetOrder || it->name == targetName) {
            g_procs.erase(it);
            break;
        }
    }

    for (size_t i = 0; i < g_procs.size(); ++i) {
        g_procs[i].order = static_cast<int>(i);
    }
    for (size_t i = 0; i < g_displayProcs.size(); ++i) {
        g_displayProcs[i].order = static_cast<int>(i);
    }

    RefreshInputList(g_displayProcs);
    UpdateAiAnalysis(nullptr);
}

static void HandleClearSelectedColumn(HWND hwnd) {
    if (g_displayProcs.empty()) return;
    int colSel = static_cast<int>(SendMessageW(g_hComboCol, CB_GETCURSEL, 0, 0));
    int colIdx = colSel + 1;
    if (colIdx < 1 || colIdx > 6) {
        MessageBoxW(hwnd, L"Choose a column first.", L"Clear Column", MB_ICONINFORMATION | MB_OK);
        return;
    }

    for (int r = 0; r < static_cast<int>(g_displayProcs.size()); ++r) {
        SetTableCellValue(r, colIdx, L"");
    }
}

static LRESULT CALLBACK CellPopupProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static CellEditContext* s_ctx = nullptr;
    static HWND s_hEdit = nullptr;

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        s_ctx = reinterpret_cast<CellEditContext*>(cs->lpCreateParams);

        CreateWindowW(L"STATIC", L"Value (leave empty & click Clear Cell to remove):",
            WS_CHILD | WS_VISIBLE, 14, 12, 290, 20, hwnd, nullptr, nullptr, nullptr);

        s_hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", s_ctx->initialText.c_str(),
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 14, 36, 290, 26,
            hwnd, reinterpret_cast<HMENU>(ID_POPUP_EDIT), nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"Save", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            14, 74, 88, 28, hwnd, reinterpret_cast<HMENU>(ID_POPUP_OK), nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"Clear Cell", WS_CHILD | WS_VISIBLE,
            112, 74, 96, 28, hwnd, reinterpret_cast<HMENU>(ID_POPUP_EMPTY), nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
            216, 74, 88, 28, hwnd, reinterpret_cast<HMENU>(IDCANCEL), nullptr, nullptr);

        SetFocus(s_hEdit);
        SendMessageW(s_hEdit, EM_SETSEL, 0, -1);
        return 0;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == ID_POPUP_OK && s_ctx) {
            wchar_t buf[128] = { 0 };
            GetWindowTextW(s_hEdit, buf, 128);
            s_ctx->resultText = buf;
            s_ctx->confirmed = true;
            DestroyWindow(hwnd);
            return 0;
        }
        if (LOWORD(wParam) == ID_POPUP_EMPTY && s_ctx) {
            s_ctx->resultText = L"";
            s_ctx->confirmed = true;
            DestroyWindow(hwnd);
            return 0;
        }
        if (LOWORD(wParam) == IDCANCEL && s_ctx) {
            s_ctx->confirmed = false;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void OpenCellEditorPopup(HWND parent, int row, int col) {
    if (row < 0 || row >= static_cast<int>(g_displayProcs.size())) return;
    if (col < 0 || col > 6) return;

    wchar_t curText[128] = { 0 };
    ListView_GetItemText(g_hListProcs, row, col, curText, 128);

    CellEditContext ctx;
    ctx.row = row;
    ctx.col = col;
    ctx.initialText = curText;
    ctx.resultText = curText;
    ctx.confirmed = false;

    static bool popClassRegistered = false;
    if (!popClassRegistered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = CellPopupProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        wc.lpszClassName = L"CellEditorPopupClass";
        RegisterClassW(&wc);
        popClassRegistered = true;
    }

    RECT prc;
    GetWindowRect(parent, &prc);
    int pw = 330;
    int ph = 150;
    int px = prc.left + ((prc.right - prc.left) - pw) / 2;
    int py = prc.top + ((prc.bottom - prc.top) - ph) / 2;

    EnableWindow(parent, FALSE);
    HWND hPop = CreateWindowExW(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        L"CellEditorPopupClass",
        L"Edit / Clear Cell",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        px, py, pw, ph,
        parent, nullptr, GetModuleHandleW(nullptr), &ctx
    );

    MSG msg{};
    while (IsWindow(hPop) && GetMessageW(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hPop, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    EnableWindow(parent, TRUE);
    SetForegroundWindow(parent);

    if (ctx.confirmed) {
        SetTableCellValue(ctx.row, ctx.col, ctx.resultText);
    }
}

// 1. FCFS
static void RunFCFS(std::vector<Process>& procs, std::vector<GanttBlock>& gantt) {
    ResetMetrics(procs);
    std::sort(procs.begin(), procs.end(), [](const Process& a, const Process& b) {
        if (a.arrival != b.arrival) return a.arrival < b.arrival;
        return a.order < b.order;
        });

    int currentTime = 0;
    for (auto& p : procs) {
        if (currentTime < p.arrival) {
            AppendGantt(gantt, L"IDLE", currentTime, p.arrival);
            currentTime = p.arrival;
        }
        p.firstStart = currentTime;
        p.response = p.firstStart - p.arrival;
        currentTime += p.burst;
        p.completion = currentTime;
        p.turnaround = p.completion - p.arrival;
        p.waiting = p.turnaround - p.burst;
        AppendGantt(gantt, p.name, p.firstStart, currentTime);
    }
}

// 2. SJF (Non-Preemptive)
static void RunSJF(std::vector<Process>& procs, std::vector<GanttBlock>& gantt) {
    ResetMetrics(procs);
    const size_t n = procs.size();
    std::vector<bool> done(n, false);
    size_t completed = 0;
    int currentTime = 0;

    while (completed < n) {
        int best = -1;
        for (size_t i = 0; i < n; ++i) {
            if (!done[i] && procs[i].arrival <= currentTime) {
                if (best == -1 ||
                    procs[i].burst < procs[best].burst ||
                    (procs[i].burst == procs[best].burst && procs[i].arrival < procs[best].arrival) ||
                    (procs[i].burst == procs[best].burst && procs[i].arrival == procs[best].arrival && procs[i].order < procs[best].order)) {
                    best = static_cast<int>(i);
                }
            }
        }

        if (best == -1) {
            int nextArr = INT_MAX;
            for (size_t i = 0; i < n; ++i) {
                if (!done[i] && procs[i].arrival < nextArr) nextArr = procs[i].arrival;
            }
            AppendGantt(gantt, L"IDLE", currentTime, nextArr);
            currentTime = nextArr;
            continue;
        }

        Process& p = procs[best];
        p.firstStart = currentTime;
        p.response = p.firstStart - p.arrival;
        currentTime += p.burst;
        p.completion = currentTime;
        p.turnaround = p.completion - p.arrival;
        p.waiting = p.turnaround - p.burst;
        done[best] = true;
        completed++;
        AppendGantt(gantt, p.name, p.firstStart, currentTime);
    }
}

// 3. SRTF (Preemptive SJF)
static void RunSRTF(std::vector<Process>& procs, std::vector<GanttBlock>& gantt) {
    ResetMetrics(procs);
    const size_t n = procs.size();
    size_t completed = 0;
    int currentTime = 0;
    int currentIdx = -1;

    while (completed < n) {
        int best = -1;
        for (size_t i = 0; i < n; ++i) {
            if (procs[i].remaining > 0 && procs[i].arrival <= currentTime) {
                if (best == -1 ||
                    procs[i].remaining < procs[best].remaining ||
                    (procs[i].remaining == procs[best].remaining && static_cast<int>(i) == currentIdx) ||
                    (procs[i].remaining == procs[best].remaining && best != -1 && currentIdx != best &&
                        procs[i].arrival < procs[best].arrival)) {
                    best = static_cast<int>(i);
                }
            }
        }

        if (best == -1) {
            int nextArr = INT_MAX;
            for (size_t i = 0; i < n; ++i) {
                if (procs[i].remaining > 0 && procs[i].arrival < nextArr) nextArr = procs[i].arrival;
            }
            AppendGantt(gantt, L"IDLE", currentTime, nextArr);
            currentTime = nextArr;
            currentIdx = -1;
            continue;
        }

        if (procs[best].firstStart == -1) {
            procs[best].firstStart = currentTime;
            procs[best].response = procs[best].firstStart - procs[best].arrival;
        }

        currentIdx = best;
        AppendGantt(gantt, procs[best].name, currentTime, currentTime + 1);
        procs[best].remaining--;
        currentTime++;

        if (procs[best].remaining == 0) {
            completed++;
            procs[best].completion = currentTime;
            procs[best].turnaround = procs[best].completion - procs[best].arrival;
            procs[best].waiting = procs[best].turnaround - procs[best].burst;
            currentIdx = -1;
        }
    }
}

// 4. Priority (Non-Preemptive)
static void RunPriorityNonPreemptive(std::vector<Process>& procs, std::vector<GanttBlock>& gantt) {
    ResetMetrics(procs);
    const size_t n = procs.size();
    std::vector<bool> done(n, false);
    size_t completed = 0;
    int currentTime = 0;

    while (completed < n) {
        int best = -1;
        for (size_t i = 0; i < n; ++i) {
            if (!done[i] && procs[i].arrival <= currentTime) {
                if (best == -1 ||
                    procs[i].priority < procs[best].priority ||
                    (procs[i].priority == procs[best].priority && procs[i].arrival < procs[best].arrival) ||
                    (procs[i].priority == procs[best].priority && procs[i].arrival == procs[best].arrival && procs[i].order < procs[best].order)) {
                    best = static_cast<int>(i);
                }
            }
        }

        if (best == -1) {
            int nextArr = INT_MAX;
            for (size_t i = 0; i < n; ++i) {
                if (!done[i] && procs[i].arrival < nextArr) nextArr = procs[i].arrival;
            }
            AppendGantt(gantt, L"IDLE", currentTime, nextArr);
            currentTime = nextArr;
            continue;
        }

        Process& p = procs[best];
        p.firstStart = currentTime;
        p.response = p.firstStart - p.arrival;
        currentTime += p.burst;
        p.completion = currentTime;
        p.turnaround = p.completion - p.arrival;
        p.waiting = p.turnaround - p.burst;
        done[best] = true;
        completed++;
        AppendGantt(gantt, p.name, p.firstStart, currentTime);
    }
}

// 5. Priority (Preemptive)
static void RunPriorityPreemptive(std::vector<Process>& procs, std::vector<GanttBlock>& gantt) {
    ResetMetrics(procs);
    const size_t n = procs.size();
    size_t completed = 0;
    int currentTime = 0;
    int currentIdx = -1;

    while (completed < n) {
        int best = -1;
        for (size_t i = 0; i < n; ++i) {
            if (procs[i].remaining > 0 && procs[i].arrival <= currentTime) {
                if (best == -1 ||
                    procs[i].priority < procs[best].priority ||
                    (procs[i].priority == procs[best].priority && static_cast<int>(i) == currentIdx) ||
                    (procs[i].priority == procs[best].priority && best != -1 && currentIdx != best &&
                        procs[i].arrival < procs[best].arrival)) {
                    best = static_cast<int>(i);
                }
            }
        }

        if (best == -1) {
            int nextArr = INT_MAX;
            for (size_t i = 0; i < n; ++i) {
                if (procs[i].remaining > 0 && procs[i].arrival < nextArr) nextArr = procs[i].arrival;
            }
            AppendGantt(gantt, L"IDLE", currentTime, nextArr);
            currentTime = nextArr;
            currentIdx = -1;
            continue;
        }

        if (procs[best].firstStart == -1) {
            procs[best].firstStart = currentTime;
            procs[best].response = procs[best].firstStart - procs[best].arrival;
        }

        currentIdx = best;
        AppendGantt(gantt, procs[best].name, currentTime, currentTime + 1);
        procs[best].remaining--;
        currentTime++;

        if (procs[best].remaining == 0) {
            completed++;
            procs[best].completion = currentTime;
            procs[best].turnaround = procs[best].completion - procs[best].arrival;
            procs[best].waiting = procs[best].turnaround - procs[best].burst;
            currentIdx = -1;
        }
    }
}

// 6. Round Robin
static void RunRoundRobin(std::vector<Process>& procs, int quantum, std::vector<GanttBlock>& gantt) {
    ResetMetrics(procs);
    if (quantum <= 0) quantum = 4;

    std::vector<int> order(procs.size());
    for (size_t i = 0; i < procs.size(); ++i) {
        order[i] = static_cast<int>(i);
    }

    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (procs[a].arrival != procs[b].arrival) return procs[a].arrival < procs[b].arrival;
        return procs[a].order < procs[b].order;
        });

    std::queue<int> q;
    size_t nextIdx = 0;
    int currentTime = 0;

    auto pushArrived = [&]() {
        while (nextIdx < order.size() && procs[order[nextIdx]].arrival <= currentTime) {
            q.push(order[nextIdx]);
            ++nextIdx;
        }
        };

    if (!order.empty() && currentTime < procs[order[0]].arrival) {
        AppendGantt(gantt, L"IDLE", currentTime, procs[order[0]].arrival);
        currentTime = procs[order[0]].arrival;
    }
    pushArrived();

    while (!q.empty() || nextIdx < order.size()) {
        if (q.empty()) {
            int nextArr = procs[order[nextIdx]].arrival;
            if (currentTime < nextArr) {
                AppendGantt(gantt, L"IDLE", currentTime, nextArr);
                currentTime = nextArr;
            }
            pushArrived();
        }

        int idx = q.front();
        q.pop();

        if (procs[idx].firstStart == -1) {
            procs[idx].firstStart = currentTime;
            procs[idx].response = procs[idx].firstStart - procs[idx].arrival;
        }

        int execTime = (quantum < procs[idx].remaining) ? quantum : procs[idx].remaining;
        int start = currentTime;
        currentTime += execTime;
        procs[idx].remaining -= execTime;

        AppendGantt(gantt, procs[idx].name, start, currentTime);
        pushArrived();

        if (procs[idx].remaining > 0) {
            q.push(idx);
        }
        else {
            procs[idx].completion = currentTime;
            procs[idx].turnaround = procs[idx].completion - procs[idx].arrival;
            procs[idx].waiting = procs[idx].turnaround - procs[idx].burst;
        }
    }
}

static AlgoResult ExecuteSingleAlgorithm(int algoSel, int quantum) {
    AlgoResult res;
    res.algoIndex = algoSel;
    res.procs = g_procs;

    switch (algoSel) {
    case 0:
        res.algoName = L"1. FCFS";
        RunFCFS(res.procs, res.gantt);
        break;
    case 1:
        res.algoName = L"2. SJF (Non-Preemptive)";
        RunSJF(res.procs, res.gantt);
        break;
    case 2:
        res.algoName = L"3. SRTF (Preemptive SJF)";
        RunSRTF(res.procs, res.gantt);
        break;
    case 3:
        res.algoName = L"4. Priority (Non-Preemptive)";
        RunPriorityNonPreemptive(res.procs, res.gantt);
        break;
    case 4:
        res.algoName = L"5. Priority (Preemptive)";
        RunPriorityPreemptive(res.procs, res.gantt);
        break;
    case 5:
        res.algoName = L"6. Round Robin (RR)";
        RunRoundRobin(res.procs, quantum, res.gantt);
        break;
    default:
        res.algoName = L"1. FCFS";
        RunFCFS(res.procs, res.gantt);
        break;
    }

    std::sort(res.procs.begin(), res.procs.end(), [](const Process& a, const Process& b) {
        return a.order < b.order;
        });

    double sumWt = 0.0, sumTat = 0.0, sumRt = 0.0;
    for (const auto& p : res.procs) {
        sumWt += p.waiting;
        sumTat += p.turnaround;
        sumRt += p.response;
    }
    double count = static_cast<double>(res.procs.size());
    res.avgWt = sumWt / count;
    res.avgTat = sumTat / count;
    res.avgRt = sumRt / count;
    return res;
}

static void ApplyResultToUI(const AlgoResult& res) {
    g_displayProcs = res.procs;
    g_gantt = res.gantt;
    RefreshInputList(g_displayProcs);
    InvalidateRect(g_hGanttCanvas, nullptr, TRUE);
}

static int GetQuantumValue() {
    wchar_t qBuf[32] = { 0 };
    GetWindowTextW(g_hEditQuantum, qBuf, 32);
    int quantum = _wtoi(qBuf);
    return (quantum <= 0) ? 4 : quantum;
}

static void HandleRunSchedule(HWND hwnd) {
    if (g_procs.empty()) {
        MessageBoxW(hwnd, L"Please add at least one process first.", L"Empty List", MB_ICONWARNING | MB_OK);
        return;
    }

    int algoSel = static_cast<int>(SendMessageW(g_hComboAlgo, CB_GETCURSEL, 0, 0));
    int quantum = GetQuantumValue();

    AlgoResult res = ExecuteSingleAlgorithm(algoSel, quantum);
    ApplyResultToUI(res);
    UpdateAiAnalysis(&res);

    std::wstring info = L"Selected: " + res.algoName +
        L"  |  Avg WT: " + FormatFloat(res.avgWt) +
        L"  |  Avg TAT: " + FormatFloat(res.avgTat) +
        L"  |  Avg RT: " + FormatFloat(res.avgRt);
    SetWindowTextW(g_hLblBestAlgo, info.c_str());
}

static void RefreshCompareList() {
    ListView_DeleteAllItems(g_hListCompare);
    for (int i = 0; i < static_cast<int>(g_compareResults.size()); ++i) {
        const auto& r = g_compareResults[i];
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.iSubItem = 0;
        item.pszText = const_cast<LPWSTR>(r.algoName.c_str());
        int idx = ListView_InsertItem(g_hListCompare, &item);

        std::wstring wtStr = FormatFloat(r.avgWt);
        std::wstring tatStr = FormatFloat(r.avgTat);
        std::wstring rtStr = FormatFloat(r.avgRt);
        std::wstring statusStr = (i == g_bestAlgoIdxInCompare) ? L"RECOMMENDED" : L"-";

        ListView_SetItemText(g_hListCompare, idx, 1, wtStr.data());
        ListView_SetItemText(g_hListCompare, idx, 2, tatStr.data());
        ListView_SetItemText(g_hListCompare, idx, 3, rtStr.data());
        ListView_SetItemText(g_hListCompare, idx, 4, statusStr.data());
    }
}

static void HandleCompareAll(HWND hwnd) {
    if (g_procs.empty()) {
        MessageBoxW(hwnd, L"Please add at least one process first.", L"Empty List", MB_ICONWARNING | MB_OK);
        return;
    }

    int quantum = GetQuantumValue();
    g_compareResults.clear();
    g_compareResults.reserve(6);

    for (int algo = 0; algo < 6; ++algo) {
        g_compareResults.push_back(ExecuteSingleAlgorithm(algo, quantum));
    }

    g_bestAlgoIdxInCompare = 0;
    for (int i = 1; i < static_cast<int>(g_compareResults.size()); ++i) {
        const auto& cur = g_compareResults[i];
        const auto& best = g_compareResults[g_bestAlgoIdxInCompare];
        if (cur.avgWt < best.avgWt - 1e-9 ||
            (std::abs(cur.avgWt - best.avgWt) <= 1e-9 && cur.avgTat < best.avgTat - 1e-9) ||
            (std::abs(cur.avgWt - best.avgWt) <= 1e-9 && std::abs(cur.avgTat - best.avgTat) <= 1e-9 && cur.avgRt < best.avgRt - 1e-9)) {
            g_bestAlgoIdxInCompare = i;
        }
    }

    RefreshCompareList();

    const auto& winner = g_compareResults[g_bestAlgoIdxInCompare];
    std::wstring banner = L"Best Algorithm for Your Workload: " + winner.algoName +
        L"  (Avg WT: " + FormatFloat(winner.avgWt) +
        L", Avg TAT: " + FormatFloat(winner.avgTat) +
        L", Avg RT: " + FormatFloat(winner.avgRt) + L")";
    SetWindowTextW(g_hLblBestAlgo, banner.c_str());

    ApplyResultToUI(winner);
    UpdateAiAnalysis(&winner);
}

static void HandleAddProcess(HWND hwnd) {
    wchar_t nameBuf[64] = { 0 };
    wchar_t arrBuf[32] = { 0 };
    wchar_t burBuf[32] = { 0 };
    wchar_t prioBuf[32] = { 0 };

    GetWindowTextW(g_hEditName, nameBuf, 64);
    GetWindowTextW(g_hEditArrival, arrBuf, 32);
    GetWindowTextW(g_hEditBurst, burBuf, 32);
    GetWindowTextW(g_hEditPrio, prioBuf, 32);

    std::wstring name = nameBuf;
    if (name.empty()) {
        name = L"P" + std::to_wstring(g_procs.size() + 1);
    }

    int arrival = _wtoi(arrBuf);
    int burst = _wtoi(burBuf);
    int priority = _wtoi(prioBuf);

    if (arrival < 0) arrival = 0;
    if (burst <= 0) {
        MessageBoxW(hwnd, L"Burst time must be greater than 0.", L"Invalid Input", MB_ICONWARNING | MB_OK);
        return;
    }
    if (priority <= 0) priority = 1;

    Process p;
    p.order = static_cast<int>(g_procs.size());
    p.name = name;
    p.arrival = arrival;
    p.burst = burst;
    p.priority = priority;
    p.remaining = burst;
    g_procs.push_back(p);

    g_compareResults.clear();
    g_bestAlgoIdxInCompare = -1;
    g_displayProcs = g_procs;

    SetWindowTextW(g_hEditName, L"");
    SetWindowTextW(g_hEditArrival, L"0");
    SetWindowTextW(g_hEditBurst, L"4");
    SetWindowTextW(g_hEditPrio, L"1");
    RefreshInputList(g_displayProcs);
    UpdateAiAnalysis(nullptr);
}

static void HandleAiGenerateWorkload(HWND hwnd) {
    g_procs.clear();
    g_compareResults.clear();
    g_bestAlgoIdxInCompare = -1;

    int baseArr = rand() % 2;
    struct SampleSpec { std::wstring name; int arr; int burst; int prio; };
    std::vector<SampleSpec> samples = {
        { L"P1_Sys",  baseArr,     7 + (rand() % 4), 2 },
        { L"P2_UI",   baseArr + 1, 2 + (rand() % 2), 1 },
        { L"P3_Data", baseArr + 2, 9 + (rand() % 5), 4 },
        { L"P4_Net",  baseArr + 3, 1 + (rand() % 2), 1 },
        { L"P5_Log",  baseArr + 4, 4 + (rand() % 3), 3 }
    };

    for (size_t i = 0; i < samples.size(); ++i) {
        Process p;
        p.order = static_cast<int>(i);
        p.name = samples[i].name;
        p.arrival = samples[i].arr;
        p.burst = samples[i].burst;
        p.priority = samples[i].prio;
        p.remaining = samples[i].burst;
        g_procs.push_back(p);
    }

    int optQ = ComputeRecommendedQuantum();
    std::wstring qStr = std::to_wstring(optQ);
    SetWindowTextW(g_hEditQuantum, qStr.c_str());

    HandleCompareAll(hwnd);
}

static void HandleAiOptimizeQuantum(HWND hwnd) {
    if (g_procs.empty()) {
        MessageBoxW(hwnd, L"Add processes first so AI can calculate the optimal Quantum.", L"AI Quantum", MB_ICONINFORMATION | MB_OK);
        return;
    }
    int optQ = ComputeRecommendedQuantum();
    std::wstring qStr = std::to_wstring(optQ);
    SetWindowTextW(g_hEditQuantum, qStr.c_str());
    SendMessageW(g_hComboAlgo, CB_SETCURSEL, 5, 0);
    HandleRunSchedule(hwnd);
}

static void HandleClearAll() {
    g_procs.clear();
    g_displayProcs.clear();
    g_gantt.clear();
    g_compareResults.clear();
    g_bestAlgoIdxInCompare = -1;

    ListView_DeleteAllItems(g_hListProcs);
    ListView_DeleteAllItems(g_hListCompare);
    SetWindowTextW(g_hLblBestAlgo, L"Add processes and click 'Compare All 6 _Best' to find the optimal algorithm.");
    InvalidateRect(g_hGanttCanvas, nullptr, TRUE);
    UpdateAiAnalysis(nullptr);
}

static void DrawHeart(HDC hdc, int cx, int cy, int size, COLORREF color) {
    HBRUSH hBrush = CreateSolidBrush(color);
    HPEN hPen = CreatePen(PS_SOLID, 1, color);
    HGDIOBJ oldBrush = SelectObject(hdc, hBrush);
    HGDIOBJ oldPen = SelectObject(hdc, hPen);

    BeginPath(hdc);
    int topY = cy - size / 4;
    MoveToEx(hdc, cx, topY, nullptr);
    POINT rightCurve[3] = {
        { cx + size / 2, cy - size },
        { cx + size + size / 4, cy - size / 6 },
        { cx, cy + size }
    };
    PolyBezierTo(hdc, rightCurve, 3);

    POINT leftCurve[3] = {
        { cx - size - size / 4, cy - size / 6 },
        { cx - size / 2, cy - size },
        { cx, topY }
    };
    PolyBezierTo(hdc, leftCurve, 3);
    EndPath(hdc);
    FillPath(hdc);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

static void SetMainSystemVisible(HWND hwnd, bool visible) {
    int cmd = visible ? SW_SHOW : SW_HIDE;
    const int ids[] = {
        ID_LBL_NAME, ID_EDIT_NAME,
        ID_LBL_ARRIVAL, ID_EDIT_ARRIVAL,
        ID_LBL_BURST, ID_EDIT_BURST,
        ID_LBL_PRIO, ID_EDIT_PRIO,
        ID_LBL_QUANTUM, ID_EDIT_QUANTUM,
        ID_BTN_ADD, ID_BTN_CLEAR,
        ID_BTN_DEL_ROW, ID_COMBO_COL, ID_BTN_CLEAR_COL,
        ID_BTN_AI_WORKLOAD, ID_BTN_AI_QUANTUM,
        ID_LBL_ALGO, ID_COMBO_ALGO,
        ID_BTN_RUN, ID_BTN_COMPARE_ALL,
        ID_LBL_BEST_ALGO, ID_LIST_COMPARE,
        ID_GANTT_CANVAS, ID_AI_PANEL_CANVAS, ID_LIST_PROCS
    };
    for (int id : ids) {
        HWND hCtrl = GetDlgItem(hwnd, id);
        if (hCtrl) ShowWindow(hCtrl, cmd);
    }
    if (g_hBtnEnter) {
        ShowWindow(g_hBtnEnter, visible ? SW_HIDE : SW_SHOW);
    }
}

static void EnterMainSystem(HWND hwnd) {
    if (!g_showSplash) return;
    g_showSplash = false;
    KillTimer(hwnd, ID_TIMER_SPLASH);
    SetMainSystemVisible(hwnd, true);
    InvalidateRect(hwnd, nullptr, TRUE);
}

static void DrawStyledButton(LPDRAWITEMSTRUCT dis, COLORREF fillColor, COLORREF textColor) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;

    if (dis->itemState & ODS_SELECTED) {
        fillColor = RGB(
            MaxInt(0, static_cast<int>(GetRValue(fillColor)) - 30),
            MaxInt(0, static_cast<int>(GetGValue(fillColor)) - 30),
            MaxInt(0, static_cast<int>(GetBValue(fillColor)) - 30)
        );
    }

    HBRUSH hBr = CreateSolidBrush(fillColor);
    FillRect(hdc, &rc, hBr);
    DeleteObject(hBr);

    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(71, 85, 105));
    HGDIOBJ oldPen = SelectObject(hdc, hPen);
    HGDIOBJ oldBr = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBr);
    DeleteObject(hPen);

    wchar_t text[128] = { 0 };
    GetWindowTextW(dis->hwndItem, text, 128);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textColor);
    SelectObject(hdc, g_hFontBold);
    DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static LRESULT CALLBACK AiPanelProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        RECT rc;
        GetClientRect(hwnd, &rc);

        HBRUSH hBg = CreateSolidBrush(RGB(23, 21, 36));
        FillRect(hdc, &rc, hBg);
        DeleteObject(hBg);

        RECT accent{ 0, 0, 5, rc.bottom };
        HBRUSH hAcc = CreateSolidBrush(RGB(168, 85, 247));
        FillRect(hdc, &accent, hAcc);
        DeleteObject(hAcc);

        SetBkMode(hdc, TRANSPARENT);

        RECT badgeRc{ 14, 8, 92, 28 };
        HBRUSH hBadge = CreateSolidBrush(RGB(126, 34, 206));
        FillRect(hdc, &badgeRc, hBadge);
        DeleteObject(hBadge);

        SelectObject(hdc, g_hFontSmall);
        SetTextColor(hdc, RGB(255, 255, 255));
        DrawTextW(hdc, L"AI ADVISOR", -1, &badgeRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, g_hFontBold);
        SetTextColor(hdc, RGB(216, 180, 254));
        RECT headRc{ 102, 7, rc.right - 12, 29 };
        DrawTextW(hdc, g_aiHeadline.c_str(), -1, &headRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, g_hFontMain);
        SetTextColor(hdc, RGB(228, 228, 231));
        RECT l1Rc{ 14, 33, rc.right - 12, 54 };
        DrawTextW(hdc, g_aiLine1.c_str(), -1, &l1Rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        SetTextColor(hdc, RGB(167, 243, 208));
        RECT l2Rc{ 14, 56, rc.right - 12, 78 };
        DrawTextW(hdc, g_aiLine2.c_str(), -1, &l2Rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK GanttCanvasProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        RECT rc;
        GetClientRect(hwnd, &rc);

        HBRUSH hBg = CreateSolidBrush(RGB(24, 24, 27));
        FillRect(hdc, &rc, hBg);
        DeleteObject(hBg);

        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, g_hFontBold);
        SetTextColor(hdc, RGB(244, 244, 245));
        RECT hdr{ 14, 6, rc.right - 14, 26 };
        DrawTextW(hdc, L"CPU Gantt Chart", -1, &hdr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        if (g_gantt.empty()) {
            SelectObject(hdc, g_hFontMain);
            SetTextColor(hdc, RGB(161, 161, 170));
            RECT emptyRc{ 14, 30, rc.right - 14, rc.bottom - 8 };
            DrawTextW(hdc, L"Add processes (or click 'AI Auto-Fill') and click 'Compare All 6 _Best'.", -1, &emptyRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            EndPaint(hwnd, &ps);
            return 0;
        }

        int totalStart = g_gantt.front().start;
        int totalEnd = g_gantt.back().end;
        int span = MaxInt(1, totalEnd - totalStart);

        int leftMargin = 16;
        int rightMargin = 16;
        int availW = MaxInt(100, static_cast<int>(rc.right) - leftMargin - rightMargin);
        int barTop = 30;
        int barBottom = MaxInt(barTop + 32, static_cast<int>(rc.bottom) - 22);

        SelectObject(hdc, g_hFontSmall);
        for (const auto& blk : g_gantt) {
            int x1 = leftMargin + static_cast<int>(((blk.start - totalStart) * 1.0 / span) * availW);
            int x2 = leftMargin + static_cast<int>(((blk.end - totalStart) * 1.0 / span) * availW);
            if (x2 <= x1 + 2) x2 = x1 + 3;

            RECT blkRc{ x1, barTop, x2, barBottom };
            HBRUSH hBlk = CreateSolidBrush(blk.color);
            FillRect(hdc, &blkRc, hBlk);
            DeleteObject(hBlk);

            HPEN hBorder = CreatePen(PS_SOLID, 1, RGB(24, 24, 27));
            HGDIOBJ oldPen = SelectObject(hdc, hBorder);
            HGDIOBJ oldBr = SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, blkRc.left, blkRc.top, blkRc.right, blkRc.bottom);
            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBr);
            DeleteObject(hBorder);

            SetTextColor(hdc, RGB(15, 23, 42));
            DrawTextW(hdc, blk.label.c_str(), -1, &blkRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            SetTextColor(hdc, RGB(161, 161, 170));
            std::wstring tStart = std::to_wstring(blk.start);
            RECT tRc{ x1 - 6, barBottom + 2, x1 + 28, static_cast<int>(rc.bottom) - 2 };
            DrawTextW(hdc, tStart.c_str(), -1, &tRc, DT_LEFT | DT_TOP | DT_SINGLELINE);
        }

        int endX = leftMargin + availW;
        SetTextColor(hdc, RGB(74, 222, 128));
        std::wstring tEnd = std::to_wstring(totalEnd);
        RECT endRc{ endX - 24, barBottom + 2, endX + 10, static_cast<int>(rc.bottom) - 2 };
        DrawTextW(hdc, tEnd.c_str(), -1, &endRc, DT_RIGHT | DT_TOP | DT_SINGLELINE);

        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void LayoutUI(HWND hwnd, int w, int h) {
    if (g_hBtnEnter) {
        int btnW = 240;
        int btnH = 44;
        MoveWindow(g_hBtnEnter, (w - btnW) / 2, (h / 2) + 156, btnW, btnH, TRUE);
    }

    const int pad = 14;
    const int sidebarW = 285;
    const int mainX = pad + sidebarW + 14;
    const int mainW = MaxInt(320, w - mainX - pad);

    int y = pad;
    MoveWindow(GetDlgItem(hwnd, ID_LBL_NAME), pad, y, sidebarW, 18, TRUE);
    MoveWindow(g_hEditName, pad, y + 20, sidebarW, 28, TRUE);
    y += 54;

    int halfSide = (sidebarW - 10) / 2;
    MoveWindow(GetDlgItem(hwnd, ID_LBL_ARRIVAL), pad, y, halfSide, 18, TRUE);
    MoveWindow(g_hEditArrival, pad, y + 20, halfSide, 28, TRUE);

    MoveWindow(GetDlgItem(hwnd, ID_LBL_BURST), pad + halfSide + 10, y, halfSide, 18, TRUE);
    MoveWindow(g_hEditBurst, pad + halfSide + 10, y + 20, halfSide, 28, TRUE);
    y += 54;

    MoveWindow(GetDlgItem(hwnd, ID_LBL_PRIO), pad, y, halfSide, 18, TRUE);
    MoveWindow(g_hEditPrio, pad, y + 20, halfSide, 28, TRUE);

    MoveWindow(GetDlgItem(hwnd, ID_LBL_QUANTUM), pad + halfSide + 10, y, halfSide, 18, TRUE);
    MoveWindow(g_hEditQuantum, pad + halfSide + 10, y + 20, halfSide, 28, TRUE);
    y += 54;

    MoveWindow(GetDlgItem(hwnd, ID_BTN_ADD), pad, y, halfSide, 30, TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_BTN_CLEAR), pad + halfSide + 10, y, halfSide, 30, TRUE);
    y += 36;

    MoveWindow(GetDlgItem(hwnd, ID_BTN_DEL_ROW), pad, y, sidebarW, 28, TRUE);
    y += 34;

    int colComboW = (sidebarW * 3) / 5;
    int colBtnW = sidebarW - colComboW - 8;
    MoveWindow(g_hComboCol, pad, y, colComboW, 180, TRUE);
    MoveWindow(GetDlgItem(hwnd, ID_BTN_CLEAR_COL), pad + colComboW + 8, y, colBtnW, 28, TRUE);
    y += 36;

    MoveWindow(GetDlgItem(hwnd, ID_BTN_AI_WORKLOAD), pad, y, sidebarW, 32, TRUE);
    y += 40;

    MoveWindow(GetDlgItem(hwnd, ID_LBL_ALGO), pad, y, sidebarW, 18, TRUE);
    MoveWindow(g_hComboAlgo, pad, y + 20, sidebarW, 200, TRUE);
    y += 54;

    MoveWindow(GetDlgItem(hwnd, ID_BTN_RUN), pad, y, sidebarW, 30, TRUE);
    y += 36;
    MoveWindow(GetDlgItem(hwnd, ID_BTN_COMPARE_ALL), pad, y, sidebarW, 34, TRUE);
    y += 40;
    MoveWindow(GetDlgItem(hwnd, ID_BTN_AI_QUANTUM), pad, y, sidebarW, 30, TRUE);

    int ry = pad;
    int bestH = 36;
    MoveWindow(g_hLblBestAlgo, mainX, ry, mainW, bestH, TRUE);
    ry += bestH + 8;

    int compareH = 165;
    MoveWindow(g_hListCompare, mainX, ry, mainW, compareH, TRUE);
    ry += compareH + 8;

    int ganttH = 86;
    MoveWindow(g_hGanttCanvas, mainX, ry, mainW, ganttH, TRUE);
    ry += ganttH + 8;

    int aiH = 84;
    MoveWindow(g_hAiPanelCanvas, mainX, ry, mainW, aiH, TRUE);
    ry += aiH + 8;

    int procH = MaxInt(130, h - ry - pad);
    MoveWindow(g_hListProcs, mainX, ry, mainW, procH, TRUE);
}

// واجهة الاسم الإبداعية: موجات مضيئة، ألوان متدرجة، مدار قلب، وأشرطة إيقاع
static void DrawSplashScreen(HWND hwnd, HDC hdc) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right;
    int h = rc.bottom;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

    HBRUSH bgBrush = CreateSolidBrush(RGB(11, 9, 19));
    FillRect(memDC, &rc, bgBrush);
    DeleteObject(bgBrush);

    int cx = w / 2;
    int cy = h / 2 - 28;
    double t = g_splashTick * 0.065;

    // ألوان متدرجة متحركة مع الزمن
    double colorBlend = 0.5 + 0.5 * std::sin(t * 0.8);
    COLORREF accentA = LerpColor(RGB(244, 63, 94), RGB(192, 132, 252), colorBlend);
    COLORREF accentB = LerpColor(RGB(236, 72, 153), RGB(56, 189, 248), colorBlend);

    // 1. موجات مضيئة متداخلة في الخلفية
    if (w > 20) {
        HPEN hWave1 = CreatePen(PS_SOLID, 2, LerpColor(RGB(35, 16, 48), accentA, 0.35));
        HGDIOBJ oldP = SelectObject(memDC, hWave1);
        for (int x = 0; x <= w; x += 8) {
            double y1 = cy + 28.0 * std::sin(x * 0.012 + t * 1.5) + 12.0 * std::cos(x * 0.025 - t);
            if (x == 0) MoveToEx(memDC, x, static_cast<int>(y1), nullptr);
            else LineTo(memDC, x, static_cast<int>(y1));
        }
        SelectObject(memDC, oldP);
        DeleteObject(hWave1);

        HPEN hWave2 = CreatePen(PS_SOLID, 2, LerpColor(RGB(24, 18, 52), accentB, 0.30));
        oldP = SelectObject(memDC, hWave2);
        for (int x = 0; x <= w; x += 8) {
            double y2 = cy + 22.0 * std::cos(x * 0.015 - t * 1.2) + 10.0 * std::sin(x * 0.02 + t * 0.9);
            if (x == 0) MoveToEx(memDC, x, static_cast<int>(y2), nullptr);
            else LineTo(memDC, x, static_cast<int>(y2));
        }
        SelectObject(memDC, oldP);
        DeleteObject(hWave2);
    }

    // 2. قلوب طائرة في الخلفية
    for (size_t i = 0; i < g_hearts.size(); ++i) {
        const auto& fh = g_hearts[i];
        int drawX = static_cast<int>(fh.x + std::sin(g_splashTick * 0.08 + fh.swayPhase) * 22.0);
        int drawY = static_cast<int>(fh.y);
        if (w > 100) drawX = (drawX % (w - 40)) + 20;
        DrawHeart(memDC, drawX, drawY, fh.size, fh.color);
    }

    // 3. مسار قلب هندسي تدور حوله نقاط مضيئة حول الاسم
    const int orbitPoints = 36;
    double scale = 12.5 + 0.8 * std::sin(t * 2.2);
    for (int i = 0; i < orbitPoints; ++i) {
        double angle = (i * 6.28318530718 / orbitPoints) + t * 0.7;
        double hx = 16.0 * std::pow(std::sin(angle), 3);
        double hy = -(13.0 * std::cos(angle) - 5.0 * std::cos(2.0 * angle) - 2.0 * std::cos(3.0 * angle) - std::cos(4.0 * angle));

        int px = cx + static_cast<int>(hx * scale);
        int py = cy + static_cast<int>(hy * scale) - 10;

        COLORREF dotCol = (i % 3 == 0) ? accentA : ((i % 3 == 1) ? accentB : RGB(251, 113, 133));
        int dotR = (i % 4 == 0) ? 4 : 3;

        HBRUSH hDot = CreateSolidBrush(dotCol);
        HPEN hDotPen = CreatePen(PS_SOLID, 1, dotCol);
        HGDIOBJ oldB = SelectObject(memDC, hDot);
        HGDIOBJ oldP = SelectObject(memDC, hDotPen);
        Ellipse(memDC, px - dotR, py - dotR, px + dotR, py + dotR);
        SelectObject(memDC, oldB);
        SelectObject(memDC, oldP);
        DeleteObject(hDot);
        DeleteObject(hDotPen);
    }

    int pulse = static_cast<int>(5.0 * std::sin(g_splashTick * 0.22));
    DrawHeart(memDC, cx, cy - 135, 18 + pulse, accentA);

    SetBkMode(memDC, TRANSPARENT);

    // 4. ظهور الاسم حرف بحرف مع ظل متوهج
    const std::wstring fullHero = L"R E H A M";
    size_t visibleChars = static_cast<size_t>((g_splashTick / 4) + 1);
    if (visibleChars > fullHero.size()) visibleChars = fullHero.size();
    std::wstring shownHero = fullHero.substr(0, visibleChars);

    SelectObject(memDC, g_hFontHero);
    SetTextColor(memDC, LerpColor(RGB(136, 19, 55), RGB(88, 28, 135), colorBlend));
    RECT glowRc{ cx - 340 + 4, cy - 42 + 4, cx + 340 + 4, cy + 28 + 4 };
    DrawTextW(memDC, shownHero.c_str(), -1, &glowRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SetTextColor(memDC, LerpColor(RGB(255, 241, 242), RGB(243, 232, 255), colorBlend * 0.45));
    RECT nameRc{ cx - 340, cy - 42, cx + 340, cy + 28 };
    DrawTextW(memDC, shownHero.c_str(), -1, &nameRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // خط مضيء متحرك تحت الاسم
    double lineProgress = std::min(1.0, g_splashTick / 45.0);
    int halfLine = static_cast<int>(135.0 * lineProgress);
    if (halfLine > 2) {
        HPEN hLinePen = CreatePen(PS_SOLID, 2, accentA);
        HGDIOBJ oldP = SelectObject(memDC, hLinePen);
        MoveToEx(memDC, cx - halfLine, cy + 34, nullptr);
        LineTo(memDC, cx + halfLine, cy + 34);
        SelectObject(memDC, oldP);
        DeleteObject(hLinePen);
    }

    // أشرطة إيقاع بصرية أسفل الخط
    const int eqBars = 19;
    int eqSpacing = 12;
    int eqStartX = cx - ((eqBars - 1) * eqSpacing) / 2;
    int eqBaseY = cy + 54;
    for (int i = 0; i < eqBars; ++i) {
        double distFromCenter = std::abs(i - eqBars / 2.0) / (eqBars / 2.0);
        double amp = (1.15 - 0.55 * distFromCenter) * (0.55 + 0.45 * std::sin(t * 3.1 + i * 0.65));
        int barH = MaxInt(4, static_cast<int>(16.0 * amp));
        RECT eqRc{ eqStartX + i * eqSpacing - 2, eqBaseY - barH / 2, eqStartX + i * eqSpacing + 2, eqBaseY + barH / 2 };
        HBRUSH hEq = CreateSolidBrush((i % 2 == 0) ? accentA : accentB);
        FillRect(memDC, &eqRc, hEq);
        DeleteObject(hEq);
    }

    // العنوان الفرعي
    if (g_splashTick > 20) {
        SelectObject(memDC, g_hFontSubHero);
        SetTextColor(memDC, LerpColor(RGB(244, 114, 182), RGB(192, 132, 252), colorBlend));
        RECT arRc{ cx - 340, cy + 66, cx + 340, cy + 100 };
        DrawTextW(memDC, L"ريهام  •  Creative AI CPU Studio", -1, &arRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    // شريط التحميل
    int barW = 340;
    int barH = 8;
    int barX = cx - barW / 2;
    int barY = cy + 110;

    RECT trackRc{ barX, barY, barX + barW, barY + barH };
    HBRUSH trackBr = CreateSolidBrush(RGB(45, 38, 58));
    FillRect(memDC, &trackRc, trackBr);
    DeleteObject(trackBr);

    double progress = static_cast<double>(g_splashTick) / SPLASH_MAX_TICKS;
    if (progress > 1.0) progress = 1.0;
    int fillW = static_cast<int>(barW * progress);

    RECT fillRc{ barX, barY, barX + fillW, barY + barH };
    HBRUSH fillBr = CreateSolidBrush(accentA);
    FillRect(memDC, &fillRc, fillBr);
    DeleteObject(fillBr);

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        srand(static_cast<unsigned int>(time(nullptr)));
        InitFloatingHearts();

        INITCOMMONCONTROLSEX icc{};
        icc.dwSize = sizeof(icc);
        icc.dwICC = ICC_LISTVIEW_CLASSES;
        InitCommonControlsEx(&icc);

        g_hBrushMainBg = CreateSolidBrush(RGB(15, 15, 18));
        g_hBrushSidebar = CreateSolidBrush(RGB(24, 24, 29));
        g_hBrushBest = CreateSolidBrush(RGB(20, 52, 40));

        g_hFontMain = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hFontBold = CreateFontW(-14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hFontLabel = CreateFontW(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hFontSmall = CreateFontW(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hFontHero = CreateFontW(-54, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        g_hFontSubHero = CreateFontW(-20, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

        g_hBtnEnter = CreateWindowW(L"BUTTON", L"♥  Enter System  ♥", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_ENTER_SYSTEM), nullptr, nullptr);

        HWND hLblName = CreateWindowW(L"STATIC", L"Process Name", WS_CHILD,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LBL_NAME), nullptr, nullptr);
        g_hEditName = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_EDIT_NAME), nullptr, nullptr);

        HWND hLblArr = CreateWindowW(L"STATIC", L"Arrival", WS_CHILD,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LBL_ARRIVAL), nullptr, nullptr);
        g_hEditArrival = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | ES_NUMBER,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_EDIT_ARRIVAL), nullptr, nullptr);

        HWND hLblBur = CreateWindowW(L"STATIC", L"Burst", WS_CHILD,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LBL_BURST), nullptr, nullptr);
        g_hEditBurst = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"4", WS_CHILD | ES_NUMBER,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_EDIT_BURST), nullptr, nullptr);

        HWND hLblPrio = CreateWindowW(L"STATIC", L"Priority", WS_CHILD,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LBL_PRIO), nullptr, nullptr);
        g_hEditPrio = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | ES_NUMBER,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_EDIT_PRIO), nullptr, nullptr);

        HWND hLblQ = CreateWindowW(L"STATIC", L"Quantum (RR)", WS_CHILD,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LBL_QUANTUM), nullptr, nullptr);
        g_hEditQuantum = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"4", WS_CHILD | ES_NUMBER,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_EDIT_QUANTUM), nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"+ Add", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_ADD), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Clear", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_CLEAR), nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"Delete Row", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_DEL_ROW), nullptr, nullptr);

        g_hComboCol = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_COMBO_COL), nullptr, nullptr);
        SendMessageW(g_hComboCol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Arrival"));
        SendMessageW(g_hComboCol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Burst"));
        SendMessageW(g_hComboCol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Priority"));
        SendMessageW(g_hComboCol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Waiting"));
        SendMessageW(g_hComboCol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Turnaround"));
        SendMessageW(g_hComboCol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Response"));
        SendMessageW(g_hComboCol, CB_SETCURSEL, 0, 0);

        CreateWindowW(L"BUTTON", L"Clear Col", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_CLEAR_COL), nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"AI Auto-Fill Workload", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_AI_WORKLOAD), nullptr, nullptr);

        HWND hLblAlgo = CreateWindowW(L"STATIC", L"Single Algorithm", WS_CHILD,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LBL_ALGO), nullptr, nullptr);
        g_hComboAlgo = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_COMBO_ALGO), nullptr, nullptr);
        SendMessageW(g_hComboAlgo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"1. FCFS"));
        SendMessageW(g_hComboAlgo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"2. SJF (Non-Preemptive)"));
        SendMessageW(g_hComboAlgo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"3. SRTF (Preemptive SJF)"));
        SendMessageW(g_hComboAlgo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"4. Priority (Non-Preemptive)"));
        SendMessageW(g_hComboAlgo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"5. Priority (Preemptive)"));
        SendMessageW(g_hComboAlgo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"6. Round Robin (RR)"));
        SendMessageW(g_hComboAlgo, CB_SETCURSEL, 0, 0);

        CreateWindowW(L"BUTTON", L"Run Selected", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_RUN), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Compare All 6 _Best", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_COMPARE_ALL), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"AI Optimal Quantum (RR)", WS_CHILD | BS_OWNERDRAW,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_BTN_AI_QUANTUM), nullptr, nullptr);

        g_hLblBestAlgo = CreateWindowW(L"STATIC",
            L"Add processes and click 'Compare All 6 _Best' to find the optimal algorithm.",
            WS_CHILD | SS_CENTER | SS_CENTERIMAGE,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LBL_BEST_ALGO), nullptr, nullptr);

        g_hListCompare = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | LVS_REPORT | LVS_SINGLESEL,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LIST_COMPARE), nullptr, nullptr);
        ListView_SetExtendedListViewStyle(g_hListCompare, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        ListView_SetBkColor(g_hListCompare, RGB(24, 24, 29));
        ListView_SetTextBkColor(g_hListCompare, RGB(24, 24, 29));
        ListView_SetTextColor(g_hListCompare, RGB(244, 244, 245));

        const wchar_t* cmpCols[] = { L"Algorithm", L"Avg WT", L"Avg TAT", L"Avg RT", L"Recommendation" };
        int cmpWidths[] = { 210, 90, 90, 90, 140 };
        for (int i = 0; i < 5; ++i) {
            LVCOLUMNW col{};
            col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
            col.fmt = (i == 0) ? LVCFMT_LEFT : LVCFMT_CENTER;
            col.cx = cmpWidths[i];
            col.pszText = const_cast<LPWSTR>(cmpCols[i]);
            ListView_InsertColumn(g_hListCompare, i, &col);
        }

        WNDCLASSW ganttWc{};
        ganttWc.lpfnWndProc = GanttCanvasProc;
        ganttWc.hInstance = GetModuleHandleW(nullptr);
        ganttWc.lpszClassName = L"GanttCanvasClass";
        RegisterClassW(&ganttWc);

        g_hGanttCanvas = CreateWindowExW(WS_EX_CLIENTEDGE, L"GanttCanvasClass", L"",
            WS_CHILD, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_GANTT_CANVAS), nullptr, nullptr);

        WNDCLASSW aiWc{};
        aiWc.lpfnWndProc = AiPanelProc;
        aiWc.hInstance = GetModuleHandleW(nullptr);
        aiWc.lpszClassName = L"AiPanelCanvasClass";
        RegisterClassW(&aiWc);

        g_hAiPanelCanvas = CreateWindowExW(WS_EX_CLIENTEDGE, L"AiPanelCanvasClass", L"",
            WS_CHILD, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_AI_PANEL_CANVAS), nullptr, nullptr);

        g_hListProcs = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
            WS_CHILD | LVS_REPORT | LVS_SINGLESEL,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_LIST_PROCS), nullptr, nullptr);
        ListView_SetExtendedListViewStyle(g_hListProcs, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        ListView_SetBkColor(g_hListProcs, RGB(24, 24, 29));
        ListView_SetTextBkColor(g_hListProcs, RGB(24, 24, 29));
        ListView_SetTextColor(g_hListProcs, RGB(244, 244, 245));

        const wchar_t* procCols[] = { L"Process", L"Arrival", L"Burst", L"Priority", L"Waiting", L"Turnaround", L"Response" };
        int procWidths[] = { 100, 90, 90, 90, 95, 105, 95 };
        for (int i = 0; i < 7; ++i) {
            LVCOLUMNW col{};
            col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
            col.fmt = (i == 0) ? LVCFMT_LEFT : LVCFMT_CENTER;
            col.cx = procWidths[i];
            col.pszText = const_cast<LPWSTR>(procCols[i]);
            ListView_InsertColumn(g_hListProcs, i, &col);
        }

        HWND labels[] = { hLblName, hLblArr, hLblBur, hLblPrio, hLblQ, hLblAlgo };
        for (HWND hL : labels) SendMessageW(hL, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFontLabel), TRUE);

        HWND edits[] = { g_hEditName, g_hEditArrival, g_hEditBurst, g_hEditPrio, g_hEditQuantum, g_hComboAlgo, g_hComboCol };
        for (HWND hE : edits) SendMessageW(hE, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFontMain), TRUE);

        SendMessageW(g_hLblBestAlgo, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFontBold), TRUE);
        SendMessageW(g_hListCompare, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFontMain), TRUE);
        SendMessageW(g_hListProcs, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFontMain), TRUE);

        SetTimer(hwnd, ID_TIMER_SPLASH, 30, nullptr);
        return 0;
    }

    case WM_NOTIFY: {
        NMHDR* pnmh = reinterpret_cast<NMHDR*>(lParam);
        if (pnmh && pnmh->idFrom == ID_LIST_PROCS && pnmh->code == NM_DBLCLK) {
            NMITEMACTIVATE* pia = reinterpret_cast<NMITEMACTIVATE*>(lParam);
            if (pia->iItem >= 0 && pia->iSubItem >= 0) {
                OpenCellEditorPopup(hwnd, pia->iItem, pia->iSubItem);
            }
            return 0;
        }
        break;
    }

    case WM_TIMER: {
        if (wParam == ID_TIMER_SPLASH && g_showSplash) {
            g_splashTick++;

            RECT rc;
            GetClientRect(hwnd, &rc);
            int h = MaxInt(400, static_cast<int>(rc.bottom));

            for (auto& fh : g_hearts) {
                fh.y -= fh.speedY;
                if (fh.y < -25.0) {
                    fh.y = h + 20.0;
                }
            }

            if (g_splashTick >= SPLASH_MAX_TICKS) {
                EnterMainSystem(hwnd);
            }
            else {
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        break;
    }

    case WM_KEYDOWN: {
        if (g_showSplash && (wParam == VK_RETURN || wParam == VK_SPACE)) {
            EnterMainSystem(hwnd);
            return 0;
        }
        break;
    }

    case WM_SIZE: {
        int w = LOWORD(lParam);
        int h = HIWORD(lParam);
        LayoutUI(hwnd, w, h);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        HWND hCtrl = reinterpret_cast<HWND>(lParam);
        SetBkMode(hdc, TRANSPARENT);
        if (hCtrl == g_hLblBestAlgo) {
            SetTextColor(hdc, RGB(74, 222, 128));
            return reinterpret_cast<LRESULT>(g_hBrushBest);
        }
        SetTextColor(hdc, RGB(228, 228, 231));
        return reinterpret_cast<LRESULT>(g_hBrushSidebar);
    }

    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
        switch (dis->CtlID) {
        case ID_BTN_ENTER_SYSTEM:
            DrawStyledButton(dis, RGB(225, 29, 72), RGB(255, 255, 255));
            return TRUE;
        case ID_BTN_ADD:
            DrawStyledButton(dis, RGB(34, 197, 94), RGB(15, 23, 42));
            return TRUE;
        case ID_BTN_CLEAR:
            DrawStyledButton(dis, RGB(239, 68, 68), RGB(255, 255, 255));
            return TRUE;
        case ID_BTN_DEL_ROW:
            DrawStyledButton(dis, RGB(185, 28, 28), RGB(255, 255, 255));
            return TRUE;
        case ID_BTN_CLEAR_COL:
            DrawStyledButton(dis, RGB(71, 85, 105), RGB(255, 255, 255));
            return TRUE;
        case ID_BTN_AI_WORKLOAD:
            DrawStyledButton(dis, RGB(147, 51, 234), RGB(255, 255, 255));
            return TRUE;
        case ID_BTN_AI_QUANTUM:
            DrawStyledButton(dis, RGB(126, 34, 206), RGB(255, 255, 255));
            return TRUE;
        case ID_BTN_RUN:
            DrawStyledButton(dis, RGB(59, 130, 246), RGB(255, 255, 255));
            return TRUE;
        case ID_BTN_COMPARE_ALL:
            DrawStyledButton(dis, RGB(245, 158, 11), RGB(15, 23, 42));
            return TRUE;
        }
        break;
    }

    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case ID_BTN_ENTER_SYSTEM:
            EnterMainSystem(hwnd);
            return 0;
        case ID_BTN_ADD:
            HandleAddProcess(hwnd);
            return 0;
        case ID_BTN_CLEAR:
            HandleClearAll();
            return 0;
        case ID_BTN_DEL_ROW:
            HandleDeleteSelectedRow(hwnd);
            return 0;
        case ID_BTN_CLEAR_COL:
            HandleClearSelectedColumn(hwnd);
            return 0;
        case ID_BTN_AI_WORKLOAD:
            HandleAiGenerateWorkload(hwnd);
            return 0;
        case ID_BTN_AI_QUANTUM:
            HandleAiOptimizeQuantum(hwnd);
            return 0;
        case ID_BTN_RUN:
            HandleRunSchedule(hwnd);
            return 0;
        case ID_BTN_COMPARE_ALL:
            HandleCompareAll(hwnd);
            return 0;
        }
        break;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (g_showSplash) {
            DrawSplashScreen(hwnd, hdc);
        }
        else {
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_hBrushMainBg);

            RECT sideRc{ 0, 0, 313, rc.bottom };
            FillRect(hdc, &sideRc, g_hBrushSidebar);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY: {
        KillTimer(hwnd, ID_TIMER_SPLASH);
        DeleteObject(g_hBrushMainBg);
        DeleteObject(g_hBrushSidebar);
        DeleteObject(g_hBrushBest);
        DeleteObject(g_hFontMain);
        DeleteObject(g_hFontBold);
        DeleteObject(g_hFontLabel);
        DeleteObject(g_hFontSmall);
        DeleteObject(g_hFontHero);
        DeleteObject(g_hFontSubHero);
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"CPUSchedulingStudioClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        L"CPUSchedulingStudioClass",
        L"CPU Scheduling Studio - Creative AI & Reham Edition",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 1320, 780,
        nullptr, nullptr, hInstance, nullptr
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}