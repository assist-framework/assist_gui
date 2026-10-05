#include "AssistGuiFileIO.h"

#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/ast/AstParser.h>
#include <assist/ast/AstPluginMetadata.h>

#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("assist_gui", 25);
    if (window_glfw == nullptr)
        std::cerr << "Cannot create glfw window" << std::endl;

    assist::ast::AstParserRegistry::setLoad(&assist::app::gui::loadFromFile);
    assist::ast::AstParserRegistry::setSave(&assist::app::gui::saveToFile);

    // File/Open/Save/Save As belong to the always-loaded ImGui shell. Their
    // parser implementation remains AST-owned and is discovered lazily from
    // manifests when a filename extension is actually selected.
    auto & fileActions = assist::visual::MenuBar::fileActions();
    fileActions.open = [](const std::string & filename) {
        assist::ast::AstParserRegistry::load(filename);
    };
    fileActions.save = [](const std::string & filename) {
        assist::ast::AstParserRegistry::save(filename);
    };
    fileActions.extensions = []() {
        return assist::ast::AstPluginMetadata::extensions("scene");
    };

    std::string scene;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "-load") {
            if (++i >= argc) {
                std::cerr << "Missing plugin name after -load" << std::endl;
                return 1;
            }
            assist::core::helper::PluginRepository::load_plugin(argv[i]);
        } else {
            scene = argv[i];
        }
    }

    if (!scene.empty())
        assist::app::gui::loadFromFile(scene);

    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}
