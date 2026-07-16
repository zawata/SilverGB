#pragma once

#include <memory>
#include <wx/frame.h>
#include <wx/notebook.h>

namespace Silver::Views::Debug {

    class DisassemblyPanel;
    class RegisterPanel;
    class MemoryPanel;
    class IORegistryPanel;
    class VRAMPanel;
    class OBJPanel;
    class MapPanel;

    enum class DebugTab {
        CPU      = 0,
        Memory   = 1,
        IO       = 2,
        Graphics = 3,
        Maps     = 4,
    };

    class DebugFrame: public wxFrame {
    public:
        explicit DebugFrame(wxWindow *parent);
        ~DebugFrame() override = default;

        void        selectTab(DebugTab tab);

        // Tab accessors
        wxNotebook *getNotebook() { return notebook_; }
        
        DisassemblyPanel* getDisassemblyPanel() { return disassemblyPanel_; }
        RegisterPanel* getRegisterPanel() { return registerPanel_; }
        MemoryPanel* getMemoryPanel() { return memoryPanel_; }
        IORegistryPanel* getIORegistryPanel() { return ioPanel_; }
        VRAMPanel* getVRAMPanel() { return vramPanel_; }
        OBJPanel* getOBJPanel() { return objPanel_; }
        MapPanel* getMapPanel() { return mapPanel_; }

    private:
        wxNotebook *notebook_;
        
        DisassemblyPanel* disassemblyPanel_;
        RegisterPanel* registerPanel_;
        MemoryPanel* memoryPanel_;
        IORegistryPanel* ioPanel_;
        VRAMPanel* vramPanel_;
        OBJPanel* objPanel_;
        MapPanel* mapPanel_;
    };

} // namespace Silver::Views::Debug
