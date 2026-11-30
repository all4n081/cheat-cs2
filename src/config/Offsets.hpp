#pragma once
// Todo valor dependente de build vive aqui ou em Offsets.generated.hpp.
//  - Offsets.generated.hpp : dump de terceiros (a2x/cs2-dumper) da build 14201. NAO medido por mim em runtime.
//  - StructuralConstants   : layout interno do entity system. Conhecimento da comunidade, NAO esta no dump e NAO foi medido por mim.
//                            O startup faz um auto-teste (Game::SelfTest) que o confirma ou reprova na build real.
//  - Overrides             : valores DESCONHECIDOS (ausentes no dump). Ficam "nao definidos" ate voce preencher cs2_overrides.ini.
//                            Nao definido (nullopt) e diferente de zero. Features dependentes ficam bloqueadas.
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "config/Offsets.generated.hpp"

namespace cs2::config {

struct StructuralConstants {
    std::uint32_t entityListChunkShift = 9;      // indice >> 9 escolhe o chunk
    std::uint32_t entityListChunkTableOff = 16;  // tabela de chunks dentro do CGameEntitySystem
    std::uint32_t entityIdentityStride = 0x78;   // tamanho de CEntityIdentity
    std::uint32_t entityIndexMask = 0x7FFF;      // handle & mask => indice da entidade
    int maxControllers = 64;                     // controllers de jogadores em 1..64
    std::size_t playerNameMax = 128;
};
inline constexpr StructuralConstants kStruct{};

struct Overrides {
    std::optional<std::uint32_t> boneArrayInModelState;  // offset do ponteiro de bones dentro de CModelState
    std::optional<std::uint32_t> boneStride;             // bytes por bone
    std::optional<int> headBoneIndex;                    // indice do bone da cabeca para o modelo de jogador
    std::vector<std::pair<int, int>> skeletonPairs;      // pares de bones para desenhar o esqueleto
    std::optional<std::uint32_t> aimPunchInPawn;         // offset (no pawn) de um Vec2 float {pitch,yaw} em graus
    std::optional<float> aimPunchScale;                  // fator a aplicar no punch (calibrar)
    std::optional<std::uint32_t> localControllerIndexBias;  // reservado: bit do spottedByMask = indice - bias
};

// Le cs2_overrides.ini (chave=valor, '#' comentario). Retorna false e preenche `err` se a sintaxe estiver errada.
// Arquivo ausente NAO e erro: tudo fica nullopt.
bool LoadOverrides(const std::string& path, Overrides& out, std::string& err);

}  // namespace cs2::config
