//
//  cconfig.cpp
//  xlxd
//
//  Configuration management for runtime YAML configuration
//

#include "cconfig.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <functional>

////////////////////////////////////////////////////////////////////////////////////////
// Global instance

CConfig g_Config;

////////////////////////////////////////////////////////////////////////////////////////
// Constructor & Destructor

CConfig::CConfig()
{
    SetDefaults();
}

CConfig::~CConfig()
{
}

////////////////////////////////////////////////////////////////////////////////////////
// Public methods

bool CConfig::LoadFromFile(const std::string& configPath)
{
    std::ifstream file(configPath);
    if (!file.is_open())
    {
        std::cerr << "Could not open config file: " << configPath << std::endl;
        std::cerr << "Using default configuration values" << std::endl;
        return false;
    }
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();
    
    try
    {
        ParseYAML(content);
        std::cout << "Configuration loaded from: " << configPath << std::endl;
        return true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error parsing config file: " << e.what() << std::endl;
        std::cerr << "Using default configuration values" << std::endl;
        return false;
    }
}

void CConfig::SetDefaults()
{
    // Global settings
    m_ModuleCount = 10;
    m_JsonMonitorEnabled = true;
    m_RunAsDaemon = true;
    
    // Protocol ports
    m_DExtraPort = 30001;
    m_DPlusPort = 20001;
    m_DCSPort = 30051;
    m_XLXPort = 10002;
    m_DMRPlusPort = 8880;
    m_DMRMMDVMPort = 62030;
    m_YSFPort = 42000;
    m_G3PresencePort = 12346;
    m_G3ConfigPort = 12345;
    m_G3DVPort = 40000;
    m_IMRSPort = 21110;
    m_TranscoderPort = 10100;
    m_JsonPort = 10001;
    
    // Keepalive periods (in seconds)
    m_DExtraKeepalivePeriod = 3;
    m_DPlusKeepalivePeriod = 1;
    m_DCSKeepalivePeriod = 1;
    m_XLXKeepalivePeriod = 1;
    m_DMRPlusKeepalivePeriod = 1;
    m_DMRMMDVMKeepalivePeriod = 10;
    m_YSFKeepalivePeriod = 3;
    m_G3KeepalivePeriod = 10;
    m_IMRSKeepalivePeriod = 30;
    m_TranscoderKeepalivePeriod = 5;
    
    // Keepalive timeouts (in seconds)
    m_DExtraKeepaliveTimeout = 30;  // DEXTRA_KEEPALIVE_PERIOD*10
    m_DPlusKeepaliveTimeout = 10;   // DPLUS_KEEPALIVE_PERIOD*10
    m_DCSKeepaliveTimeout = 30;     // DCS_KEEPALIVE_PERIOD*30
    m_XLXKeepaliveTimeout = 30;     // XLX_KEEPALIVE_PERIOD*30
    m_DMRPlusKeepaliveTimeout = 10; // DMRPLUS_KEEPALIVE_PERIOD*10
    m_DMRMMDVMKeepaliveTimeout = 100; // DMRMMDVM_KEEPALIVE_PERIOD*10
    m_YSFKeepaliveTimeout = 30;     // YSF_KEEPALIVE_PERIOD*10
    m_G3KeepaliveTimeout = 3600;    // 1 hour
    m_IMRSKeepaliveTimeout = 150;   // IMRS_KEEPALIVE_PERIOD*5
    m_TranscoderKeepaliveTimeout = 30;
    
    // YSF specific settings
    m_YSFDefaultNodeTxFreq = 437000000;
    m_YSFDefaultNodeRxFreq = 437000000;
    m_YSFAutolinkEnable = 0;
    m_YSFAutolinkModule = 'B';
    
    // IMRS specific settings
    m_IMRSDefaultModule = 'B';
    
    // Database settings
    m_DMRIDDBUseRLXServer = true;
    m_DMRIDDBPath = "/xlxd/dmrid.dat";
    m_DMRIDDBRefreshRate = 180;
    
    m_YSFNodeDBUseRLXServer = true;
    m_YSFNodeDBPath = "/xlxd/ysfnode.dat";
    m_YSFNodeDBRefreshRate = 180;
    
    // System paths
    m_XMLPath = "/var/log/xlxd.xml";
    m_WhitelistPath = "/xlxd/xlxd.whitelist";
    m_BlacklistPath = "/xlxd/xlxd.blacklist";
    m_InterlinklistPath = "/xlxd/xlxd.interlink";
    m_TerminalOptionsPath = "/xlxd/xlxd.terminal";
    m_DebugDumpPath = "/var/log/xlxd.debug";
    
    // Reporting settings
    m_XMLUpdatePeriod = 10;
    m_JsonUpdatePeriod = 10;
    m_LastHeardUsersMaxSize = 100;
}

////////////////////////////////////////////////////////////////////////////////////////
// Private methods

void CConfig::ParseYAML(const std::string& content)
{
    std::map<std::string, std::string> values;
    std::istringstream iss(content);
    std::string line;
    
    while (std::getline(iss, line))
    {
        // Remove leading/trailing whitespace
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);
        
        // Skip empty lines and comments
        if (line.empty() || line[0] == '#')
            continue;
        
        // Find the colon separator
        size_t colonPos = line.find(':');
        if (colonPos == std::string::npos)
            continue;
        
        std::string key = line.substr(0, colonPos);
        std::string value = line.substr(colonPos + 1);
        
        // Remove whitespace from key and value
        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t") + 1);
        
        // Remove inline comments from value
        size_t commentPos = value.find('#');
        if (commentPos != std::string::npos)
        {
            value = value.substr(0, commentPos);
            // Remove trailing whitespace after removing comment
            value.erase(value.find_last_not_of(" \t") + 1);
        }
        
        // Remove quotes from value if present
        if (!value.empty() && (value.front() == '"' || value.front() == '\''))
        {
            value.erase(0, 1);
            if (!value.empty() && (value.back() == '"' || value.back() == '\''))
                value.pop_back();
        }
        
        values[key] = value;
    }
    
    // Parse values
    m_ModuleCount = GetIntValue(values, "module_count", m_ModuleCount);
    m_JsonMonitorEnabled = GetBoolValue(values, "json_monitor_enabled", m_JsonMonitorEnabled);
    m_RunAsDaemon = GetBoolValue(values, "run_as_daemon", m_RunAsDaemon);
    
    // Protocol ports
    m_DExtraPort = GetIntValue(values, "dextra_port", m_DExtraPort);
    m_DPlusPort = GetIntValue(values, "dplus_port", m_DPlusPort);
    m_DCSPort = GetIntValue(values, "dcs_port", m_DCSPort);
    m_XLXPort = GetIntValue(values, "xlx_port", m_XLXPort);
    m_DMRPlusPort = GetIntValue(values, "dmrplus_port", m_DMRPlusPort);
    m_DMRMMDVMPort = GetIntValue(values, "dmrmmdvm_port", m_DMRMMDVMPort);
    m_YSFPort = GetIntValue(values, "ysf_port", m_YSFPort);
    m_G3PresencePort = GetIntValue(values, "g3_presence_port", m_G3PresencePort);
    m_G3ConfigPort = GetIntValue(values, "g3_config_port", m_G3ConfigPort);
    m_G3DVPort = GetIntValue(values, "g3_dv_port", m_G3DVPort);
    m_IMRSPort = GetIntValue(values, "imrs_port", m_IMRSPort);
    m_TranscoderPort = GetIntValue(values, "transcoder_port", m_TranscoderPort);
    m_JsonPort = GetIntValue(values, "json_port", m_JsonPort);
    
    // Keepalive periods
    m_DExtraKeepalivePeriod = GetIntValue(values, "dextra_keepalive_period", m_DExtraKeepalivePeriod);
    m_DPlusKeepalivePeriod = GetIntValue(values, "dplus_keepalive_period", m_DPlusKeepalivePeriod);
    m_DCSKeepalivePeriod = GetIntValue(values, "dcs_keepalive_period", m_DCSKeepalivePeriod);
    m_XLXKeepalivePeriod = GetIntValue(values, "xlx_keepalive_period", m_XLXKeepalivePeriod);
    m_DMRPlusKeepalivePeriod = GetIntValue(values, "dmrplus_keepalive_period", m_DMRPlusKeepalivePeriod);
    m_DMRMMDVMKeepalivePeriod = GetIntValue(values, "dmrmmdvm_keepalive_period", m_DMRMMDVMKeepalivePeriod);
    m_YSFKeepalivePeriod = GetIntValue(values, "ysf_keepalive_period", m_YSFKeepalivePeriod);
    m_G3KeepalivePeriod = GetIntValue(values, "g3_keepalive_period", m_G3KeepalivePeriod);
    m_IMRSKeepalivePeriod = GetIntValue(values, "imrs_keepalive_period", m_IMRSKeepalivePeriod);
    m_TranscoderKeepalivePeriod = GetIntValue(values, "transcoder_keepalive_period", m_TranscoderKeepalivePeriod);
    
    // Keepalive timeouts
    m_DExtraKeepaliveTimeout = GetIntValue(values, "dextra_keepalive_timeout", m_DExtraKeepaliveTimeout);
    m_DPlusKeepaliveTimeout = GetIntValue(values, "dplus_keepalive_timeout", m_DPlusKeepaliveTimeout);
    m_DCSKeepaliveTimeout = GetIntValue(values, "dcs_keepalive_timeout", m_DCSKeepaliveTimeout);
    m_XLXKeepaliveTimeout = GetIntValue(values, "xlx_keepalive_timeout", m_XLXKeepaliveTimeout);
    m_DMRPlusKeepaliveTimeout = GetIntValue(values, "dmrplus_keepalive_timeout", m_DMRPlusKeepaliveTimeout);
    m_DMRMMDVMKeepaliveTimeout = GetIntValue(values, "dmrmmdvm_keepalive_timeout", m_DMRMMDVMKeepaliveTimeout);
    m_YSFKeepaliveTimeout = GetIntValue(values, "ysf_keepalive_timeout", m_YSFKeepaliveTimeout);
    m_G3KeepaliveTimeout = GetIntValue(values, "g3_keepalive_timeout", m_G3KeepaliveTimeout);
    m_IMRSKeepaliveTimeout = GetIntValue(values, "imrs_keepalive_timeout", m_IMRSKeepaliveTimeout);
    m_TranscoderKeepaliveTimeout = GetIntValue(values, "transcoder_keepalive_timeout", m_TranscoderKeepaliveTimeout);
    
    // YSF specific settings
    m_YSFDefaultNodeTxFreq = GetIntValue(values, "ysf_default_node_tx_freq", m_YSFDefaultNodeTxFreq);
    m_YSFDefaultNodeRxFreq = GetIntValue(values, "ysf_default_node_rx_freq", m_YSFDefaultNodeRxFreq);
    m_YSFAutolinkEnable = GetIntValue(values, "ysf_autolink_enable", m_YSFAutolinkEnable);
    
    std::string ysfAutolinkModule = GetStringValue(values, "ysf_autolink_module", "B");
    if (!ysfAutolinkModule.empty())
        m_YSFAutolinkModule = ysfAutolinkModule[0];
    
    // IMRS specific settings
    std::string imrsDefaultModule = GetStringValue(values, "imrs_default_module", "B");
    if (!imrsDefaultModule.empty())
        m_IMRSDefaultModule = imrsDefaultModule[0];
    
    // Database settings
    m_DMRIDDBUseRLXServer = GetBoolValue(values, "dmriddb_use_rlx_server", m_DMRIDDBUseRLXServer);
    m_DMRIDDBPath = GetStringValue(values, "dmriddb_path", m_DMRIDDBPath);
    m_DMRIDDBRefreshRate = GetIntValue(values, "dmriddb_refresh_rate", m_DMRIDDBRefreshRate);
    
    m_YSFNodeDBUseRLXServer = GetBoolValue(values, "ysfnodedb_use_rlx_server", m_YSFNodeDBUseRLXServer);
    m_YSFNodeDBPath = GetStringValue(values, "ysfnodedb_path", m_YSFNodeDBPath);
    m_YSFNodeDBRefreshRate = GetIntValue(values, "ysfnodedb_refresh_rate", m_YSFNodeDBRefreshRate);
    
    // System paths
    m_XMLPath = GetStringValue(values, "xml_path", m_XMLPath);
    m_WhitelistPath = GetStringValue(values, "whitelist_path", m_WhitelistPath);
    m_BlacklistPath = GetStringValue(values, "blacklist_path", m_BlacklistPath);
    m_InterlinklistPath = GetStringValue(values, "interlinklist_path", m_InterlinklistPath);
    m_TerminalOptionsPath = GetStringValue(values, "terminal_options_path", m_TerminalOptionsPath);
    m_DebugDumpPath = GetStringValue(values, "debug_dump_path", m_DebugDumpPath);
    
    // Reporting settings
    m_XMLUpdatePeriod = GetIntValue(values, "xml_update_period", m_XMLUpdatePeriod);
    m_JsonUpdatePeriod = GetIntValue(values, "json_update_period", m_JsonUpdatePeriod);
    m_LastHeardUsersMaxSize = GetIntValue(values, "lastheard_users_max_size", m_LastHeardUsersMaxSize);
}

std::string CConfig::GetStringValue(const std::map<std::string, std::string>& values, const std::string& key, const std::string& defaultValue)
{
    auto it = values.find(key);
    return (it != values.end()) ? it->second : defaultValue;
}

int CConfig::GetIntValue(const std::map<std::string, std::string>& values, const std::string& key, int defaultValue)
{
    auto it = values.find(key);
    if (it != values.end())
    {
        try
        {
            return std::stoi(it->second);
        }
        catch (const std::exception&)
        {
            std::cerr << "Warning: Invalid integer value for " << key << ": " << it->second << std::endl;
        }
    }
    return defaultValue;
}

bool CConfig::GetBoolValue(const std::map<std::string, std::string>& values, const std::string& key, bool defaultValue)
{
    auto it = values.find(key);
    if (it != values.end())
    {
        std::string value = it->second;
        // Remove any remaining whitespace or invisible characters
        value.erase(std::remove_if(value.begin(), value.end(), ::isspace), value.end());
        std::transform(value.begin(), value.end(), value.begin(), ::tolower);
        
        if (value == "true" || value == "yes" || value == "1" || value == "on")
            return true;
        if (value == "false" || value == "no" || value == "0" || value == "off")
            return false;
        
        // Debug output to see what we actually got
        std::cerr << "Warning: Invalid boolean value for " << key << ": '" << value << "' (original: '" << it->second << "')" << std::endl;
    }
    return defaultValue;
}