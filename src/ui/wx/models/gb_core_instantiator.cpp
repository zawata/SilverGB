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
            std::shared_ptr<File> rom, const std::string &gb_bios_path, const std::string &cgb_bios_path) {
        // Sniff CGB flag at ROM header 0x143. 0x80 (CGB-compatible) or 0xC0 (CGB-only) => use CGB BIOS.
        bool is_cgb = false;
        if(rom && rom->getSize() >= 0x150) {
            u8 cgb_flag = rom->getByte(0x143);
            is_cgb      = (cgb_flag == 0x80) || (cgb_flag == 0xC0);
        }

        auto bios   = loadBiosFile(is_cgb ? cgb_bios_path : gb_bios_path);
        auto device = is_cgb ? device_GBC : device_GB;

        return std::make_shared<Silver::GB::Core>(rom, bios, device);
    }
} // namespace Silver::Models
