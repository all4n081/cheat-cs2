#include "ui/Menu.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "config/Offsets.generated.hpp"
#include "imgui.h"

namespace cs2::ui {
namespace {

// ---- Geometria do painel (pixels) ----
constexpr float kWidth = 760.0f, kHeight = 620.0f;
constexpr float kHeader = 58.0f, kFooter = 34.0f, kSidebar = 172.0f;

// ---- Paleta ----
const ImVec4 kText{0.92f, 0.93f, 0.96f, 1.0f};
const ImVec4 kMuted{0.58f, 0.60f, 0.68f, 1.0f};
const ImVec4 kFaint{0.42f, 0.44f, 0.52f, 1.0f};
const ImVec4 kGood{0.30f, 0.82f, 0.50f, 1.0f};
const ImVec4 kOffState{0.22f, 0.23f, 0.29f, 1.0f};

ImVec4 Alpha(ImVec4 c, float a) { c.w = a; return c; }
ImVec4 Lerp(const ImVec4& a, const ImVec4& b, float t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t};
}
ImVec4 Brighten(const ImVec4& c, float t) { return Lerp(c, {1, 1, 1, c.w}, t); }
ImVec4 AccentOf(const features::UiSettings& u) { return {u.accent[0], u.accent[1], u.accent[2], 1.0f}; }

ImFont* BoldFont() {
    ImVector<ImFont*>& f = ImGui::GetIO().Fonts->Fonts;
    return f.Size > 1 ? f[1] : ImGui::GetFont();  // sem fonte bold carregada, cai na fonte padrao
}

// Empilha cores/estilo so para o painel; o radar e outras janelas ImGui nao sao afetados.
class ThemeScope {
public:
    explicit ThemeScope(const ImVec4& accent) {
        Color(ImGuiCol_WindowBg, {0.060f, 0.065f, 0.085f, 0.985f});
        Color(ImGuiCol_ChildBg, {0.092f, 0.098f, 0.125f, 1.0f});
        Color(ImGuiCol_PopupBg, {0.075f, 0.080f, 0.105f, 0.99f});
        Color(ImGuiCol_Border, {1.0f, 1.0f, 1.0f, 0.075f});
        Color(ImGuiCol_Text, kText);
        Color(ImGuiCol_TextDisabled, kFaint);
        Color(ImGuiCol_FrameBg, {0.125f, 0.133f, 0.170f, 1.0f});
        Color(ImGuiCol_FrameBgHovered, {0.160f, 0.170f, 0.215f, 1.0f});
        Color(ImGuiCol_FrameBgActive, {0.190f, 0.200f, 0.250f, 1.0f});
        Color(ImGuiCol_SliderGrab, accent);
        Color(ImGuiCol_SliderGrabActive, Brighten(accent, 0.25f));
        Color(ImGuiCol_CheckMark, accent);
        Color(ImGuiCol_Header, Alpha(accent, 0.22f));
        Color(ImGuiCol_HeaderHovered, Alpha(accent, 0.34f));
        Color(ImGuiCol_HeaderActive, Alpha(accent, 0.46f));
        Color(ImGuiCol_Button, {0.150f, 0.160f, 0.205f, 1.0f});
        Color(ImGuiCol_ButtonHovered, {0.190f, 0.200f, 0.255f, 1.0f});
        Color(ImGuiCol_ButtonActive, Alpha(accent, 0.55f));
        Color(ImGuiCol_Separator, {1.0f, 1.0f, 1.0f, 0.08f});
        Color(ImGuiCol_ScrollbarBg, {0, 0, 0, 0});
        Color(ImGuiCol_ScrollbarGrab, {1.0f, 1.0f, 1.0f, 0.14f});
        Color(ImGuiCol_ScrollbarGrabHovered, {1.0f, 1.0f, 1.0f, 0.26f});
        Color(ImGuiCol_ScrollbarGrabActive, Alpha(accent, 0.8f));

        Var(ImGuiStyleVar_WindowRounding, 12.0f);
        Var(ImGuiStyleVar_ChildRounding, 10.0f);
        Var(ImGuiStyleVar_FrameRounding, 7.0f);
        Var(ImGuiStyleVar_GrabRounding, 7.0f);
        Var(ImGuiStyleVar_PopupRounding, 8.0f);
        Var(ImGuiStyleVar_ScrollbarRounding, 8.0f);
        Var(ImGuiStyleVar_ScrollbarSize, 6.0f);
        Var(ImGuiStyleVar_GrabMinSize, 14.0f);
        Var(ImGuiStyleVar_WindowBorderSize, 1.0f);
        Var(ImGuiStyleVar_ChildBorderSize, 1.0f);
        Var(ImGuiStyleVar_PopupBorderSize, 1.0f);
        Var(ImGuiStyleVar_WindowPadding, ImVec2{0, 0});
        Var(ImGuiStyleVar_FramePadding, ImVec2{10, 6});
        Var(ImGuiStyleVar_ItemSpacing, ImVec2{10, 9});
    }
    ~ThemeScope() {
        ImGui::PopStyleVar(vars_);
        ImGui::PopStyleColor(colors_);
    }
    ThemeScope(const ThemeScope&) = delete;
    ThemeScope& operator=(const ThemeScope&) = delete;

private:
    void Color(ImGuiCol idx, const ImVec4& c) { ImGui::PushStyleColor(idx, c); ++colors_; }
    void Var(ImGuiStyleVar idx, float v) { ImGui::PushStyleVar(idx, v); ++vars_; }
    void Var(ImGuiStyleVar idx, ImVec2 v) { ImGui::PushStyleVar(idx, v); ++vars_; }
    int colors_ = 0, vars_ = 0;
};

// ---- Layout: colunas e cartoes ----
void SectionTitle(const char* title, const ImVec4& accent) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddText(BoldFont(), 14.5f, p, ImGui::GetColorU32(accent), title);
    ImGui::Dummy({0.0f, 20.0f});
}

void BeginColumn(const char* id, float width) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0, 0});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4{0, 0, 0, 0});
    ImGui::BeginChild(id, {width, 0.0f}, ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
}
void EndColumn() { ImGui::EndChild(); }

void BeginCard(const char* title, const ImVec4& accent, float width = 0.0f) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{16, 14});
    ImGui::BeginChild(title, {width, 0.0f},
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    SectionTitle(title, accent);
}
void EndCard() { ImGui::EndChild(); }

float HalfWidth() { return std::floor((ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f); }

void Hint(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, kFaint);
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

// ---- Widgets ----
const char* LabelEnd(const char* label) {
    const char* p = std::strstr(label, "##");
    return p ? p : label + std::strlen(label);
}

// Interruptor com animacao; o rotulo fica a esquerda e a chave a direita da linha.
bool Toggle(const char* label, bool* v, const ImVec4& accent) {
    ImGui::PushID(label);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float rowH = ImGui::GetFrameHeight(), rowW = ImGui::GetContentRegionAvail().x;
    const bool pressed = ImGui::InvisibleButton("##t", {rowW, rowH});
    if (pressed) *v = !*v;
    const bool hovered = ImGui::IsItemHovered();

    ImGuiStorage* st = ImGui::GetStateStorage();
    const ImGuiID id = ImGui::GetItemID();
    const float target = *v ? 1.0f : 0.0f;
    float t = st->GetFloat(id, target);
    t += (target - t) * std::min(1.0f, ImGui::GetIO().DeltaTime * 16.0f);
    st->SetFloat(id, t);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float trackW = 40.0f, trackH = 22.0f;
    const ImVec2 tp{p.x + rowW - trackW, p.y + (rowH - trackH) * 0.5f};
    ImVec4 track = Lerp(kOffState, accent, t);
    if (hovered) track = Brighten(track, 0.10f);
    dl->AddRectFilled(tp, {tp.x + trackW, tp.y + trackH}, ImGui::GetColorU32(track), trackH * 0.5f);
    const float r = trackH * 0.5f - 3.0f;
    const float kx = tp.x + 3.0f + r + (trackW - 6.0f - 2.0f * r) * t;
    dl->AddCircleFilled({kx, tp.y + trackH * 0.5f}, r, ImGui::GetColorU32(ImVec4{1, 1, 1, 1}), 24);

    const char* end = LabelEnd(label);
    const float th = ImGui::GetTextLineHeight();
    dl->AddText({p.x, p.y + (rowH - th) * 0.5f}, ImGui::GetColorU32(ImGuiCol_Text), label, end);
    ImGui::PopID();
    return pressed;
}

// Interruptor que pode ficar bloqueado por falta de configuracao; o motivo aparece sob a linha e no tooltip.
void ToggleRow(const char* label, bool* v, const ImVec4& accent, const char* blockedReason = nullptr) {
    const bool blocked = blockedReason != nullptr;
    ImGui::BeginDisabled(blocked);
    Toggle(label, v, accent);
    ImGui::EndDisabled();
    if (blocked) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", blockedReason);
        Hint(blockedReason);
    }
}

void ValueHeader(const char* label, const char* value) {
    ImGui::TextColored(kMuted, "%s", label);
    ImGui::SameLine();
    const float w = ImGui::CalcTextSize(value).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - w));
    ImGui::TextUnformatted(value);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4.0f);
}

bool SliderF(const char* label, float* v, float lo, float hi, const char* valueFmt) {
    ImGui::PushID(label);
    char buf[40];
    std::snprintf(buf, sizeof(buf), valueFmt, static_cast<double>(*v));
    ValueHeader(label, buf);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2{10, 3});
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool changed = ImGui::SliderFloat("##s", v, lo, hi, "", ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopStyleVar();
    ImGui::PopID();
    return changed;
}

bool SliderI(const char* label, int* v, int lo, int hi, const char* valueFmt) {
    ImGui::PushID(label);
    char buf[40];
    std::snprintf(buf, sizeof(buf), valueFmt, *v);
    ValueHeader(label, buf);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2{10, 3});
    ImGui::SetNextItemWidth(-FLT_MIN);
    const bool changed = ImGui::SliderInt("##s", v, lo, hi, "", ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopStyleVar();
    ImGui::PopID();
    return changed;
}

void KeyCombo(const char* label, int& vk) {
    struct Key { int vk; const char* name; };
    static constexpr Key kKeys[] = {{VK_LBUTTON, "Mouse1"}, {VK_RBUTTON, "Mouse2"}, {VK_XBUTTON1, "Mouse4"}, {VK_XBUTTON2, "Mouse5"},
                                    {VK_SHIFT, "Shift"},    {VK_MENU, "Alt"},       {VK_CAPITAL, "CapsLock"}};
    const char* cur = nullptr;
    for (const Key& k : kKeys)
        if (k.vk == vk) cur = k.name;
    char fallback[16];
    if (!cur) { std::snprintf(fallback, sizeof(fallback), "VK 0x%02X", static_cast<unsigned>(vk)); cur = fallback; }

    ImGui::PushID(label);
    ImGui::TextColored(kMuted, "%s", label);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4.0f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##k", cur)) {
        for (const Key& k : kKeys)
            if (ImGui::Selectable(k.name, k.vk == vk)) vk = k.vk;
        ImGui::EndCombo();
    }
    ImGui::PopID();
}

void ColorRow(const char* label, float c[4]) {
    ImGui::PushID(label);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kMuted, "%s", label);
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeight()));
    ImGui::ColorEdit4("##c", c, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar);
    ImGui::PopID();
}

void StatusRow(const char* label, bool ok, const char* okText, const char* noText) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float rowH = ImGui::GetTextLineHeight() + 6.0f, rowW = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy({rowW, rowH});
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float cy = p.y + rowH * 0.5f;
    dl->AddCircleFilled({p.x + 5.0f, cy}, 4.0f, ImGui::GetColorU32(ok ? kGood : kOffState), 16);
    const float th = ImGui::GetTextLineHeight();
    dl->AddText({p.x + 18.0f, cy - th * 0.5f}, ImGui::GetColorU32(ImGuiCol_Text), label);
    const char* d = ok ? okText : noText;
    const float dw = ImGui::CalcTextSize(d).x;
    dl->AddText({p.x + rowW - dw, cy - th * 0.5f}, ImGui::GetColorU32(ok ? kGood : kMuted), d);
}

bool TabButton(const char* label, bool selected, bool moduleOn, const ImVec4& accent) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x, h = 38.0f;
    const bool clicked = ImGui::InvisibleButton(label, {w, h});
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (selected || hovered)
        dl->AddRectFilled(p, {p.x + w, p.y + h}, ImGui::GetColorU32(selected ? Alpha(accent, 0.16f) : ImVec4{1, 1, 1, 0.05f}), 8.0f);
    if (selected) dl->AddRectFilled({p.x, p.y + 9.0f}, {p.x + 3.0f, p.y + h - 9.0f}, ImGui::GetColorU32(accent), 2.0f);
    const float th = ImGui::GetTextLineHeight();
    dl->AddText({p.x + 16.0f, p.y + (h - th) * 0.5f}, ImGui::GetColorU32(selected ? kText : kMuted), label);
    if (moduleOn) dl->AddCircleFilled({p.x + w - 14.0f, p.y + h * 0.5f}, 3.5f, ImGui::GetColorU32(selected ? accent : Alpha(accent, 0.75f)), 12);
    return clicked;
}

void PageTitle(const char* title, const char* subtitle) {
    ImGui::PushFont(BoldFont());
    ImGui::TextUnformatted(title);
    ImGui::PopFont();
    ImGui::TextColored(kMuted, "%s", subtitle);
    ImGui::Dummy({0.0f, 2.0f});
}

// ---- Pre-visualizacao ilustrativa do ESP (espelha o layout real de DrawEsp) ----
void EspPreview(const features::EspSettings& e, bool skeletonCap) {
    const float w = ImGui::GetContentRegionAvail().x, h = 150.0f;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy({w, h});
    const ImVec2 q{p.x + w, p.y + h};
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, q, IM_COL32(12, 13, 18, 255), 8.0f);
    dl->PushClipRect(p, q, true);
    for (float x = p.x + 18.0f; x < q.x; x += 24.0f) dl->AddLine({x, p.y}, {x, q.y}, IM_COL32(255, 255, 255, 8));
    for (float y = p.y + 18.0f; y < q.y; y += 24.0f) dl->AddLine({p.x, y}, {q.x, y}, IM_COL32(255, 255, 255, 8));

    const float a = e.enabled ? 1.0f : 0.30f;
    auto mul = [a](ImU32 c) { return (c & 0x00FFFFFF) | (static_cast<ImU32>(static_cast<float>(c >> 24) * a) << 24); };
    const ImU32 col = mul(ImGui::ColorConvertFloat4ToU32({e.colVisible[0], e.colVisible[1], e.colVisible[2], e.colVisible[3]}));
    const ImU32 shadow = mul(IM_COL32(0, 0, 0, 200));
    const ImU32 white = mul(IM_COL32(255, 255, 255, 255));

    const float cx = p.x + w * 0.5f, top = p.y + 26.0f, bot = p.y + h - 30.0f, bh = bot - top, bw = bh * e.boxAspect;
    const ImVec2 A{cx - bw * 0.5f, top}, B{cx + bw * 0.5f, bot};
    const ImVec2 head{cx, top + bh * 0.11f};
    const float hr = bh * 0.07f;

    dl->AddCircleFilled(head, hr, mul(IM_COL32(52, 56, 72, 255)), 20);
    dl->AddRectFilled({cx - bw * 0.26f, top + bh * 0.20f}, {cx + bw * 0.26f, top + bh * 0.58f}, mul(IM_COL32(52, 56, 72, 255)), 6.0f);
    dl->AddRectFilled({cx - bw * 0.24f, top + bh * 0.60f}, {cx - bw * 0.03f, bot - 3.0f}, mul(IM_COL32(44, 48, 62, 255)), 4.0f);
    dl->AddRectFilled({cx + bw * 0.03f, top + bh * 0.60f}, {cx + bw * 0.24f, bot - 3.0f}, mul(IM_COL32(44, 48, 62, 255)), 4.0f);

    if (e.snaplines) dl->AddLine({cx, q.y}, {cx, B.y}, col);
    if (e.skeleton && skeletonCap) {
        const ImVec2 neck{cx, top + bh * 0.20f}, pelvis{cx, top + bh * 0.58f};
        dl->AddLine(head, neck, col, 1.2f);
        dl->AddLine(neck, pelvis, col, 1.2f);
        dl->AddLine(neck, {cx - bw * 0.30f, top + bh * 0.45f}, col, 1.2f);
        dl->AddLine(neck, {cx + bw * 0.30f, top + bh * 0.45f}, col, 1.2f);
        dl->AddLine(pelvis, {cx - bw * 0.14f, bot - 3.0f}, col, 1.2f);
        dl->AddLine(pelvis, {cx + bw * 0.14f, bot - 3.0f}, col, 1.2f);
    }
    if (e.box) {
        dl->AddRect({A.x - 1, A.y - 1}, {B.x + 1, B.y + 1}, shadow);
        dl->AddRect(A, B, col, 0.0f, 0, 1.5f);
    }
    if (e.health) {
        const float f = 0.72f, x = A.x - 5.0f;
        dl->AddRectFilled({x - 1, A.y - 1}, {x + 3, B.y + 1}, shadow);
        dl->AddRectFilled({x, B.y - (B.y - A.y) * f}, {x + 2, B.y},
                          mul(IM_COL32(static_cast<int>(255 * (1 - f)), static_cast<int>(255 * f), 40, 255)));
    }
    if (e.armor) dl->AddRectFilled({A.x, B.y + 3}, {A.x + (B.x - A.x) * 0.6f, B.y + 5}, mul(IM_COL32(80, 160, 255, 255)));
    if (e.name) {
        const char* n = "Jogador";
        const ImVec2 ts = ImGui::CalcTextSize(n);
        dl->AddText({cx - ts.x * 0.5f + 1, A.y - 15.0f}, shadow, n);
        dl->AddText({cx - ts.x * 0.5f, A.y - 16.0f}, white, n);
    }
    if (e.distance) {
        const char* d = "850u";
        const ImVec2 ts = ImGui::CalcTextSize(d);
        dl->AddText({cx - ts.x * 0.5f, B.y + 7.0f}, mul(IM_COL32(255, 255, 255, 220)), d);
    }
    if (e.headDot) dl->AddCircle(head, std::max(2.0f, bw * 0.06f), col, 12, 1.5f);
    const char* cap = "ilustrativo";
    dl->AddText({q.x - ImGui::CalcTextSize(cap).x - 8.0f, q.y - ImGui::GetTextLineHeight() - 5.0f}, IM_COL32(255, 255, 255, 60), cap);
    dl->PopClipRect();
    dl->AddRect(p, q, IM_COL32(255, 255, 255, 18), 8.0f);
}

// ---- Paginas ----
void PageAim(features::AimSettings& a, float& hfov, const game::Game& g, const ImVec4& accent) {
    PageTitle("Mira", "Assistência de mira por cone de FOV, com suavização.");
    const float half = HalfWidth();
    BeginColumn("##l", half);
    BeginCard("Geral", accent);
    Toggle("Ativar aimbot", &a.enabled, accent);
    KeyCombo("Tecla de ativação (segurar)", a.key);
    EndCard();
    BeginCard("Filtros", accent);
    Toggle("Checar time", &a.teamCheck, accent);
    Toggle("Somente visível", &a.visibleOnly, accent);
    Hint("Visibilidade por heurística (m_bSpottedByMask).");
    ToggleRow("Compensar recuo (RCS)", &a.rcs, accent, g.caps().recoil ? nullptr : "Requer aim punch configurado (aba Sistema).");
    EndCard();
    EndColumn();
    ImGui::SameLine();
    BeginColumn("##r", 0.0f);
    BeginCard("Precisão", accent);
    SliderF("FOV (raio do cone)", &a.fovDeg, 0.5f, 30.0f, "%.1f°");
    SliderF("Suavização", &a.smooth, 1.0f, 40.0f, "%.1f");
    Hint("1 = trava instantânea; N = percorre 1/N do delta por frame.");
    EndCard();
    BeginCard("Círculo de FOV", accent);
    Toggle("Desenhar círculo", &a.drawFov, accent);
    SliderF("FOV horizontal do jogo", &hfov, 60.0f, 130.0f, "%.0f°");
    Hint("Valor assumido, só afeta o tamanho do círculo. Ajuste para o FOV real do jogo.");
    EndCard();
    EndColumn();
}

void PageTrigger(features::TriggerSettings& t, const ImVec4& accent) {
    PageTitle("Gatilho", "Dispara automaticamente quando a mira está sobre um alvo.");
    const float half = HalfWidth();
    BeginColumn("##l", half);
    BeginCard("Geral", accent);
    Toggle("Ativar triggerbot", &t.enabled, accent);
    KeyCombo("Tecla de ativação (segurar)", t.key);
    Toggle("Checar time", &t.teamCheck, accent);
    EndCard();
    EndColumn();
    ImGui::SameLine();
    BeginColumn("##r", 0.0f);
    BeginCard("Temporização", accent);
    SliderI("Atraso até o disparo", &t.delayMs, 0, 300, "%d ms");
    SliderI("Duração do clique", &t.holdMs, 10, 120, "%d ms");
    EndCard();
    EndColumn();
}

void PageVisual(features::EspSettings& e, const game::Game& g, const ImVec4& accent) {
    PageTitle("Visual", "ESP sobre jogadores, desenhado no overlay.");
    const float half = HalfWidth();
    BeginColumn("##l", half);
    BeginCard("Elementos", accent);
    Toggle("Caixa", &e.box, accent);
    Toggle("Nome", &e.name, accent);
    Toggle("Vida", &e.health, accent);
    Toggle("Colete", &e.armor, accent);
    Toggle("Distância", &e.distance, accent);
    Toggle("Snaplines", &e.snaplines, accent);
    Toggle("Ponto na cabeça", &e.headDot, accent);
    ToggleRow("Esqueleto", &e.skeleton, accent, g.caps().skeleton ? nullptr : "Requer bones configurados (aba Sistema).");
    EndCard();
    EndColumn();
    ImGui::SameLine();
    BeginColumn("##r", 0.0f);
    BeginCard("Geral", accent);
    Toggle("Ativar ESP", &e.enabled, accent);
    Toggle("Somente inimigos", &e.teamCheck, accent);
    ImGui::Separator();
    ColorRow("Cor visível", e.colVisible);
    ColorRow("Cor oculto", e.colHidden);
    EndCard();
    BeginCard("Pré-visualização", accent);
    EspPreview(e, g.caps().skeleton);
    EndCard();
    EndColumn();
}

void PageRadar(features::RadarSettings& r, const ImVec4& accent) {
    PageTitle("Radar", "Mapa 2D com os jogadores ao redor.");
    const float half = HalfWidth();
    BeginColumn("##l", half);
    BeginCard("Geral", accent);
    Toggle("Ativar radar", &r.enabled, accent);
    Toggle("Somente inimigos", &r.teamCheck, accent);
    Hint("Com o painel aberto, arraste o radar para reposicioná-lo.");
    EndCard();
    EndColumn();
    ImGui::SameLine();
    BeginColumn("##r", 0.0f);
    BeginCard("Dimensões", accent);
    SliderF("Tamanho", &r.sizePx, 120.0f, 400.0f, "%.0f px");
    SliderF("Alcance", &r.rangeUnits, 500.0f, 6000.0f, "%.0f u");
    Hint("Alcance em unidades do jogo.");
    EndCard();
    EndColumn();
}

void PageSystem(features::UiSettings& ui, const game::Game& g, const ImVec4& accent) {
    PageTitle("Sistema", "Aparência, capacidades detectadas e atalhos.");
    const float half = HalfWidth();
    BeginColumn("##l", half);
    BeginCard("Tema", accent);
    ImGui::TextColored(kMuted, "Cor de destaque");
    static const ImVec4 kPresets[] = {{0.36f, 0.56f, 1.00f, 1.0f}, {0.62f, 0.45f, 1.00f, 1.0f}, {0.30f, 0.80f, 0.50f, 1.0f},
                                      {1.00f, 0.38f, 0.38f, 1.0f}, {1.00f, 0.62f, 0.25f, 1.0f}, {1.00f, 0.45f, 0.75f, 1.0f}};
    for (int i = 0; i < IM_ARRAYSIZE(kPresets); ++i) {
        ImGui::PushID(i);
        if (i) ImGui::SameLine();
        if (ImGui::ColorButton("##p", kPresets[i], ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoBorder, {26, 26})) {
            ui.accent[0] = kPresets[i].x; ui.accent[1] = kPresets[i].y; ui.accent[2] = kPresets[i].z; ui.accent[3] = 1.0f;
        }
        const bool selected = std::fabs(ui.accent[0] - kPresets[i].x) < 0.002f && std::fabs(ui.accent[1] - kPresets[i].y) < 0.002f &&
                              std::fabs(ui.accent[2] - kPresets[i].z) < 0.002f;
        if (selected) {
            const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRect({mn.x - 3, mn.y - 3}, {mx.x + 3, mx.y + 3}, ImGui::GetColorU32(kText), 9.0f, 0, 1.5f);
        }
        ImGui::PopID();
    }
    ImGui::Dummy({0.0f, 2.0f});
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kMuted, "Personalizada");
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeight()));
    ImGui::ColorEdit3("##custom", ui.accent, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    EndCard();
    BeginCard("Atalhos", accent);
    ImGui::TextColored(accent, "INSERT");
    ImGui::SameLine(88.0f);
    ImGui::TextColored(kMuted, "Abrir / fechar o painel");
    ImGui::TextColored(accent, "END");
    ImGui::SameLine(88.0f);
    ImGui::TextColored(kMuted, "Encerrar o programa");
    EndCard();
    EndColumn();
    ImGui::SameLine();
    BeginColumn("##r", 0.0f);
    BeginCard("Capacidades", accent);
    StatusRow("Cabeça por bone", g.caps().bones, "ativo", "usando o olho");
    StatusRow("Esqueleto", g.caps().skeleton, "ativo", "não configurado");
    StatusRow("Recoil (aim punch)", g.caps().recoil, "ativo", "não configurado");
    Hint("Bones e aim punch não vêm no dump; são configurados em cs2_overrides.ini (receitas no README).");
    EndCard();
    BeginCard("Offsets", accent);
    ImGui::TextColored(kMuted, "Build do dump");
    ImGui::SameLine();
    char b[16];
    std::snprintf(b, sizeof(b), "%d", offsets::kDumpBuildNumber);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(b).x));
    ImGui::TextUnformatted(b);
    Hint("Verificada contra o engine2.dll do jogo na inicialização.");
    EndCard();
    EndColumn();
}

// ---- Cabecalho e rodape (desenhados no draw list da janela principal) ----
void DrawHeader(ImVec2 wp, float ww, const ImVec4& accent) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(wp, {wp.x + ww, wp.y + kHeader}, IM_COL32(21, 23, 30, 255), 12.0f, ImDrawFlags_RoundCornersTop);
    const ImU32 acc = ImGui::GetColorU32(accent), accClear = ImGui::GetColorU32(Alpha(accent, 0.0f));
    dl->AddRectFilledMultiColor({wp.x, wp.y + kHeader - 2.0f}, {wp.x + ww, wp.y + kHeader}, acc, accClear, accClear, acc);

    const ImVec2 lp{wp.x + 18.0f, wp.y + 14.0f};
    dl->AddRectFilled(lp, {lp.x + 30.0f, lp.y + 30.0f}, acc, 8.0f);
    ImFont* bold = BoldFont();
    const ImVec2 ks = bold->CalcTextSizeA(18.0f, FLT_MAX, 0.0f, "K");
    dl->AddText(bold, 18.0f, {lp.x + (30.0f - ks.x) * 0.5f, lp.y + (30.0f - ks.y) * 0.5f}, IM_COL32(10, 12, 18, 255), "K");
    dl->AddText(bold, 19.0f, {wp.x + 58.0f, wp.y + 11.0f}, ImGui::GetColorU32(kText), "KS NEXUS");
    dl->AddText(ImGui::GetFont(), 13.0f, {wp.x + 59.0f, wp.y + 33.0f}, ImGui::GetColorU32(kMuted), "CS2 · externo");

    const char* hint = "INSERT  painel     END  sair";
    const ImVec2 hs = ImGui::GetFont()->CalcTextSizeA(13.0f, FLT_MAX, 0.0f, hint);
    dl->AddText(ImGui::GetFont(), 13.0f, {wp.x + ww - hs.x - 20.0f, wp.y + (kHeader - hs.y) * 0.5f}, ImGui::GetColorU32(kFaint), hint);
}

void DrawFooter(ImVec2 wp, float ww, float wh, const game::Game& g) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float y = wp.y + wh - kFooter;
    dl->AddRectFilled({wp.x, y}, {wp.x + ww, wp.y + wh}, IM_COL32(21, 23, 30, 255), 12.0f, ImDrawFlags_RoundCornersBottom);
    dl->AddLine({wp.x, y}, {wp.x + ww, y}, IM_COL32(255, 255, 255, 16));

    float x = wp.x + 18.0f;
    const float th = ImGui::GetTextLineHeight(), cy = y + kFooter * 0.5f;
    auto chip = [&](const char* label, bool ok) {
        dl->AddCircleFilled({x + 4.0f, cy}, 3.5f, ImGui::GetColorU32(ok ? kGood : kOffState), 12);
        dl->AddText({x + 14.0f, cy - th * 0.5f}, ImGui::GetColorU32(ok ? kMuted : kFaint), label);
        x += 14.0f + ImGui::CalcTextSize(label).x + 20.0f;
    };
    chip("Bones", g.caps().bones);
    chip("Esqueleto", g.caps().skeleton);
    chip("Recoil", g.caps().recoil);

    char info[48];
    std::snprintf(info, sizeof(info), "build %d  ·  %.0f FPS", offsets::kDumpBuildNumber, static_cast<double>(ImGui::GetIO().Framerate));
    dl->AddText({wp.x + ww - ImGui::CalcTextSize(info).x - 18.0f, cy - th * 0.5f}, ImGui::GetColorU32(kFaint), info);
}

}  // namespace

void DrawMenu(features::Settings& s, const game::Game& g, float& hfov) {
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec4 accent = AccentOf(s.ui);
    ThemeScope theme(accent);

    const ImVec2 size{std::max(480.0f, std::min(kWidth, io.DisplaySize.x - 24.0f)), std::max(340.0f, std::min(kHeight, io.DisplaySize.y - 24.0f))};
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGui::SetNextWindowPos({60.0f, 60.0f}, ImGuiCond_FirstUseEver);
    constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                                        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings;
    if (!ImGui::Begin("##ksnexus_panel", nullptr, kFlags)) { ImGui::End(); return; }

    const ImVec2 wp = ImGui::GetWindowPos();
    const float ww = size.x, wh = size.y, bodyH = wh - kHeader - kFooter;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    DrawHeader(wp, ww, accent);
    dl->AddRectFilled({wp.x, wp.y + kHeader}, {wp.x + kSidebar, wp.y + wh - kFooter}, IM_COL32(15, 16, 22, 255));
    dl->AddLine({wp.x + kSidebar, wp.y + kHeader}, {wp.x + kSidebar, wp.y + wh - kFooter}, IM_COL32(255, 255, 255, 14));
    DrawFooter(wp, ww, wh, g);

    static int tab = 0;
    struct Tab { const char* name; bool on; };
    const Tab tabs[] = {{"Mira", s.aim.enabled}, {"Gatilho", s.trigger.enabled}, {"Visual", s.esp.enabled}, {"Radar", s.radar.enabled}, {"Sistema", false}};

    // Barra lateral
    ImGui::SetCursorPos({0.0f, kHeader});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{10, 14});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4{0, 0, 0, 0});
    ImGui::BeginChild("##sidebar", {kSidebar, bodyH}, ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{0, 4});
    ImGui::TextColored(kFaint, "MÓDULOS");
    ImGui::Dummy({0.0f, 2.0f});
    for (int i = 0; i < IM_ARRAYSIZE(tabs); ++i) {
        if (i == IM_ARRAYSIZE(tabs) - 1) ImGui::Dummy({0.0f, 10.0f});
        if (TabButton(tabs[i].name, tab == i, tabs[i].on, accent)) tab = i;
    }
    ImGui::PopStyleVar();
    ImGui::EndChild();

    // Conteudo
    ImGui::SetCursorPos({kSidebar, kHeader});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{22, 18});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4{0, 0, 0, 0});
    ImGui::BeginChild("##content", {ww - kSidebar, bodyH}, ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_None);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::PushID(tab);
    switch (tab) {
        case 0: PageAim(s.aim, hfov, g, accent); break;
        case 1: PageTrigger(s.trigger, accent); break;
        case 2: PageVisual(s.esp, g, accent); break;
        case 3: PageRadar(s.radar, accent); break;
        default: PageSystem(s.ui, g, accent); break;
    }
    ImGui::PopID();
    ImGui::EndChild();

    ImGui::End();
}

}  // namespace cs2::ui
