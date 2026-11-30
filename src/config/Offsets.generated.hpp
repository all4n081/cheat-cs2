// GERADO por tools/gen_offsets.py - nao editar a mao.
// Origem: a2x/cs2-dumper, build_number=14201, timestamp=2026-11-24T17:33:37.700932400+00:00
// Status: valores de TERCEIROS. Nao foram medidos por mim em processo vivo; o programa valida build e limites no startup.
// Globais = RVA relativo a base do modulo. Campos = offset dentro da classe (schema).
#pragma once
#include <cstdint>
namespace cs2::offsets {
inline constexpr int kDumpBuildNumber = 14201;
namespace rva {
inline constexpr std::uint32_t client_dwEntityList = 40977840;  // client.dll
inline constexpr std::uint32_t client_dwLocalPlayerController = 39019264;  // client.dll
inline constexpr std::uint32_t client_dwLocalPlayerPawn = 39185080;  // client.dll
inline constexpr std::uint32_t client_dwViewMatrix = 39207888;  // client.dll
inline constexpr std::uint32_t client_dwViewAngles = 39275496;  // client.dll
inline constexpr std::uint32_t engine2_dwBuildNumber = 7023900;  // engine2.dll
}  // namespace rva
namespace field {
inline constexpr std::uint32_t CBasePlayerController_m_iszPlayerName = 1788;
inline constexpr std::uint32_t CCSPlayerController_m_hPlayerPawn = 2348;
inline constexpr std::uint32_t CCSPlayerController_m_bPawnIsAlive = 2356;
inline constexpr std::uint32_t C_BaseEntity_m_iHealth = 844;
inline constexpr std::uint32_t C_BaseEntity_m_iTeamNum = 999;
inline constexpr std::uint32_t C_BaseEntity_m_lifeState = 852;
inline constexpr std::uint32_t C_BaseEntity_m_pGameSceneNode = 816;
inline constexpr std::uint32_t C_BasePlayerPawn_m_vOldOrigin = 5284;
inline constexpr std::uint32_t C_BaseModelEntity_m_vecViewOffset = 3936;
inline constexpr std::uint32_t C_CSPlayerPawn_m_ArmorValue = 7936;
inline constexpr std::uint32_t C_CSPlayerPawn_m_iShotsFired = 7912;
inline constexpr std::uint32_t C_CSPlayerPawn_m_entitySpottedState = 7864;
inline constexpr std::uint32_t C_CSPlayerPawn_m_iIDEntIndex = 14092;
inline constexpr std::uint32_t C_CSPlayerPawn_m_bIsScoped = 7888;
inline constexpr std::uint32_t EntitySpottedState_t_m_bSpotted = 8;
inline constexpr std::uint32_t EntitySpottedState_t_m_bSpottedByMask = 12;
inline constexpr std::uint32_t CGameSceneNode_m_vecAbsOrigin = 200;
inline constexpr std::uint32_t CSkeletonInstance_m_modelState = 320;
}  // namespace field
}  // namespace cs2::offsets
