#include "gb_core/core.hpp"
#include "gb_core/defs.hpp"

#include "core_instantiator.hpp"

namespace Silver::Models {

    static std::optional<std::shared_ptr<Silver::File>> loadBiosFile(const std::string &path) {
        if(path.empty()) {
            return std::nullopt;
        }
        auto *raw = Silver::File::openFile(path);
        if(!raw) {
            return std::nullopt;
        }
        return std::shared_ptr<Silver::File>(raw);
    }

    std::shared_ptr<IEmulatorCore> create_gameboy_core(
            const std::shared_ptr<File>& rom, const std::string &bios_path, bool is_cgb) {
        auto bios   = loadBiosFile(bios_path);
        auto device = is_cgb ? device_GBC : device_GB;
        return std::make_shared<Silver::GB::Core>(rom, bios, device);
    }
} // namespace Silver::Models
