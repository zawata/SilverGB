#pragma once

#include <memory>
#include <string>

#include "util/file.hpp"

#include "common/core.hpp"

namespace Silver::Models {
    std::shared_ptr<IEmulatorCore> create_gameboy_core(
            std::shared_ptr<File> rom, const std::string &gb_bios_path, const std::string &cgb_bios_path);
    std::shared_ptr<IEmulatorCore> create_gameboy_advance_core(
            std::shared_ptr<File> rom, const std::string &gba_bios_path);
}
