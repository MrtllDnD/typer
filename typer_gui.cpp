#include <windows.h>
#include <commdlg.h>
#include <fstream>
#include <string>
#include <thread>
#include <chrono>

std::wstring utf8_to_wstring(const std::string& utf8)
{
    if (utf8.empty())
        return {};

    int size_needed = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), nullptr, 0);
    if (size_needed == 0)
        return {};

    std::wstring wide(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), &wide[0], size_needed);
    return wide;
}

void sendUnicodeChar(wchar_t ch)
{
    INPUT input[2] = {};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wVk = 0;
    input[0].ki.wScan = ch;
    input[0].ki.dwFlags = KEYEVENTF_UNICODE;

    input[1] = input[0];
    input[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;

    SendInput(2, input, sizeof(INPUT));
}

void sendReturn()
{
    INPUT input[2] = {};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wVk = VK_RETURN;
    input[1] = input[0];
    input[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, input, sizeof(INPUT));
}

void TypeFile(const std::wstring& filePath)
{
    std::ifstream file(filePath.c_str(), std::ios::binary);
    if (!file.is_open())
    {
        MessageBoxW(nullptr, L"Failed to open file.", L"Error", MB_ICONERROR);
        return;
    }

    std::this_thread::sleep_for(std::chrono::seconds(10));

    std::string line;
    bool firstLine = true;
    while (std::getline(file, line))
    {
        if (firstLine && !line.empty())
        {
            if (line.size() >= 3 &&
                (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB &&
                (unsigned char)line[2] == 0xBF)
            {
                line.erase(0, 3);
            }
        }
        firstLine = false;

        std::wstring wideLine = utf8_to_wstring(line);
        for (wchar_t ch : wideLine)
        {
            sendUnicodeChar(ch);
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }

        sendReturn();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    static HWND lbl;
    static std::wstring selectedFile;

    switch (msg)
    {
    case WM_CREATE:
        CreateWindowW(L"BUTTON", L"Choose file", WS_VISIBLE | WS_CHILD,
                      20, 20, 120, 30, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Run", WS_VISIBLE | WS_CHILD,
                      160, 20, 120, 30, hwnd, (HMENU)2, nullptr, nullptr);
        lbl = CreateWindowW(L"STATIC", L"No file selected", WS_VISIBLE | WS_CHILD,
                            20, 70, 440, 20, hwnd, nullptr, nullptr, nullptr);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wParam) == 1)
        {
            OPENFILENAMEW ofn = {};
            wchar_t fileName[MAX_PATH] = {};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = fileName;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"Text Files\0*.txt\0All Files\0*.*\0";
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

            if (GetOpenFileNameW(&ofn))
            {
                selectedFile = fileName;
                SetWindowTextW(lbl, selectedFile.c_str());
            }
        }
        else if (LOWORD(wParam) == 2)
        {
            if (selectedFile.empty())
            {
                MessageBoxW(hwnd, L"Please choose a file first.", L"Info", MB_OK | MB_ICONINFORMATION);
            }
            else
            {
                std::thread worker(TypeFile, selectedFile);
                worker.detach();
            }
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"TyperGuiClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"Typer GUI",
                                WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
                                CW_USEDEFAULT, CW_USEDEFAULT, 520, 160,
                                nullptr, nullptr, hInstance, nullptr);

    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}
