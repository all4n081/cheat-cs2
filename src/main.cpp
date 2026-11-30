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

using namespace cs2;

namespace {

bool EdgePressed(int vk, bool& prev) {
    const bool now = (GetAsyncKeyState(vk) & 0x8000) != 0;
    const bool edge = now && !prev;
    prev = now;
    return edge;
}

const char* KeyName(int vk) {
    switch (vk) {
        case VK_LBUTTON: return "Mouse1";   case VK_RBUTTON: return "Mouse2";
        case VK_XBUTTON1: return "Mouse4";  case VK_XBUTTON2: return "Mouse5";
        case VK_SHIFT: return "Shift";      case VK_MENU: return "Alt";
        case VK_CAPITAL: return "CapsLock"; default: return "?";
    }
}
void KeyCombo(const char* label, int& vk) {
    static const int keys[] = {VK_LBUTTON, VK_RBUTTON, VK_XBUTTON1, VK_XBUTTON2, VK_SHIFT, VK_MENU, VK_CAPITAL};
    if (ImGui::BeginCombo(label, KeyName(vk))) {
        for (int k : keys)
            if (ImGui::Selectable(KeyName(k), k == vk)) vk = k;
        ImGui::EndCombo();
    }
}

void DrawMenu(features::Settings& s, const game::Game& g, float& hfov) {
    ImGui::SetNextWindowSize({360, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("KS NEXUS | CS2 externo (INSERT: menu, END: sair)");
    if (ImGui::CollapsingHeader("Aimbot", ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& a = s.aim;
        ImGui::Checkbox("Ativar##aim", &a.enabled);
        KeyCombo("Tecla##aim", a.key);
        ImGui::SliderFloat("FOV (graus)", &a.fovDeg, 0.5f, 30.0f);
        ImGui::SliderFloat("Suavizacao", &a.smooth, 1.0f, 40.0f);
        ImGui::Checkbox("Checar time##aim", &a.teamCheck);
        ImGui::Checkbox("Somente visivel (heuristica)", &a.visibleOnly);
        ImGui::BeginDisabled(!g.caps().recoil);
        ImGui::Checkbox("RCS (precisa aim punch configurado)", &a.rcs);
        ImGui::EndDisabled();
        ImGui::Checkbox("Desenhar FOV", &a.drawFov);
        ImGui::SliderFloat("FOV horizontal do jogo (p/ circulo)", &hfov, 60.0f, 130.0f);
    }
    if (ImGui::CollapsingHeader("Triggerbot")) {
        auto& t = s.trigger;
        ImGui::Checkbox("Ativar##trg", &t.enabled);
        KeyCombo("Tecla##trg", t.key);
        ImGui::SliderInt("Atraso (ms)", &t.delayMs, 0, 300);
        ImGui::SliderInt("Clique (ms)", &t.holdMs, 10, 120);
        ImGui::Checkbox("Checar time##trg", &t.teamCheck);
    }
    if (ImGui::CollapsingHeader("ESP", ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& e = s.esp;
        ImGui::Checkbox("Ativar##esp", &e.enabled);
        ImGui::Checkbox("Caixa", &e.box); ImGui::SameLine(); ImGui::Checkbox("Nome", &e.name);
        ImGui::Checkbox("Vida", &e.health); ImGui::SameLine(); ImGui::Checkbox("Colete", &e.armor);
        ImGui::Checkbox("Distancia", &e.distance); ImGui::SameLine(); ImGui::Checkbox("Snaplines", &e.snaplines);
        ImGui::BeginDisabled(!g.caps().skeleton);
        ImGui::Checkbox("Esqueleto (precisa bones configurados)", &e.skeleton);
        ImGui::EndDisabled();
        ImGui::Checkbox("Ponto na cabeca", &e.headDot);
        ImGui::Checkbox("Somente inimigos", &e.teamCheck);
        ImGui::ColorEdit4("Cor visivel", e.colVisible, ImGuiColorEditFlags_NoInputs);
        ImGui::ColorEdit4("Cor oculto", e.colHidden, ImGuiColorEditFlags_NoInputs);
    }
    if (ImGui::CollapsingHeader("Radar")) {
        auto& r = s.radar;
        ImGui::Checkbox("Ativar##radar", &r.enabled);
        ImGui::SliderFloat("Tamanho", &r.sizePx, 120.0f, 400.0f);
        ImGui::SliderFloat("Alcance (unidades)", &r.rangeUnits, 500.0f, 6000.0f);
        ImGui::Checkbox("Somente inimigos##radar", &r.teamCheck);
    }
    if (ImGui::CollapsingHeader("Status")) {
        ImGui::Text("Cabeca por bone: %s", g.caps().bones ? "sim" : "nao (usando olho)");
        ImGui::Text("Esqueleto: %s", g.caps().skeleton ? "sim" : "nao configurado");
        ImGui::Text("Recoil: %s", g.caps().recoil ? "sim" : "nao configurado");
    }
    ImGui::End();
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
            if (settings.menuOpen) DrawMenu(settings, game, hfov);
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
