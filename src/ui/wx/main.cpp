#include <wx/app.h>

#include "presenters/main_presenter.hpp"

class SilverApp: public wxApp {
public:
    bool OnInit() override;
    int  OnExit() override;

private:
    std::unique_ptr<Silver::Presenters::MainPresenter> presenter_;
};

bool SilverApp::OnInit() {
    if(!wxApp::OnInit()) {
        return false;
    }

    // Create main presenter (which creates model and view)
    presenter_ = std::make_unique<Silver::Presenters::MainPresenter>();

    // Set the main view as the top window so app exits when it closes
    SetTopWindow(presenter_->getView());

    // Show the main window
    presenter_->show();

    return true;
}

int SilverApp::OnExit() {
    // Explicitly release the presenter before app exits
    presenter_.reset();
    return wxApp::OnExit();
}

// Application entry point
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast) — wx macro does the downcast.
wxIMPLEMENT_APP(SilverApp);
