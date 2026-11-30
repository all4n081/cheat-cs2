#!/usr/bin/env python3
"""Gera src/config/Offsets.generated.hpp a partir do dump do a2x/cs2-dumper (offsets.json, client_dll.json, info.json).
Uso: python3 tools/gen_offsets.py <pasta-com-os-json> <saida.hpp>"""
import json, sys, pathlib

src = pathlib.Path(sys.argv[1]); out = pathlib.Path(sys.argv[2])
info = json.loads((src / "info.json").read_text())
offs = json.loads((src / "offsets.json").read_text())
classes = json.loads((src / "client_dll.json").read_text())["client.dll"]["classes"]

GLOBALS = [("client.dll", "dwEntityList"), ("client.dll", "dwLocalPlayerController"),
           ("client.dll", "dwLocalPlayerPawn"), ("client.dll", "dwViewMatrix"),
           ("client.dll", "dwViewAngles"), ("engine2.dll", "dwBuildNumber")]
FIELDS = [("CBasePlayerController", "m_iszPlayerName"), ("CCSPlayerController", "m_hPlayerPawn"),
          ("CCSPlayerController", "m_bPawnIsAlive"), ("C_BaseEntity", "m_iHealth"),
          ("C_BaseEntity", "m_iTeamNum"), ("C_BaseEntity", "m_lifeState"),
          ("C_BaseEntity", "m_pGameSceneNode"), ("C_BasePlayerPawn", "m_vOldOrigin"),
          ("C_BaseModelEntity", "m_vecViewOffset"), ("C_CSPlayerPawn", "m_ArmorValue"),
          ("C_CSPlayerPawn", "m_iShotsFired"), ("C_CSPlayerPawn", "m_entitySpottedState"),
          ("C_CSPlayerPawn", "m_iIDEntIndex"), ("C_CSPlayerPawn", "m_bIsScoped"),
          ("EntitySpottedState_t", "m_bSpotted"), ("EntitySpottedState_t", "m_bSpottedByMask"),
          ("CGameSceneNode", "m_vecAbsOrigin"), ("CSkeletonInstance", "m_modelState")]

L = ["// GERADO por tools/gen_offsets.py - nao editar a mao.",
     f"// Origem: a2x/cs2-dumper, build_number={info['build_number']}, timestamp={info['timestamp']}",
     "// Status: valores de TERCEIROS. Nao foram medidos por mim em processo vivo; o programa valida build e limites no startup.",
     "// Globais = RVA relativo a base do modulo. Campos = offset dentro da classe (schema).",
     "#pragma once", "#include <cstdint>", "namespace cs2::offsets {",
     f"inline constexpr int kDumpBuildNumber = {info['build_number']};", "namespace rva {"]
for mod, name in GLOBALS:
    L.append(f"inline constexpr std::uint32_t {mod.split('.')[0]}_{name} = {offs[mod][name]};  // {mod}")
L.append("}  // namespace rva"); L.append("namespace field {")
for cls, name in FIELDS:
    cur, val = cls, None
    while cur and val is None:  # resolve herdado
        val = classes[cur]["fields"].get(name); cur = classes[cur].get("parent")
    if val is None: sys.exit(f"campo ausente no dump: {cls}.{name}")
    L.append(f"inline constexpr std::uint32_t {cls}_{name} = {val};")
L += ["}  // namespace field", "}  // namespace cs2::offsets", ""]
out.write_text("\n".join(L)); print("ok", out)
