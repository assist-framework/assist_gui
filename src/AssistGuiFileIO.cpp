#include "AssistGuiFileIO.h"

#include <assist/ast/AstFactory.h>
#include <assist/ast/AstParser.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/model/Context.h>

#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <cstdlib>

namespace assist::app::gui {

using namespace assist::ast;
static bool s_modelLoadValid = true;

bool loadModel(const std::string & filename)
{
    auto parser = AstParserRegistry::getParserByFilename(filename);
    if (!parser) {
        std::cerr << "[AST] No loader found for filename " << filename << std::endl;
        return false;
    }

    std::ifstream file(filename);
    if (!file) {
        std::cout << "[AST Warning] File " << filename << " does not exist" << std::endl;
        return false;
    }

    auto root = AstRootElement::create();
    if (!parser->read(file, root.get())) {
        std::cerr << "[AST] Cannot parse file " << filename << std::endl;
        return false;
    }

    core::RootContext::getRootContext()->clear();
    core::RootContext::getRootContext()->internalData()
        .get_or_create<AstWriteOptions>()->m_loaded_model_complete = false;
    core::helper::FileRepository::setScenePath(filename);
    core::helper::FileRepository::setSceneDescription({});
    s_modelLoadValid = false;
    if (!AstLoadFactory::invoke(core::RootContext::getRootContext(), root.get())) {
        std::cerr << "[AST] Cannot load parsed file: " << filename << std::endl;
        return false;
    }

    auto options = core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    options->m_loaded_model = root;
    core::helper::FileRepository::setSceneDescription(root->getDescription());
    // AstLoadFactory deliberately leaves incomplete graphs available for
    // inspection and Recovery Save As. Report that load as unsuccessful so
    // callers never treat a missing component as a valid scene.
    s_modelLoadValid = options->m_loaded_model_complete;
    return s_modelLoadValid;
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
    if (loadModel(filename)) loadView(filename);
}

bool saveModel(const std::string & filename)
{
    auto criticalError = [](const char* msg){
        std::cerr << "\033[31m\033[1m" // bold and red
                  << "\n======[ AST Saving Error ]=====\n"
                  << "\n" << msg << "\n"
                  << "\n_______________________________\n"
                  << "\033[0m" << std::endl;
    };

    if (filename.empty()) {
        criticalError("[AST] Cannot save model without a filename");
        return false;
    }

    auto options = core::RootContext::getRootContext()->internalData().get_or_create<AstWriteOptions>();
    const bool incomplete = !s_modelLoadValid || !options->m_loaded_model_complete;
    const auto source = core::helper::FileRepository::getScenePath();
    std::error_code sourceError, targetError;
    const auto sourcePath = std::filesystem::weakly_canonical(source, sourceError);
    const auto targetPath = std::filesystem::weakly_canonical(filename, targetError);
    const bool recoverySaveAs = incomplete && !source.empty() && !sourceError && !targetError &&
                                sourcePath != targetPath;
    if (incomplete && !recoverySaveAs) {
        criticalError("[AST] The loaded scene is incomplete. Use Save As with a different filename; the original scene will not be overwritten");
        return false;
    }
    if (recoverySaveAs)
        std::cerr << "[AST] Recovery Save As: writing only the components and connections currently loaded to "
                  << filename << ". Missing content will not be copied.\n";

    auto root = AstRootElement::create();
    // Preserve the active scene's preamble even when generating a fresh AST.
    root->setDescription(core::helper::FileRepository::getSceneDescription());
    // A recovery copy must reflect the live model. Never merge missing nodes
    // back from the broken source AST or reuse their loaded values.
    bool savedToAst = false;
    if (recoverySaveAs) {
        AstSaveStatus::ScopedLoadedValuesAsCurrent liveValues;
        savedToAst = AstSaveFactory::invoke(core::RootContext::getRootContext(), root.get());
    } else {
        savedToAst = AstSaveFactory::invoke(core::RootContext::getRootContext(), root.get());
    }
    if (!savedToAst) {
        criticalError("[AST] Cannot save model to AST");
        return false;
    }

    auto * rootToSave = root.get();
    AstRootElement::SPtr incremental;

    if (!recoverySaveAs && options && options->m_write_incremental_model && options->m_loaded_model) {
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

    // Byte-for-byte preservation is valid only when the output is in the
    // SAME format as the loaded model.  When saving .flow -> .ts, comparing
    // both ASTs through the *target* parser can yield equality even though
    // copying the .flow source would produce an invalid .ts file.
    std::string output = buffer.str();
    const bool sameFormat = !source.empty() &&
        std::filesystem::path(source).extension() == std::filesystem::path(filename).extension();
    if (!recoverySaveAs && sameFormat && options && options->m_loaded_model) {
        std::ostringstream original;
        if (parser->write(original, options->m_loaded_model.get()) && original.str() == buffer.str()) {
            if (std::filesystem::path(filename) == std::filesystem::path(source)) {
                std::cout << "[AST] Model unchanged; original file preserved" << std::endl;
                return true;
            }
            std::ifstream in(source, std::ios::binary);
            if (in) {
                std::ostringstream originalBytes;
                originalBytes << in.rdbuf();
                output = originalBytes.str();
            }
        }
    }

    auto verification = AstRootElement::create();
    std::istringstream generated(output);
    if (!parser->read(generated, verification.get())) {
        std::cerr << "[AST] Generated model cannot be parsed; original file preserved" << std::endl;
        // Opt-in diagnostic for malformed output. Never write the invalid XML
        // to the requested scene path, even when diagnosing a failed save.
        if (const char* dumpPath = std::getenv("ASSIST_AST_FAILED_XML_DUMP")) {
            if (*dumpPath) {
                std::ofstream dump(dumpPath, std::ios::binary | std::ios::trunc);
                if (dump)
                    dump.write(output.data(), static_cast<std::streamsize>(output.size()));
            }
        }
        return false;
    }

    const std::filesystem::path target(filename);
    const std::filesystem::path staging = target.string() + ".assist-save-tmp";
    {
        std::ofstream out(staging, std::ios::binary | std::ios::trunc);
        if (!out || !(out << output) || !out.flush()) {
            std::cerr << "[AST] Cannot write temporary file: " << staging << std::endl;
            std::error_code ignored;
            std::filesystem::remove(staging, ignored);
            return false;
        }
    }

    std::error_code error;
    std::filesystem::rename(staging, target, error);
    if (error) {
        std::filesystem::remove(staging);
        std::cerr << "[AST] Cannot replace model file: " << error.message() << std::endl;
        return false;
    }

    // Subsequent Ctrl+S must merge against this newly saved AST, not against
    // the old .flow/.xml model.  Keep the bindings that identify surviving
    // runtime nodes; the parsed verification AST has no such bindings.
    if (options) {
        options->m_loaded_model = std::dynamic_pointer_cast<AstRootElement>(rootToSave->clone());
        if (recoverySaveAs)
            options->m_loaded_model_complete = true;
    }
    if (recoverySaveAs) {
        s_modelLoadValid = true;
        core::helper::FileRepository::setScenePath(filename);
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
