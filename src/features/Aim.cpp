#include "features/Aim.hpp"

#include <cmath>

namespace cs2::features {
namespace {

bool KeyHeld(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
bool GameFocused(HWND w) { return w && GetForegroundWindow() == w; }

void SendLeft(bool down) {
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
    SendInput(1, &in, sizeof(in));
}

}  // namespace

bool IsEnemy(const game::Player& local, const game::Player& p, bool teamCheck) {
    if (p.health <= 0) return false;
    if (!teamCheck) return true;
    return (p.team == 2 || p.team == 3) && p.team != local.team;
}

bool Aimbot::Run(const game::Game& game, const game::Snapshot& snap, const AimSettings& cfg, HWND gameWindow) {
    lastTarget_ = 0;
    if (!cfg.enabled || !snap.valid || snap.local.health <= 0) return false;
    if (!GameFocused(gameWindow) || !KeyHeld(cfg.key)) return false;

    const bool useRcs = cfg.rcs && game.caps().recoil && snap.shotsFired > 1;
    const float punchScale = game.aimPunchScale();

    const game::Player* best = nullptr;
    math::Angles bestAngles{};
    float bestFov = cfg.fovDeg;
    for (const auto& p : snap.others) {
        if (!IsEnemy(snap.local, p, cfg.teamCheck)) continue;
        if (cfg.visibleOnly && !p.visible) continue;
        math::Angles want = math::CalcAngles(snap.local.eye, p.head);
        if (useRcs) { want.pitch -= snap.aimPunch.pitch * punchScale; want.yaw -= snap.aimPunch.yaw * punchScale; }
        if (!math::IsFinite(want)) continue;
        const float fov = math::AngularDistance(snap.viewAngles, want);
        if (fov <= bestFov) { bestFov = fov; best = &p; bestAngles = want; }
    }
    if (!best) return false;
    lastTarget_ = best->pawn;

    // Revalida logo antes de escrever: alvo vivo, tecla e foco ainda validos, view angles frescos.
    int health = 0;
    if (!game.ReadHealthAlive(best->pawn, health)) return false;
    if (!GameFocused(gameWindow) || !KeyHeld(cfg.key)) return false;
    math::Angles cur{};
    if (!game.process().Read(snap.viewAnglesAddr, cur) || !math::IsFinite(cur)) return false;

    const math::Angles want = math::Clamp(bestAngles);
    const math::Angles next = math::SmoothTowards(cur, want, cfg.smooth);
    if (!math::IsFinite(next)) return false;
    return game.process().Write(snap.viewAnglesAddr, next);
}

void Triggerbot::Release() {
    if (down_) { SendLeft(false); down_ = false; }
    aiming_ = false;
}

void Triggerbot::Run(const game::Snapshot& snap, const TriggerSettings& cfg, HWND gameWindow) {
    using clock = std::chrono::steady_clock;
    const bool armed = cfg.enabled && snap.valid && snap.local.health > 0 && GameFocused(gameWindow) && KeyHeld(cfg.key);
    if (!armed) { Release(); return; }

    bool onEnemy = false;
    if (snap.crosshairPawn)
        for (const auto& p : snap.others)
            if (p.pawn == snap.crosshairPawn && IsEnemy(snap.local, p, cfg.teamCheck)) { onEnemy = true; break; }

    const auto now = clock::now();
    if (down_) {
        if (now - since_ >= std::chrono::milliseconds(cfg.holdMs) || !onEnemy) Release();
        return;
    }
    if (!onEnemy) { aiming_ = false; return; }
    if (!aiming_) { aiming_ = true; since_ = now; }
    if (now - since_ >= std::chrono::milliseconds(cfg.delayMs)) {
        SendLeft(true);
        down_ = true;
        since_ = now;
    }
}

}  // namespace cs2::features
