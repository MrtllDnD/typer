#include <windows.h>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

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

int wmain(int argc, wchar_t* argv[])
{
    if (argc < 2)
    {
        std::wcerr << L"Usage: typer.exe <path-to-txt-file>\n";
        return 1;
    }

    std::wstring filePath = argv[1];
    std::ifstream file(filePath.c_str(), std::ios::binary);
    if (!file.is_open())
    {
        std::wcerr << L"Failed to open file: " << filePath << L"\n";
        return 1;
    }

    std::this_thread::sleep_for(std::chrono::seconds(10));

    std::string line;
    bool firstLine = true;

    while (std::getline(file, line))
    {
        if (firstLine && !line.empty())
        {
            // Remove UTF-8 BOM if present
            if (line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF)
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

    return 0;
}
