#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/treeio/TreeIOParser.h>
#include <iostream>
#include <fstream>

void load_model(const std::string & filename) {
    auto parser = assist::treeio::TreeIOParserRegistry::getParserByFilename(filename);
    if (! parser ) {
        std::cerr << "[LOADER] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cerr << "[LOADER] File " << filename << " does not exists";
        return;
    }


    auto root = parser->parse(file);

    if (!root) {
        std::cerr << "[LOADER] Cannot parse file " << filename << std::endl;
        return;
    }

    assist::core::Context::getRootContext()->clear();
    assist::core::helper::FileRepository::setScenePath(filename);
    if (! assist::treeio::TreeIOLoadFactory::invoke(assist::core::Context::getRootContext(),root.get())) {
        std::cerr << "[LOADER] Cannot load parsed file" << std::endl;
        return;
    }
    root->load_connections();

    auto options = assist::core::Context::getRootContext()->internalData().get_or_create<assist::treeio::TreeIOWriteOptions>();
    options->m_loaded_model = root;

    //Last pass to initialize the datas
    // initializeDataFromXML(rootElement);
    assist::core::Context::getRootContext()->initContext();
}

void load_view(const std::string & scene) {
    std::string filename = assist::core::helper::FileRepository::getParentDirectory(scene) +
                           "/." +
                           assist::core::helper::FileRepository::fileName(scene) +
                           ".view";

    auto parser = assist::treeio::TreeIOParserRegistry::getParserByFilename(filename);
    if (! parser ) {
        std::cerr << "[LOADER] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cerr << "[LOADER] File " << filename << " does not exists";
        return;
    }

    auto root = parser->parse(file);

    if (!root) {
        std::cerr << "[LOADER] Cannot parse file " << filename << std::endl;
        return;
    }

    if (! assist::treeio::TreeIOLoadFactory::invoke(&assist::core::Context::getRootContext()->internalData(),
                                                    root.get())) {
        std::cerr << "[LOADER] Cannot load parsed file" << std::endl;
        return;
    }

    auto options = assist::core::Context::getRootContext()->internalData().get_or_create<assist::treeio::TreeIOWriteOptions>();
    options->m_loaded_view = root;

}

void load_from_file(const std::string & filename) {
    load_model(filename);
    load_view(filename);
}

void save_model(const std::string & filename) {
    //gert treeio representation
    auto root = assist::treeio::RootTreeElement::create("Node");
    if (! assist::treeio::TreeIOSaveFactory::invoke(assist::core::Context::getRootContext(),
                                                    root.get())) {
        std::cerr << "[SAVE] Cannot save to treeio " << std::endl;
        return;
    }

    auto options = assist::core::Context::getRootContext()->internalData().get<assist::treeio::TreeIOWriteOptions>();
    if (options->m_write_incremental_model) {
        root = assist::treeio::TreeIOParserRegistry::make_incremental(options->m_loaded_model,root);
    }

    //get parser
    auto parser_model = assist::treeio::TreeIOParserRegistry::getParserByFilename(filename.c_str());
    if (! parser_model) {
        std::cerr << "[SAVE] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ofstream out(filename);
    if (!out) {
        std::cerr << "[SAVE] Cannot create file " << filename << std::endl;
        return;
    }

    //write to file
    if (!parser_model->write(out,root.get())) {
        std::cerr << "[SAVE] Cannot save to buffer " << std::endl;
        return;
    }
}

void save_view(const std::string & scene) {
    std::string filename = assist::core::helper::FileRepository::getParentDirectory(scene) +
                           "/." +
                           assist::core::helper::FileRepository::fileName(scene) +
                           ".view";

    //gert treeio representation
    auto root = assist::treeio::RootTreeElement::create("Node");
    if (! assist::treeio::TreeIOSaveFactory::invoke(&assist::core::Context::getRootContext()->internalData(),
                                                    root.get())) {
        std::cerr << "[SAVE] Cannot save to treeio " << std::endl;
        return;
    }

    //get parser
    auto parser = assist::treeio::TreeIOParserRegistry::getParserByFilename(filename);
    if (! parser) {
        std::cerr << "[SAVE] No loader found for view filename" << filename << std::endl;
        return;
    }

    std::ofstream out(filename);
    if (!out) {
        std::cerr << "[SAVE] Cannot create file" << filename << std::endl;
        return;
    }

    //write to file
    if (!parser->write(out,root.get())) {
        std::cerr << "[SAVE] Cannot save view to buffer" << std::endl;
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

    assist::treeio::TreeIOParserRegistry::setLoad(&load_from_file);
    assist::treeio::TreeIOParserRegistry::setSave(&save_to_file);

    if (argc==1) ;
    else if (argc>=2) load_from_file(argv[1]);

    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}

