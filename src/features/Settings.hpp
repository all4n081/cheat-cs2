#pragma once
#include <windows.h>

namespace cs2::features {

struct AimSettings {
    bool enabled = false;
    int key = VK_XBUTTON1;     // tecla de ativacao (segurar)
    float fovDeg = 5.0f;       // raio angular do cone de busca, em graus
    float smooth = 8.0f;       // 1 = trava instantanea; N = percorre 1/N do delta por frame
    bool teamCheck = true;     // desligue em modos free-for-all
    bool visibleOnly = true;   // usa spottedByMask (heuristica)
    bool rcs = false;          // so tem efeito com aim punch configurado (caps.recoil)
    bool drawFov = true;
};

struct TriggerSettings {
    bool enabled = false;
    int key = VK_XBUTTON2;
    int delayMs = 30;          // espera entre mira no alvo e o disparo
    int holdMs = 40;           // tempo do clique pressionado
    bool teamCheck = true;
};

struct EspSettings {
    bool enabled = true;
    bool box = true;
    bool name = true;
    bool health = true;
    bool armor = true;
    bool distance = true;
    bool snaplines = false;
    bool skeleton = true;      // so desenha se bones/skeleton configurados
    bool headDot = true;
    bool teamCheck = true;     // true = so inimigos
    float boxPadUnits = 8.0f;  // folga acima do olho (unidades do jogo), cosmetica
    float boxAspect = 0.5f;    // largura/altura da caixa, cosmetica
    float colVisible[4] = {0.2f, 1.0f, 0.2f, 1.0f};
    float colHidden[4] = {1.0f, 0.25f, 0.25f, 1.0f};
};

struct RadarSettings {
    bool enabled = true;
    float sizePx = 220.0f;
    float rangeUnits = 2500.0f;  // alcance do radar em unidades do jogo
    bool teamCheck = true;
};

struct UiSettings {
    float accent[4] = {0.36f, 0.56f, 1.0f, 1.0f};  // cor de destaque do painel
};

struct Settings {
    AimSettings aim;
    TriggerSettings trigger;
    EspSettings esp;
    RadarSettings radar;
    UiSettings ui;
    bool menuOpen = true;
};

}  // namespace cs2::features
