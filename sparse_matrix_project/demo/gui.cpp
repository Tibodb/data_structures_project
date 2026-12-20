// demo/gui.cpp - small Win32 window with a slider and buttons around SparseMatrix.
// All calculations are done by your SparseMatrix; the window only displays text.

#include <windows.h>
#include <commctrl.h>

#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "sparse_matrix/sparse_matrix.hpp"

// =====================================================================
// Network and calculations (same logic as the terminal version)
// =====================================================================
using Edge = std::pair<std::size_t, std::size_t>;
const std::size_t MAX_NODES = 12;

std::vector<Edge> makeEdges()
{
    std::random_device rnd;
    std::mt19937 rng(rnd());

    std::vector<Edge> edges;
    for (std::size_t k = 1; k < MAX_NODES; ++k)
    {
        std::uniform_int_distribution<std::size_t> pick(0, k - 1);
        std::size_t parent = pick(rng);
        edges.push_back({parent, k});                 // mandatory link: keeps the network connected

        if (k >= 3 && rng() % 3 == 0)                 // sometimes an extra link
        {
            std::size_t other = pick(rng);
            if (other != parent) edges.push_back({other, k});
        }
    }
    return edges;
}

SparseMatrix<int> buildNetwork(std::size_t n, const std::vector<Edge>& edges)
{
    SparseMatrix<int> adj(n, n);
    for (const auto& [a, b] : edges)
        if (b < n)                                    // only routers that take part
        {
            adj(a, b) = 1;
            adj(b, a) = 1;                            // links work in both directions
        }
    return adj;
}

// dist[i][j] = number of hops of the shortest path, -1 = unreachable
std::vector<std::vector<int>> distances(const SparseMatrix<int>& adj)
{
    const std::size_t n = adj.rows();
    std::vector<std::vector<int>> dist(n, std::vector<int>(n, -1));
    for (std::size_t i = 0; i < n; ++i) dist[i][i] = 0;

    SparseMatrix<int> walks = adj;                    // routes of exactly 1 hop
    for (std::size_t k = 1; k < n; ++k)
    {
        for (const auto& [i, row] : walks.data())
            for (const auto& [j, v] : row)
                if (v != 0 && dist[i][j] == -1)
                    dist[i][j] = static_cast<int>(k); // first time reachable

        const SparseMatrix<int> product = walks * adj; // routes of k+1 hops

        SparseMatrix<int> next(n, n);                 // back to 0/1, avoids overflow
        for (const auto& [i, row] : product.data())
            for (const auto& [j, v] : row)
                if (v != 0) next(i, j) = 1;

        walks = std::move(next);
    }
    return dist;
}

// =====================================================================
// Text for the output box
// =====================================================================
std::string matrixText(const SparseMatrix<int>& m)
{
    std::ostringstream out;
    for (std::size_t i = 0; i < m.rows(); ++i)
    {
        for (std::size_t j = 0; j < m.columns(); ++j)
        {
            int v = m(i, j);
            if (v == 0) out << std::setw(4) << '.';
            else        out << std::setw(4) << v;
        }
        out << '\n';
    }
    return out.str();
}

std::string networkText(const SparseMatrix<int>& adj)
{
    std::ostringstream out;
    out << "Adjacency matrix (1 = connected):\n    ";
    for (std::size_t j = 0; j < adj.columns(); ++j)
        out << std::setw(3) << char('A' + j);
    out << '\n';

    for (std::size_t i = 0; i < adj.rows(); ++i)
    {
        out << std::setw(3) << char('A' + i) << ' ';
        for (std::size_t j = 0; j < adj.columns(); ++j)
            out << std::setw(3) << (adj(i, j) ? "1" : ".");
        out << '\n';
    }

    out << "\nNeighbours:\n";
    for (std::size_t i = 0; i < adj.rows(); ++i)
    {
        out << "  " << char('A' + i) << ":";
        for (std::size_t j = 0; j < adj.columns(); ++j)
            if (adj(i, j)) out << ' ' << char('A' + j);
        out << '\n';
    }
    return out.str();
}

std::string routingText(const SparseMatrix<int>& adj, std::size_t src)
{
    const auto dist = distances(adj);
    const std::size_t n = adj.rows();

    std::ostringstream out;
    out << "Routing table of router " << char('A' + src) << ":\n";
    out << "  " << std::setw(11) << "destination" << std::setw(8) << "hops"
        << std::setw(10) << "next hop" << '\n';

    for (std::size_t dest = 0; dest < n; ++dest)
    {
        if (dest == src) continue;
        const int d = dist[src][dest];

        char hop = '?';
        for (std::size_t m = 0; m < n; ++m)           // neighbour that is one hop closer
            if (adj(src, m) != 0 && dist[m][dest] == d - 1)
            {
                hop = char('A' + m);
                break;
            }

        out << "  " << std::setw(11) << char('A' + dest) << std::setw(8) << d
            << std::setw(10) << hop << '\n';
    }
    return out.str();
}

std::string multiplyDemo()
{
    std::ostringstream out;
    SparseMatrix<int> a(2, 2), b(2, 2);
    a(0, 0) = 1; a(0, 1) = 2; a(1, 1) = 3;
    b(0, 0) = 4; b(0, 1) = 5; b(1, 0) = 6; b(1, 1) = 7;

    out << "A =\n" << matrixText(a);
    out << "\nB =\n" << matrixText(b);
    out << "\nA * B =\n" << matrixText(a * b);

    SparseMatrix<int> x(2, 3), y(2, 3);
    out << "\nA 2x3 matrix times a 2x3 matrix:\n";
    try
    {
        SparseMatrix<int> z = x * y;
        (void)z;
        out << "  (unexpectedly succeeded)\n";
    }
    catch (const std::invalid_argument& e)
    {
        out << "  Not possible: " << e.what() << '\n';
    }
    return out.str();
}

std::string iteratorDemo(const SparseMatrix<int>& adj)
{
    std::ostringstream out;
    std::size_t count = 0;
    int sum = 0;
    for (const auto& x : adj)               // const matrix -> const_iterator
    {
        sum += x;
        ++count;
    }
    out << "Iterating with the const_iterator:\n";
    out << "  Positions visited:     " << count << "  (= " << adj.rows() << " x "
        << adj.columns() << ")\n";
    out << "  Sum of all positions:  " << sum << "  (= 2 x number of links)\n";
    out << "  Number of links:       " << sum / 2 << "\n\n";
    out << "The iterator visits every position, including the empty ones,\n";
    out << "while the matrix only stores the links.\n";
    return out.str();
}

std::string elementDemo()
{
    std::ostringstream out;
    SparseMatrix<int> m(3, 3);
    m(0, 1) = 5;
    m(2, 2) = 9;
    const SparseMatrix<int>& c = m;

    out << "3x3 matrix with m(0,1) = 5 and m(2,2) = 9:\n" << matrixText(c);
    out << "\nReading (const):\n";
    out << "  m(0,1) = " << c(0, 1) << "\n";
    out << "  m(1,1) = " << c(1, 1) << "   (does not exist -> 0)\n";

    out << "\nReading outside the matrix:\n";
    try
    {
        out << "  m(3,0) = " << c(3, 0) << '\n';
    }
    catch (const std::out_of_range& e)
    {
        out << "  Error: " << e.what() << '\n';
    }
    return out.str();
}

// =====================================================================
// Window
// =====================================================================
enum
{
    ID_SLIDER = 101, ID_SOURCE = 102, ID_COUNT = 103, ID_OUTPUT = 104,
    ID_BTN_NET = 110, ID_BTN_MUL = 111, ID_BTN_ITER = 112, ID_BTN_ELEM = 113
};

HWND hSlider, hSource, hCount, hOutput;
std::vector<Edge> g_edges;

void setOutput(const std::string& text)
{
    std::string converted;
    for (char ch : text)
    {
        if (ch == '\n') converted += "\r\n";
        else            converted += ch;
    }
    SetWindowTextA(hOutput, converted.c_str());
}

std::size_t routerCount()
{
    return static_cast<std::size_t>(SendMessageA(hSlider, TBM_GETPOS, 0, 0));
}

void fillSources(std::size_t n)
{
    int sel = static_cast<int>(SendMessageA(hSource, CB_GETCURSEL, 0, 0));
    SendMessageA(hSource, CB_RESETCONTENT, 0, 0);
    for (std::size_t i = 0; i < n; ++i)
    {
        char label[2] = {char('A' + i), 0};
        SendMessageA(hSource, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    }
    if (sel < 0 || sel >= static_cast<int>(n)) sel = 0;
    SendMessageA(hSource, CB_SETCURSEL, sel, 0);
}

void refreshNetwork()
{
    const std::size_t n = routerCount();
    SetWindowTextA(hCount, std::to_string(n).c_str());

    const SparseMatrix<int> adj = buildNetwork(n, g_edges);
    std::size_t src = static_cast<std::size_t>(SendMessageA(hSource, CB_GETCURSEL, 0, 0));
    if (src >= n) src = 0;

    setOutput(networkText(adj) + "\n" + routingText(adj, src));
}

HWND makeControl(const char* cls, const char* text, DWORD style,
                 int x, int y, int w, int h, HWND parent, int id, HFONT font)
{
    HWND ctl = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                               x, y, w, h, parent,
                               reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                               GetModuleHandleA(nullptr), nullptr);
    SendMessageA(ctl, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return ctl;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        HFONT ui   = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HFONT mono = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");

        makeControl("STATIC", "Number of routers:", 0, 10, 16, 110, 20, hwnd, -1, ui);
        hSlider = makeControl("msctls_trackbar32", "", TBS_AUTOTICKS,
                              125, 8, 290, 32, hwnd, ID_SLIDER, ui);
        SendMessageA(hSlider, TBM_SETRANGE, TRUE, MAKELPARAM(2, MAX_NODES));
        SendMessageA(hSlider, TBM_SETTICFREQ, 1, 0);
        SendMessageA(hSlider, TBM_SETPOS, TRUE, 4);
        hCount = makeControl("STATIC", "4", 0, 425, 16, 30, 20, hwnd, ID_COUNT, ui);

        makeControl("STATIC", "Source router:", 0, 470, 16, 85, 20, hwnd, -1, ui);
        hSource = makeControl("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
                              560, 12, 60, 200, hwnd, ID_SOURCE, ui);

        makeControl("BUTTON", "Network + routing table", BS_PUSHBUTTON,
                    10, 50, 170, 28, hwnd, ID_BTN_NET, ui);
        makeControl("BUTTON", "A x B demo", BS_PUSHBUTTON,
                    190, 50, 170, 28, hwnd, ID_BTN_MUL, ui);
        makeControl("BUTTON", "Iterator demo", BS_PUSHBUTTON,
                    370, 50, 170, 28, hwnd, ID_BTN_ITER, ui);
        makeControl("BUTTON", "Read / write element", BS_PUSHBUTTON,
                    550, 50, 170, 28, hwnd, ID_BTN_ELEM, ui);

        hOutput = makeControl("EDIT", "",
                              ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER,
                              10, 88, 710, 450, hwnd, ID_OUTPUT, mono);

        g_edges = makeEdges();
        fillSources(routerCount());
        refreshNetwork();
        return 0;
    }

    case WM_HSCROLL:
        if (reinterpret_cast<HWND>(lp) == hSlider)
        {
            fillSources(routerCount());
            refreshNetwork();
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case ID_SOURCE:
            if (HIWORD(wp) == CBN_SELCHANGE) refreshNetwork();
            break;
        case ID_BTN_NET:
            refreshNetwork();
            break;
        case ID_BTN_MUL:
            setOutput(multiplyDemo());
            break;
        case ID_BTN_ITER:
            setOutput(iteratorDemo(buildNetwork(routerCount(), g_edges)));
            break;
        case ID_BTN_ELEM:
            setOutput(elementDemo());
            break;
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show)
{
    INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_BAR_CLASSES};
    InitCommonControlsEx(&icc);

    WNDCLASSA wc = {};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = inst;
    wc.hCursor       = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SparseMatrixWindow";
    RegisterClassA(&wc);

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rect = {0, 0, 730, 548};
    AdjustWindowRect(&rect, style, FALSE);

    HWND hwnd = CreateWindowExA(0, "SparseMatrixWindow", "Sparse matrix - routing demo",
                                style, CW_USEDEFAULT, CW_USEDEFAULT,
                                rect.right - rect.left, rect.bottom - rect.top,
                                nullptr, nullptr, inst, nullptr);
    ShowWindow(hwnd, show);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}