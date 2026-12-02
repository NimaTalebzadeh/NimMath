/* NimMath GUI -- native Win32 button-driven scientific calculator.
 *
 * Everything is entered by buttons. Pressing a function button such as sin
 * inserts "sin(" into the expression, so pressing sin then cos then 5 builds
 * "sin(cos(5))" exactly as typed. The DLL evaluates the finished expression
 * through NimMath_Evaluate (see Expression.cpp), so no parsing happens here.
 *
 * Two modes:
 *   Simple   -- digits and four operations
 *   Advanced -- adds trigonometry, logarithms, powers, constants
 *
 * Presentation: custom-drawn buttons with a press animation, an animated
 * result reveal, and an eased panel expansion when switching to advanced mode.
 *
 * All mathematics is performed by NimMath.dll, resolved at runtime through
 * GetProcAddress; this file never links against NimMath.lib. */

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <windowsx.h>

#include "NimMathTypes.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwctype>
#include <string>
#include <vector>

namespace
{

/* ---------------------------------------------------------------- palette */

const COLORREF kBackground = RGB(30, 30, 46);
const COLORREF kDisplay    = RGB(24, 24, 37);
const COLORREF kDisplayExc = RGB(49, 50, 68);
const COLORREF kDigit      = RGB(49, 50, 68);
const COLORREF kDigitHot   = RGB(69, 71, 90);
const COLORREF kOperator   = RGB(69, 71, 90);
const COLORREF kOperatorHot = RGB(88, 91, 112);
const COLORREF kFunction   = RGB(88, 91, 112);
const COLORREF kFunctionHot = RGB(108, 112, 134);
const COLORREF kAccent     = RGB(137, 180, 250);
const COLORREF kAccentHot  = RGB(166, 200, 255);
const COLORREF kEqual      = RGB(166, 227, 161);
const COLORREF kEqualHot   = RGB(190, 245, 186);
const COLORREF kDanger     = RGB(243, 139, 168);
const COLORREF kText       = RGB(205, 214, 244);
const COLORREF kTextDim    = RGB(127, 132, 156);
const COLORREF kResultText = RGB(166, 227, 161);

/* ------------------------------------------------------------------ DLL */

struct Abi
{
    HMODULE module = nullptr;
    double(NIM_CALL* evaluate)(const char*) = nullptr;
    int(NIM_CALL* getLastError)() = nullptr;
    const char*(NIM_CALL* getLastErrorText)() = nullptr;
    int(NIM_CALL* setAngleMode)(int) = nullptr;
    int(NIM_CALL* getAngleMode)() = nullptr;
};

Abi g_api;

/* ---------------------------------------------------------------- state */

enum Action
{
    ACT_INSERT,   /* insert `insert` into the expression */
    ACT_EQUALS,
    ACT_CLEAR,
    ACT_BACK,
    ACT_TOGGLE,
    ACT_ANGLE,
    ACT_GROUP_PREV,
    ACT_GROUP_NEXT,
    ACT_NONE
};

struct Button
{
    RECT rect{};
    std::wstring label;
    std::wstring insert;
    Action action = ACT_INSERT;
    bool advancedOnly = false;   /* shown in advanced and full modes */
    bool fullOnly = false;       /* part of the scrollable full function list */
    bool operatorStyle = false;
    bool functionStyle = false;
    bool equalsStyle = false;
    bool dangerStyle = false;
};

/* Every engine function exposed in full mode, as label / inserted text.
 * A trailing comma count tells how many arguments the function takes so the
 * inserted text can include the opening parenthesis. */
struct FullEntry
{
    const wchar_t* label;
    const wchar_t* insert;
};

/* Grouped so every engine function is reachable without one endless list. */
struct FullGroup
{
    const wchar_t* name;
    std::vector<FullEntry> entries;
};

std::vector<FullGroup> BuildFullGroups()
{
    std::vector<FullGroup> g;

    g.push_back({ L"√  Powers", {
        { L"√", L"sqrt(" }, { L"cbrt", L"cbrt(" }, { L"root", L"root(" },
        { L"abs", L"abs(" }, { L"sign", L"sign(" }, { L"square", L"square(" },
        { L"cube", L"cube(" }, { L"pow", L"pow(" }, { L"ipow", L"ipow(" },
        { L"exp", L"exp(" }, { L"exp2", L"exp2(" }, { L"exp10", L"exp10(" },
        { L"expm1", L"expm1(" }, { L"hypot", L"hypot(" }, { L"π", L"pi" },
    }});

    g.push_back({ L"∫  Trig", {
        { L"sin", L"sin(" }, { L"cos", L"cos(" }, { L"tan", L"tan(" },
        { L"cot", L"cot(" }, { L"sec", L"sec(" }, { L"csc", L"csc(" },
        { L"asin", L"asin(" }, { L"acos", L"acos(" }, { L"atan", L"atan(" },
        { L"acot", L"acot(" }, { L"asec", L"asec(" }, { L"acsc", L"acsc(" },
        { L"atan2", L"atan2(" }, { L"deg2rad", L"deg2rad(" }, { L"rad2deg", L"rad2deg(" },
    }});

    g.push_back({ L"∿  Hyperbolic", {
        { L"sinh", L"sinh(" }, { L"cosh", L"cosh(" }, { L"tanh", L"tanh(" },
        { L"coth", L"coth(" }, { L"sech", L"sech(" }, { L"csch", L"csch(" },
        { L"asinh", L"asinh(" }, { L"acosh", L"acosh(" }, { L"atanh", L"atanh(" },
        { L"acoth", L"acoth(" }, { L"asech", L"asech(" }, { L"acsch", L"acsch(" },
    }});

    g.push_back({ L"log  Logs", {
        { L"ln", L"ln(" }, { L"log", L"log(" }, { L"log2", L"log2(" },
        { L"logb", L"logb(" }, { L"log1p", L"log1p(" },
        { L"floor", L"floor(" }, { L"ceil", L"ceil(" }, { L"round", L"round(" },
        { L"trunc", L"trunc(" }, { L"frac", L"frac(" }, { L"min", L"min(" },
        { L"max", L"max(" }, { L"clamp", L"clamp(" }, { L"e", L"e" }, { L"tau", L"tau" },
    }});

    g.push_back({ L"Γ  Special", {
        { L"gamma", L"gamma(" }, { L"lgamma", L"lgamma(" }, { L"erf", L"erf(" },
        { L"erfc", L"erfc(" }, { L"erfinv", L"erfinv(" }, { L"sinc", L"sinc(" },
        { L"beta", L"beta(" }, { L"lbeta", L"lbeta(" }, { L"igamma", L"igamma(" },
        { L"igammac", L"igammac(" }, { L"ibeta", L"ibeta(" },
        { L"Legndr", L"legendre(" }, { L"sbesslJ", L"sbesselj(" },
        { L"sbesslY", L"sbessely(" }, { L"besselj", L"besselj(" },
    }});

    g.push_back({ L"#  Counting", {
        { L"fact", L"fact(" }, { L"fact2", L"fact2(" }, { L"perm", L"perm(" },
        { L"comb", L"comb(" }, { L"gcd", L"gcd(" }, { L"lcm", L"lcm(" },
        { L"fib", L"fib(" }, { L"prime", L"prime(" }, { L"nextprime", L"nextprime(" },
        { L"prevprime", L"prevprime(" }, { L"totient", L"totient(" },
        { L"modpow", L"modpow(" }, { L"isdiv", L"isdivisible(" },
        { L"#facts", L"nfactors(" }, { L"nthroot", L"nthroot(" },
    }});

    g.push_back({ L"ⓘ  Complex", {
        { L"|a+bi|", L"cabs(" }, { L"arg", L"carg(" },
    }});

    g.push_back({ L"∑  Stats", {
        { L"mean", L"mean(" }, { L"median", L"median(" }, { L"mode", L"mode(" },
        { L"variance", L"variance(" }, { L"stddev", L"stddev(" },
        { L"pvariance", L"pvariance(" }, { L"svariance", L"svariance(" },
        { L"sum", L"sum(" }, { L"product", L"product(" }, { L"min>", L"amin(" },
        { L"max>", L"amax(" }, { L"sumsq", L"sumsq(" }, { L"mad", L"mad(" },
        { L"dot", L"dot(" },
    }});

    g.push_back({ L"◔  Distrib", {
        { L"ncdf", L"ncdf(" }, { L"npdf", L"npdf(" }, { L"ninv", L"ninv(" },
        { L"chicdf", L"chicdf(" }, { L"chiinv", L"chiinv(" }, { L"tcdf", L"tcdf(" },
        { L"tinv", L"tinv(" }, { L"fcdf", L"fcdf(" }, { L"finv", L"finv(" },
    }});

    g.push_back({ L"π  Constants", {
        { L"π", L"pi" }, { L"e", L"e" }, { L"φ", L"phi" }, { L"τ", L"tau" },
        { L"√2", L"sqrt2" }, { L"√3", L"sqrt3" }, { L"ln2", L"ln2" },
        { L"ln10", L"ln10" }, { L"log2e", L"log2e" }, { L"log10e", L"log10e" },
        { L"γ", L"eulergamma" }, { L"catalan", L"catalan" }, { L"apéry", L"apery" },
        { L"lnπ", L"lnpi" }, { L"√½", L"sqrthalf" },
    }});

    return g;
}

std::vector<FullGroup> g_groups = BuildFullGroups();
int g_group = 0;   /* active group index in full mode */

std::vector<Button> g_buttons;

enum Mode { MODE_SIMPLE, MODE_ADVANCED, MODE_FULL };

std::wstring g_expr;       /* the expression being built */
std::wstring g_result;     /* last computed result */
bool g_hasResult = false;
Mode g_mode = MODE_SIMPLE;
int  g_angleMode = 0;      /* 0 radians, 1 degrees, 2 gradians */

int  g_hover = -1;
int  g_pressed = -1;

/* Animations */
double g_resultAnim = 1.0;   /* 0 -> 1 reveal of the result text */
double g_panelAnim = 0.0;    /* 0 -> 1 advanced panel expansion */
int    g_animTimer = 0;

HWND g_hwnd = nullptr;

constexpr int kCols = 5;
constexpr int kRowH = 52;
constexpr int kGap = 8;
constexpr int kMargin = 14;
constexpr int kAdvancedRows = 2;

/* ------------------------------------------------------------- helpers */

HFONT MakeFont(int px, int weight)
{
    return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH, L"Segoe UI");
}

std::string ToUtf8(const std::wstring& text)
{
    if (text.empty())
    {
        return {};
    }
    int n = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string out(n > 0 ? n - 1 : 0, '\0');
    if (n > 0)
    {
        WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, out.data(), n, nullptr, nullptr);
    }
    return out;
}

std::wstring FormatNumber(double value)
{
    if (std::isnan(value))
    {
        return L"undefined";
    }
    if (std::isinf(value))
    {
        return value > 0 ? L"∞" : L"-∞";
    }
    wchar_t buf[64];
    std::swprintf(buf, 64, L"%.12g", value);
    return buf;
}

int OpenParenBalance(const std::wstring& s)
{
    int depth = 0;
    for (wchar_t ch : s)
    {
        if (ch == L'(') ++depth;
        else if (ch == L')') depth = (depth > 0) ? depth - 1 : 0;
    }
    return depth;
}

bool EndsWithOperator(const std::wstring& s)
{
    if (s.empty())
    {
        return false;
    }
    const wchar_t c = s.back();
    return c == L'+' || c == L'*' || c == L'/' || c == L'^' || c == L'×' ||
           c == L'÷' || c == L'−';
}

/* Attempts a live preview; returns true when the expression evaluates. */
bool TryEvaluate(const std::wstring& expr, double& out)
{
    if (expr.empty() || !g_api.evaluate)
    {
        return false;
    }
    std::wstring closed = expr;
    const int depth = OpenParenBalance(closed);
    for (int i = 0; i < depth; ++i)
    {
        closed.push_back(L')');
    }
    out = g_api.evaluate(ToUtf8(closed).c_str());
    return g_api.getLastError() == 0 && !std::isnan(out);
}

/* Appends to the expression following calculator conventions. */
void Insert(const std::wstring& text)
{
    if (g_hasResult)
    {
        /* A digit after "=" starts fresh; an operator continues from the answer. */
        const bool digit = !text.empty() &&
            (iswdigit(text[0]) || text[0] == L'.' || text[0] == L'(');
        if (digit)
        {
            g_expr = g_result;
        }
        g_hasResult = false;
    }

    const bool operatorInsert = text == L"+" || text == L"-" || text == L"*" ||
                                text == L"/" || text == L"^";

    if (operatorInsert && !g_expr.empty())
    {
        /* Replace a trailing operator rather than stacking them. */
        if (EndsWithOperator(g_expr) && g_expr.back() != L')')
        {
            g_expr.pop_back();
        }
        /* Allow a leading minus; ignore other leading operators. */
        if (g_expr.empty() && text != L"-")
        {
            return;
        }
    }

    g_expr += text;

    double preview;
    if (TryEvaluate(g_expr, preview))
    {
        g_result = FormatNumber(preview);
    }
}

void Backspace()
{
    if (g_expr.empty())
    {
        return;
    }
    /* Remove a whole function name such as "sin(" in one press. */
    if (g_expr.size() >= 4 && g_expr.back() == L'(')
    {
        const std::wstring head = g_expr.substr(0, g_expr.size() - 1);
        std::size_t i = head.size();
        while (i > 0 && iswalpha(head[i - 1]))
        {
            --i;
        }
        if (i < head.size())
        {
            g_expr.erase(i);
            return;
        }
    }
    g_expr.pop_back();
}

void Equals()
{
    if (g_expr.empty() || !g_api.evaluate)
    {
        return;
    }
    std::wstring closed = g_expr;
    const int depth = OpenParenBalance(closed);
    for (int i = 0; i < depth; ++i)
    {
        closed.push_back(L')');
    }

    const double value = g_api.evaluate(ToUtf8(closed).c_str());
    if (g_api.getLastError() != 0)
    {
        const char* msg = g_api.getLastErrorText();
        std::wstring text = L"Error: ";
        text += std::wstring(msg, msg + std::char_traits<char>::length(msg));
        g_result = text;
    }
    else
    {
        g_result = FormatNumber(value);
    }
    g_expr = closed;
    g_hasResult = true;

    g_resultAnim = 0.0;
    SetTimer(g_hwnd, 1, 16, nullptr);
}

void ClearAll()
{
    g_expr.clear();
    g_result.clear();
    g_hasResult = false;
}

/* -------------------------------------------------------------- layout */

void Layout()
{
    RECT client;
    GetClientRect(g_hwnd, &client);
    const int width = client.right - client.left;

    const int usable = width - 2 * kMargin;
    const int bw = (usable - (kCols - 1) * kGap) / kCols;

    g_buttons.clear();

    const int functionTop = 200;
    const int advHeight = kAdvancedRows * (kRowH + kGap);

    /* In full mode: one group-selector row plus up to three function rows. */
    int fullRows = 0;
    if (g_mode == MODE_FULL)
    {
        const int count = static_cast<int>(g_groups[g_group].entries.size());
        fullRows = (count + kCols - 1) / kCols;
        if (fullRows > 3) fullRows = 3;
        fullRows += 1; /* group selector row */
    }

    const int padTop = functionTop + (g_mode == MODE_ADVANCED ? advHeight : 0) +
                       (g_mode == MODE_FULL ? fullRows * (kRowH + kGap) : 0);

    /* Advanced function rows (advanced mode only). */
    if (g_mode == MODE_ADVANCED)
    {
        const wchar_t* advRow0[kCols] = { L"sin", L"cos", L"tan", L"ln", L"√" };
        const wchar_t* advRow1[kCols] = { L"(", L")", L"^", L"π", L"e" };
        const wchar_t* rows[2] = { nullptr, nullptr };
        (void)rows;
        for (int r = 0; r < 2; ++r)
        {
            const int y = functionTop + r * (kRowH + kGap);
            for (int c = 0; c < kCols; ++c)
            {
                Button b;
                b.label = (r == 0) ? advRow0[c] : advRow1[c];
                b.rect = { kMargin + c * (bw + kGap), y,
                           kMargin + c * (bw + kGap) + bw, y + kRowH };
                b.advancedOnly = true;
                b.functionStyle = true;
                const std::wstring& Lb = b.label;
                if (Lb == L"(") b.insert = L"(";
                else if (Lb == L")") b.insert = L")";
                else if (Lb == L"^") b.insert = L"^";
                else if (Lb == L"π") b.insert = L"pi";
                else if (Lb == L"e") b.insert = L"e";
                else if (Lb == L"√") b.insert = L"sqrt(";
                else b.insert = b.label + std::wstring(L"(");
                g_buttons.push_back(b);
            }
        }
    }

    /* Full-mode: group selector row, then that group's function buttons. */
    if (g_mode == MODE_FULL)
    {
        const int y0 = functionTop;

        /* Group selector: [◀] [ group name (spans 3 cells) ] [▶] [,]  */
        {
            Button prev;
            prev.label = L"◀";
            prev.action = ACT_GROUP_PREV;
            prev.rect = { kMargin, y0, kMargin + bw, y0 + kRowH };
            prev.functionStyle = true;
            g_buttons.push_back(prev);

            Button name;
            name.label = g_groups[g_group].name;
            name.action = ACT_NONE;
            const int nx = kMargin + (bw + kGap);
            name.rect = { nx, y0, nx + 3 * bw + 2 * kGap, y0 + kRowH };
            name.functionStyle = true;
            g_buttons.push_back(name);

            Button next;
            next.label = L"▶";
            next.action = ACT_GROUP_NEXT;
            next.rect = { kMargin + 4 * (bw + kGap), y0,
                          kMargin + 4 * (bw + kGap) + bw, y0 + kRowH };
            next.functionStyle = true;
            g_buttons.push_back(next);
        }

        /* Two utility buttons for multi-argument calls, on the same row after
         * the group name are not possible without crowding; put them into the
         * last cell of the selector via a compact pair below. */
        const auto& entries = g_groups[g_group].entries;
        for (int r = 0; r < 3; ++r)
        {
            const int y = y0 + (r + 1) * (kRowH + kGap);
            for (int c = 0; c < kCols; ++c)
            {
                const int fi = r * kCols + c;
                if (fi >= static_cast<int>(entries.size()))
                {
                    break;
                }
                Button b;
                b.label = entries[fi].label;
                b.insert = entries[fi].insert;
                b.rect = { kMargin + c * (bw + kGap), y,
                           kMargin + c * (bw + kGap) + bw, y + kRowH };
                b.fullOnly = true;
                b.functionStyle = true;
                g_buttons.push_back(b);
            }
        }
    }

    /* Digit pad rows (always visible). In full mode the '%' key becomes ','
     * so multi-argument functions can be entered; '%' is postfix elsewhere. */
    const wchar_t* pad[4][kCols] = {
        { L"7", L"8", L"9", L"÷", L"C" },
        { L"4", L"5", L"6", L"×", L"⌫" },
        { L"1", L"2", L"3", L"−", nullptr },
        { L"0", L".", L"±", L"+", L"=" }
    };
    const bool fullMode = (g_mode == MODE_FULL);
    pad[2][4] = fullMode ? L"," : L"%";

    for (int r = 0; r < 4; ++r)
    {
        for (int c = 0; c < kCols; ++c)
        {
            Button b;
            b.label = pad[r][c];
            const int y = padTop + r * (kRowH + kGap);
            b.rect = { kMargin + c * (bw + kGap), y,
                       kMargin + c * (bw + kGap) + bw, y + kRowH };

            const std::wstring& L = b.label;
            if (L == L"=") { b.action = ACT_EQUALS; b.equalsStyle = true; }
            else if (L == L"C") { b.action = ACT_CLEAR; b.dangerStyle = true; }
            else if (L == L"⌫") { b.action = ACT_BACK; b.operatorStyle = true; }
            else if (L == L"±") { b.action = ACT_INSERT; b.insert = L"-"; b.operatorStyle = true; }
            else if (L == L"÷") { b.action = ACT_INSERT; b.insert = L"/"; b.operatorStyle = true; }
            else if (L == L"×") { b.action = ACT_INSERT; b.insert = L"*"; b.operatorStyle = true; }
            else if (L == L"−") { b.action = ACT_INSERT; b.insert = L"-"; b.operatorStyle = true; }
            else if (L == L"+") { b.action = ACT_INSERT; b.insert = L"+"; b.operatorStyle = true; }
            else if (L == L"%") { b.action = ACT_INSERT; b.insert = L"%"; b.operatorStyle = true; }
            else { b.action = ACT_INSERT; b.insert = L; }

            g_buttons.push_back(b);
        }
    }

}

/* In advanced mode the two function rows occupy space; in simple mode the
 * window shows only the digit pad. The window is resized so the layout is
 * always tight. */
void ResizeForMode()
{
    RECT client;
    GetClientRect(g_hwnd, &client);

    const int padHeight = 4 * kRowH + 3 * kGap;
    const int advHeight = kAdvancedRows * (kRowH + kGap);
    const int fullRowsHeight = 4 * (kRowH + kGap); /* 1 selector + 3 function rows */
    const int bottomMargin = 16;

    int extra = 0;
    if (g_mode == MODE_ADVANCED) extra = advHeight;
    else if (g_mode == MODE_FULL) extra = fullRowsHeight;

    const int wantedClient = 200 + extra + padHeight + bottomMargin;

    RECT wr;
    GetWindowRect(g_hwnd, &wr);
    RECT cr = { 0, 0, client.right, client.bottom };
    AdjustWindowRect(&cr, static_cast<DWORD>(GetWindowLongW(g_hwnd, GWL_STYLE)), FALSE);
    const int frameW = (cr.right - cr.left) - client.right;
    const int frameH = (cr.bottom - cr.top) - client.bottom;

    SetWindowPos(g_hwnd, nullptr, 0, 0,
                 client.right + frameW, wantedClient + frameH,
                 SWP_NOMOVE | SWP_NOZORDER);
}

/* ------------------------------------------------------------- painting */

void FillRoundRect(HDC dc, const RECT& r, COLORREF color, int radius)
{
    HBRUSH brush = CreateSolidBrush(color);
    HBRUSH old = (HBRUSH)SelectObject(dc, brush);
    HPEN pen = CreatePen(PS_NULL, 0, color);
    HPEN oldPen = (HPEN)SelectObject(dc, pen);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(dc, old);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

bool Contains(const RECT& r, int x, int y)
{
    return x >= r.left && x < r.right && y >= r.top && y < r.bottom;
}

void DrawButton(HDC dc, int index, HFONT font)
{
    const Button& b = g_buttons[index];

    RECT r = b.rect;
    bool hot = (g_hover == index);
    bool pressed = (g_pressed == index);

    /* Panel buttons fade in during the mode-switch animation. */
    if ((b.advancedOnly || b.fullOnly) && g_panelAnim < 0.02)
    {
        return;
    }

    if (pressed)
    {
        r.top += 1;
        r.bottom += 1;
    }

    COLORREF base;
    if (b.equalsStyle)      base = pressed ? kEqualHot : kEqual;
    else if (b.dangerStyle) base = pressed ? RGB(255, 170, 190) : kDanger;
    else if (b.functionStyle) base = pressed ? kFunctionHot : kFunction;
    else if (b.operatorStyle) base = pressed ? kOperatorHot : kOperator;
    else                    base = pressed ? kDigitHot : kDigit;

    if (hot && !pressed)
    {
        /* Brighten on hover. */
        base = RGB((std::min)(255, static_cast<int>(GetRValue(base)) + 18),
                   (std::min)(255, static_cast<int>(GetGValue(base)) + 18),
                   (std::min)(255, static_cast<int>(GetBValue(base)) + 18));
    }

    FillRoundRect(dc, r, base, 12);

    COLORREF textColor = kText;
    if (b.equalsStyle) textColor = RGB(24, 24, 37);
    if (b.dangerStyle) textColor = RGB(40, 20, 28);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, textColor);
    HFONT old = (HFONT)SelectObject(dc, font);
    DrawTextW(dc, b.label.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old);
}

void Paint(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    RECT client;
    GetClientRect(hwnd, &client);

    /* Double buffer to avoid flicker during animation. */
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP back = CreateCompatibleBitmap(dc, client.right, client.bottom);
    HBITMAP oldBmp = (HBITMAP)SelectObject(mem, back);

    HBRUSH bg = CreateSolidBrush(kBackground);
    FillRect(mem, &client, bg);
    DeleteObject(bg);

    /* Display panel. */
    RECT display = { kMargin, 14, client.right - kMargin, 132 };
    FillRoundRect(mem, display, kDisplay, 14);

    /* Mode / angle caption. */
    HFONT smallFont = MakeFont(15, FW_NORMAL);
    HFONT bigFont = MakeFont(34, FW_SEMIBOLD);
    HFONT btnFont = MakeFont(22, FW_NORMAL);
    HFONT funcFont = MakeFont(19, FW_NORMAL);
    HFONT labelFont = MakeFont(16, FW_NORMAL);

    SetBkMode(mem, TRANSPARENT);
    {
        HFONT old = (HFONT)SelectObject(mem, smallFont);
        SetTextColor(mem, kTextDim);
        RECT tag = { display.left + 16, display.top + 8, display.right - 16, display.top + 30 };
        const wchar_t* mode = (g_mode == MODE_FULL) ? L"FULL"
                            : (g_mode == MODE_ADVANCED) ? L"ADVANCED" : L"SIMPLE";
        const wchar_t* angle = (g_angleMode == 1) ? L"DEG" : (g_angleMode == 2) ? L"GRAD" : L"RAD";
        std::wstring caption = std::wstring(mode) + L"  ·  " + angle;
        DrawTextW(mem, caption.c_str(), -1, &tag, DT_LEFT | DT_SINGLELINE);
        SelectObject(mem, old);
    }

    /* Expression, right aligned. */
    {
        HFONT old = (HFONT)SelectObject(mem, bigFont);
        SetTextColor(mem, kText);
        RECT er = { display.left + 16, display.top + 28, display.right - 16, display.top + 70 };
        std::wstring shown = g_expr.empty() ? L"0" : g_expr;
        DrawTextW(mem, shown.c_str(), -1, &er, DT_RIGHT | DT_SINGLELINE | DT_END_ELLIPSIS);
        SelectObject(mem, old);
    }

    /* Result with reveal animation: slides up and fades from accent to green. */
    {
        double t = g_resultAnim <= 0.0 ? 1.0 : g_resultAnim;
        if (t > 1.0) t = 1.0;
        if (t < 1.0)
        {
            t = 1.0 - std::pow(1.0 - t, 3.0); /* ease out cubic */
        }
        const int offset = static_cast<int>((1.0 - t) * 14.0);
        COLORREF col = RGB(
            static_cast<int>(137 + (166 - 137) * t),
            static_cast<int>(180 + (227 - 180) * t),
            static_cast<int>(250 + (161 - 250) * t));

        HFONT old = (HFONT)SelectObject(mem, bigFont);
        SetTextColor(mem, col);
        RECT rr = { display.left + 16, display.top + 74 + offset,
                    display.right - 16, display.top + 118 + offset };
        std::wstring shown = g_result.empty()
            ? (g_hasResult ? L"" : L"")
            : (g_hasResult ? g_result : L"= " + g_result);
        if (!shown.empty())
        {
            DrawTextW(mem, shown.c_str(), -1, &rr, DT_RIGHT | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        SelectObject(mem, old);
    }

    /* Mode toggle button. */
    {
        RECT tr = { kMargin, 140, (kMargin + client.right) / 2 - 4, 178 };
        bool hot = Contains(tr, g_hover >= 0 ? 0 : 0, 0) && false; (void)hot;
        FillRoundRect(mem, tr, kFunction, 10);
        SetTextColor(mem, kText);
        HFONT old = (HFONT)SelectObject(mem, labelFont);
        const wchar_t* modeLabel = (g_mode == MODE_SIMPLE) ? L"Mode: Simple ▶"
                                : (g_mode == MODE_ADVANCED) ? L"Mode: Advanced ▶"
                                                            : L"Mode: Full ▶";
        DrawTextW(mem, modeLabel, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mem, old);
    }

    /* Angle toggle button. */
    {
        RECT ar = { (kMargin + client.right) / 2 + 4, 140, client.right - kMargin, 178 };
        FillRoundRect(mem, ar, kFunction, 10);
        SetTextColor(mem, kText);
        HFONT old = (HFONT)SelectObject(mem, labelFont);
        const wchar_t* angle = (g_angleMode == 1) ? L"Angle: DEG" : (g_angleMode == 2) ? L"Angle: GRAD" : L"Angle: RAD";
        DrawTextW(mem, angle, -1, &ar, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(mem, old);
    }

    /* Buttons. */
    for (int i = 0; i < static_cast<int>(g_buttons.size()); ++i)
    {
        const Button& b = g_buttons[i];
        DrawButton(mem, i, b.functionStyle ? funcFont : btnFont);
    }

    DeleteObject(smallFont);
    DeleteObject(bigFont);
    DeleteObject(btnFont);
    DeleteObject(funcFont);
    DeleteObject(labelFont);

    BitBlt(dc, 0, 0, client.right, client.bottom, mem, 0, 0, SRCCOPY);

    SelectObject(mem, oldBmp);
    DeleteObject(back);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
}

/* -------------------------------------------------------------- input */

RECT ModeButtonRect()
{
    RECT client;
    GetClientRect(g_hwnd, &client);
    return { kMargin, 140, (kMargin + client.right) / 2 - 4, 178 };
}

RECT AngleButtonRect()
{
    RECT client;
    GetClientRect(g_hwnd, &client);
    return { (kMargin + client.right) / 2 + 4, 140, client.right - kMargin, 178 };
}

int HitTest(int x, int y)
{
    for (int i = 0; i < static_cast<int>(g_buttons.size()); ++i)
    {
        const Button& b = g_buttons[i];
        if ((b.advancedOnly || b.fullOnly) && g_panelAnim <= 0.02)
        {
            continue;
        }
        if (Contains(b.rect, x, y))
        {
            return i;
        }
    }
    return -1;
}

void Activate(int index)
{
    if (index < 0 || index >= static_cast<int>(g_buttons.size()))
    {
        return;
    }
    const Button& b = g_buttons[index];

    switch (b.action)
    {
        case ACT_INSERT:
            Insert(b.insert);
            break;
        case ACT_EQUALS:
            Equals();
            break;
        case ACT_CLEAR:
            ClearAll();
            break;
        case ACT_BACK:
            Backspace();
            break;
        case ACT_GROUP_PREV:
            g_group = (g_group + static_cast<int>(g_groups.size()) - 1) %
                      static_cast<int>(g_groups.size());
            Layout();
            break;
        case ACT_GROUP_NEXT:
            g_group = (g_group + 1) % static_cast<int>(g_groups.size());
            Layout();
            break;
        case ACT_TOGGLE:
        case ACT_ANGLE:
        case ACT_NONE:
            break;
    }
    InvalidateRect(g_hwnd, nullptr, FALSE);
}

/* ---------------------------------------------------------- window proc */

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_hwnd = hwnd;
            g_panelAnim = 1.0;
            Layout();
            ResizeForMode(); /* fit the window to simple mode at startup */
            return 0;

        case WM_PAINT:
            Paint(hwnd);
            return 0;

        case WM_ERASEBKGND:
            return 1;

        case WM_MOUSEMOVE:
        {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            int hit = HitTest(x, y);
            if (hit != g_hover)
            {
                g_hover = hit;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            return 0;
        }

        case WM_MOUSELEAVE:
            g_hover = -1;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;

        case WM_LBUTTONDOWN:
        {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);

            if (Contains(ModeButtonRect(), x, y))
            {
                g_pressed = -2;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (Contains(AngleButtonRect(), x, y))
            {
                g_angleMode = (g_angleMode + 1) % 3;
                if (g_api.setAngleMode)
                {
                    g_api.setAngleMode(g_angleMode);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }

            g_pressed = HitTest(x, y);
            InvalidateRect(hwnd, nullptr, FALSE);
            SetCapture(hwnd);
            return 0;
        }

        case WM_LBUTTONUP:
        {
            ReleaseCapture();
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);

            if (g_pressed == -2)
            {
                g_pressed = -1;
                if (Contains(ModeButtonRect(), x, y))
                {
                    /* Cycle Simple -> Advanced -> Full -> Simple. */
                    g_mode = (g_mode == MODE_SIMPLE) ? MODE_ADVANCED
                           : (g_mode == MODE_ADVANCED) ? MODE_FULL : MODE_SIMPLE;
                    g_group = 0;
                    g_panelAnim = 0.0;
                    ResizeForMode();
                    Layout();
                    SetTimer(hwnd, 2, 16, nullptr);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }

            const int pressed = g_pressed;
            g_pressed = -1;
            if (pressed >= 0 && HitTest(x, y) == pressed)
            {
                Activate(pressed);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_TIMER:
            if (wParam == 1)
            {
                g_resultAnim += 0.06;
                if (g_resultAnim >= 1.0)
                {
                    g_resultAnim = 1.0;
                    KillTimer(hwnd, 1);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            else if (wParam == 2)
            {
                g_panelAnim += 0.12;
                if (g_panelAnim >= 1.0)
                {
                    g_panelAnim = 1.0;
                    KillTimer(hwnd, 2);
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show)
{
    g_api.module = LoadLibraryA("NimMath.dll");
    if (!g_api.module)
    {
        MessageBoxW(nullptr, L"Could not load NimMath.dll.\nPlace it beside the executable.",
                    L"NimMath", MB_ICONERROR | MB_OK);
        return 1;
    }

    g_api.evaluate = reinterpret_cast<double(NIM_CALL*)(const char*)>(
        GetProcAddress(g_api.module, "NimMath_Evaluate"));
    g_api.getLastError = reinterpret_cast<int(NIM_CALL*)()>(
        GetProcAddress(g_api.module, "NimMath_GetLastErrorCode"));
    g_api.getLastErrorText = reinterpret_cast<const char*(NIM_CALL*)()>(
        GetProcAddress(g_api.module, "NimMath_GetLastErrorMessage"));
    g_api.setAngleMode = reinterpret_cast<int(NIM_CALL*)(int)>(
        GetProcAddress(g_api.module, "NimMath_SetAngleMode"));
    g_api.getAngleMode = reinterpret_cast<int(NIM_CALL*)()>(
        GetProcAddress(g_api.module, "NimMath_GetAngleMode"));

    if (!g_api.evaluate || !g_api.getLastError)
    {
        MessageBoxW(nullptr, L"NimMath.dll is missing NimMath_Evaluate.",
                    L"NimMath", MB_ICONERROR | MB_OK);
        FreeLibrary(g_api.module);
        return 1;
    }

    /* Icon and version info are embedded by Gui/res/app.rc (id 1 / VERSIONINFO). */
    HICON appIcon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(1),
                                                  IMAGE_ICON, 0, 0,
                                                  LR_DEFAULTSIZE | LR_SHARED));

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hIcon = appIcon;
    wc.hbrBackground = CreateSolidBrush(kBackground);
    wc.lpszClassName = L"NimMathCalcWindow";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName,
        L"NimMath Calculator  —  by NimaDev",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 420, 560,
        nullptr, nullptr, instance, nullptr);
    if (hwnd)
    {
        SendMessageW(hwnd, WM_SETICON, ICON_BIG,
                     reinterpret_cast<LPARAM>(appIcon));
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL,
                     reinterpret_cast<LPARAM>(appIcon));
    }
    if (!hwnd)
    {
        FreeLibrary(g_api.module);
        return 1;
    }

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    FreeLibrary(g_api.module);
    return 0;
}