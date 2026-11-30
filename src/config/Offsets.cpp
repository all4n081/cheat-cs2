#include "config/Offsets.hpp"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace cs2::config {
namespace {

std::string Trim(std::string s) {
    const char* ws = " \t\r\n";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

bool ParseUInt(const std::string& s, std::uint32_t& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    errno = 0;
    const unsigned long long v = std::strtoull(s.c_str(), &end, 0);  // aceita 0x..
    if (errno != 0 || *end != '\0' || v > 0xFFFFFFFFull) return false;
    out = static_cast<std::uint32_t>(v);
    return true;
}

}  // namespace

bool LoadOverrides(const std::string& path, Overrides& out, std::string& err) {
    std::ifstream f(path);
    if (!f) return true;  // ausente: tudo nao definido
    std::string line;
    int ln = 0;
    while (std::getline(f, line)) {
        ++ln;
        const auto hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        line = Trim(line);
        if (line.empty()) continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) { err = "linha " + std::to_string(ln) + ": falta '='"; return false; }
        const std::string key = Trim(line.substr(0, eq)), val = Trim(line.substr(eq + 1));
        std::uint32_t u = 0;
        if (key == "modelstate.bonearray" || key == "bone.stride" || key == "pawn.aimpunch" || key == "bone.head" ||
            key == "controller.spotbias") {
            if (!ParseUInt(val, u)) { err = "linha " + std::to_string(ln) + ": numero invalido '" + val + "'"; return false; }
            if (key == "modelstate.bonearray") out.boneArrayInModelState = u;
            else if (key == "bone.stride") out.boneStride = u;
            else if (key == "pawn.aimpunch") out.aimPunchInPawn = u;
            else if (key == "bone.head") out.headBoneIndex = static_cast<int>(u);
            else out.localControllerIndexBias = u;
        } else if (key == "pawn.aimpunch.scale") {
            char* end = nullptr;
            const float v = std::strtof(val.c_str(), &end);
            if (*end != '\0') { err = "linha " + std::to_string(ln) + ": float invalido"; return false; }
            out.aimPunchScale = v;
        } else if (key == "skeleton.pairs") {  // "6-5,5-4,..."
            std::stringstream ss(val);
            std::string tok;
            out.skeletonPairs.clear();
            while (std::getline(ss, tok, ',')) {
                const auto d = tok.find('-');
                std::uint32_t a = 0, b = 0;
                if (d == std::string::npos || !ParseUInt(Trim(tok.substr(0, d)), a) || !ParseUInt(Trim(tok.substr(d + 1)), b)) {
                    err = "linha " + std::to_string(ln) + ": par invalido '" + tok + "'";
                    return false;
                }
                out.skeletonPairs.emplace_back(static_cast<int>(a), static_cast<int>(b));
            }
        } else {
            err = "linha " + std::to_string(ln) + ": chave desconhecida '" + key + "'";
            return false;
        }
    }
    return true;
}

}  // namespace cs2::config
