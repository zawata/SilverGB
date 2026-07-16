# Project Context: SilverGB

## Coding Standards
- **Formatting:** Code **MUST** strictly adhere to the formatting rules defined in `.clang-format`.
- **Linting:** Code **MUST** pass the static analysis checks defined in `.clang-tidy`.
- **Verification Steps:**
  - To check formatting: `clang-format -n <file_path>` (or use `-i` to fix in-place).
  - To check linting: `clang-tidy <file_path> -p build` (requires a compilation database in `build/`).

## Build System
- **Tool:** CMake
- **Build Directory:** `build/`
- **CRITICAL WARNING:** **NEVER** delete the `build/` directory. Regenerating the build environment is extremely expensive (hours). Clean specific targets if necessary, but preserve the directory structure and vcpkg cache.
- **Configuration:** The project uses `CMakeLists.txt` at the root.

## Dependency Management
- **Tool:** vcpkg
- **Manifest:** `vcpkg.json`
- **Behavior:** Dependencies defined in `vcpkg.json` are automatically installed/updated by CMake during the configuration phase.
- **Constraint:** **DO NOT** add, remove, or modify dependencies in `vcpkg.json` unless explicitly requested by the user.

## Project Structure & File Placement

### Source Code (`src/`)
- **`src/gb_core/`**: Core emulation logic for the original GameBoy (DMG/CGB).
  - Place CPU, PPU, APU, Memory, and Cartridge mapper logic here.
- **`src/gba_core/`**: Core emulation logic for the GameBoy Advance (AGB).
  - Place ARM7TDMI, IO, and GBA-specific hardware logic here.
- **`src/ui/`**: User Interface and Frontend layers.
  - **`common/`**: Platform-agnostic UI logic, audio backends (`audio/`), and input handling (`input/`).
  - **`imgui/`**: ImGui-based graphical user interface implementation.
  - **`sdl/`**: SDL2/SDL3 specific entry points and window management.
  - **`wx/`**: wxWidgets implementation (check migration status before heavily modifying).
- **`src/util/`**: General purpose utilities.
  - logging, file I/O, bit manipulation, and data structures (ring buffers, etc.).
**Constraint**: **DO NOT** modify any code outside of the `src/ui` directory.

### Resources & Documentation
- **`docs/`**: Technical datasheets and hardware reference manuals.
- **`res/`**: Application assets (fonts, icons).
- **`misc/`**: Helper scripts (Python) and auxiliary configs.
- **`test_files/`**: Test ROMs and verification data.

### Configuration Files
- **Root:**
  - `.clang-format`: Formatting rules.
  - `.clang-tidy`: Linter rules.
  - `vcpkg.json`: Dependency definitions.
  - `CMakeLists.txt`: Main build script.
