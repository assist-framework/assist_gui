#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/core/helper/FileRepository.h>

int main(int argc, char* argv[]) {
    auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("assist_gui", 25);
    if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;

    if (argc==1) ;
    else if (argc>=2) {
        assist::core::helper::FileRepository::setScenePath(argv[1]);

        std::filesystem::path filepath(argv[1]);
        std::string ext = filepath.extension().string();

        if (ext == ".flow") assist::core::helper::PluginRepository::load_plugin("assist_xml");
        else std::cerr << "No loader known for file " << argv[1] << std::endl;
    }

    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}

