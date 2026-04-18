#pragma once

#include <memory>

#include "util/file.hpp"

#include "common/core.hpp"

namespace Silver::Models {
    std::shared_ptr<IEmulatorCore> create_gameboy_core(std::shared_ptr<File> file);
    std::shared_ptr<IEmulatorCore> create_gameboy_advance_core(std::shared_ptr<File> file);
}
