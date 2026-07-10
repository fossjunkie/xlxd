//
//  main.cpp
//  xlxd
//
//  Created by Jean-Luc Deltombe (LX3JL) on 31/10/2015.
//  Copyright © 2015 Jean-Luc Deltombe (LX3JL). All rights reserved.
//
// ----------------------------------------------------------------------------
//    This file is part of xlxd.
//
//    xlxd is free software: you can redistribute it and/or modify
//    it under the terms of the GNU General Public License as published by
//    the Free Software Foundation, either version 3 of the License, or
//    (at your option) any later version.
//
//    xlxd is distributed in the hope that it will be useful,
//    but WITHOUT ANY WARRANTY; without even the implied warranty of
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//    GNU General Public License for more details.
//
//    You should have received a copy of the GNU General Public License
//    along with Foobar.  If not, see <http://www.gnu.org/licenses/>. 
// ----------------------------------------------------------------------------

#include "main.h"
#include "creflector.h"
#include "cdmriddirfile.h"
#include "cdmriddirhttp.h"
#include "cysfnodedirfile.h"
#include "cysfnodedirhttp.h"

#include "syslog.h"
#include <sys/stat.h>


////////////////////////////////////////////////////////////////////////////////////////
// global objects

CReflector  g_Reflector;
CDmridDir   *g_DmridDir = NULL;
CYsfNodeDir *g_YsfNodeDir = NULL;

////////////////////////////////////////////////////////////////////////////////////////
// function declaration

#include "cusers.h"

static void PrintUsage(void)
{
    std::cout << "Usage: xlxd [-c <configfile>] [-f]" << std::endl;
    std::cout << "       xlxd <callsign> <listenip> <ambedip>       (deprecated)" << std::endl;
    std::cout << std::endl;
    std::cout << "  -c, --config <file>   configuration file (default /etc/xlxd/xlxd.ini)" << std::endl;
    std::cout << "  -f, --foreground      stay in foreground, log to stdout" << std::endl;
    std::cout << "  -h, --help            this help" << std::endl;
}

int main(int argc, const char * argv[])
{
    std::string configpath("/etc/xlxd/xlxd.ini");
    bool configexplicit = false;
    bool forceforeground = false;
    std::vector<std::string> positional;

    // parse command line
    for ( int i = 1; i < argc; i++ )
    {
        std::string arg(argv[i]);
        if ( (arg == "-c") || (arg == "--config") )
        {
            if ( ++i >= argc )
            {
                PrintUsage();
                return 1;
            }
            configpath = argv[i];
            configexplicit = true;
        }
        else if ( (arg == "-f") || (arg == "--foreground") )
        {
            forceforeground = true;
        }
        else if ( (arg == "-h") || (arg == "--help") )
        {
            PrintUsage();
            return 0;
        }
        else if ( !arg.empty() && (arg[0] == '-') )
        {
            std::cout << "Unknown option " << arg << std::endl;
            PrintUsage();
            return 1;
        }
        else
        {
            positional.push_back(arg);
        }
    }

    // load configuration file
    if ( !g_Config.LoadFromFile(configpath, configexplicit) )
    {
        return 1;
    }

    // legacy positional arguments override the configuration file
    if ( positional.size() == 3 )
    {
        std::cout << "Warning: positional arguments are deprecated, "
                  << "please use " << configpath << " instead (see xlxd -h)" << std::endl;
        g_Config.SetCallsign(positional[0]);
        g_Config.SetListenIp(positional[1]);
        g_Config.SetTranscoderIp(positional[2]);
    }
    else if ( !positional.empty() )
    {
        PrintUsage();
        return 1;
    }

    // a callsign is mandatory
    if ( g_Config.GetCallsign().empty() )
    {
        std::cout << "No reflector callsign configured "
                  << "(set [reflector] callsign in " << configpath << ")" << std::endl;
        return 1;
    }

    // daemonize if configured and not overridden
    if ( g_Config.IsDaemon() && !forceforeground )
    {
        // redirect cout, cerr and clog to syslog
        // (leaked deliberately: they must live until process exit)
        new syslog::redirect(std::cout);
        new syslog::redirect(std::cerr);
        new syslog::redirect(std::clog);

        // Fork the Parent Process
        pid_t pid, sid;
        pid = ::fork();
        if ( pid < 0 )
        {
            exit(EXIT_FAILURE);
        }

        // We got a good pid, Close the Parent Process
        if ( pid > 0 )
        {
            exit(EXIT_SUCCESS);
        }

        // Change File Mask
        ::umask(0);

        // Create a new Signature Id for our child
        sid = ::setsid();
        if ( sid < 0 )
        {
            exit(EXIT_FAILURE);
        }

        // Change Directory
        // If we cant find the directory we exit with failure.
        if ( (::chdir("/")) < 0 )
        {
            exit(EXIT_FAILURE);
        }

        // Close Standard File Descriptors
        close(STDIN_FILENO);
        close(STDOUT_FILENO);
        close(STDERR_FILENO);
    }

    // splash
    std::cout << "Starting xlxd " << VERSION_MAJOR << "." << VERSION_MINOR << "." << VERSION_REVISION << std::endl << std::endl;
    g_Config.Dump();

    // instantiate the callsign databases per config
    g_DmridDir = g_Config.IsDmridDbHttp()
               ? (CDmridDir *)new CDmridDirHttp : (CDmridDir *)new CDmridDirFile;
    g_YsfNodeDir = g_Config.IsYsfNodeDbHttp()
               ? (CYsfNodeDir *)new CYsfNodeDirHttp : (CYsfNodeDir *)new CYsfNodeDirFile;

    // initialize reflector
    g_Reflector.SetCallsign(g_Config.GetCallsign().c_str());
    g_Reflector.SetListenIp(CIp(g_Config.GetListenIp().c_str()));
    g_Reflector.SetTranscoderIp(CIp(g_Config.GetTranscoderIp().c_str()));

    // and let it run
    if ( !g_Reflector.Start() )
    {
        std::cout << "Error starting reflector" << std::endl;
        exit(EXIT_FAILURE);
    }
    std::cout << "Reflector " << g_Reflector.GetCallsign()
              << " started and listening on " << g_Reflector.GetListenIp() << std::endl;

    // run forever
    while ( true )
    {
        // sleep 60 seconds
        CTimePoint::TaskSleepFor(60000);
    }

    // and wait for end
    g_Reflector.Stop();
    std::cout << "Reflector stopped" << std::endl;

    // done
    exit(EXIT_SUCCESS);
}
