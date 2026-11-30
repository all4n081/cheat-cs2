#pragma once
#include "features/Settings.hpp"
#include "game/Game.hpp"
#include "imgui.h"

namespace cs2::features {

// Desenha no draw list de fundo do ImGui. viewport = tamanho do client do jogo em pixels.
void DrawEsp(const game::Snapshot& snap, const EspSettings& cfg, ImVec2 viewport, std::uintptr_t aimTarget);
void DrawRadar(const game::Snapshot& snap, const RadarSettings& cfg);
void DrawFovCircle(const game::Snapshot& snap, const AimSettings& cfg, ImVec2 viewport, float horizontalFovDeg);

}  // namespace cs2::features
