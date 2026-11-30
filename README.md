# CS2 externo (aimbot, triggerbot, ESP, radar) - KS NEXUS

Externo (ReadProcessMemory/WriteProcessMemory) + overlay transparente D3D11/ImGui. C++20, x64.

## Build
Linux (cross, mingw-w64): `cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`
Windows (MSVC): `cmake -S . -B build -A x64 && cmake --build build --config Release`
Dependencia: ImGui v1.91.5 (tag git) em `third_party/imgui` (nao esta no repo):
`git clone --depth 1 --branch v1.91.5 https://github.com/ocornut/imgui third_party/imgui`
Regenerar offsets de uma build nova: baixe offsets.json/client_dll.json/info.json do a2x/cs2-dumper para `tools/dump/` e rode
`python3 tools/gen_offsets.py tools/dump src/config/Offsets.generated.hpp`.

## Uso
Rode `cs2_ext.exe` (mesmo nivel de privilegio do cs2.exe). INSERT abre/fecha o menu, END sai.

## Proveniencia dos dados (nada aqui foi medido por mim em processo vivo)
- `Offsets.generated.hpp`: dump de terceiros a2x/cs2-dumper, build 14201 (2026-11-24). O startup recusa rodar se `engine2.dll+dwBuildNumber` != 14201.
- `StructuralConstants` (chunk shift 9, tabela +16, stride 0x78, mask 0x7FFF, controllers 1..64): conhecimento da comunidade, NAO esta no dump. `Game::SelfTest` valida em partida (controller local achado e handle do pawn resolve para dwLocalPlayerPawn).
- Inimigo = team 2/3 diferente do local (convencao da comunidade; confirme). `visible` = bit (indiceController-1) de m_bSpottedByMask (heuristica; use `controller.spotbias` se estiver deslocado).
- Triggerbot depende de `m_iIDEntIndex` resolvido pelo mesmo entity system.

## Bloqueado ate voce medir (ausente do dump) - receitas
1. Bones (cabeca/esqueleto): sem isso a mira usa o olho (origin+m_vecViewOffset). Em CSkeletonInstance+m_modelState (320) ache o ponteiro para o array de bones: no ReClass, em um pawn vivo, procure o ponteiro cujo alvo contem Vec3 que se movem com o jogador; o stride e o espacamento entre entradas; o indice da cabeca e o Vec3 com maior Z do jogador em pe. Preencha `modelstate.bonearray`, `bone.stride`, `bone.head`, `skeleton.pairs`.
2. Recoil (RCS): `m_aimPunchCache`/angulo de punch nao esta no dump (so `m_pAimPunchServices`=5528 em C_CSPlayerPawn). No CE: atire em rajada e procure Vec2 float que muda junto com `m_iShotsFired`(pawn+7912); valide que volta a 0 ao parar. Preencha `pawn.aimpunch` e calibre `pawn.aimpunch.scale`.
