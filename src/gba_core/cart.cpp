#include "gba_core/cart.hpp"

#include <cassert>
#include <vector>

#include "util/file.hpp"
#include "util/log.hpp"
#include "util/util.hpp"

using namespace Silver::GBA;

/**
 * Cartridge Data
 */
static std::string get_ram_file_name(const std::string &rom_file_name) {
    std::string ram_file_name = rom_file_name;
    auto        ext           = rom_file_name.find_last_of('.') + 1;

    ram_file_name.erase(ext, std::string::npos);
    ram_file_name.append("sav");

    return ram_file_name;
}

bool Cartridge::loadRAMFile(const std::string &ram_file_name, std::vector<u32> &ram_buffer) {
    if(!Silver::File::fileExists(ram_file_name)) {
        LogWarn("Cartridge") << "SAV File: does not exist";
        return false;
    }

    Silver::File *ram_file = Silver::File::openFile(ram_file_name);
    if(ram_file == nullptr) {
        LogWarn("Cartridge") << "SAV File: could not be opened";
        return false;
    }

    // if(ram_file->getSize() != getRAMSize()) {
    //     LogWarn("Cartridge") << "SAV File: incorrect size";
    //     return false;
    // }

    ram_file->toVector<u32>(ram_buffer);

    LogInfo("Cartridge") << "SAV File: loaded";
    return true;
}

bool Cartridge::saveRAMFile(std::string ram_file_name, std::vector<u32> const &ram_buffer) {
    Silver::File *ram_file;
    if(Silver::File::fileExists(ram_file_name)) {
        ram_file = Silver::File::openFile(ram_file_name, true, true);
    } else {
        ram_file = Silver::File::createFile(ram_file_name);
    }

    if(ram_file == nullptr) {
        LogWarn("Cartridge") << "SAV File: could not be opened/created";
        return false;
    }

    LogInfo("Cartridge") << "SAV File: saved";
    ram_file->fromVector(ram_buffer);

    return true;
}

Cartridge::Cartridge(std::shared_ptr<Silver::File> f) :
    rom_file(f) {
    f->toVector<u32>(rom);

    // TODO: Cartridge RAM
}

Cartridge::~Cartridge() = default;

u32  Cartridge::read(u32 offset) const { return rom.at(offset >> 2); }

void Cartridge::write(u32 offset, u32 data) {
    nowide::cout << "tried to write " << as_hex(data) << " to " << as_hex(offset) << std::endl;
}
