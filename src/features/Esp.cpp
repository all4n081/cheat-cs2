#include "features/Esp.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "features/Aim.hpp"

namespace cs2::features {
namespace {

ImU32 Col(const float c[4]) { return ImGui::ColorConvertFloat4ToU32({c[0], c[1], c[2], c[3]}); }

bool Project(const game::Snapshot& s, const math::Vec3& p, ImVec2 vp, ImVec2& out) {
    math::Vec2 o{};
    if (!math::WorldToScreen(s.viewMatrix, p, vp.x, vp.y, o)) return false;
    out = {o.x, o.y};
    return true;
}

}  // namespace

void DrawEsp(const game::Snapshot& snap, const EspSettings& cfg, ImVec2 vp, std::uintptr_t aimTarget) {
    if (!cfg.enabled || !snap.valid) return;
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    for (const auto& p : snap.others) {
        if (cfg.teamCheck && !IsEnemy(snap.local, p, true)) continue;
        const ImU32 col = Col(p.visible ? cfg.colVisible : cfg.colHidden);
        const ImU32 shadow = IM_COL32(0, 0, 0, 200);

        ImVec2 feet{}, top{};
        if (!Project(snap, p.origin, vp, feet) || !Project(snap, p.eye + math::Vec3{0, 0, cfg.boxPadUnits}, vp, top)) continue;
        const float h = feet.y - top.y;
        if (!(h > 2.0f) || h > vp.y * 4.0f) continue;
        const float w = h * cfg.boxAspect;
        const ImVec2 a{top.x - w * 0.5f, top.y}, b{top.x + w * 0.5f, feet.y};

        if (cfg.box) {
            dl->AddRect({a.x - 1, a.y - 1}, {b.x + 1, b.y + 1}, shadow);
            dl->AddRect(a, b, p.pawn == aimTarget ? IM_COL32(255, 255, 0, 255) : col, 0.0f, 0, 1.5f);
        }
        if (cfg.health) {
            const float f = std::clamp(p.health / 100.0f, 0.0f, 1.0f);
            const float x = a.x - 5.0f;
            dl->AddRectFilled({x - 1, a.y - 1}, {x + 3, b.y + 1}, shadow);
            dl->AddRectFilled({x, b.y - (b.y - a.y) * f}, {x + 2, b.y}, IM_COL32(int(255 * (1 - f)), int(255 * f), 40, 255));
        }
        if (cfg.armor && p.armor > 0) {
            const float f = std::clamp(p.armor / 100.0f, 0.0f, 1.0f);
            dl->AddRectFilled({a.x, b.y + 3}, {a.x + (b.x - a.x) * f, b.y + 5}, IM_COL32(80, 160, 255, 255));
        }
        float ty = a.y - 14.0f;
        if (cfg.name && !p.name.empty()) {
            const ImVec2 ts = ImGui::CalcTextSize(p.name.c_str());
            const ImVec2 pos{top.x - ts.x * 0.5f, ty};
            dl->AddText({pos.x + 1, pos.y + 1}, shadow, p.name.c_str());
            dl->AddText(pos, IM_COL32(255, 255, 255, 255), p.name.c_str());
        }
        if (cfg.distance) {
            char buf[24];
            // 1 unidade do jogo != metro; mostrada em unidades do jogo (nao inventamos conversao).
            std::snprintf(buf, sizeof(buf), "%.0fu", math::Length(p.origin - snap.local.origin));
            const ImVec2 ts = ImGui::CalcTextSize(buf);
            dl->AddText({top.x - ts.x * 0.5f, b.y + 7}, IM_COL32(255, 255, 255, 220), buf);
        }
        if (cfg.snaplines) dl->AddLine({vp.x * 0.5f, vp.y}, {top.x, b.y}, col);
        if (cfg.skeleton) {
            for (std::size_t i = 0; i < p.skeletonA.size(); ++i) {
                ImVec2 sa{}, sb{};
                if (Project(snap, p.skeletonA[i], vp, sa) && Project(snap, p.skeletonB[i], vp, sb)) dl->AddLine(sa, sb, col, 1.2f);
            }
        }
        if (cfg.headDot) {
            ImVec2 hs{};
            if (Project(snap, p.head, vp, hs)) dl->AddCircle(hs, std::max(2.0f, w * 0.06f), col, 12, 1.5f);
        }
    }
}

void DrawRadar(const game::Snapshot& snap, const RadarSettings& cfg) {
    if (!cfg.enabled || !snap.valid) return;
    ImGui::SetNextWindowSize({cfg.sizePx, cfg.sizePx}, ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    if (ImGui::Begin("##radar", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing)) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 o = ImGui::GetWindowPos();
        const ImVec2 c{o.x + cfg.sizePx * 0.5f, o.y + cfg.sizePx * 0.5f};
        dl->AddLine({o.x, c.y}, {o.x + cfg.sizePx, c.y}, IM_COL32(255, 255, 255, 40));
        dl->AddLine({c.x, o.y}, {c.x, o.y + cfg.sizePx}, IM_COL32(255, 255, 255, 40));
        dl->AddCircleFilled(c, 3.0f, IM_COL32(255, 255, 255, 255));
        // yaw anti-horario a partir de +X. forward=(cos,sin); right=(sin,-cos). Em tela, frente = cima.
        const float yaw = snap.viewAngles.yaw * math::kDegToRad;
        const float fx = std::cos(yaw), fy = std::sin(yaw), rx = std::sin(yaw), ry = -std::cos(yaw);
        const float scale = (cfg.sizePx * 0.5f) / cfg.rangeUnits;
        for (const auto& p : snap.others) {
            if (cfg.teamCheck && !IsEnemy(snap.local, p, true)) continue;
            const float dx = p.origin.x - snap.local.origin.x, dy = p.origin.y - snap.local.origin.y;
            ImVec2 pt{c.x + (dx * rx + dy * ry) * scale, c.y - (dx * fx + dy * fy) * scale};
            pt.x = std::clamp(pt.x, o.x + 4, o.x + cfg.sizePx - 4);
            pt.y = std::clamp(pt.y, o.y + 4, o.y + cfg.sizePx - 4);
            dl->AddCircleFilled(pt, 4.0f, p.visible ? IM_COL32(60, 255, 60, 255) : IM_COL32(255, 70, 70, 255));
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

// Circulo de FOV aproximado: raio em pixels = tan(fov)/tan(hfov/2) * (largura/2). hfov e suposicao do usuario (menu).
void DrawFovCircle(const game::Snapshot& snap, const AimSettings& cfg, ImVec2 vp, float horizontalFovDeg) {
    if (!cfg.enabled || !cfg.drawFov || !snap.valid) return;
    const float r = std::tan(cfg.fovDeg * math::kDegToRad) / std::tan(horizontalFovDeg * 0.5f * math::kDegToRad) * vp.x * 0.5f;
    ImGui::GetBackgroundDrawList()->AddCircle({vp.x * 0.5f, vp.y * 0.5f}, r, IM_COL32(255, 255, 255, 90), 64);
}

}  // namespace cs2::features
