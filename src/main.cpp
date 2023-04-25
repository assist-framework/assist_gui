#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/visual/MainWindow.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <assist/core/visual/FlowView.h>
#include <assist/core/visual/custom_gui/MainGUI/LeftPane.h>
#include <assist/core/visual/custom_gui/MainGUI/MainView.h>


#include <assist/core/visual/custom_gui/CustomGUI/SelectionInsight.h>
#include <assist/core/visual/custom_gui/CustomGUI/ObjectCreator.h>
#include <assist/core/visual/NodeView.h>
//#include <assist/core/qt/gui/MainWindow.h>

#include <assist/core/components/RTScheduler.h>
#include <assist/visual/MainWindow.h>
#include <GLFW/glfw3.h>

int main(int argc, char* argv[]) {
    assist::core::Context * ctx = assist::core::Context::getRootContext();

    if (argc==1) ;
    else if (argc>=2)
	{
        if (assist::core::helper::XmlLoader::loadXML(argv[1],ctx,true))
		{
			if (std::filesystem::exists(std::string(argv[1]) + std::string(".view")))
			{
				if(! assist::core::helper::XmlLoader::loadView(std::string(argv[1]) + std::string(".view"),
															   ctx))
				{
					std::cerr << "View file not loaded" << std::endl;
				}
			}
			else
				std::cerr << "View file does not exist" << std::endl;
		}
		else
		{
			std::cerr << "FILE NOT LOADED" << std::endl;
			return 1;
		}
	}
	if (argc>2)
	{
		if (strcmp("-s", argv[2]))
		{
			std::cerr << "Option " << argv[2]
					  << " unknown. To set the AdvancedTimer log, use -s option followed by the number of millisecond for each time integration in integer"
					  << std::endl;
			return 1;
		}
		else if(argc == 3)
		{
			std::cerr
					<< "You should specify a the number of millisecond for each time integration in integer. Ignoring this option."
					<< std::endl;
			return 1;
		}
	}

//    assist::core::Context * fc = assist::core::gui::FlowContext::getGuiContext(ctx);

    auto window_glfw = assist::visual::MainWindow::create<assist::visual::ImGuiMainWindow>("Assist blueprint", true, 25, new assist::visual::FlowView(ctx));
    if (window_glfw==NULL) std::cerr << "Cannot create glfw window" << std::endl;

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

    if(argc==1)
    {
        assist::core::helper::Scheduler::executeLater([](){
            auto CTXIn = assist::visual::CustomGUIFactory::getFactory()->createCustomGUI("ContextInspector");
            if(CTXIn)
            {
                CTXIn->d_name.setValue("Context");
                assist::visual::CustomGuiContext::getGUIContext()->setGUI(CTXIn);
                assist::visual::LeftPane * leftPane = assist::core::Context::getRootContext()->internalData().get<assist::visual::LeftPane>();
                if(leftPane)
                    leftPane->drawGUI(CTXIn);
            }

            auto nodeView = assist::visual::CustomGUIFactory::getFactory()->createCustomGUI("NodeView");
            if(nodeView)
            {
                nodeView->d_name.setValue("Node view");
                assist::visual::CustomGuiContext::getGUIContext()->setGUI(nodeView);
                assist::visual::MainView * mainView = assist::core::Context::getRootContext()->internalData().get<assist::visual::MainView>();
                if(mainView)
                    mainView->drawGUI(nodeView);
            }
/*SelectionInsight
  ObjectCreator    */
            auto SelectionInsight = assist::visual::CustomGUIFactory::getFactory()->createCustomGUI("SelectionInsight");
            auto ObjectCreator = assist::visual::CustomGUIFactory::getFactory()->createCustomGUI("ObjectCreator");
			assist::visual::RightPane * rightPane = assist::core::Context::getRootContext()->internalData().get<assist::visual::RightPane>();
			if(SelectionInsight)
            {
				SelectionInsight->d_name.setValue("Selection insight");
				assist::visual::CustomGuiContext::getGUIContext()->setGUI(SelectionInsight);
                if(rightPane)
					rightPane->drawGUI(SelectionInsight);
            }
			if(ObjectCreator)
            {
				ObjectCreator->d_name.setValue("Object creator");
				assist::visual::CustomGuiContext::getGUIContext()->setGUI(ObjectCreator);
                if(rightPane)
					rightPane->drawGUI(ObjectCreator);
            }
        });
    }
    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}

