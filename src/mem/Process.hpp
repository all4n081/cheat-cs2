#pragma once
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace cs2::mem {

class UniqueHandle {
public:
    UniqueHandle() = default;
    explicit UniqueHandle(HANDLE h) : h_(h) {}
    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;
    UniqueHandle(UniqueHandle&& o) noexcept : h_(o.h_) { o.h_ = nullptr; }
    UniqueHandle& operator=(UniqueHandle&& o) noexcept {
        if (this != &o) { reset(); h_ = o.h_; o.h_ = nullptr; }
        return *this;
    }
    ~UniqueHandle() { reset(); }
    HANDLE get() const { return h_; }
    void reset() { if (h_ && h_ != INVALID_HANDLE_VALUE) CloseHandle(h_); h_ = nullptr; }
private:
    HANDLE h_{nullptr};
};

struct Module { std::uintptr_t base{}; std::uint32_t size{}; };

class Process {
public:
    // Abre o primeiro processo com esse nome de exe. nullopt se nao existir ou sem acesso.
    static std::optional<Process> Attach(const wchar_t* exeName);

    DWORD pid() const { return pid_; }
    bool Alive() const;  // false se o processo encerrou
    std::optional<Module> FindModule(const wchar_t* name) const;
    HWND MainWindow() const;  // maior janela visivel do PID

    // Leitura parcial conta como falha.
    bool ReadBytes(std::uintptr_t addr, void* out, std::size_t n) const;
    bool WriteBytes(std::uintptr_t addr, const void* in, std::size_t n) const;

    template <class T>
    bool Read(std::uintptr_t addr, T& out) const { return ReadBytes(addr, &out, sizeof(T)); }
    template <class T>
    T ReadOr(std::uintptr_t addr, T fallback = {}) const { T v{}; return Read(addr, v) ? v : fallback; }
    template <class T>
    bool Write(std::uintptr_t addr, const T& v) const { return WriteBytes(addr, &v, sizeof(T)); }

    bool ReadCString(std::uintptr_t addr, std::string& out, std::size_t maxLen) const;

private:
    Process(UniqueHandle h, DWORD pid) : handle_(std::move(h)), pid_(pid) {}
    UniqueHandle handle_;
    DWORD pid_{};
};

// Ponteiro de usermode x64 plausivel (nao nulo, alinhado a 8 bytes, dentro do espaco de usuario).
inline bool PlausiblePtr(std::uintptr_t p) { return p >= 0x10000 && p < 0x00007FFFFFFF0000ull && (p & 7) == 0; }

}  // namespace cs2::mem
