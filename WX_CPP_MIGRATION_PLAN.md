# Silver Emulator UI - wxWidgets C++ Migration Plan

## Overview

This document outlines the migration plan for the Silver Emulator frontend. The project uses **wxWidgets** with **C++**, following the **Model-View-Presenter (MVP)** architectural pattern, with **OpenGL rendering** for the emulator display.

**Key Constraints:**
- All code modifications restricted to `src/ui/wx/` directory
- MVP design pattern maintained
- User-friendliness prioritized in UI design
- Single-threaded emulator execution (no multi-threading)
- OpenGL for rendering
- Question-driven development (ask before assuming)
- No filesystem SUMMARY documents after implementation steps

---

## Current Status

**Repository State:**
- Active C++ codebase with wxWidgets UI
- MVP architecture in place
- Directory structure: `src/ui/wx/` contains all UI code
- Phases 5 & 6 (Integration & Settings) Completed

**Build System:**
- CMake-based build system
- wxWidgets library integration
- OpenGL support required

---

## Phase 7: Debug Tools (Finalized)

### Goals
1. Provide real-time introspection of Emulator state (CPU, Memory, Graphics).
2. Allow control over execution flow (Pause, Step, Breakpoints).
3. Ensure GBA readiness with 32-bit address and data support.
4. Maintain strict MVP separation and modular UI design.

### UI Architecture
The **Debug Window** (`DebugFrame`) is a separate top-level window using a `wxNotebook` for tabbed navigation. Each tool is implemented as a standalone `wxPanel` in its own file.

*   **Tab 1: "CPU"**
    *   **`DisassemblyPanel`**: Virtual list control for mnemonics. Supports 32-bit addresses and breakpoint toggling.
    *   **`RegisterPanel`**: Visual display of CPU registers and flags. Handles variable widths (8/16/32-bit) as indicated by the core.
*   **Tab 2: "Memory"**
    *   **`MemoryPanel`**: Virtualized hex viewer supporting 32-bit addressing with a "Go to Address" navigation bar.
*   **Tab 3: "IO & System"**
    *   **`IORegistryPanel`**: Searchable list of hardware registers (Name, 32-bit Address, 32-bit Value).
*   **Tab 4: "Graphics"**
    *   **`VRAMPanel`**: Tile-based VRAM explorer.
    *   **`OBJPanel`**: Sprite/OAM explorer.
*   **Tab 5: "Maps"**
    *   **`MapPanel`**: Tile-map viewer with a dropdown to select between available maps (e.g., "BG0", "Window") fetched from the core.

### Core Interface Requirements (Human Implementation Only)
The following structures and methods are required in the `Silver::Core` interface. **Agent will not implement these.**

```cpp
struct IORegisterEntry {
    std::string name;
    uint32_t addr;
    uint32_t value;
    uint8_t width; // 8, 16, or 32 bits
};

struct RegisterEntry {
    std::string name;
    uint32_t value;
    uint8_t width;
};

// Planned Silver::Core Additions:
// u8                       readByteRaw(u32 addr);
// std::string              disassemble(u32 addr);
// void                     getIORegisters(std::vector<IORegisterEntry> &out);
// void                     getCPURegisters(std::vector<RegisterEntry> &out);
// std::vector<std::string> getAvailableMaps();
// void                     getMapData(const std::string &mapName, std::vector<u8> &out);
```

### Resource Management
- **Shared Resources**: Use `std::shared_ptr<Silver::Core>` for sharing the core instance between the main UI and the debug window.
- **Transient Data**: Register lists and small memory buffers passed by value or reference.

### Implementation Steps

1.  **Step 1: Infrastructure & Frame**
    *   Create `DebugFrame` and `wxNotebook` container.
    *   Add "Debug" menu to `MainView`.
    *   Wire up `MainPresenter` to manage `DebugFrame` lifecycle.

2.  **Step 2: CPU & Memory UI (Mocked)**
    *   Implement `DisassemblyPanel`, `RegisterPanel`, and `MemoryPanel` using virtual list logic.
    *   Verify rendering with mocked 32-bit data.

3.  **Step 3: IO & Graphics UI (Mocked)**
    *   Implement `IORegistryPanel`, `VRAMPanel`, `OBJPanel`, and `MapPanel`.
    *   Implement dynamic map selection logic via core query.

4.  **Step 4: Presenter & Core Binding**
    *   Implement `DebugPresenter` to bridge panels with `Silver::Core`.
    *   Connect real core data (where available) and placeholders for planned API additions.

---

## Phase 8: Advanced Features (Future)

### Implementation Tasks
- Save state system
- Cheat system
- Screenshot capture
- Audio recording
- File management dialogs

---

## Phase 9: Polish & Optimization (Future)

### Implementation Tasks
- Performance profiling and optimization
- UI refinement based on user feedback
- Accessibility improvements
- Platform-specific enhancements
- Final bug fixes

---

## Phase 10: Documentation & Release (Future)

### Implementation Tasks
- User manual/guide
- Build instructions
- Installation packages
- Release workflow
- Final testing and QA

---

## Development Guidelines

### Question-Driven Development
- **Always ask** before implementing features with multiple possible approaches
- **Clarify requirements** when user needs are ambiguous
- **Propose options** when design choices exist
- **Confirm understanding** before significant code changes

### Code Changes
- **Restrict modifications** to `src/ui/wx/` directory only
- **Maintain MVP pattern** - keep model, view, and presenter separate
- **Keep it simple** - prefer straightforward solutions
- **Document decisions** - comment non-obvious choices

### User-Friendliness Priority
- **Clear feedback** for all user actions
- **Helpful error messages** that suggest solutions
- **Intuitive workflows** - minimize clicks/steps
- **Consistent UI** - follow platform conventions
- **Responsive interface** - never freeze the UI

### OpenGL Rendering
- **Efficient texture updates** - minimize GPU uploads
- **Proper context management** - handle resize, minimize, restore
- **Fallback handling** - graceful degradation if OpenGL unavailable
- **Clean shutdown** - properly release OpenGL resources

### Single-Threaded Execution
- **Event-driven** - use wxWidgets event loop
- **Frame pacing** - consistent timing without blocking
- **Responsive UI** - process events between frames
- **No threading** - keep emulator in main thread

### Testing Approach
- **Manual testing** for UI interactions
- **Edge cases** - test error conditions
- **Cross-platform** - verify on target platforms
- **User testing** - get feedback early and often

---

## Next Steps

We will begin with **Step 1: Infrastructure & Frame** of Phase 7. This includes creating the `DebugFrame` and adding the "Debug" menu to the main application.

---

## Notes

- This plan is iterative and will be updated based on implementation discoveries
- User feedback drives design decisions
- No summary documents will be created in the filesystem after steps