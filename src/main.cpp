#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstParser.h>
#include <assist/ast/AstSaveStatus.h>
#include <iostream>
#include <fstream>

using namespace assist::ast;

void load_model(const std::string & filename) {
    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (! parser ) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cout << "[AST Warning] File " << filename << " does not exists" << std::endl;;
        return;
    }

    //Some loader (sofa) load the file from scene path and instantiate components directly in the read function
    //clear and set scene must be done before
    assist::core::RootContext::getRootContext()->clear();
    assist::core::helper::FileRepository::setScenePath(filename);

    auto root = AstRootElement::create();
    if (! parser->read(file,root.get())) {
        std::cerr << "[AST] Cannot parse file " << filename << std::endl;
        return;
    }

    if (! AstLoadFactory::invoke(assist::core::RootContext::getRootContext(),root.get())) {
        std::cerr << "[AST] Cannot load parsed file : " << filename << std::endl;
        return;
    }

    auto options = assist::core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    options->m_loaded_model = root;
}

void load_view(const std::string & scene) {
    std::string filename = assist::core::helper::FileRepository::getParentDirectory(scene) +
                           "/." +
                           assist::core::helper::FileRepository::fileName_NoExt(scene) +
                           ".view";

    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (! parser ) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cerr << "[AST] File " << filename << " does not exists";
        return;
    }

    auto root = AstInternalDataContainer::create();
    if (! parser->read(file,root.get())) {
        std::cerr << "[AST] Cannot parse file " << filename << std::endl;
        return;
    }

    if (! AstLoadFactory::invoke(&assist::core::RootContext::getRootContext()->internalData(),
                                 root.get())) {
        std::cerr << "[AST] Cannot load parsed file" << std::endl;
        return;
    }

    auto options = assist::core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    options->m_loaded_view = root;
}

void load_from_file(const std::string & filename) {
    load_model(filename);
    load_view(filename);
}

void save_model(const std::string & filename) {
    auto root = AstRootElement::create();
    if (! AstSaveFactory::invoke(assist::core::RootContext::getRootContext(),
                                 root.get())) {
        std::cerr << "[AST] Cannot save to ast " << std::endl;
        return;
    }

    auto root_to_save = root.get();
    AstRootElement::SPtr res_incremental = NULL;

    auto options = assist::core::RootContext::getRootContext()->internalData().get<AstWriteOptions>();
    if (options->m_write_incremental_model) {
        res_incremental = AstParserRegistry::increment(options->m_loaded_model,root);
        root_to_save = res_incremental.get();
    }

    //get parser
    auto parser_model = AstParserRegistry::getParserByFilename(filename.c_str());
    if (! parser_model) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        // return;
    }

    std::ostringstream buffer;

    // Generate content first
    if (!parser_model->write(buffer, root_to_save)) {
        std::cerr << "[AST] Cannot generate file content" << std::endl;
        return;
    }

    // Only touch the file if serialization succeeded
    std::ofstream out(filename);
    if (!out) {
        std::cerr << "[AST] Cannot create file: " << filename << std::endl;
        return;
    }

    out << buffer.str();

    if (!out) {
        std::cerr << "[AST] Cannot write file: " << filename << std::endl;
        return;
    }

    std::cout << "[AST] Model saved in " << filename << std::endl;
}

void save_view(const std::string & scene) {
    std::string filename = assist::core::helper::FileRepository::getParentDirectory(scene) +
                           "/." +
                           assist::core::helper::FileRepository::fileName_NoExt(scene) +
                           ".view";

    auto root = AstInternalDataContainer::create();
    if (! AstSaveFactory::invoke(&assist::core::RootContext::getRootContext()->internalData(),
                                 root.get())) {
        std::cerr << "[SAVE] Cannot save to ast " << std::endl;
        return;
    }

    //get parser
    auto parser =AstParserRegistry::getParserByFilename(filename);
    if (! parser) {
        std::cerr << "[SAVE] No loader found for view filename" << filename << std::endl;
        return;
    }

    std::ostringstream buffer;

    // First serialize to memory
    if (!parser->write(buffer, root.get())) {
        std::cerr << "[SAVE] Cannot save view to buffer" << std::endl;
        return;
    }

    // Only create/overwrite the file if serialization succeeded
    std::ofstream out(filename);
    if (!out) {
        std::cerr << "[SAVE] Cannot create file : " << filename << std::endl;
        return;
    }

    out << buffer.str();

    if (!out) {
        std::cerr << "[SAVE] Cannot write file : " << filename << std::endl;
        return;
    }
}

void save_to_file(const std::string & filename) {
    save_model(filename);
    save_view(filename);
}

int main(int argc, char* argv[]) {
    auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("assist_gui", 25);
    if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;

    AstParserRegistry::setLoad(&load_from_file);
    AstParserRegistry::setSave(&save_to_file);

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
    if (!scene.empty()) load_from_file(scene);

    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}
