#include "AssistGuiFileIO.h"

#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/visual/GlfwBackend.h>
#include <assist/ast/AstParser.h>
#include <assist/ast/AstPluginMetadata.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#if !defined(_WIN32)
#include <cerrno>
#include <fcntl.h>
#include <sys/socket.h>
#include <signal.h>
#include <unistd.h>
#include <dlfcn.h>
#if defined(__linux__)
#include <sys/prctl.h>
#endif

namespace {
// The parent forks this executable with a connected socket, but no GUI.
// Both GUI creation and view-data restoration happen only after Open GUI.
struct ForkGuiState {
    int fd = -1;
    std::string scene;
    assist::visual::ImguiWindow* window = nullptr;
    bool viewLoaded = false;
    std::chrono::steady_clock::time_point lastFpsReport = std::chrono::steady_clock::now();
};

void reportForkGuiState(int fd, char state) {
    (void)::send(fd, &state, 1, MSG_NOSIGNAL | MSG_DONTWAIT);
}

int forkControlFd() {
    const char* value = std::getenv("ASSIST_FORK_CONTROL_FD");
    if (!value || !*value) return -1;
    char* end = nullptr;
    const long fd = std::strtol(value, &end, 10);
    return end && *end == '\0' && fd >= 3 && fd <= 1024 &&
                   ::fcntl(static_cast<int>(fd), F_GETFD) >= 0
        ? static_cast<int>(fd) : -1;
}
} // namespace
#endif

int main(int argc, char* argv[])
{
#if !defined(_WIN32)
    // The optional sketch plugin captures in this child process, before any
    // window is created. Normal assist_gui startup is unchanged.
    if (argc >= 2 && std::string(argv[1]) == "--sketch-capture") {
        assist::core::helper::PluginRepository::load_plugin("assist_sketch");
        using Capture = int (*)(int, char**);
        const auto capture = reinterpret_cast<Capture>(dlsym(RTLD_DEFAULT, "assist_sketch_capture"));
        if (!capture) {
            std::cerr << "Sketch capture requires the assist_sketch plugin" << std::endl;
            return 2;
        }
        return capture(argc - 1, argv + 1);
    }
#endif
    std::string capturePath;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--capture-bmp") {
            if (++i >= argc) {
                std::cerr << "Missing output path after --capture-bmp" << std::endl;
                return 1;
            }
            capturePath = argv[i];
        }
    }
    if (!capturePath.empty()) {
#if defined(_WIN32)
        _putenv_s("ASSIST_GUI_OFFSCREEN", "1");
#else
        ::setenv("ASSIST_GUI_OFFSCREEN", "1", 1);
#endif
    }
    int controlFd = -1;
    bool controlled = false;
#if !defined(_WIN32)
    controlFd = forkControlFd();
    controlled = controlFd >= 0;
    if (controlled) {
#if defined(__linux__)
        // Linux notifies this child if its controlling parent dies without
        // executing the normal ForkController shutdown sequence.
        const char* expected = std::getenv("ASSIST_FORK_PARENT_PID");
        const pid_t parent = expected ? static_cast<pid_t>(std::strtol(expected, nullptr, 10)) : -1;
        if (::prctl(PR_SET_PDEATHSIG, SIGTERM) != 0 || parent <= 1 ||
            ::getppid() != parent)
            return 1;
#endif
        // Redirected streams are pipes, not terminals. Flush C stdio by line
        // so the parent can display child output while the simulation runs.
        std::setvbuf(stdout, nullptr, _IOLBF, 0);
        std::setvbuf(stderr, nullptr, _IONBF, 0);
    }
#endif

    if (controlled) {
        // Closing the last visible window must not stop the running model.
        assist::visual::GlfwBackend::setClosePolicy(assist::visual::CLOSE_APP_NEVER);
    } else {
        auto* glfw = assist::visual::GlfwBackend::getBackend();
        if (!glfw) {
            std::cerr << "Cannot initialize the GLFW backend" << std::endl;
            return EXIT_FAILURE;
        }
        auto* backend = assist::visual::MainWindow::getBackend();
        if (!backend->getBackend())
            backend->setBackend(glfw);
        auto* window = assist::visual::MainWindow::create<assist::visual::ImguiWindow>(
            "assist_gui", 25);
        if (!window) {
            std::cerr << "Cannot create glfw window" << std::endl;
            return EXIT_FAILURE;
        }
    }

    assist::ast::AstParserRegistry::setLoad(&assist::app::gui::loadFromFile);
    assist::ast::AstParserRegistry::setSave(&assist::app::gui::saveToFile);

    auto& fileActions = assist::visual::MenuBar::fileActions();
    fileActions.open = [](const std::string& filename) {
        assist::ast::AstParserRegistry::load(filename);
    };
    fileActions.save = [](const std::string& filename) {
        assist::ast::AstParserRegistry::save(filename);
    };
    fileActions.extensions = []() {
        return assist::ast::AstPluginMetadata::extensions("scene");
    };

    std::string scene;
    double stopMillis = 0.0;
    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        if (argument == "-load") {
            if (++i >= argc) {
                std::cerr << "Missing plugin name after -load" << std::endl;
                return 1;
            }
            assist::core::helper::PluginRepository::load_plugin(argv[i]);
        } else if (controlled && argument == "-timer") {
            // assist_main accepts this option; its timer scheduler is currently disabled.
            if (++i >= argc) {
                std::cerr << "Missing value after -timer" << std::endl;
                return 1;
            }
        } else if (controlled && argument == "-stop") {
            if (++i >= argc) {
                std::cerr << "Missing value after -stop" << std::endl;
                return 1;
            }
            stopMillis = std::stod(argv[i]);
        } else if (argument == "--capture-bmp") {
            ++i;
        } else if (controlled && argument == "-plugin") {
            // Informational assist_main switch; keep the child scene argument intact.
        } else {
            scene = argument;
        }
    }

    if (!scene.empty()) {
        if (controlled)
            assist::app::gui::loadModel(scene); // No .view or GUI interfaces yet.
        else
            assist::app::gui::loadFromFile(scene);
    }

#if !defined(_WIN32)
    if (controlled) {
        // Do not retain this socket in any subprocess launched by this child.
        ::fcntl(controlFd, F_SETFD, FD_CLOEXEC);
        auto state = std::make_shared<ForkGuiState>();
        state->fd = controlFd;
        state->scene = scene;

        const auto openGui = [state]() {
            if (state->window &&
                assist::visual::GlfwBackend::getAllWindows().contains(state->window))
                return;
            auto* window = assist::visual::MainWindow::create<assist::visual::ImguiWindow>(
                "assist_gui", 25);
            if (!window) {
                reportForkGuiState(state->fd, 'E');
                return;
            }
            state->window = window;
            if (!state->viewLoaded && !state->scene.empty()) {
                assist::app::gui::loadView(state->scene);
                state->viewLoaded = true;
            }
            reportForkGuiState(state->fd, 'O');
        };

        assist::core::helper::Scheduler::addScheduler(
            state.get(), "Fork GUI control", [state, openGui]() {
                // Report the actual scheduler loop frequency; no core change or
                // dependency on whether this child currently shows a GUI.
                const auto now = std::chrono::steady_clock::now();
                if (now - state->lastFpsReport >= std::chrono::seconds(1)) {
                    const auto message = std::string("F") +
                        std::to_string(assist::core::helper::Scheduler::getFPS()) + "\n";
                    (void)::send(state->fd, message.data(), message.size(),
                                 MSG_NOSIGNAL | MSG_DONTWAIT);
                    state->lastFpsReport = now;
                }
                if (state->window &&
                    !assist::visual::GlfwBackend::getAllWindows().contains(state->window)) {
                    state->window = nullptr;
                    reportForkGuiState(state->fd, 'C');
                }
                char command;
                for (;;) {
                    const ssize_t received = ::recv(state->fd, &command, 1, MSG_DONTWAIT);
                    if (received == 1) {
                        if (command == 'O') openGui();
                    } else if (received == 0 ||
                               (received < 0 && errno != EAGAIN &&
                                errno != EWOULDBLOCK && errno != EINTR)) {
                        // An unexpected parent exit closes the control socket.
                        assist::core::helper::Scheduler::stop();
                        break;
                    } else {
                        break;
                    }
                }
            }, 50);

        const char* visible = std::getenv("ASSIST_FORK_GUI_ON_START");
        if (visible && std::string(visible) == "1")
            openGui();
        else
            reportForkGuiState(controlFd, 'C');
    }
#endif

    if (stopMillis > 0.0) {
        assist::core::helper::Scheduler::addScheduler(
            &stopMillis, "stop", []() {
                assist::core::helper::Scheduler::stop();
            }, stopMillis);
    }

    if (!capturePath.empty()) {
        auto frames = std::make_shared<int>(0);
        assist::core::helper::Scheduler::addScheduler(
            frames.get(), "offline scene capture", [frames, capturePath]() {
                if (++*frames < 12) return;
                assist::visual::MainWindow* window = nullptr;
                for (const auto& [candidate, content] : assist::visual::GlfwBackend::getAllWindows())
                    if (content.name == "assist_gui") { window = candidate; break; }
                const bool saved = window &&
                    (assist::visual::GlfwBackend::renderOnce(window),
                     assist::visual::GlfwBackend::saveBMP(window, capturePath, true));
                if (!saved) std::cerr << "Cannot capture offscreen scene: " << capturePath << std::endl;
                assist::core::helper::Scheduler::stop();
            }, 25);
    }

    assist::core::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;
    return 0;
}
