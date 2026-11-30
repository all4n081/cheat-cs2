#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "config/Offsets.hpp"
#include "math/Math.hpp"
#include "mem/Process.hpp"

namespace cs2::game {

struct Player {
    std::uintptr_t pawn{};
    int controllerIndex{};
    int team{};
    int health{};
    int armor{};
    bool scoped{};
    bool visible{};          // spottedByMask contra o jogador local (heuristica - ver README)
    std::uint32_t spottedMask{};
    math::Vec3 origin{};     // pes
    math::Vec3 eye{};        // origin + m_vecViewOffset (medido pelo schema)
    math::Vec3 head{};       // bone da cabeca se configurado; senao igual a eye
    bool headFromBone{};
    std::string name;
    std::vector<math::Vec3> skeletonA, skeletonB;  // segmentos do esqueleto (vazio se bones nao configurados)
};

struct Snapshot {
    bool valid{};
    std::uint64_t frame{};
    math::Mat4 viewMatrix{};
    math::Angles viewAngles{};
    std::uintptr_t viewAnglesAddr{};
    Player local;
    int localControllerIndex{};
    int shotsFired{};
    math::Angles aimPunch{};  // so valido se caps().recoil
    std::uintptr_t crosshairPawn{};  // pawn sob a mira (0 se nenhum)
    std::vector<Player> others;      // todos menos o local, vivos
};

struct Capabilities {
    bool bones = false;       // cabeca/esqueleto por bone
    bool skeleton = false;
    bool recoil = false;      // aim punch resolvido
};

class Game {
public:
    Game(mem::Process proc, mem::Module client, mem::Module engine, config::Overrides ov);

    // Validacao de startup: build, RVAs dentro da imagem. Retorna "" se ok, senao o motivo.
    std::string ValidateImage() const;
    // Auto-teste das constantes estruturais: precisa estar em partida. Retorna "" se ok.
    std::string SelfTest();           // tenta constantes padrao; se falhar, calibra medindo na build real
    std::string Diagnostics() const;
    const std::string& calibrationNote() const { return calibNote_; }

    bool Update(Snapshot& out);  // snapshot por frame; false se invalido (fora de partida / leitura parcial)
    bool ReadHealthAlive(std::uintptr_t pawn, int& health) const;  // releitura barata antes de agir
    std::uintptr_t EntityByIndex(std::uint32_t index) const;

    const mem::Process& process() const { return proc_; }
    const Capabilities& caps() const { return caps_; }
    float aimPunchScale() const { return ov_.aimPunchScale.value_or(0.0f); }
    std::uintptr_t clientBase() const { return client_.base; }

private:
    bool ReadPlayer(std::uintptr_t pawn, std::uintptr_t controller, int controllerIndex, Player& p, bool wantName) const;

    bool LoadEntitySystem() const;
    bool FindLocalController(std::uintptr_t localCtrl, std::uintptr_t localPawn) const;

    config::StructuralConstants params_{config::kStruct};
    bool systemDirect_ = false;
    std::string calibNote_;
    mem::Process proc_;
    mem::Module client_, engine_;
    config::Overrides ov_;
    Capabilities caps_;
    mutable std::uintptr_t entitySystem_{};
    std::uint64_t frame_{};
};

}  // namespace cs2::game
