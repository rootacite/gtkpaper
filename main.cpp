#include <complex>
#include <gtkmm.h>
#include <gtkmmconfig.h>
#include <iostream>

#include "MainWindow.h"

Glib::RefPtr<Gtk::Application> app = nullptr;
MainWindow* mainWindow = nullptr;

int main(int argc, char* argv[])
{
    if (argc < 2)
        return EXIT_FAILURE;

    app = Gtk::Application::create("com.acitelight.gtkpaper");

    auto refBuilder = Gtk::Builder::create();

    refBuilder->add_from_file("/usr/local/share/gtkpaper/ui");

    mainWindow = Gtk::Builder::get_widget_derived<MainWindow>(refBuilder, "main_window");
    mainWindow->video_path = argv[1];

    app->signal_activate().connect([](){
        app->add_window(*mainWindow);
        mainWindow->show();
    });
    return app->run();
}