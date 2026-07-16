#pragma once

#include <memory>
#include <string>

#include "util/file.hpp"

#include "common/core.hpp"

namespace Silver::Models {
    std::shared_ptr<IEmulatorCore> create_gameboy_core(
            const std::shared_ptr<File>& rom, const std::string &bios_path, bool is_cgb);
    std::shared_ptr<IEmulatorCore> create_gameboy_advance_core(
            const std::shared_ptr<File>& rom, const std::string &gba_bios_path);
}
