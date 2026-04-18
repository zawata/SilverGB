#include "gba_core/core.hpp"

#include "core_instantiator.hpp"

namespace Silver::Models {
    std::shared_ptr<IEmulatorCore> create_gameboy_advance_core(std::shared_ptr<File> file) {
        return std::make_shared<Silver::GBA::Core>(file);
    }
}
