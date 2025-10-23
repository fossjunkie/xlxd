//
//  main.h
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

#ifndef main_h
#define main_h

#include <vector>
#include <array>
#include <map>
#include <queue>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <ctime>
#include <cctype>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <arpa/inet.h>
#include <ifaddrs.h>

////////////////////////////////////////////////////////////////////////////////////////
// defines

// version -----------------------------------------------------

#define VERSION_MAJOR                   2
#define VERSION_MINOR                   5
#define VERSION_REVISION                3

// global ------------------------------------------------------

#define RUN_AS_DAEMON
#define JSON_MONITOR

// debug -------------------------------------------------------

//#define DEBUG_NO_ERROR_ON_XML_OPEN_FAIL
//#define DEBUG_DUMPFILE
//#define DEBUG_NO_G3_ICMP_SOCKET

// reflector ---------------------------------------------------

#define NB_OF_MODULES                   10
//#define NB_OF_MODULES                   NB_MODULES_MAX

// protocols ---------------------------------------------------

#define NB_OF_PROTOCOLS                 9

#define PROTOCOL_ANY                    -1
#define PROTOCOL_NONE                   0
#define PROTOCOL_DEXTRA                 1
#define PROTOCOL_DPLUS                  2
#define PROTOCOL_DCS                    3
#define PROTOCOL_XLX                    4
#define PROTOCOL_DMRPLUS                5
#define PROTOCOL_DMRMMDVM               6
#define PROTOCOL_YSF                    7
#define PROTOCOL_G3                     8
#define PROTOCOL_IMRS                   9

// DExtra
#define DEXTRA_PORT                     (g_Config.GetDExtraPort())                               // UDP port
#define DEXTRA_KEEPALIVE_PERIOD         (g_Config.GetDExtraKeepalivePeriod())                   // in seconds
#define DEXTRA_KEEPALIVE_TIMEOUT        (g_Config.GetDExtraKeepaliveTimeout())                  // in seconds

// DPlus
#define DPLUS_PORT                      (g_Config.GetDPlusPort())                               // UDP port
#define DPLUS_KEEPALIVE_PERIOD          (g_Config.GetDPlusKeepalivePeriod())                   // in seconds
#define DPLUS_KEEPALIVE_TIMEOUT         (g_Config.GetDPlusKeepaliveTimeout())                  // in seconds

// DCS
#define DCS_PORT                        (g_Config.GetDCSPort())                               // UDP port
#define DCS_KEEPALIVE_PERIOD            (g_Config.GetDCSKeepalivePeriod())                   // in seconds
#define DCS_KEEPALIVE_TIMEOUT           (g_Config.GetDCSKeepaliveTimeout())                  // in seconds

// XLX
#define XLX_PORT                        (g_Config.GetXLXPort())                               // UDP port
#define XLX_KEEPALIVE_PERIOD            (g_Config.GetXLXKeepalivePeriod())                   // in seconds
#define XLX_KEEPALIVE_TIMEOUT           (g_Config.GetXLXKeepaliveTimeout())                  // in seconds
#define XLX_RECONNECT_PERIOD            (g_Config.GetXLXReconnectPeriod())                   // in seconds

// DMRPlus (dongle)
#define DMRPLUS_PORT                    (g_Config.GetDMRPlusPort())                                // UDP port
#define DMRPLUS_KEEPALIVE_PERIOD        (g_Config.GetDMRPlusKeepalivePeriod())                   // in seconds
#define DMRPLUS_KEEPALIVE_TIMEOUT       (g_Config.GetDMRPlusKeepaliveTimeout())                  // in seconds
#define DMRPLUS_REFLECTOR_SLOT          (g_Config.GetDMRPlusReflectorSlot())
#define DMRPLUS_REFLECTOR_COLOUR        (g_Config.GetDMRPlusReflectorColour())

// DMRMmdvm
#define DMRMMDVM_PORT                   (g_Config.GetDMRMmdvmPort())                               // UDP port
#define DMRMMDVM_KEEPALIVE_PERIOD       (g_Config.GetDMRMmdvmKeepalivePeriod())                   // in seconds
#define DMRMMDVM_KEEPALIVE_TIMEOUT      (g_Config.GetDMRMmdvmKeepaliveTimeout())                  // in seconds
#define DMRMMDVM_REFLECTOR_SLOT         (g_Config.GetDMRMmdvmReflectorSlot())
#define DMRMMDVM_REFLECTOR_COLOUR       (g_Config.GetDMRMmdvmReflectorColour())

// YSF
#define YSF_PORT                        (g_Config.GetYSFPort())                               // UDP port
#define YSF_KEEPALIVE_PERIOD            (g_Config.GetYSFKeepalivePeriod())                   // in seconds
#define YSF_KEEPALIVE_TIMEOUT           (g_Config.GetYSFKeepaliveTimeout())                  // in seconds
#define YSF_DEFAULT_NODE_TX_FREQ        (g_Config.GetYSFDefaultNodeTxFreq())                 // in Hz
#define YSF_DEFAULT_NODE_RX_FREQ        (g_Config.GetYSFDefaultNodeRxFreq())                 // in Hz
#define YSF_AUTOLINK_ENABLE             0                                   // 1 = enable, 0 = disable auto-link
#define YSF_AUTOLINK_MODULE             (g_Config.GetYSFAutolinkModule())                    // module for client to auto-link to

// G3 Terminal
#define G3_PRESENCE_PORT                (g_Config.GetG3PresencePort())                               // UDP port
#define G3_CONFIG_PORT                  (g_Config.GetG3ConfigPort())                                 // UDP port
#define G3_DV_PORT                      (g_Config.GetG3DVPort())                                     // UDP port
#define G3_KEEPALIVE_PERIOD             (g_Config.GetG3KeepalivePeriod())                            // in seconds
#define G3_KEEPALIVE_TIMEOUT            (g_Config.GetG3KeepaliveTimeout())                           // in seconds, 1 hour

// IMRS
#define IMRS_PORT                       (g_Config.GetIMRSPort())                               // UDP port
#define IMRS_KEEPALIVE_PERIOD           (g_Config.GetIMRSKeepalivePeriod())                   // in seconds
#define IMRS_KEEPALIVE_TIMEOUT          (g_Config.GetIMRSKeepaliveTimeout())                  // in seconds
#define IMRS_DEFAULT_MODULE             (g_Config.GetIMRSDefaultModule())                     // default module to link in

// Transcoder server --------------------------------------------

#define TRANSCODER_PORT                 (g_Config.GetTranscoderPort())                               // UDP port
#define TRANSCODER_KEEPALIVE_PERIOD     (g_Config.GetTranscoderKeepalivePeriod())                   // in seconds
#define TRANSCODER_KEEPALIVE_TIMEOUT    (g_Config.GetTranscoderKeepaliveTimeout())                  // in seconds
#define TRANSCODER_AMBEPACKET_TIMEOUT   (g_Config.GetTranscoderAmbePacketTimeout())                 // in ms

// codec --------------------------------------------------------

#define CODEC_NONE                      0
#define CODEC_AMBEPLUS                  1                                   // DStar
#define CODEC_AMBE2PLUS                 2                                   // DMR


// DMRid database -----------------------------------------------

#define DMRIDDB_USE_RLX_SERVER          1                                   // 1 = use http, 0 = use local file
#define DMRIDDB_PATH                    "/xlxd/dmrid.dat"                   // local file path
#define DMRIDDB_REFRESH_RATE            180                                 // in minutes

// Wires-X node database ----------------------------------------

#define YSFNODEDB_USE_RLX_SERVER        1                                   // 1 = use http, 0 = use local file
#define YSFNODEDB_PATH                  "/xlxd/ysfnode.dat"                 // local file path
#define YSFNODEDB_REFRESH_RATE          180                                 // in minutes

// xml & json reporting -----------------------------------------

#define LASTHEARD_USERS_MAX_SIZE        (g_Config.GetLastHeardUsersMaxSize())
#define XML_UPDATE_PERIOD               (g_Config.GetXMLUpdatePeriod())                              // in seconds
#define JSON_UPDATE_PERIOD              (g_Config.GetJsonUpdatePeriod())                              // in seconds
#define JSON_PORT                       (g_Config.GetJsonPort())

// system paths -------------------------------------------------

#define XML_PATH                        "/var/log/xlxd.xml"
#define WHITELIST_PATH                  "/xlxd/xlxd.whitelist"
#define BLACKLIST_PATH                  "/xlxd/xlxd.blacklist"
#define INTERLINKLIST_PATH              "/xlxd/xlxd.interlink"
#define TERMINALOPTIONS_PATH            "/xlxd/xlxd.terminal"
#define DEBUGDUMP_PATH                  "/var/log/xlxd.debug"

// system constants ---------------------------------------------

#define NB_MODULES_MAX                  26

////////////////////////////////////////////////////////////////////////////////////////
// typedefs

typedef unsigned char           uint8;
typedef unsigned short          uint16;
typedef unsigned int            uint32;
typedef unsigned int            uint;


////////////////////////////////////////////////////////////////////////////////////////
// macros

#define MIN(a,b) 				((a) < (b))?(a):(b)
#define MAX(a,b) 				((a) > (b))?(a):(b)
#define MAKEWORD(low, high)		((uint16)(((uint8)(low)) | (((uint16)((uint8)(high))) << 8)))
#define MAKEDWORD(low, high)	((uint32)(((uint16)(low)) | (((uint32)((uint16)(high))) << 16)))
#define LOBYTE(w)				((uint8)(uint16)(w & 0x00FF))
#define HIBYTE(w)				((uint8)((((uint16)(w)) >> 8) & 0xFF))
#define LOWORD(dw)				((uint16)(uint32)(dw & 0x0000FFFF))
#define HIWORD(dw)				((uint16)((((uint32)(dw)) >> 16) & 0xFFFF))

////////////////////////////////////////////////////////////////////////////////////////
// global objects

class CReflector;
extern CReflector  g_Reflector;

class CGateKeeper;
extern CGateKeeper g_GateKeeper;

#if (DMRIDDB_USE_RLX_SERVER == 1)
    class CDmridDirHttp;
    extern CDmridDirHttp   g_DmridDir;
#else
    class CDmridDirFile;
    extern CDmridDirFile   g_DmridDir;
#endif

#if (YSFNODEDB_USE_RLX_SERVER == 1)
    class CYsfNodeDirHttp;
    extern CYsfNodeDirHttp   g_YsfNodeDir;
#else
    class CYsfNodeDirFile;
    extern CYsfNodeDirFile   g_YsfNodeDir;
#endif

class CTranscoder;
extern CTranscoder g_Transcoder;

// Configuration - include after all defines to avoid circular dependencies
#include "cconfig.h"
extern CConfig& g_Config;

////////////////////////////////////////////////////////////////////////////////////////
#endif /* main_h */
