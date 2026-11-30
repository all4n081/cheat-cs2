#include "game/Game.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace cs2::game {
namespace {
namespace off = cs2::offsets;
using config::kStruct;

constexpr float kMaxReach = 400.0f;  // bone da cabeca mais longe que isso do pawn e lixo
}  // namespace

Game::Game(mem::Process proc, mem::Module client, mem::Module engine, config::Overrides ov)
    : proc_(std::move(proc)), client_(client), engine_(engine), ov_(std::move(ov)) {
    caps_.bones = ov_.boneArrayInModelState && ov_.boneStride && ov_.headBoneIndex;
    caps_.skeleton = caps_.bones && !ov_.skeletonPairs.empty();
    caps_.recoil = ov_.aimPunchInPawn && ov_.aimPunchScale;
}

std::string Game::ValidateImage() const {
    const std::uint32_t clientRvas[] = {off::rva::client_dwEntityList, off::rva::client_dwLocalPlayerController,
                                        off::rva::client_dwLocalPlayerPawn, off::rva::client_dwViewMatrix,
                                        off::rva::client_dwViewAngles};
    for (auto r : clientRvas)
        if (r + 8ull > client_.size) return "RVA do client.dll fora da imagem (client.dll size=" + std::to_string(client_.size) + ")";
    if (off::rva::engine2_dwBuildNumber + 4ull > engine_.size) return "RVA do engine2.dll fora da imagem";
    std::int32_t build = 0;
    if (!proc_.Read(engine_.base + off::rva::engine2_dwBuildNumber, build)) return "falha lendo build do engine2.dll";
    if (build != off::kDumpBuildNumber)
        return "build do jogo=" + std::to_string(build) + " diferente do dump=" + std::to_string(off::kDumpBuildNumber) +
               " - regenere os offsets (tools/gen_offsets.py)";
    return {};
}

std::uintptr_t Game::EntityByIndex(std::uint32_t index) const {
    if (!mem::PlausiblePtr(entitySystem_)) return 0;
    std::uintptr_t chunk = 0;
    const std::uintptr_t chunkSlot =
        entitySystem_ + kStruct.entityListChunkTableOff + 8ull * (index >> kStruct.entityListChunkShift);
    if (!proc_.Read(chunkSlot, chunk) || !mem::PlausiblePtr(chunk)) return 0;
    std::uintptr_t ent = 0;
    const std::uint32_t inChunk = index & ((1u << kStruct.entityListChunkShift) - 1);
    if (!proc_.Read(chunk + static_cast<std::uintptr_t>(kStruct.entityIdentityStride) * inChunk, ent) || !mem::PlausiblePtr(ent))
        return 0;
    return ent;
}

bool Game::ReadHealthAlive(std::uintptr_t pawn, int& health) const {
    std::int32_t h = 0;
    if (!mem::PlausiblePtr(pawn) || !proc_.Read(pawn + off::field::C_BaseEntity_m_iHealth, h)) return false;
    health = h;
    return h > 0 && h <= 1000;
}

bool Game::ReadPlayer(std::uintptr_t pawn, std::uintptr_t controller, int controllerIndex, Player& p, bool wantName) const {
    std::int32_t health = 0, armor = 0;
    std::uint8_t team = 0, scoped = 0;
    math::Vec3 origin{}, viewOff{};
    std::uint32_t mask = 0;
    if (!proc_.Read(pawn + off::field::C_BaseEntity_m_iHealth, health) ||
        !proc_.Read(pawn + off::field::C_BaseEntity_m_iTeamNum, team) ||
        !proc_.Read(pawn + off::field::C_BasePlayerPawn_m_vOldOrigin, origin) ||
        !proc_.Read(pawn + off::field::C_BaseModelEntity_m_vecViewOffset, viewOff))
        return false;
    if (health <= 0 || health > 1000 || !math::IsFinite(origin) || !math::IsFinite(viewOff)) return false;
    if (std::fabs(origin.x) > 1e5f || std::fabs(origin.y) > 1e5f || std::fabs(origin.z) > 1e5f) return false;
    proc_.Read(pawn + off::field::C_CSPlayerPawn_m_ArmorValue, armor);
    proc_.Read(pawn + off::field::C_CSPlayerPawn_m_bIsScoped, scoped);
    proc_.Read(pawn + off::field::C_CSPlayerPawn_m_entitySpottedState + off::field::EntitySpottedState_t_m_bSpottedByMask, mask);

    p = Player{};
    p.pawn = pawn;
    p.controllerIndex = controllerIndex;
    p.team = team;
    p.health = health;
    p.armor = armor;
    p.scoped = scoped != 0;
    p.spottedMask = mask;
    p.origin = origin;
    p.eye = origin + viewOff;
    p.head = p.eye;
    if (wantName) proc_.ReadCString(controller + off::field::CBasePlayerController_m_iszPlayerName, p.name, kStruct.playerNameMax);

    if (caps_.bones) {
        std::uintptr_t sceneNode = 0, bones = 0;
        const std::uint32_t stride = *ov_.boneStride;
        int maxIdx = *ov_.headBoneIndex;
        if (caps_.skeleton) for (auto [a, b] : ov_.skeletonPairs) maxIdx = std::max({maxIdx, a, b});
        if (maxIdx >= 0 && maxIdx < 512 && stride >= sizeof(math::Vec3) && stride <= 256 &&
            proc_.Read(pawn + off::field::C_BaseEntity_m_pGameSceneNode, sceneNode) && mem::PlausiblePtr(sceneNode) &&
            proc_.Read(sceneNode + off::field::CSkeletonInstance_m_modelState + *ov_.boneArrayInModelState, bones) &&
            mem::PlausiblePtr(bones)) {
            std::vector<unsigned char> buf(static_cast<std::size_t>(maxIdx + 1) * stride);
            if (proc_.ReadBytes(bones, buf.data(), buf.size())) {
                auto at = [&](int i, math::Vec3& v) {
                    std::memcpy(&v, buf.data() + static_cast<std::size_t>(i) * stride, sizeof(v));
                    return math::IsFinite(v) && math::Length(v - origin) < kMaxReach;
                };
                math::Vec3 h{};
                if (at(*ov_.headBoneIndex, h)) { p.head = h; p.headFromBone = true; }
                if (caps_.skeleton)
                    for (auto [a, b] : ov_.skeletonPairs) {
                        math::Vec3 va{}, vb{};
                        if (at(a, va) && at(b, vb)) { p.skeletonA.push_back(va); p.skeletonB.push_back(vb); }
                    }
            }
        }
    }
    return true;
}

bool Game::Update(Snapshot& out) {
    out.valid = false;
    out.others.clear();
    ++frame_;
    out.frame = frame_;

    std::uintptr_t localPawn = 0, localCtrl = 0;
    if (!proc_.Read(client_.base + off::rva::client_dwEntityList, entitySystem_) || !mem::PlausiblePtr(entitySystem_)) return false;
    if (!proc_.Read(client_.base + off::rva::client_dwLocalPlayerPawn, localPawn) || !mem::PlausiblePtr(localPawn)) return false;
    if (!proc_.Read(client_.base + off::rva::client_dwLocalPlayerController, localCtrl) || !mem::PlausiblePtr(localCtrl)) return false;
    if (!proc_.Read(client_.base + off::rva::client_dwViewMatrix, out.viewMatrix)) return false;
    out.viewAnglesAddr = client_.base + off::rva::client_dwViewAngles;
    if (!proc_.Read(out.viewAnglesAddr, out.viewAngles) || !math::IsFinite(out.viewAngles)) return false;
    for (auto& row : out.viewMatrix.m) for (float f : row) if (!std::isfinite(f)) return false;

    bool haveLocal = false;
    for (int i = 1; i <= kStruct.maxControllers; ++i) {
        const std::uintptr_t ctrl = EntityByIndex(static_cast<std::uint32_t>(i));
        if (!ctrl) continue;
        std::uint32_t handle = 0;
        if (!proc_.Read(ctrl + off::field::CCSPlayerController_m_hPlayerPawn, handle) || handle == 0xFFFFFFFFu) continue;
        const std::uintptr_t pawn = EntityByIndex(handle & kStruct.entityIndexMask);
        if (!pawn) continue;
        Player p;
        const bool isLocal = (ctrl == localCtrl);
        if (!ReadPlayer(pawn, ctrl, i, p, !isLocal)) {
            if (isLocal) { out.local = Player{}; out.local.pawn = localPawn; out.localControllerIndex = i; }
            continue;
        }
        if (isLocal) {
            if (pawn != localPawn) return false;  // inconsistencia: entity system nao bate com dwLocalPlayerPawn
            out.local = p;
            out.localControllerIndex = i;
            haveLocal = true;
        } else {
            out.others.push_back(std::move(p));
        }
    }
    if (!haveLocal) return false;

    const int bit = out.localControllerIndex - 1 - static_cast<int>(ov_.localControllerIndexBias.value_or(0));
    for (auto& p : out.others) p.visible = bit >= 0 && bit < 32 && ((p.spottedMask >> bit) & 1u);

    std::int32_t shots = 0;
    proc_.Read(localPawn + off::field::C_CSPlayerPawn_m_iShotsFired, shots);
    out.shotsFired = shots;
    out.aimPunch = {};
    if (caps_.recoil) {
        math::Angles punch{};
        if (proc_.Read(localPawn + *ov_.aimPunchInPawn, punch) && math::IsFinite(punch) && std::fabs(punch.pitch) < 90 &&
            std::fabs(punch.yaw) < 90)
            out.aimPunch = punch;
    }
    out.crosshairPawn = 0;
    std::uint32_t idEnt = 0;
    if (proc_.Read(localPawn + off::field::C_CSPlayerPawn_m_iIDEntIndex, idEnt) && idEnt != 0 && idEnt != 0xFFFFFFFFu)
        out.crosshairPawn = EntityByIndex(idEnt & kStruct.entityIndexMask);
    out.valid = true;
    return true;
}

std::string Game::SelfTest() {
    std::uintptr_t localPawn = 0, localCtrl = 0;
    if (!proc_.Read(client_.base + off::rva::client_dwEntityList, entitySystem_) || !mem::PlausiblePtr(entitySystem_))
        return "dwEntityList nao aponta para um ponteiro plausivel (entre em uma partida/mapa e tente de novo)";
    if (!proc_.Read(client_.base + off::rva::client_dwLocalPlayerPawn, localPawn) || !mem::PlausiblePtr(localPawn))
        return "dwLocalPlayerPawn nulo/implausivel (voce esta em partida?)";
    if (!proc_.Read(client_.base + off::rva::client_dwLocalPlayerController, localCtrl) || !mem::PlausiblePtr(localCtrl))
        return "dwLocalPlayerController nulo/implausivel";
    for (int i = 1; i <= kStruct.maxControllers; ++i) {
        if (EntityByIndex(static_cast<std::uint32_t>(i)) != localCtrl) continue;
        std::uint32_t handle = 0;
        if (!proc_.Read(localCtrl + off::field::CCSPlayerController_m_hPlayerPawn, handle)) return "falha lendo m_hPlayerPawn";
        if (EntityByIndex(handle & kStruct.entityIndexMask) != localPawn)
            return "handle do pawn resolveu para outro endereco: constantes do entity system (mask/stride) nao batem nesta build";
        std::int32_t health = 0;
        if (!proc_.Read(localPawn + off::field::C_BaseEntity_m_iHealth, health) || health < 0 || health > 1000)
            return "m_iHealth implausivel (" + std::to_string(health) + ")";
        return {};
    }
    return "controller local nao encontrado nos indices 1.." + std::to_string(kStruct.maxControllers) +
           ": constantes do entity system (chunk shift/offset/stride) nao batem nesta build";
}

}  // namespace cs2::game
