#pragma once
#include <windows.h>

#include <memory>

#include "imgui.h"

namespace cs2::overlay {

// Janela transparente topmost sobre o client do jogo + D3D11 + ImGui. Dona de todos os recursos (RAII).
class Overlay {
public:
    static std::unique_ptr<Overlay> Create();
    ~Overlay();
    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;

    bool PumpMessages();                      // false apos WM_QUIT
    void Follow(HWND game, bool menuOpen);    // acompanha a janela do jogo; menu aberto => clicavel
    bool BeginFrame();                        // false se a janela esta oculta (nada a desenhar)
    bool EndFrame();                          // false se o device foi perdido (recriar o Overlay)
    ImVec2 size() const;

private:
    Overlay();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cs2::overlay
