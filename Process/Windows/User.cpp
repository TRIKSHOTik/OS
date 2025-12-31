#include <windows.h>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
#include <psapi.h>
#include <algorithm>
#include <cctype>
#include <filesystem>

const std::string KILLER_EXE_DIR = "D:\\programming\\Processes";

std::string GetProcessName(DWORD processID) {
    TCHAR szProcessName[MAX_PATH] = TEXT("<unknown>");
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processID);
    if (NULL != hProcess) {
        HMODULE hMod;
        DWORD cbNeeded;
        if (EnumProcessModules(hProcess, &hMod, sizeof(hMod), &cbNeeded)) {
            GetModuleBaseName(hProcess, hMod, szProcessName, sizeof(szProcessName) / sizeof(TCHAR));
        }
    }
    CloseHandle(hProcess);

    std::string name;

#ifdef UNICODE
    int length = WideCharToMultiByte(CP_UTF8, 0, szProcessName, -1, NULL, 0, NULL, NULL);
    if (length > 0) {
        name.resize(length - 1);
        WideCharToMultiByte(CP_UTF8, 0, szProcessName, -1, &name[0], length, NULL, NULL);
    }
#else
    name = szProcessName;
#endif
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    return name;
}

bool IsProcessRunning(const std::string& name) {
    std::string lower_name = name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), ::tolower);

    DWORD aProcesses[1024], cbNeeded, cProcesses;
    unsigned int i;

    if (!EnumProcesses(aProcesses, sizeof(aProcesses), &cbNeeded)) {
        return false;
    }

    cProcesses = cbNeeded / sizeof(DWORD);

    for (i = 0; i < cProcesses; i++) {
        if (aProcesses[i] != 0) {
            std::string processName = GetProcessName(aProcesses[i]);
            if (processName == lower_name) {
                return true;
            }
        }
    }
    return false;
}


void RunKiller(const std::string& args) {
    std::string killer_path = KILLER_EXE_DIR + "\\Killer.exe";
    std::string cmd = killer_path + " " + args;
    STARTUPINFO si;
    PROCESS_INFORMATION pi;

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcess(NULL, const_cast<LPSTR>(cmd.c_str()), NULL,NULL,
                       TRUE,0,NULL,NULL,&si,&pi)) {
        std::cerr << "CreateProcess failed for '" << cmd << "', Error: " << GetLastError() << std::endl;
        return;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

int main() {
    std::vector<std::string> processes = {
        "notepad.exe",
        "mspaint.exe"
};

    std::cout << "Setting PROC_TO_KILL\n";

    std::string env_value = "notepad.exe, mspaint.exe";
    SetEnvironmentVariableA("PROC_TO_KILL", env_value.c_str());

    std::cout << "Launching Notepad\n";
    system("start notepad");

    std::cout << "Launching Paint\n";
    system("start mspaint");

    Sleep(4000);

    std::cout << "\nChecking BEFORE Killer\n";
    for (auto &name : processes)
        std::cout << name << ": " << (IsProcessRunning(name) ? "RUNNING" : "NOT RUNNING") << "\n";

    std::cout << "\nRunning Killer\n";
    RunKiller("");
    Sleep(500);

    std::cout << "\nChecking AFTER Killer\n";
    for (auto &name : processes)
        std::cout << name << ": " << (IsProcessRunning(name) ? "RUNNING" : "NOT RUNNING") << "\n";

    SetEnvironmentVariableA("PROC_TO_KILL", NULL);

    return 0;
}