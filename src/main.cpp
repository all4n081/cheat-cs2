#include <windows.h>

#include <chrono>
#include <cstdio>
#include <thread>

#include "config/Offsets.hpp"
#include "features/Aim.hpp"
#include "features/Esp.hpp"
#include "features/Settings.hpp"
#include "game/Game.hpp"
#include "overlay/Overlay.hpp"
#include "ui/Menu.hpp"

using namespace cs2;

namespace {

bool EdgePressed(int vk, bool& prev) {
    const bool now = (GetAsyncKeyState(vk) & 0x8000) != 0;
    const bool edge = now && !prev;
    prev = now;
    return edge;
}

}  // namespace

int main() {
    SetProcessDPIAware();  // coordenadas em pixels reais, iguais ao client do jogo
    std::puts("[KS NEXUS] CS2 externo - aguardando cs2.exe...");

    std::optional<mem::Process> proc;
    while (!(proc = mem::Process::Attach(L"cs2.exe"))) {
        if (GetAsyncKeyState(VK_END) & 0x8000) return 0;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    std::optional<mem::Module> client, engine;
    while (proc->Alive() && !((client = proc->FindModule(L"client.dll")) && (engine = proc->FindModule(L"engine2.dll")))) {
        if (GetAsyncKeyState(VK_END) & 0x8000) return 0;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    if (!client || !engine) { std::puts("cs2.exe encerrou antes de carregar os modulos."); return 1; }

    config::Overrides ov;
    std::string err;
    if (!config::LoadOverrides("cs2_overrides.ini", ov, err)) { std::printf("cs2_overrides.ini invalido: %s\n", err.c_str()); return 1; }

    game::Game game(std::move(*proc), *client, *engine, std::move(ov));
    if (auto e = game.ValidateImage(); !e.empty()) { std::printf("Validacao da imagem falhou: %s\n", e.c_str()); return 1; }
    std::puts("Imagem validada (build bate com o dump). Entre em uma partida/mapa para o auto-teste...");

    std::string lastErr;
    bool diagShown = false;
    for (;;) {
        if (!game.process().Alive()) { std::puts("cs2.exe encerrou."); return 1; }
        if (GetAsyncKeyState(VK_END) & 0x8000) return 0;
        const std::string e = game.SelfTest();
        if (e.empty()) break;
        if (e != lastErr) { std::printf("  auto-teste: %s\n", e.c_str()); lastErr = e; }
        if (!diagShown && e.find("nem apos calibrar") != std::string::npos) {
            std::printf("  DIAGNOSTICO: %s\n", game.Diagnostics().c_str());
            diagShown = true;
        }
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
    std::printf("  %s\n", game.calibrationNote().c_str());
    std::puts("Auto-teste do entity system OK. Overlay iniciado. INSERT = menu, END = sair.");
    std::printf("Bones: %s | Esqueleto: %s | Recoil: %s\n", game.caps().bones ? "sim" : "nao", game.caps().skeleton ? "sim" : "nao",
                game.caps().recoil ? "sim" : "nao");

    auto overlay = overlay::Overlay::Create();
    if (!overlay) { std::puts("Falha criando overlay D3D11."); return 1; }

    features::Settings settings;
    features::Aimbot aim;
    features::Triggerbot trigger;
    game::Snapshot snap;
    float hfov = 90.0f;  // SUPOSICAO para o circulo de FOV; ajuste no menu
    bool prevInsert = false, prevEnd = false;
    int recreateBudget = 3;

    while (game.process().Alive()) {
        if (!overlay->PumpMessages()) break;
        if (EdgePressed(VK_END, prevEnd)) break;
        if (EdgePressed(VK_INSERT, prevInsert)) settings.menuOpen = !settings.menuOpen;

        const HWND gw = game.process().MainWindow();
        overlay->Follow(gw, settings.menuOpen);
        const bool ok = game.Update(snap);
        aim.Run(game, snap, settings.aim, gw);
        trigger.Run(snap, settings.trigger, gw);

        if (overlay->BeginFrame()) {
            const ImVec2 vp = overlay->size();
            if (ok) {
                features::DrawEsp(snap, settings.esp, vp, aim.lastTarget());
                features::DrawFovCircle(snap, settings.aim, vp, hfov);
                features::DrawRadar(snap, settings.radar);
            }
            if (settings.menuOpen) ui::DrawMenu(settings, game, hfov);
            if (!overlay->EndFrame()) {
                overlay.reset();
                if (recreateBudget-- <= 0 || !(overlay = overlay::Overlay::Create())) { std::puts("Device D3D perdido e nao recriavel."); break; }
            }
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
    }
    trigger.Release();
    return 0;
}
