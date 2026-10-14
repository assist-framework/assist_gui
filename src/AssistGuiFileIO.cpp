#include "AssistGuiFileIO.h"

#include <assist/ast/AstFactory.h>
#include <assist/ast/AstParser.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/model/Context.h>

#include <fstream>
#include <iostream>
#include <sstream>

namespace assist::app::gui {

using namespace assist::ast;

void loadModel(const std::string & filename)
{
    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (!parser) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cout << "[AST Warning] File " << filename << " does not exist" << std::endl;
        return;
    }

    core::RootContext::getRootContext()->clear();
    core::helper::FileRepository::setScenePath(filename);
    core::helper::FileRepository::setSceneDescription({});

    auto root = AstRootElement::create();
    if (!parser->read(file, root.get())) {
        std::cerr << "[AST] Cannot parse file " << filename << std::endl;
        return;
    }

    if (!AstLoadFactory::invoke(core::RootContext::getRootContext(), root.get())) {
        std::cerr << "[AST] Cannot load parsed file: " << filename << std::endl;
        return;
    }

    auto options = core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    options->m_loaded_model = root;
    core::helper::FileRepository::setSceneDescription(root->getDescription());
}

void loadView(const std::string & scene)
{
    if (scene.empty())
        return;

    const std::string filename = core::helper::FileRepository::getParentDirectory(scene) +
                                 "/." +
                                 core::helper::FileRepository::fileName_NoExt(scene) +
                                 ".view";

    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (!parser) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        return;
    }

    std::ifstream file(filename);
    if (!file)
        return;

    auto root = AstInternalDataContainer::create();
    if (!parser->read(file, root.get())) {
        std::cerr << "[AST] Cannot parse file " << filename << std::endl;
        return;
    }

    if (!AstLoadFactory::invoke(&core::RootContext::getRootContext()->internalData(), root.get())) {
        std::cerr << "[AST] Cannot load parsed view file" << std::endl;
        return;
    }

    auto options = core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    options->m_loaded_view = root;
}

void loadFromFile(const std::string & filename)
{
    if (filename.empty())
        return;
    loadModel(filename);
    loadView(filename);
}

bool saveModel(const std::string & filename)
{
    if (filename.empty()) {
        std::cerr << "[AST] Cannot save model without a filename" << std::endl;
        return false;
    }

    auto root = AstRootElement::create();
    // Preserve the active scene's preamble even when generating a fresh AST.
    root->setDescription(core::helper::FileRepository::getSceneDescription());
    if (!AstSaveFactory::invoke(core::RootContext::getRootContext(), root.get())) {
        std::cerr << "[AST] Cannot save model to AST" << std::endl;
        return false;
    }

    auto * rootToSave = root.get();
    AstRootElement::SPtr incremental;

    auto options = core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    if (options && options->m_write_incremental_model && options->m_loaded_model) {
        incremental = AstParserRegistry::increment(options->m_loaded_model, root);
        if (incremental)
            rootToSave = incremental.get();
    }

    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (!parser) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        return false;
    }

    std::ostringstream buffer;
    if (!parser->write(buffer, rootToSave)) {
        std::cerr << "[AST] Cannot generate file content" << std::endl;
        return false;
    }

    std::ofstream out(filename);
    if (!out) {
        std::cerr << "[AST] Cannot create file: " << filename << std::endl;
        return false;
    }

    out << buffer.str();
    if (!out) {
        std::cerr << "[AST] Cannot write file: " << filename << std::endl;
        return false;
    }

    std::cout << "[AST] Model saved in " << filename << std::endl;
    return true;
}

bool saveView(const std::string & scene)
{
    if (scene.empty())
        return false;

    const std::string filename = core::helper::FileRepository::getParentDirectory(scene) +
                                 "/." +
                                 core::helper::FileRepository::fileName_NoExt(scene) +
                                 ".view";

    auto root = AstInternalDataContainer::create();

    // A .view is a snapshot of the current GUI/internal-data state. Values
    // restored from the previous .view carry MODE_LOADED; without this scoped
    // override, edits made after loading (for example Node Editor positions)
    // would be replaced by the old loaded strings during serialization.
    AstSaveStatus::ScopedLoadedValuesAsCurrent currentViewValues;
    if (!AstSaveFactory::invoke(&core::RootContext::getRootContext()->internalData(), root.get())) {
        std::cerr << "[SAVE] Cannot save view to AST" << std::endl;
        return false;
    }

    auto * rootToSave = root.get();
    AstInternalDataContainer::SPtr incremental;
    auto options = core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    if (options && options->m_write_incremental_view && options->m_loaded_view) {
        incremental = AstParserRegistry::increment(options->m_loaded_view, root);
        if (incremental) rootToSave = incremental.get();
    }

    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (!parser) {
        std::cerr << "[SAVE] No loader found for view filename " << filename << std::endl;
        return false;
    }

    std::ostringstream buffer;
    if (!parser->write(buffer, rootToSave)) {
        std::cerr << "[SAVE] Cannot save view to buffer" << std::endl;
        return false;
    }

    std::ofstream out(filename);
    if (!out) {
        std::cerr << "[SAVE] Cannot create file: " << filename << std::endl;
        return false;
    }

    out << buffer.str();
    return static_cast<bool>(out);
}

void saveToFile(const std::string & filename)
{
    if (!saveModel(filename))
        return;

    // Save As establishes the current scene only after model serialization has
    // succeeded. Subsequent Ctrl+S therefore writes to the same file.
    core::helper::FileRepository::setScenePath(filename);
    saveView(filename);
}

} // namespace assist::app::gui
