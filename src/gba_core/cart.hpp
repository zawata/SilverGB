#pragma once
#include <memory>
#include <string>

#include "util/file.hpp"

namespace Silver::GBA {

    class Cartridge {
    public:
        explicit Cartridge(std::shared_ptr<Silver::File> f);

        ~Cartridge();

        bool              loadRAMFile(const std::string &ram_file_name, std::vector<u32> &ram_buffer);

        bool              saveRAMFile(std::string ram_file_name, std::vector<u32> const &ram_buffer);

        [[nodiscard]] u32 read(u32 loc) const;

        void              write(u32 loc, u32 data);

    private:
        std::shared_ptr<Silver::File> rom_file;
        std::vector<u32>              rom;
        std::vector<u32>              ram;
    };

} // namespace Silver::GBA