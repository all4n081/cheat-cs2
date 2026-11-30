#pragma once
#include "features/Settings.hpp"
#include "game/Game.hpp"

namespace cs2::ui {

// Painel principal (janela ImGui propria, tema aplicado so dentro dela). Chamar entre NewFrame e Render.
// hfov = FOV horizontal assumido para o circulo de FOV do aimbot (editado pelo painel).
void DrawMenu(features::Settings& settings, const game::Game& game, float& hfov);

}  // namespace cs2::ui
