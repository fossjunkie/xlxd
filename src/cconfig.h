//
//  cconfig.h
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

#ifndef cconfig_h
#define cconfig_h

#include <string>
#include <mutex>
#include <yaml-cpp/yaml.h>

class CConfig
{
public:
    // Singleton access
    static CConfig& GetInstance();
    
    // Initialization
    bool Load(const std::string& configPath = "/xlxd/xlxd.yaml");
    bool Reload();
    
    // Server configuration
    int GetModuleCount() const { return m_ModuleCount; }
    bool GetRunAsDaemon() const { return m_RunAsDaemon; }
    bool GetJsonMonitor() const { return m_JsonMonitor; }
    
    // Network ports
    int GetDExtraPort() const { return m_DExtraPort; }
    int GetDPlusPort() const { return m_DPlusPort; }
    int GetDCSPort() const { return m_DCSPort; }
    int GetXLXPort() const { return m_XLXPort; }
    int GetDMRPlusPort() const { return m_DMRPlusPort; }
    int GetDMRMmdvmPort() const { return m_DMRMmdvmPort; }
    int GetYSFPort() const { return m_YSFPort; }
    int GetG3PresencePort() const { return m_G3PresencePort; }
    int GetG3ConfigPort() const { return m_G3ConfigPort; }
    int GetG3DVPort() const { return m_G3DVPort; }
    int GetIMRSPort() const { return m_IMRSPort; }
    int GetTranscoderPort() const { return m_TranscoderPort; }
    int GetJsonPort() const { return m_JsonPort; }
    
    // Timing configuration
    int GetDExtraKeepalivePeriod() const { return m_DExtraKeepalivePeriod; }
    int GetDExtraKeepaliveTimeout() const { return m_DExtraKeepaliveTimeout; }
    int GetDPlusKeepalivePeriod() const { return m_DPlusKeepalivePeriod; }
    int GetDPlusKeepaliveTimeout() const { return m_DPlusKeepaliveTimeout; }
    int GetDCSKeepalivePeriod() const { return m_DCSKeepalivePeriod; }
    int GetDCSKeepaliveTimeout() const { return m_DCSKeepaliveTimeout; }
    int GetXLXKeepalivePeriod() const { return m_XLXKeepalivePeriod; }
    int GetXLXKeepaliveTimeout() const { return m_XLXKeepaliveTimeout; }
    int GetXLXReconnectPeriod() const { return m_XLXReconnectPeriod; }
    int GetDMRPlusKeepalivePeriod() const { return m_DMRPlusKeepalivePeriod; }
    int GetDMRPlusKeepaliveTimeout() const { return m_DMRPlusKeepaliveTimeout; }
    int GetDMRMmdvmKeepalivePeriod() const { return m_DMRMmdvmKeepalivePeriod; }
    int GetDMRMmdvmKeepaliveTimeout() const { return m_DMRMmdvmKeepaliveTimeout; }
    int GetYSFKeepalivePeriod() const { return m_YSFKeepalivePeriod; }
    int GetYSFKeepaliveTimeout() const { return m_YSFKeepaliveTimeout; }
    int GetG3KeepalivePeriod() const { return m_G3KeepalivePeriod; }
    int GetG3KeepaliveTimeout() const { return m_G3KeepaliveTimeout; }
    int GetIMRSKeepalivePeriod() const { return m_IMRSKeepalivePeriod; }
    int GetIMRSKeepaliveTimeout() const { return m_IMRSKeepaliveTimeout; }
    int GetTranscoderKeepalivePeriod() const { return m_TranscoderKeepalivePeriod; }
    int GetTranscoderKeepaliveTimeout() const { return m_TranscoderKeepaliveTimeout; }
    int GetTranscoderAmbePacketTimeout() const { return m_TranscoderAmbePacketTimeout; }
    
    // Protocol-specific settings
    int GetDMRPlusReflectorSlot() const { return m_DMRPlusReflectorSlot; }
    int GetDMRPlusReflectorColour() const { return m_DMRPlusReflectorColour; }
    int GetDMRMmdvmReflectorSlot() const { return m_DMRMmdvmReflectorSlot; }
    int GetDMRMmdvmReflectorColour() const { return m_DMRMmdvmReflectorColour; }
    uint32_t GetYSFDefaultNodeTxFreq() const { return m_YSFDefaultNodeTxFreq; }
    uint32_t GetYSFDefaultNodeRxFreq() const { return m_YSFDefaultNodeRxFreq; }
    bool GetYSFAutolinkEnable() const { return m_YSFAutolinkEnable; }
    char GetYSFAutolinkModule() const { return m_YSFAutolinkModule; }
    char GetIMRSDefaultModule() const { return m_IMRSDefaultModule; }
    
    // Database configuration
    bool GetDMRIDDBUseRLXServer() const { return m_DMRIDDBUseRLXServer; }
    const std::string& GetDMRIDDBPath() const { return m_DMRIDDBPath; }
    int GetDMRIDDBRefreshRate() const { return m_DMRIDDBRefreshRate; }
    bool GetYSFNodeDBUseRLXServer() const { return m_YSFNodeDBUseRLXServer; }
    const std::string& GetYSFNodeDBPath() const { return m_YSFNodeDBPath; }
    int GetYSFNodeDBRefreshRate() const { return m_YSFNodeDBRefreshRate; }
    
    // Reporting configuration
    int GetLastHeardUsersMaxSize() const { return m_LastHeardUsersMaxSize; }
    int GetXMLUpdatePeriod() const { return m_XMLUpdatePeriod; }
    int GetJsonUpdatePeriod() const { return m_JsonUpdatePeriod; }
    
    // File paths
    const std::string& GetXMLPath() const { return m_XMLPath; }
    const std::string& GetWhitelistPath() const { return m_WhitelistPath; }
    const std::string& GetBlacklistPath() const { return m_BlacklistPath; }
    const std::string& GetInterlinkPath() const { return m_InterlinkPath; }
    const std::string& GetTerminalOptionsPath() const { return m_TerminalOptionsPath; }
    const std::string& GetDebugDumpPath() const { return m_DebugDumpPath; }
    
    // Validation
    bool IsValid() const { return m_IsValid; }
    const std::string& GetLastError() const { return m_LastError; }

private:
    CConfig();
    ~CConfig() = default;
    CConfig(const CConfig&) = delete;
    CConfig& operator=(const CConfig&) = delete;
    
    void SetDefaults();
    bool LoadFromYAML(const YAML::Node& config);
    void ValidateConfiguration();
    
    mutable std::mutex m_ConfigMutex;
    std::string m_ConfigPath;
    bool m_IsValid;
    std::string m_LastError;
    
    // Server configuration
    int m_ModuleCount;
    bool m_RunAsDaemon;
    bool m_JsonMonitor;
    
    // Network ports
    int m_DExtraPort;
    int m_DPlusPort;
    int m_DCSPort;
    int m_XLXPort;
    int m_DMRPlusPort;
    int m_DMRMmdvmPort;
    int m_YSFPort;
    int m_G3PresencePort;
    int m_G3ConfigPort;
    int m_G3DVPort;
    int m_IMRSPort;
    int m_TranscoderPort;
    int m_JsonPort;
    
    // Timing configuration
    int m_DExtraKeepalivePeriod;
    int m_DExtraKeepaliveTimeout;
    int m_DPlusKeepalivePeriod;
    int m_DPlusKeepaliveTimeout;
    int m_DCSKeepalivePeriod;
    int m_DCSKeepaliveTimeout;
    int m_XLXKeepalivePeriod;
    int m_XLXKeepaliveTimeout;
    int m_XLXReconnectPeriod;
    int m_DMRPlusKeepalivePeriod;
    int m_DMRPlusKeepaliveTimeout;
    int m_DMRMmdvmKeepalivePeriod;
    int m_DMRMmdvmKeepaliveTimeout;
    int m_YSFKeepalivePeriod;
    int m_YSFKeepaliveTimeout;
    int m_G3KeepalivePeriod;
    int m_G3KeepaliveTimeout;
    int m_IMRSKeepalivePeriod;
    int m_IMRSKeepaliveTimeout;
    int m_TranscoderKeepalivePeriod;
    int m_TranscoderKeepaliveTimeout;
    int m_TranscoderAmbePacketTimeout;
    
    // Protocol-specific settings
    int m_DMRPlusReflectorSlot;
    int m_DMRPlusReflectorColour;
    int m_DMRMmdvmReflectorSlot;
    int m_DMRMmdvmReflectorColour;
    uint32_t m_YSFDefaultNodeTxFreq;
    uint32_t m_YSFDefaultNodeRxFreq;
    bool m_YSFAutolinkEnable;
    char m_YSFAutolinkModule;
    char m_IMRSDefaultModule;
    
    // Database configuration
    bool m_DMRIDDBUseRLXServer;
    std::string m_DMRIDDBPath;
    int m_DMRIDDBRefreshRate;
    bool m_YSFNodeDBUseRLXServer;
    std::string m_YSFNodeDBPath;
    int m_YSFNodeDBRefreshRate;
    
    // Reporting configuration
    int m_LastHeardUsersMaxSize;
    int m_XMLUpdatePeriod;
    int m_JsonUpdatePeriod;
    
    // File paths
    std::string m_XMLPath;
    std::string m_WhitelistPath;
    std::string m_BlacklistPath;
    std::string m_InterlinkPath;
    std::string m_TerminalOptionsPath;
    std::string m_DebugDumpPath;
};

#endif /* cconfig_h */