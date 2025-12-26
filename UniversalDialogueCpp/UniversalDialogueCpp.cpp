#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>

static const int WINDOW_WIDTH = 300;
static const int WINDOW_HEIGHT = 200;
static const int BUTTON_HEIGHT = 30;
static const int BUTTON_ID_OK = 1001;

static std::wstring ToLowerW(std::wstring s)
{
    std::transform(s.begin(), s.end(), s.begin(), ::towlower);
    return s;
}

static void EnableDpiAwareness()
{
    HMODULE user32 = LoadLibraryW(L"user32.dll");
    if (user32)
    {
        typedef BOOL(WINAPI* SetProcessDpiAwarenessContext_t)(HANDLE);
        SetProcessDpiAwarenessContext_t pSetContext = (SetProcessDpiAwarenessContext_t)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
        if (pSetContext)
        {
            pSetContext((HANDLE)-4);
            FreeLibrary(user32);
            return;
        }
        FreeLibrary(user32);
    }

    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore)
    {
        typedef HRESULT(WINAPI* SetProcessDpiAwareness_t)(int);
        SetProcessDpiAwareness_t p = (SetProcessDpiAwareness_t)GetProcAddress(shcore, "SetProcessDpiAwareness");
        if (p)
        {
            p(2);
        }
        FreeLibrary(shcore);
        return;
    }

    HMODULE u32 = LoadLibraryW(L"user32.dll");
    if (u32)
    {
        typedef BOOL(WINAPI* SetProcessDPIAware_t)();
        SetProcessDPIAware_t sp = (SetProcessDPIAware_t)GetProcAddress(u32, "SetProcessDPIAware");
        if (sp) sp();
        FreeLibrary(u32);
    }
}

INT_PTR ShowMessageBox(const std::wstring& text, const std::wstring& title, const std::wstring& icon)
{
    UINT flags = MB_OK;
    std::wstring lc = ToLowerW(icon);
    if (lc == L"error") flags |= MB_ICONERROR;
    else if (lc == L"warning") flags |= MB_ICONWARNING;
    else if (lc == L"question") flags |= MB_ICONQUESTION;
    else flags |= MB_ICONINFORMATION;

    return MessageBoxW(nullptr, text.c_str(), title.c_str(), flags);
}

struct DialogData
{
    std::wstring text;
    HFONT hFont;
};

LRESULT CALLBACK DialogWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    DialogData* pData = reinterpret_cast<DialogData*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

    switch (msg)
    {
    case WM_CREATE:
    {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        DialogData* data = new DialogData();
        data->hFont = nullptr;
        if (cs && cs->lpCreateParams)
        {
            data->text = *reinterpret_cast<std::wstring*>(cs->lpCreateParams);
        }
        NONCLIENTMETRICS ncm = {};
        ncm.cbSize = sizeof(ncm);
        if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0))
        {
            LOGFONTW lf = ncm.lfMessageFont;
            data->hFont = CreateFontIndirectW(&lf);
        }
        if (!data->hFont)
        {
            data->hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        }

        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(data));

        RECT rc;
        GetClientRect(hWnd, &rc);
        int btnW = 80;
        int btnX = (rc.right - btnW) / 2;
        int btnY = rc.bottom - BUTTON_HEIGHT - 10;
        HWND hBtn = CreateWindowW(L"BUTTON", L"OK",
            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            btnX, btnY, btnW, BUTTON_HEIGHT,
            hWnd, (HMENU)BUTTON_ID_OK, (HINSTANCE)GetWindowLongPtrW(hWnd, GWLP_HINSTANCE), nullptr);

        if (hBtn && data->hFont)
            SendMessageW(hBtn, WM_SETFONT, (WPARAM)data->hFont, TRUE);

        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == BUTTON_ID_OK)
        {
            PostMessageW(hWnd, WM_CLOSE, 0, 0);
        }
        return 0;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        if (pData)
        {
            RECT rc;
            GetClientRect(hWnd, &rc);
            rc.bottom -= (BUTTON_HEIGHT + 20);
            SetBkMode(hdc, TRANSPARENT);
            HFONT hOld = nullptr;
            if (pData->hFont)
                hOld = (HFONT)SelectObject(hdc, pData->hFont);

            DrawTextW(hdc, pData->text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_WORDBREAK);

            if (hOld)
                SelectObject(hdc, hOld);
        }
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        if (pData)
        {
            NONCLIENTMETRICS ncmCheck = {};
            ncmCheck.cbSize = sizeof(ncmCheck);
            bool createdFont = true;
            HGDIOBJ stock = GetStockObject(DEFAULT_GUI_FONT);
            if (pData->hFont && pData->hFont != stock)
                DeleteObject(pData->hFont);

            delete pData;
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, 0);
        }
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}

int wmain(int argc, wchar_t* argv[])
{
    EnableDpiAwareness();

    std::wstring title = L"Universal Dialogue";
    std::wstring text = L"Arguments:\n- title <string>: Set the title of the dialogue box.\n- text <string>: Set the content of the dialogue box.\n- icon <string> [information, error, warning, question]: Set the icon of the dialogue box.";
    std::wstring icon = L"information";

    for (int i = 1; i < argc; ++i)
    {
        std::wstring arg = argv[i];
        if (arg == L"-title" && i + 1 < argc)
        {
            title = argv[++i];
        }
        else if (arg == L"-text" && i + 1 < argc)
        {
            text = argv[++i];
        }
        else if (arg == L"-icon" && i + 1 < argc)
        {
            icon = argv[++i];
        }
    }

    ShowMessageBox(text, title, icon);

    return 0;
}