//
//  cconfig.cpp
//  xlxd
//
//  Created for XLX Configuration Management
//  Copyright © 2024 XLX Project. All rights reserved.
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
#include "cconfig.h"
#include <fstream>
#include <iostream>

CConfig& CConfig::GetInstance()
{
    static CConfig instance;
    return instance;
}

CConfig::CConfig()
    : m_IsValid(false)
{
    SetDefaults();
}

void CConfig::SetDefaults()
{
    std::lock_guard<std::mutex> lock(m_ConfigMutex);
    
    // Server configuration (from main.h defaults)
    m_ModuleCount = 10;  // NB_OF_MODULES
    m_RunAsDaemon = true;  // RUN_AS_DAEMON defined
    m_JsonMonitor = true;  // JSON_MONITOR defined
    
    // Network ports
    m_DExtraPort = 30001;  // DEXTRA_PORT
    m_DPlusPort = 20001;   // DPLUS_PORT
    m_DCSPort = 30051;     // DCS_PORT
    m_XLXPort = 10002;     // XLX_PORT
    m_DMRPlusPort = 8880;  // DMRPLUS_PORT
    m_DMRMmdvmPort = 62030; // DMRMMDVM_PORT
    m_YSFPort = 42000;     // YSF_PORT
    m_G3PresencePort = 12346; // G3_PRESENCE_PORT
    m_G3ConfigPort = 12345;   // G3_CONFIG_PORT
    m_G3DVPort = 40000;       // G3_DV_PORT
    m_IMRSPort = 21110;       // IMRS_PORT
    m_TranscoderPort = 10100; // TRANSCODER_PORT
    m_JsonPort = 10001;       // JSON_PORT
    
    // Timing configuration
    m_DExtraKeepalivePeriod = 3;   // DEXTRA_KEEPALIVE_PERIOD
    m_DExtraKeepaliveTimeout = 30; // DEXTRA_KEEPALIVE_TIMEOUT (period * 10)
    m_DPlusKeepalivePeriod = 1;    // DPLUS_KEEPALIVE_PERIOD
    m_DPlusKeepaliveTimeout = 10;  // DPLUS_KEEPALIVE_TIMEOUT (period * 10)
    m_DCSKeepalivePeriod = 1;      // DCS_KEEPALIVE_PERIOD
    m_DCSKeepaliveTimeout = 30;    // DCS_KEEPALIVE_TIMEOUT (period * 30)
    m_XLXKeepalivePeriod = 1;      // XLX_KEEPALIVE_PERIOD
    m_XLXKeepaliveTimeout = 30;    // XLX_KEEPALIVE_TIMEOUT (period * 30)
    m_XLXReconnectPeriod = 5;      // XLX_RECONNECT_PERIOD
    m_DMRPlusKeepalivePeriod = 1;  // DMRPLUS_KEEPALIVE_PERIOD
    m_DMRPlusKeepaliveTimeout = 10; // DMRPLUS_KEEPALIVE_TIMEOUT (period * 10)
    m_DMRMmdvmKeepalivePeriod = 10; // DMRMMDVM_KEEPALIVE_PERIOD
    m_DMRMmdvmKeepaliveTimeout = 100; // DMRMMDVM_KEEPALIVE_TIMEOUT (period * 10)
    m_YSFKeepalivePeriod = 3;      // YSF_KEEPALIVE_PERIOD
    m_YSFKeepaliveTimeout = 30;    // YSF_KEEPALIVE_TIMEOUT (period * 10)
    m_G3KeepalivePeriod = 10;      // G3_KEEPALIVE_PERIOD
    m_G3KeepaliveTimeout = 3600;   // G3_KEEPALIVE_TIMEOUT
    m_IMRSKeepalivePeriod = 30;    // IMRS_KEEPALIVE_PERIOD
    m_IMRSKeepaliveTimeout = 150;  // IMRS_KEEPALIVE_TIMEOUT (period * 5)
    m_TranscoderKeepalivePeriod = 5; // TRANSCODER_KEEPALIVE_PERIOD
    m_TranscoderKeepaliveTimeout = 30; // TRANSCODER_KEEPALIVE_TIMEOUT
    m_TranscoderAmbePacketTimeout = 400; // TRANSCODER_AMBEPACKET_TIMEOUT
    
    // Protocol-specific settings
    m_DMRPlusReflectorSlot = 2;    // DMRPLUS_REFLECTOR_SLOT (DMR_SLOT2)
    m_DMRPlusReflectorColour = 1;  // DMRPLUS_REFLECTOR_COLOUR
    m_DMRMmdvmReflectorSlot = 2;   // DMRMMDVM_REFLECTOR_SLOT (DMR_SLOT2)
    m_DMRMmdvmReflectorColour = 1; // DMRMMDVM_REFLECTOR_COLOUR
    m_YSFDefaultNodeTxFreq = 437000000; // YSF_DEFAULT_NODE_TX_FREQ
    m_YSFDefaultNodeRxFreq = 437000000; // YSF_DEFAULT_NODE_RX_FREQ
    m_YSFAutolinkEnable = false;   // YSF_AUTOLINK_ENABLE (0)
    m_YSFAutolinkModule = 'B';     // YSF_AUTOLINK_MODULE
    m_IMRSDefaultModule = 'B';     // IMRS_DEFAULT_MODULE
    
    // Database configuration
    m_DMRIDDBUseRLXServer = true;  // DMRIDDB_USE_RLX_SERVER (1)
    m_DMRIDDBPath = "/xlxd/dmrid.dat"; // DMRIDDB_PATH
    m_DMRIDDBRefreshRate = 180;    // DMRIDDB_REFRESH_RATE
    m_YSFNodeDBUseRLXServer = true; // YSFNODEDB_USE_RLX_SERVER (1)
    m_YSFNodeDBPath = "/xlxd/ysfnode.dat"; // YSFNODEDB_PATH
    m_YSFNodeDBRefreshRate = 180;  // YSFNODEDB_REFRESH_RATE
    
    // Reporting configuration
    m_LastHeardUsersMaxSize = 100; // LASTHEARD_USERS_MAX_SIZE
    m_XMLUpdatePeriod = 10;        // XML_UPDATE_PERIOD
    m_JsonUpdatePeriod = 10;       // JSON_UPDATE_PERIOD
    
    // File paths
    m_XMLPath = "/var/log/xlxd.xml";           // XML_PATH
    m_WhitelistPath = "/xlxd/xlxd.whitelist";  // WHITELIST_PATH
    m_BlacklistPath = "/xlxd/xlxd.blacklist";  // BLACKLIST_PATH
    m_InterlinkPath = "/xlxd/xlxd.interlink";  // INTERLINKLIST_PATH
    m_TerminalOptionsPath = "/xlxd/xlxd.terminal"; // TERMINALOPTIONS_PATH
    m_DebugDumpPath = "/var/log/xlxd.debug";   // DEBUGDUMP_PATH
    
    m_IsValid = true;
    m_LastError.clear();
}

bool CConfig::Load(const std::string& configPath)
{
    std::lock_guard<std::mutex> lock(m_ConfigMutex);
    
    m_ConfigPath = configPath;
    
    try {
        // First set defaults
        SetDefaults();
        
        // Try to load YAML config file
        std::ifstream file(configPath);
        if (file.good()) {
            YAML::Node config = YAML::LoadFile(configPath);
            if (!LoadFromYAML(config)) {
                return false;
            }
            std::cout << "Configuration loaded from: " << configPath << std::endl;
        } else {
            std::cout << "Configuration file not found, using defaults: " << configPath << std::endl;
        }
        
        ValidateConfiguration();
        return m_IsValid;
        
    } catch (const std::exception& e) {
        m_LastError = "Failed to load configuration: " + std::string(e.what());
        m_IsValid = false;
        std::cerr << m_LastError << std::endl;
        return false;
    }
}

bool CConfig::Reload()
{
    return Load(m_ConfigPath);
}

bool CConfig::LoadFromYAML(const YAML::Node& config)
{
    try {
        // Server configuration
        if (config["server"]) {
            auto server = config["server"];
            if (server["modules"]) m_ModuleCount = server["modules"].as<int>();
            if (server["run_as_daemon"]) m_RunAsDaemon = server["run_as_daemon"].as<bool>();
            if (server["json_monitor"]) m_JsonMonitor = server["json_monitor"].as<bool>();
        }
        
        // Network configuration
        if (config["network"] && config["network"]["protocols"]) {
            auto protocols = config["network"]["protocols"];
            
            if (protocols["dextra"]) {
                auto dextra = protocols["dextra"];
                if (dextra["port"]) m_DExtraPort = dextra["port"].as<int>();
                if (dextra["keepalive_period"]) m_DExtraKeepalivePeriod = dextra["keepalive_period"].as<int>();
                if (dextra["keepalive_timeout"]) m_DExtraKeepaliveTimeout = dextra["keepalive_timeout"].as<int>();
            }
            
            if (protocols["dplus"]) {
                auto dplus = protocols["dplus"];
                if (dplus["port"]) m_DPlusPort = dplus["port"].as<int>();
                if (dplus["keepalive_period"]) m_DPlusKeepalivePeriod = dplus["keepalive_period"].as<int>();
                if (dplus["keepalive_timeout"]) m_DPlusKeepaliveTimeout = dplus["keepalive_timeout"].as<int>();
            }
            
            if (protocols["dcs"]) {
                auto dcs = protocols["dcs"];
                if (dcs["port"]) m_DCSPort = dcs["port"].as<int>();
                if (dcs["keepalive_period"]) m_DCSKeepalivePeriod = dcs["keepalive_period"].as<int>();
                if (dcs["keepalive_timeout"]) m_DCSKeepaliveTimeout = dcs["keepalive_timeout"].as<int>();
            }
            
            if (protocols["xlx"]) {
                auto xlx = protocols["xlx"];
                if (xlx["port"]) m_XLXPort = xlx["port"].as<int>();
                if (xlx["keepalive_period"]) m_XLXKeepalivePeriod = xlx["keepalive_period"].as<int>();
                if (xlx["keepalive_timeout"]) m_XLXKeepaliveTimeout = xlx["keepalive_timeout"].as<int>();
                if (xlx["reconnect_period"]) m_XLXReconnectPeriod = xlx["reconnect_period"].as<int>();
            }
            
            if (protocols["dmrplus"]) {
                auto dmrplus = protocols["dmrplus"];
                if (dmrplus["port"]) m_DMRPlusPort = dmrplus["port"].as<int>();
                if (dmrplus["keepalive_period"]) m_DMRPlusKeepalivePeriod = dmrplus["keepalive_period"].as<int>();
                if (dmrplus["keepalive_timeout"]) m_DMRPlusKeepaliveTimeout = dmrplus["keepalive_timeout"].as<int>();
                if (dmrplus["reflector_slot"]) m_DMRPlusReflectorSlot = dmrplus["reflector_slot"].as<int>();
                if (dmrplus["reflector_colour"]) m_DMRPlusReflectorColour = dmrplus["reflector_colour"].as<int>();
            }
            
            if (protocols["dmrmmdvm"]) {
                auto dmrmmdvm = protocols["dmrmmdvm"];
                if (dmrmmdvm["port"]) m_DMRMmdvmPort = dmrmmdvm["port"].as<int>();
                if (dmrmmdvm["keepalive_period"]) m_DMRMmdvmKeepalivePeriod = dmrmmdvm["keepalive_period"].as<int>();
                if (dmrmmdvm["keepalive_timeout"]) m_DMRMmdvmKeepaliveTimeout = dmrmmdvm["keepalive_timeout"].as<int>();
                if (dmrmmdvm["reflector_slot"]) m_DMRMmdvmReflectorSlot = dmrmmdvm["reflector_slot"].as<int>();
                if (dmrmmdvm["reflector_colour"]) m_DMRMmdvmReflectorColour = dmrmmdvm["reflector_colour"].as<int>();
            }
            
            if (protocols["ysf"]) {
                auto ysf = protocols["ysf"];
                if (ysf["port"]) m_YSFPort = ysf["port"].as<int>();
                if (ysf["keepalive_period"]) m_YSFKeepalivePeriod = ysf["keepalive_period"].as<int>();
                if (ysf["keepalive_timeout"]) m_YSFKeepaliveTimeout = ysf["keepalive_timeout"].as<int>();
                if (ysf["default_tx_freq"]) m_YSFDefaultNodeTxFreq = ysf["default_tx_freq"].as<uint32_t>();
                if (ysf["default_rx_freq"]) m_YSFDefaultNodeRxFreq = ysf["default_rx_freq"].as<uint32_t>();
                if (ysf["autolink_enable"]) m_YSFAutolinkEnable = ysf["autolink_enable"].as<bool>();
                if (ysf["autolink_module"]) m_YSFAutolinkModule = ysf["autolink_module"].as<std::string>()[0];
            }
            
            if (protocols["g3_terminal"]) {
                auto g3 = protocols["g3_terminal"];
                if (g3["presence_port"]) m_G3PresencePort = g3["presence_port"].as<int>();
                if (g3["config_port"]) m_G3ConfigPort = g3["config_port"].as<int>();
                if (g3["dv_port"]) m_G3DVPort = g3["dv_port"].as<int>();
                if (g3["keepalive_period"]) m_G3KeepalivePeriod = g3["keepalive_period"].as<int>();
                if (g3["keepalive_timeout"]) m_G3KeepaliveTimeout = g3["keepalive_timeout"].as<int>();
            }
            
            if (protocols["imrs"]) {
                auto imrs = protocols["imrs"];
                if (imrs["port"]) m_IMRSPort = imrs["port"].as<int>();
                if (imrs["keepalive_period"]) m_IMRSKeepalivePeriod = imrs["keepalive_period"].as<int>();
                if (imrs["keepalive_timeout"]) m_IMRSKeepaliveTimeout = imrs["keepalive_timeout"].as<int>();
                if (imrs["default_module"]) m_IMRSDefaultModule = imrs["default_module"].as<std::string>()[0];
            }
        }
        
        // Transcoder configuration
        if (config["transcoder"]) {
            auto transcoder = config["transcoder"];
            if (transcoder["port"]) m_TranscoderPort = transcoder["port"].as<int>();
            if (transcoder["keepalive_period"]) m_TranscoderKeepalivePeriod = transcoder["keepalive_period"].as<int>();
            if (transcoder["keepalive_timeout"]) m_TranscoderKeepaliveTimeout = transcoder["keepalive_timeout"].as<int>();
            if (transcoder["ambe_packet_timeout"]) m_TranscoderAmbePacketTimeout = transcoder["ambe_packet_timeout"].as<int>();
        }
        
        // Reporting configuration
        if (config["reporting"]) {
            auto reporting = config["reporting"];
            if (reporting["xml"] && reporting["xml"]["update_period"]) {
                m_XMLUpdatePeriod = reporting["xml"]["update_period"].as<int>();
            }
            if (reporting["json"]) {
                auto json = reporting["json"];
                if (json["update_period"]) m_JsonUpdatePeriod = json["update_period"].as<int>();
                if (json["port"]) m_JsonPort = json["port"].as<int>();
            }
            if (reporting["lastheard_users_max"]) {
                m_LastHeardUsersMaxSize = reporting["lastheard_users_max"].as<int>();
            }
        }
        
        // Database configuration
        if (config["databases"]) {
            auto databases = config["databases"];
            if (databases["dmrid"]) {
                auto dmrid = databases["dmrid"];
                if (dmrid["use_http"]) m_DMRIDDBUseRLXServer = dmrid["use_http"].as<bool>();
                if (dmrid["file_path"]) m_DMRIDDBPath = dmrid["file_path"].as<std::string>();
                if (dmrid["refresh_rate"]) m_DMRIDDBRefreshRate = dmrid["refresh_rate"].as<int>();
            }
            if (databases["ysfnode"]) {
                auto ysfnode = databases["ysfnode"];
                if (ysfnode["use_http"]) m_YSFNodeDBUseRLXServer = ysfnode["use_http"].as<bool>();
                if (ysfnode["file_path"]) m_YSFNodeDBPath = ysfnode["file_path"].as<std::string>();
                if (ysfnode["refresh_rate"]) m_YSFNodeDBRefreshRate = ysfnode["refresh_rate"].as<int>();
            }
        }
        
        // Security configuration
        if (config["security"]) {
            auto security = config["security"];
            if (security["whitelist_path"]) m_WhitelistPath = security["whitelist_path"].as<std::string>();
            if (security["blacklist_path"]) m_BlacklistPath = security["blacklist_path"].as<std::string>();
            if (security["interlink_path"]) m_InterlinkPath = security["interlink_path"].as<std::string>();
            if (security["terminal_options_path"]) m_TerminalOptionsPath = security["terminal_options_path"].as<std::string>();
        }
        
        // Logging configuration
        if (config["logging"]) {
            auto logging = config["logging"];
            if (logging["debug_dump_path"]) m_DebugDumpPath = logging["debug_dump_path"].as<std::string>();
        }
        
        // Reporting file paths
        if (config["reporting"] && config["reporting"]["xml"] && config["reporting"]["xml"]["file_path"]) {
            m_XMLPath = config["reporting"]["xml"]["file_path"].as<std::string>();
        }
        
        return true;
        
    } catch (const std::exception& e) {
        m_LastError = "YAML parsing error: " + std::string(e.what());
        return false;
    }
}

void CConfig::ValidateConfiguration()
{
    m_IsValid = true;
    m_LastError.clear();
    
    // Validate port ranges
    auto validatePort = [this](int port, const std::string& name) {
        if (port < 1 || port > 65535) {
            m_LastError += name + " port " + std::to_string(port) + " is out of range (1-65535). ";
            m_IsValid = false;
        }
    };
    
    validatePort(m_DExtraPort, "DExtra");
    validatePort(m_DPlusPort, "DPlus");
    validatePort(m_DCSPort, "DCS");
    validatePort(m_XLXPort, "XLX");
    validatePort(m_DMRPlusPort, "DMRPlus");
    validatePort(m_DMRMmdvmPort, "DMRMmdvm");
    validatePort(m_YSFPort, "YSF");
    validatePort(m_G3PresencePort, "G3 Presence");
    validatePort(m_G3ConfigPort, "G3 Config");
    validatePort(m_G3DVPort, "G3 DV");
    validatePort(m_IMRSPort, "IMRS");
    validatePort(m_TranscoderPort, "Transcoder");
    validatePort(m_JsonPort, "JSON");
    
    // Validate module count
    if (m_ModuleCount < 1 || m_ModuleCount > 26) {
        m_LastError += "Module count " + std::to_string(m_ModuleCount) + " is out of range (1-26). ";
        m_IsValid = false;
    }
    
    // Validate timing values
    if (m_DExtraKeepalivePeriod < 1 || m_DExtraKeepalivePeriod > 300) {
        m_LastError += "DExtra keepalive period out of range. ";
        m_IsValid = false;
    }
    
    // Validate DMR slot numbers
    if (m_DMRPlusReflectorSlot < 1 || m_DMRPlusReflectorSlot > 2) {
        m_LastError += "DMRPlus reflector slot must be 1 or 2. ";
        m_IsValid = false;
    }
    
    if (m_DMRMmdvmReflectorSlot < 1 || m_DMRMmdvmReflectorSlot > 2) {
        m_LastError += "DMRMmdvm reflector slot must be 1 or 2. ";
        m_IsValid = false;
    }
    
    // Validate module characters
    if (m_YSFAutolinkModule < 'A' || m_YSFAutolinkModule > 'Z') {
        m_LastError += "YSF autolink module must be A-Z. ";
        m_IsValid = false;
    }
    
    if (m_IMRSDefaultModule < 'A' || m_IMRSDefaultModule > 'Z') {
        m_LastError += "IMRS default module must be A-Z. ";
        m_IsValid = false;
    }
    
    if (!m_IsValid) {
        std::cerr << "Configuration validation failed: " << m_LastError << std::endl;
    }
}