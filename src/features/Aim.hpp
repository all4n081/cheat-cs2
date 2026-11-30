#pragma once
#include <windows.h>

#include <chrono>

#include "features/Settings.hpp"
#include "game/Game.hpp"

namespace cs2::features {

// Inimigo = outro time com time 2/3 (convencao da comunidade para T/CT; confirme no jogo) e vivo.
bool IsEnemy(const game::Player& local, const game::Player& p, bool teamCheck);

// Aimbot: escreve view angles diretamente (dwViewAngles). Nao produz entrada de teclado/mouse.
class Aimbot {
public:
    // Retorna true se escreveu angulos neste frame.
    bool Run(const game::Game& game, const game::Snapshot& snap, const AimSettings& cfg, HWND gameWindow);
    // Alvo atual (ponteiro do pawn) para desenhar destaque; 0 se nenhum.
    std::uintptr_t lastTarget() const { return lastTarget_; }
private:
    std::uintptr_t lastTarget_{};
};

// Triggerbot: simula clique esquerdo via SendInput. Garante soltar o botao ao parar/perder foco/destruir.
class Triggerbot {
public:
    ~Triggerbot() { Release(); }
    void Run(const game::Snapshot& snap, const TriggerSettings& cfg, HWND gameWindow);
    void Release();
private:
    bool down_ = false;
    bool aiming_ = false;
    std::chrono::steady_clock::time_point since_{};
};

}  // namespace cs2::features
