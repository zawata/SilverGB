#include "debug_frame.hpp"
#include "disassembly_panel.hpp"
#include "register_panel.hpp"
#include "memory_panel.hpp"
#include "io_registry_panel.hpp"
#include "vram_panel.hpp"
#include "obj_panel.hpp"
#include "map_panel.hpp"
#include <wx/sizer.h>

namespace Silver::Views::Debug {

    DebugFrame::DebugFrame(wxWindow *parent) :
        wxFrame(parent, wxID_ANY, "Silver Debugger", wxDefaultPosition, wxSize(1000, 700)) {
        notebook_ = new wxNotebook(this, wxID_ANY);

        // CPU Tab
        auto* cpuTab = new wxPanel(notebook_);
        auto* cpuSizer = new wxBoxSizer(wxHORIZONTAL);
        
        disassemblyPanel_ = new DisassemblyPanel(cpuTab);
        registerPanel_ = new RegisterPanel(cpuTab);
        
        cpuSizer->Add(disassemblyPanel_, 2, wxEXPAND | wxALL, 2);
        cpuSizer->Add(registerPanel_, 1, wxEXPAND | wxALL, 2);
        cpuTab->SetSizer(cpuSizer);
        
        notebook_->AddPage(cpuTab, "CPU");

        // Memory Tab
        memoryPanel_ = new MemoryPanel(notebook_);
        notebook_->AddPage(memoryPanel_, "Memory");

        // IO Tab
        ioPanel_ = new IORegistryPanel(notebook_);
        notebook_->AddPage(ioPanel_, "IO & System");

        // Graphics Tab (VRAM + OBJ)
        auto* gfxTab = new wxPanel(notebook_);
        auto* gfxSizer = new wxBoxSizer(wxVERTICAL);
        
        vramPanel_ = new VRAMPanel(gfxTab);
        objPanel_ = new OBJPanel(gfxTab);
        
        gfxSizer->Add(vramPanel_, 1, wxEXPAND | wxALL, 2);
        gfxSizer->Add(objPanel_, 1, wxEXPAND | wxALL, 2);
        gfxTab->SetSizer(gfxSizer);
        
        notebook_->AddPage(gfxTab, "Graphics");

        // Maps Tab
        mapPanel_ = new MapPanel(notebook_);
        notebook_->AddPage(mapPanel_, "Maps");

        auto* mainSizer = new wxBoxSizer(wxVERTICAL);
        mainSizer->Add(notebook_, 1, wxEXPAND);
        SetSizer(mainSizer);
    }

    void DebugFrame::selectTab(DebugTab tab) {
        notebook_->SetSelection(static_cast<size_t>(tab));
    }

} // namespace Silver::Views::Debug
