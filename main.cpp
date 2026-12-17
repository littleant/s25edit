// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "RttrConfig.h"
#include "files.h"
#include "globals.h"
#include "s25util/LocaleHelper.h"
#include "s25util/file_handle.h"
#include <boost/filesystem.hpp>
#include <boost/nowide/cstdio.hpp>
#include <boost/program_options.hpp>
#include <csignal>
#include <cstdio>
#include <exception>
#include <iostream>
#include <limits>
#ifdef _WIN32
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#endif

namespace bfs = boost::filesystem;

namespace {

/// Used by the signal handlers
CGame* game = nullptr;

#ifdef _WIN32
BOOL WINAPI ConsoleSignalHandler(DWORD dwCtrlType)
{
    switch(dwCtrlType)
    {
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_C_EVENT:
        {
            if(game)
                game->quit();
            return TRUE;
        }
        break;
    }
    return FALSE;
}
#else
bool killme = false;
void ConsoleSignalHandler(int /*sig*/)
{
    if(!killme)
        std::cerr << "Do you really want to terminate the program (y/n) : ";
    else
        std::cerr << "Do you really want to kill the program (y/n) : ";

    int c = getchar();
    if(c == 'j' || c == 'y' || c == 1079565930)
    {
        if(killme)
            exit(1);

        killme = true;
        if(game)
            game->quit();
    }
}
#endif

void WaitForEnter()
{
    static bool waited = false;
    if(waited)
        return;
    waited = true;
    std::cerr << "\n\nPress ENTER to close this window . . .\n";
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

void InstallSignalHandlers()
{
#ifdef _WIN32
    SetConsoleCtrlHandler(ConsoleSignalHandler, TRUE);
#else
    struct sigaction sa;
    sa.sa_handler = ConsoleSignalHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, nullptr);
#endif
}

bool checkWriteable(const bfs::path& folder)
{
    if(!bfs::exists(folder))
    {
        boost::system::error_code ec;
        bfs::create_directories(folder, ec);
        if(ec)
            return false;
    }
    bfs::path testFileName = folder / bfs::unique_path();
    s25util::file_handle fp(boost::nowide::fopen(testFileName.string().c_str(), "wb"));
    if(!fp)
        return false;
    fp.reset();
    bfs::remove(testFileName);
    return true;
}

boost::program_options::variables_map parse_cmdline_args(int argc, char* argv[])
{
    using std::cout;
    using std::endl;
    using std::exception;
    namespace po = boost::program_options;

    po::variables_map result;

    try
    {
        po::options_description desc("Options");
        // clang-format off
        desc.add_options()
            ("help",                                                   "Show help")
            ("width",      po::value<unsigned>()->default_value(1024), "Set width")
            ("height",     po::value<unsigned>()->default_value(768),  "Set height")
            ("fullscreen", po::value<bool>()->default_value(false),    "Set fullscreen");
        // clang-format on

        po::store(po::parse_command_line(argc, argv, desc), result);
        po::notify(result);

        if(result.count("help"))
        {
            cout << desc << endl;
            exit(EXIT_SUCCESS);
        }

        cout << "Resolution set to: " << result["width"].as<unsigned>() << "x" << result["height"].as<unsigned>() << " "
             << (result["fullscreen"].as<bool>() ? "fullscreen" : "window") << "-mode" << endl;
    } catch(exception& e)
    {
        cout << "error: " << e.what() << endl;
        exit(EXIT_SUCCESS);
    } catch(...)
    {
        cout << "Exception of unknown type!" << endl;
        exit(EXIT_SUCCESS);
    }

    return result;
}
} // namespace

#undef main
int main(int argc, char* argv[])
{
    auto programOptions = parse_cmdline_args(argc, argv);

    // Use UTF-8 for file paths
    if(!LocaleHelper::init())
    {
        WaitForEnter();
        return 1;
    }
    if(!RTTRCONFIG.init())
    {
        std::cerr << "Failed to init program!" << std::endl;
        WaitForEnter();
        return 1;
    }

    global::gameDataFilePath = RTTRCONFIG.expandPath("<RTTR_GAME>");
    // Prefer application folder over user folder
    global::userMapsPath = RTTRCONFIG.expandPath("WORLDS");
    if(!checkWriteable(global::userMapsPath))
    {
        global::userMapsPath = RTTRCONFIG.expandPath(s25::folders::mapsOwn);
        if(!checkWriteable(global::userMapsPath))
        {
            std::cerr << "Could not find a writable folder for maps\nCheck " << global::userMapsPath << std::endl;
            return 1;
        }
    }
    std::cout << "Expecting S2 game files in " << global::gameDataFilePath << std::endl;
    std::cout << "Maps folder set to " << global::userMapsPath << std::endl;
    boost::system::error_code ec;
    boost::filesystem::create_directories(global::userMapsPath, ec);
    if(ec)
    {
        std::cerr << "Could not create " << global::userMapsPath << ": " << ec.message() << std::endl;
        WaitForEnter();
        return 1;
    }

    std::cout << "Initializing SDL...";
    if(SDL_Init(SDL_INIT_EVERYTHING) < 0)
    {
        std::cout << "failure";
        return 1;
    }
    std::cout << "done\n";
    InstallSignalHandlers();
    int result = 0;
    try
    {
        CGame s2(Extent(programOptions["width"].as<unsigned>(), programOptions["height"].as<unsigned>()),
                 programOptions["fullscreen"].as<bool>());
        s2.LoadSettings();
        game = &s2;
        result = s2.Execute();
        game = nullptr;
    } catch(...)
    {
        std::cerr << "Unhandled Exception" << std::endl;
        result = 1;
    }
    SDL_Quit();

    if(result)
        WaitForEnter();
    return result;
}
