#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/core/components/RTScheduler.h>
#include <assist/visual/GlfwBackend.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/xml/XMLFactory.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/xml/XmlCompatibility.h>

int main(int argc, char* argv[]) {
//    assist::core::Context * ctx = assist::core::Context::getRootContext();
    auto backend = assist::core::Context::getRootContext()->internalData().get_or_create<assist::visual::Backend>();
    backend->setBackend(assist::visual::GlfwBackend::getBackend());

    auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImguiWindow>("Assist blueprint", 25);
    if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;

    assist::core::helper::PluginRepository::auto_load();

    if (argc>2)
    {
        if (strcmp("-p", argv[2]) == 0 )
        {
            if (argc<=3) {
                std::cerr << "You asked to load a plugin option -p but did not specify which one." << std::endl;
                return 1;
            }

            assist::core::helper::PluginRepository::load_plugin(argv[3]);
        }
    }

    if (argc==1) ;
    else if (argc>=2)
    {
        assist::core::helper::FileRepository::setScenePath(argv[1]);

        assist::core::helper::TreeElement::SPtr loaded = assist::xml::XmlLoader::load_document(argv[1]);
        if (! loaded) {
            std::cerr << "Cannot read flow file : " << argv[1] << std::endl;
            return 1;
        }

        std::cout <<"before entering"<<std::endl;
        assist::xml::CompatibilityFactory::convert_model(loaded);

        bool success = assist::xml::XMLFactory::load(assist::core::Context::getRootContext(),loaded);

        if (! success) {
            std::cerr << "Context not loaded" << std::endl;
            return 1;
        }

        std::string viewfile;
        if(assist::core::helper::FileRepository::getParentDirectory(argv[1]) == "") { //if empty, no / at start
            viewfile = "." + assist::core::helper::FileRepository::fileName(argv[1]) + std::string(".view");
        } else {
           viewfile = assist::core::helper::FileRepository::getParentDirectory(argv[1]) + "/." +
                                  assist::core::helper::FileRepository::fileName(argv[1]) + std::string(".view");
        }

        assist::core::helper::TreeElement::SPtr loaded_view = assist::xml::XmlLoader::load_document(viewfile);
        if (loaded_view) {
            assist::xml::CompatibilityFactory::convert_view(loaded_view);

            for (auto it=loaded_view->childs().cbegin();it!=loaded_view->childs().cend();it++) {
                assist::xml::XMLFactory::load(&assist::core::Context::getRootContext()->internalData(),loaded_view);
            }
        } else {
            std::cerr << "Cannot read view flow file : " << viewfile << std::endl;
        }
    }



//    assist::visual::GlfwBackend::getBackend()->setMenu<assist::visual::MainMenuBar>();
//    assist::core::Context * fc = assist::core::gui::FlowContext::getGuiContext(ctx);

//    auto window_glfw2 = assist::visual::MainWindow::create<assist::visual::ImGuiMainWindow>("Assist blueprint", true, 25, new assist::visual::FlowView(ctx));
//    if (window_glfw2==NULL) std::cerr << "Cannot create glfw window" << std::endl;

//    auto window_glfw2 = assist::visual::MainWindow::create<assist::visual::ImGuiMainWindow>("Window 2", false, 25 ,new assist::visual::FlowView(ctx));
//    if (window_glfw2==NULL) std::cerr << "Cannot create glfw window" << std::endl;

//    auto window_qt = assist::core::qt::gui::MainWindow::create(ctx,true);
//    if (window_qt==NULL) std::cerr << "Cannot create qt window" << std::endl;


//    assist::core::DataNode<assist::core::DataRTScheduler> * d = new assist::core::DataNode<assist::core::DataRTScheduler>();
//    assist::core::RTScheduler * sc = new assist::core::RTScheduler();
//    d->setName("DataTest");
//    sc->setName("schedulerTest");
//    sc->d_scheduler.connect(d);

//    ctx->addObject(d);
//    ctx->addObject(sc);

//	if(argc>3)
//	{
//		assist::core::helper::Scheduler::executeLater([=]{
//			assist::core::helper::TimerScheduler* timeS = assist::core::Context::getRootContext()->internalData().get_or_create<assist::core::helper::TimerScheduler>();
//			timeS->d_ellapsed.setValue(std::stoi(std::string(argv[3])));
//			timeS->d_printLog.setValue(true);
//			timeS->startScheduler();});
//	}

    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}

