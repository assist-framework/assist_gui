#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/xml/XmlLoader.h>
#include <assist/core/helper/FileRepository.h>

int main(int argc, char* argv[]) {
    auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("assist_gui", 25);
    if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;

    assist::core::helper::PluginRepository::update_libraries();

    if (argc==1) ;
    else if (argc>=2) {
        if (assist::xml::load_context_model(argv[1])) {
            assist::xml::load_context_view();
        }
    }

    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}

