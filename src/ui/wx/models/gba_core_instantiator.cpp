#include "gba_core/core.hpp"

#include "core_instantiator.hpp"

namespace Silver::Models {

    static std::optional<std::shared_ptr<Silver::File>> loadGbaBiosFile(const std::string &path) {
        if(path.empty()) {
            return std::nullopt;
        }
        auto *raw = Silver::File::openFile(path);
        if(!raw) {
            return std::nullopt;
        }
        return std::shared_ptr<Silver::File>(raw);
    }

    std::shared_ptr<IEmulatorCore> create_gameboy_advance_core(
            const std::shared_ptr<File>& rom, const std::string &gba_bios_path) {
        auto bios = loadGbaBiosFile(gba_bios_path);
        return std::make_shared<Silver::GBA::Core>(rom, bios);
    }
} // namespace Silver::Models
