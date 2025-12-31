#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <sstream>

static inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

std::vector<std::string> split_list(const std::string& s) {
    std::vector<std::string> out;
    std::istringstream iss(s);
    std::string token;
    while (std::getline(iss, token, ',')) {
        std::string t = trim(token);
        if (!t.empty()) {
            std::transform(t.begin(), t.end(), t.begin(), ::tolower);
            out.push_back(t);
        }
    }
    return out;
}

bool name_contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

std::vector<DWORD> find_pids_by_names(const std::vector<std::string>& names) {
    std::vector<DWORD> result;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        std::cerr << "CreateToolhelp32Snapshot failed: " << GetLastError() << std::endl;
        return result;
    }

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(pe);
    if (!Process32First(snap, &pe)) {
        CloseHandle(snap);
        std::cerr << "Process32First failed: " << GetLastError() << std::endl;
        return result;
    }

    do {
        std::string exeName = pe.szExeFile;
        std::transform(exeName.begin(), exeName.end(), exeName.begin(), ::tolower);

        for (const auto& nm : names) {
            if (name_contains(exeName, nm)) {
                result.push_back(pe.th32ProcessID);
                break;
            }
        }
    } while (Process32Next(snap, &pe));

    CloseHandle(snap);
    return result;
}

bool kill_pid(DWORD pid) {
    if (pid == 0) return false;
    HANDLE h = OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) {
        std::cerr << "OpenProcess(PROCESS_TERMINATE) failed for PID " << pid
                  << ", Error: " << GetLastError() << std::endl;
        return false;
    }

    if (!TerminateProcess(h, 1)) {
        std::cerr << "TerminateProcess failed for PID " << pid << ", Error: " << GetLastError() << std::endl;
        CloseHandle(h);
        return false;
    }

    std::cout << "Terminated PID " << pid << std::endl;
    CloseHandle(h);
    return true;
}

int main(int argc, char* argv[]) {
    std::vector<std::string> names;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--name" && i + 1 < argc) {
            std::string nm = argv[++i];
            std::transform(nm.begin(), nm.end(), nm.begin(), ::tolower);
            names.push_back(nm);
        }
    }

    char* env = std::getenv("PROC_TO_KILL");
    if (env) {
        std::string envs(env);
        auto parsed = split_list(envs);
        for (auto &p : parsed) names.push_back(p);
    }

    if (names.empty()) {
        std::cout << "No process names provided. Use --name <name> or set PROC_TO_KILL environment variable." << std::endl;
        return 0;
    }

    sort(names.begin(), names.end());
    names.erase(unique(names.begin(), names.end()), names.end());

    std::cout << "Looking for processes matching:\n";
    for (auto &n : names) std::cout << "  - " << n << "\n";

    auto pids = find_pids_by_names(names);
    if (pids.empty()) {
        std::cout << "No matching processes found." << std::endl;
        return 0;
    }

    std::cout << "Found PIDs: ";
    for (auto id : pids) std::cout << id << " ";
    std::cout << std::endl;

    for (auto id : pids) {
        kill_pid(id);
    }

    return 0;
}
