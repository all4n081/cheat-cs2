#include "mem/Process.hpp"

#include <tlhelp32.h>

#include <cwchar>
#include <vector>

namespace cs2::mem {

std::optional<Process> Process::Attach(const wchar_t* exeName) {
    UniqueHandle snap(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (snap.get() == INVALID_HANDLE_VALUE) return std::nullopt;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (!Process32FirstW(snap.get(), &pe)) return std::nullopt;
    do {
        if (_wcsicmp(pe.szExeFile, exeName) != 0) continue;
        constexpr DWORD kAccess = PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION |
                                  PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE;
        HANDLE h = OpenProcess(kAccess, FALSE, pe.th32ProcessID);
        if (!h) return std::nullopt;
        return Process(UniqueHandle(h), pe.th32ProcessID);
    } while (Process32NextW(snap.get(), &pe));
    return std::nullopt;
}

bool Process::Alive() const { return WaitForSingleObject(handle_.get(), 0) == WAIT_TIMEOUT; }

std::optional<Module> Process::FindModule(const wchar_t* name) const {
    UniqueHandle snap(CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid_));
    if (snap.get() == INVALID_HANDLE_VALUE) return std::nullopt;
    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    if (!Module32FirstW(snap.get(), &me)) return std::nullopt;
    do {
        if (_wcsicmp(me.szModule, name) == 0)
            return Module{reinterpret_cast<std::uintptr_t>(me.modBaseAddr), me.modBaseSize};
    } while (Module32NextW(snap.get(), &me));
    return std::nullopt;
}

HWND Process::MainWindow() const {
    struct Ctx { DWORD pid; HWND best; long area; } ctx{pid_, nullptr, 0};
    EnumWindows(
        [](HWND w, LPARAM lp) -> BOOL {
            auto* c = reinterpret_cast<Ctx*>(lp);
            DWORD wp = 0;
            GetWindowThreadProcessId(w, &wp);
            if (wp != c->pid || !IsWindowVisible(w)) return TRUE;
            RECT r{};
            if (!GetClientRect(w, &r)) return TRUE;
            const long area = (r.right - r.left) * (r.bottom - r.top);
            if (area > c->area) { c->area = area; c->best = w; }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&ctx));
    return ctx.best;
}

bool Process::ReadBytes(std::uintptr_t addr, void* out, std::size_t n) const {
    SIZE_T got = 0;
    return ReadProcessMemory(handle_.get(), reinterpret_cast<LPCVOID>(addr), out, n, &got) && got == n;
}

bool Process::WriteBytes(std::uintptr_t addr, const void* in, std::size_t n) const {
    SIZE_T got = 0;
    return WriteProcessMemory(handle_.get(), reinterpret_cast<LPVOID>(addr), in, n, &got) && got == n;
}

bool Process::ReadCString(std::uintptr_t addr, std::string& out, std::size_t maxLen) const {
    std::vector<char> buf(maxLen + 1, 0);
    if (!ReadBytes(addr, buf.data(), maxLen)) return false;
    out.assign(buf.data(), strnlen(buf.data(), maxLen));
    return true;
}

}  // namespace cs2::mem
