//
//  cconfig.h
//  xlxd
//
//  Configuration management for runtime YAML configuration
//

#ifndef cconfig_h
#define cconfig_h

#include <string>
#include <map>

////////////////////////////////////////////////////////////////////////////////////////
// class

class CConfig
{
public:
    CConfig();
    ~CConfig();
    
    bool LoadFromFile(const std::string& configPath);
    void SetDefaults();
    
    // Global settings
    int GetModuleCount() const { return m_ModuleCount; }
    bool IsJsonMonitorEnabled() const { return m_JsonMonitorEnabled; }
    bool IsRunAsDaemon() const { return m_RunAsDaemon; }
    
    // Protocol ports
    int GetDExtraPort() const { return m_DExtraPort; }
    int GetDPlusPort() const { return m_DPlusPort; }
    int GetDCSPort() const { return m_DCSPort; }
    int GetXLXPort() const { return m_XLXPort; }
    int GetDMRPlusPort() const { return m_DMRPlusPort; }
    int GetDMRMMDVMPort() const { return m_DMRMMDVMPort; }
    int GetYSFPort() const { return m_YSFPort; }
    int GetG3PresencePort() const { return m_G3PresencePort; }
    int GetG3ConfigPort() const { return m_G3ConfigPort; }
    int GetG3DVPort() const { return m_G3DVPort; }
    int GetIMRSPort() const { return m_IMRSPort; }
    int GetTranscoderPort() const { return m_TranscoderPort; }
    int GetJsonPort() const { return m_JsonPort; }
    
    // Keepalive periods (in seconds)
    int GetDExtraKeepalivePeriod() const { return m_DExtraKeepalivePeriod; }
    int GetDPlusKeepalivePeriod() const { return m_DPlusKeepalivePeriod; }
    int GetDCSKeepalivePeriod() const { return m_DCSKeepalivePeriod; }
    int GetXLXKeepalivePeriod() const { return m_XLXKeepalivePeriod; }
    int GetDMRPlusKeepalivePeriod() const { return m_DMRPlusKeepalivePeriod; }
    int GetDMRMMDVMKeepalivePeriod() const { return m_DMRMMDVMKeepalivePeriod; }
    int GetYSFKeepalivePeriod() const { return m_YSFKeepalivePeriod; }
    int GetG3KeepalivePeriod() const { return m_G3KeepalivePeriod; }
    int GetIMRSKeepalivePeriod() const { return m_IMRSKeepalivePeriod; }
    int GetTranscoderKeepalivePeriod() const { return m_TranscoderKeepalivePeriod; }
    
    // Keepalive timeouts (in seconds)
    int GetDExtraKeepaliveTimeout() const { return m_DExtraKeepaliveTimeout; }
    int GetDPlusKeepaliveTimeout() const { return m_DPlusKeepaliveTimeout; }
    int GetDCSKeepaliveTimeout() const { return m_DCSKeepaliveTimeout; }
    int GetXLXKeepaliveTimeout() const { return m_XLXKeepaliveTimeout; }
    int GetDMRPlusKeepaliveTimeout() const { return m_DMRPlusKeepaliveTimeout; }
    int GetDMRMMDVMKeepaliveTimeout() const { return m_DMRMMDVMKeepaliveTimeout; }
    int GetYSFKeepaliveTimeout() const { return m_YSFKeepaliveTimeout; }
    int GetG3KeepaliveTimeout() const { return m_G3KeepaliveTimeout; }
    int GetIMRSKeepaliveTimeout() const { return m_IMRSKeepaliveTimeout; }
    int GetTranscoderKeepaliveTimeout() const { return m_TranscoderKeepaliveTimeout; }
    
    // YSF specific settings
    unsigned long GetYSFDefaultNodeTxFreq() const { return m_YSFDefaultNodeTxFreq; }
    unsigned long GetYSFDefaultNodeRxFreq() const { return m_YSFDefaultNodeRxFreq; }
    int GetYSFAutolinkEnable() const { return m_YSFAutolinkEnable; }
    char GetYSFAutolinkModule() const { return m_YSFAutolinkModule; }
    
    // IMRS specific settings
    char GetIMRSDefaultModule() const { return m_IMRSDefaultModule; }
    
    // Database settings
    bool GetDMRIDDBUseRLXServer() const { return m_DMRIDDBUseRLXServer; }
    const std::string& GetDMRIDDBPath() const { return m_DMRIDDBPath; }
    int GetDMRIDDBRefreshRate() const { return m_DMRIDDBRefreshRate; }
    
    bool GetYSFNodeDBUseRLXServer() const { return m_YSFNodeDBUseRLXServer; }
    const std::string& GetYSFNodeDBPath() const { return m_YSFNodeDBPath; }
    int GetYSFNodeDBRefreshRate() const { return m_YSFNodeDBRefreshRate; }
    
    // System paths
    const std::string& GetXMLPath() const { return m_XMLPath; }
    const std::string& GetWhitelistPath() const { return m_WhitelistPath; }
    const std::string& GetBlacklistPath() const { return m_BlacklistPath; }
    const std::string& GetInterlinklistPath() const { return m_InterlinklistPath; }
    const std::string& GetTerminalOptionsPath() const { return m_TerminalOptionsPath; }
    const std::string& GetDebugDumpPath() const { return m_DebugDumpPath; }
    
    // Reporting settings
    int GetXMLUpdatePeriod() const { return m_XMLUpdatePeriod; }
    int GetJsonUpdatePeriod() const { return m_JsonUpdatePeriod; }
    int GetLastHeardUsersMaxSize() const { return m_LastHeardUsersMaxSize; }
    
private:
    void ParseYAML(const std::string& content);
    std::string GetStringValue(const std::map<std::string, std::string>& values, const std::string& key, const std::string& defaultValue);
    int GetIntValue(const std::map<std::string, std::string>& values, const std::string& key, int defaultValue);
    bool GetBoolValue(const std::map<std::string, std::string>& values, const std::string& key, bool defaultValue);
    
    // Global settings
    int m_ModuleCount;
    bool m_JsonMonitorEnabled;
    bool m_RunAsDaemon;
    
    // Protocol ports
    int m_DExtraPort;
    int m_DPlusPort;
    int m_DCSPort;
    int m_XLXPort;
    int m_DMRPlusPort;
    int m_DMRMMDVMPort;
    int m_YSFPort;
    int m_G3PresencePort;
    int m_G3ConfigPort;
    int m_G3DVPort;
    int m_IMRSPort;
    int m_TranscoderPort;
    int m_JsonPort;
    
    // Keepalive periods
    int m_DExtraKeepalivePeriod;
    int m_DPlusKeepalivePeriod;
    int m_DCSKeepalivePeriod;
    int m_XLXKeepalivePeriod;
    int m_DMRPlusKeepalivePeriod;
    int m_DMRMMDVMKeepalivePeriod;
    int m_YSFKeepalivePeriod;
    int m_G3KeepalivePeriod;
    int m_IMRSKeepalivePeriod;
    int m_TranscoderKeepalivePeriod;
    
    // Keepalive timeouts
    int m_DExtraKeepaliveTimeout;
    int m_DPlusKeepaliveTimeout;
    int m_DCSKeepaliveTimeout;
    int m_XLXKeepaliveTimeout;
    int m_DMRPlusKeepaliveTimeout;
    int m_DMRMMDVMKeepaliveTimeout;
    int m_YSFKeepaliveTimeout;
    int m_G3KeepaliveTimeout;
    int m_IMRSKeepaliveTimeout;
    int m_TranscoderKeepaliveTimeout;
    
    // YSF specific settings
    unsigned long m_YSFDefaultNodeTxFreq;
    unsigned long m_YSFDefaultNodeRxFreq;
    int m_YSFAutolinkEnable;
    char m_YSFAutolinkModule;
    
    // IMRS specific settings
    char m_IMRSDefaultModule;
    
    // Database settings
    bool m_DMRIDDBUseRLXServer;
    std::string m_DMRIDDBPath;
    int m_DMRIDDBRefreshRate;
    
    bool m_YSFNodeDBUseRLXServer;
    std::string m_YSFNodeDBPath;
    int m_YSFNodeDBRefreshRate;
    
    // System paths
    std::string m_XMLPath;
    std::string m_WhitelistPath;
    std::string m_BlacklistPath;
    std::string m_InterlinklistPath;
    std::string m_TerminalOptionsPath;
    std::string m_DebugDumpPath;
    
    // Reporting settings
    int m_XMLUpdatePeriod;
    int m_JsonUpdatePeriod;
    int m_LastHeardUsersMaxSize;
};

// Global configuration instance
extern CConfig g_Config;

#endif /* cconfig_h */