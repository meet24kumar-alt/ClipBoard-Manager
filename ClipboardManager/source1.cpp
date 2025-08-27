#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>

using namespace std;

// Store both raw text and display text
struct HistoryItem {
    wstring rawText;     // For pasting
    wstring displayText; // For showing in history
};

vector<HistoryItem> clipboardHistory;
HWND hNextViewer;
int copyCount = 0;

// Custom function to replace std::to_wstring
wstring my_to_wstring(int value) {
    wstringstream wss;
    wss << value;
    return wss.str();
}

void ClearClipboardHistory() {
    clipboardHistory.clear();
    copyCount = 0;
    wcout << L"[*] Clipboard history cleared.\n";
}

void ClearSystemClipboard() {
    if (OpenClipboard(nullptr)) {
        EmptyClipboard();
        CloseClipboard();
    }
}

wstring GetClipboardText() {
    if (!OpenClipboard(nullptr)) return L"";
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData == nullptr) {
        CloseClipboard();
        return L"";
    }
    wchar_t* pszText = static_cast<wchar_t*>(GlobalLock(hData));
    if (pszText == nullptr) {
        CloseClipboard();
        return L"";
    }
    wstring text(pszText);
    GlobalUnlock(hData);
    CloseClipboard();
    return text;
}

void AddToHistory(const wstring& text) {
    if (text.empty()) return;
    if (clipboardHistory.empty() || clipboardHistory.back().rawText != text) {
        copyCount++;
        HistoryItem item;
        item.rawText = text;
        item.displayText = L"[" + my_to_wstring(copyCount) + L"] " + text;

        clipboardHistory.push_back(item);

        // Limit history to 9 items
        if (clipboardHistory.size() > 9) {
            clipboardHistory.erase(clipboardHistory.begin());
        }

        wcout << L"Copied: " << item.displayText << endl;
    }
}

void SimulateTyping(const wstring& text) {
    for (wchar_t c : text) {
        INPUT input[2] = {0};
        input[0].type = INPUT_KEYBOARD;
        input[0].ki.wScan = c;
        input[0].ki.dwFlags = KEYEVENTF_UNICODE;

        input[1] = input[0];
        input[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;

        SendInput(2, input, sizeof(INPUT));
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_DRAWCLIPBOARD: {
            wstring text = GetClipboardText();
            AddToHistory(text);
            if (hNextViewer) SendMessage(hNextViewer, msg, wParam, lParam);
            break;
        }
        case WM_CHANGECBCHAIN:
            if ((HWND)wParam == hNextViewer)
                hNextViewer = (HWND)lParam;
            else if (hNextViewer)
                SendMessage(hNextViewer, msg, wParam, lParam);
            break;
        case WM_HOTKEY: {
            int id = wParam;
            if (id == 100) { // Ctrl+Alt+C
                ClearClipboardHistory();
                ClearSystemClipboard();
            } else if (id == 110) { // Ctrl+Alt+H
                wcout << L"=== Clipboard History ===\n";
                for (size_t i = 0; i < clipboardHistory.size(); i++) {
                    wcout << (i + 1) << L": " << clipboardHistory[i].displayText << endl;
                }
                wcout << L"=========================\n";
            } else if (id >= 101 && id <= 109) {
                int index = id - 101;
                if (index < clipboardHistory.size()) {
                    wcout << L"[*] Typing: " << clipboardHistory[index].rawText << endl;
                    SimulateTyping(clipboardHistory[index].rawText);
                }
            }
            break;
        }
        case WM_DESTROY:
            ChangeClipboardChain(hwnd, hNextViewer);
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int main() {
    ClearClipboardHistory();
    ClearSystemClipboard();

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"ClipboardMonitorClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(L"ClipboardMonitorClass", L"Clipboard Monitor",
                             0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);

    hNextViewer = SetClipboardViewer(hwnd);

    // Hotkeys
    RegisterHotKey(hwnd, 100, MOD_CONTROL | MOD_ALT, 'C');
    RegisterHotKey(hwnd, 110, MOD_CONTROL | MOD_ALT, 'H');
    RegisterHotKey(hwnd, 101, MOD_CONTROL | MOD_ALT, '1');
    RegisterHotKey(hwnd, 102, MOD_CONTROL | MOD_ALT, '2');
    RegisterHotKey(hwnd, 103, MOD_CONTROL | MOD_ALT, '3');
    RegisterHotKey(hwnd, 104, MOD_CONTROL | MOD_ALT, '4');
    RegisterHotKey(hwnd, 105, MOD_CONTROL | MOD_ALT, '5');
    RegisterHotKey(hwnd, 106, MOD_CONTROL | MOD_ALT, '6');
    RegisterHotKey(hwnd, 107, MOD_CONTROL | MOD_ALT, '7');
    RegisterHotKey(hwnd, 108, MOD_CONTROL | MOD_ALT, '8');
    RegisterHotKey(hwnd, 109, MOD_CONTROL | MOD_ALT, '9');

    wcout << L"[*] Clipboard monitor started...\n";
    wcout << L"[*] Clipboard history + system clipboard cleared.\n";
    wcout << L"[*] Ctrl+Alt+C = Clear history\n";
    wcout << L"[*] Ctrl+Alt+H = Show history\n";
    wcout << L"[*] Ctrl+Alt+1..9 = Directly type history item\n";

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
