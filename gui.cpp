#include <windows.h>
#include <commdlg.h>

#include "Student.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

constexpr int ID_EDIT = 1001;
constexpr int ID_OPEN_INPUT = 2001;
constexpr int ID_SAVE_RESULT = 2002;
constexpr int ID_EXIT = 2003;
constexpr int ID_ABOUT = 2004;

HWND g_edit = nullptr;
std::wstring g_resultText;
std::wstring g_inputPath;
std::wstring g_outputPath;

std::string wideToUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string output(size ? static_cast<std::size_t>(size - 1) : 0, '\0');
    if (size > 0) {
        WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, output.data(), size - 1, nullptr, nullptr);
    }
    return output;
}

std::wstring utf8ToWide(const std::string& value) {
    if (value.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    std::wstring output(size ? static_cast<std::size_t>(size - 1) : 0, L'\0');
    if (size > 0) {
        MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, output.data(), size - 1);
    }
    return output;
}

bool openFileDialog(HWND owner, std::wstring& selectedPath) {
    wchar_t fileName[MAX_PATH] = {};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFile = fileName;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    dialog.lpstrTitle = L"Select student input file";
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (GetOpenFileNameW(&dialog)) {
        selectedPath = fileName;
        return true;
    }
    return false;
}

bool saveFileDialog(HWND owner, std::wstring& selectedPath) {
    wchar_t fileName[MAX_PATH] = {};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFile = fileName;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    dialog.lpstrDefExt = L"txt";
    dialog.lpstrTitle = L"Choose result file";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&dialog)) {
        selectedPath = fileName;
        return true;
    }
    return false;
}

std::vector<std::string> split(const std::string& line) {
    std::istringstream stream(line);
    std::vector<std::string> parts;
    std::string part;
    while (stream >> part) parts.push_back(part);
    return parts;
}

bool parseStudents(const std::wstring& inputPath, std::vector<Student>& students, std::string& error) {
    std::ifstream input(wideToUtf8(inputPath));
    if (!input) {
        error = "Unable to open the selected input file.";
        return false;
    }

    std::string line;
    std::size_t lineNumber = 0;
    std::size_t homeworkCount = 0;

    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        ++lineNumber;
        if (line.empty()) continue;

        std::vector<std::string> columns = split(line);
        if (students.empty() && homeworkCount == 0) {
            if (columns.size() < 4 || columns[0] != "Vardas" || columns[1] != "Pavarde") {
                error = "Malformed header on line " + std::to_string(lineNumber) + ".";
                return false;
            }
            homeworkCount = columns.size() - 3;
            continue;
        }

        if (columns.size() != homeworkCount + 3) {
            error = "Malformed row on line " + std::to_string(lineNumber) + ": unexpected number of columns.";
            continue;
        }

        std::vector<int> homework;
        bool valid = true;
        for (std::size_t i = 2; i < columns.size() - 1 && valid; ++i) {
            int score = 0;
            try { score = std::stoi(columns[i]); }
            catch (...) { valid = false; }
            if (score < 1 || score > 10) valid = false;
            else homework.push_back(score);
        }

        int exam = 0;
        try { exam = std::stoi(columns.back()); }
        catch (...) { valid = false; }
        if (exam < 1 || exam > 10) valid = false;

        if (valid) {
            Student student(columns[0], columns[1], homework, exam);
            student.calculateFinalGrades();
            students.push_back(student);
        }
    }

    if (homeworkCount == 0) {
        error = "The file does not contain a valid student header.";
        return false;
    }
    return true;
}

std::wstring formatResults(const std::vector<Student>& students) {
    std::wostringstream output;
    output << std::left << std::setw(12) << L"Name"
           << L"  " << std::left << std::setw(15) << L"Surname"
           << L"  " << std::right << std::setw(12) << L"Final (Avg.)"
           << L" | " << std::right << std::setw(12) << L"Final (Med.)" << L"\r\n";

    for (const Student& student : students) {
        output << std::left << std::setw(12) << utf8ToWide(student.firstName())
               << L"  " << std::left << std::setw(15) << utf8ToWide(student.surname())
               << L"  " << std::fixed << std::setprecision(2)
               << std::right << std::setw(12) << student.averageFinalGrade()
               << L" | " << std::setw(12) << student.medianFinalGrade() << L"\r\n";
    }
    return output.str();
}

void writeResultFile(const std::wstring& path, const std::wstring& text) {
    std::string utf8 = wideToUtf8(text);
    std::ofstream output(wideToUtf8(path), std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("Unable to create the result file.");
    output.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
}

void setWindowTextUtf16(const std::wstring& text) {
    SetWindowTextW(g_edit, text.c_str());
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_OPEN_INPUT: {
                    std::wstring inputPath;
                    if (!openFileDialog(window, inputPath)) break;

                    std::vector<Student> students;
                    std::string error;
                    if (!parseStudents(inputPath, students, error)) {
                        MessageBoxW(window, utf8ToWide(error).c_str(), L"SD1 - Input Error", MB_OK | MB_ICONERROR);
                        break;
                    }

                    std::sort(students.begin(), students.end(), [](const Student& left, const Student& right) {
                        if (left.surname() == right.surname()) return left.firstName() < right.firstName();
                        return left.surname() < right.surname();
                    });

                    g_inputPath = inputPath;
                    g_resultText = formatResults(students);
                    setWindowTextUtf16(g_resultText);

                    if (saveFileDialog(window, g_outputPath)) {
                        try {
                            writeResultFile(g_outputPath, g_resultText);
                            MessageBoxW(window, L"Input processed and result file created.", L"SD1", MB_OK | MB_ICONINFORMATION);
                        } catch (const std::exception& exception) {
                            MessageBoxW(window, utf8ToWide(exception.what()).c_str(), L"SD1 - Save Error", MB_OK | MB_ICONERROR);
                        }
                    }
                    break;
                }
                case ID_SAVE_RESULT:
                    if (g_resultText.empty()) {
                        MessageBoxW(window, L"Open and process an input file first.", L"SD1", MB_OK | MB_ICONINFORMATION);
                        break;
                    }
                    if (saveFileDialog(window, g_outputPath)) {
                        try {
                            writeResultFile(g_outputPath, g_resultText);
                            MessageBoxW(window, L"Result saved successfully.", L"SD1", MB_OK | MB_ICONINFORMATION);
                        } catch (const std::exception& exception) {
                            MessageBoxW(window, utf8ToWide(exception.what()).c_str(), L"SD1 - Save Error", MB_OK | MB_ICONERROR);
                        }
                    }
                    break;
                case ID_EXIT:
                    PostMessage(window, WM_CLOSE, 0, 0);
                    break;
                case ID_ABOUT:
                    MessageBoxW(window,
                        L"Student Grades (SD1) version 1.0\r\n\r\nCreator: Nassim Kachkach\r\nOrganization: VVK\r\n\r\nCalculates final grades using homework averages and medians.",
                        L"About SD1", MB_OK | MB_ICONINFORMATION);
                    break;
            }
            break;
        case WM_SIZE:
            if (g_edit) {
                RECT clientRect;
                GetClientRect(window, &clientRect);
                MoveWindow(g_edit, 10, 10, clientRect.right - 20, clientRect.bottom - 20, TRUE);
            }
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    const wchar_t* className = L"SD1StudentGradesWindow";

    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = className;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassW(&windowClass)) return 1;

    HMENU menu = CreateMenu();
    HMENU fileMenu = CreatePopupMenu();
    AppendMenuW(fileMenu, MF_STRING, ID_OPEN_INPUT, L"Open input file && choose result file...\tCtrl+O");
    AppendMenuW(fileMenu, MF_STRING, ID_SAVE_RESULT, L"Save result file...\tCtrl+S");
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, ID_EXIT, L"Exit\tAlt+F4");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(fileMenu), L"File");

    HMENU helpMenu = CreatePopupMenu();
    AppendMenuW(helpMenu, MF_STRING, ID_ABOUT, L"About SD1...");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(helpMenu), L"Help");

    HWND window = CreateWindowExW(0, className, L"Student Grades (SD1) 1.0",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 600,
        nullptr, menu, instance, nullptr);
    if (!window) return 1;

    g_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        10, 10, 860, 540, window, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(ID_EDIT)), instance, nullptr);

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    HACCEL accelerator = nullptr;
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!accelerator || !TranslateAcceleratorW(window, accelerator, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return static_cast<int>(message.wParam);
}
