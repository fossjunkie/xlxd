//
//  cconfig.cpp
//  xlxd
//
//  This file is part of xlxd; published under GPLv3 (see license.txt).
//
#include "main.h"
#include "cconfig.h"   // main.h does not include us until Task 3
#include <cstdlib>
#include <cerrno>
#include <climits>
#include <fstream>

CConfig g_Config;

////////////////////////////////////////////////////////////////////////////////////////
// constructor

CConfig::CConfig()
    : m_Callsign("")
    , m_ListenIp("0.0.0.0")
    , m_uModules(NB_OF_MODULES)
    , m_bDaemon(true)
    , m_TranscoderIp("127.0.0.1")
    , m_uTranscoderPort(TRANSCODER_PORT)
    , m_uTranscoderKeepalivePeriod(TRANSCODER_KEEPALIVE_PERIOD)
    , m_uTranscoderKeepaliveTimeout(TRANSCODER_KEEPALIVE_TIMEOUT)
    , m_uTranscoderAmbePacketTimeout(TRANSCODER_AMBEPACKET_TIMEOUT)
    , m_uDextraPort(DEXTRA_PORT)
    , m_uDextraKeepalivePeriod(DEXTRA_KEEPALIVE_PERIOD)
    , m_uDextraKeepaliveTimeout(DEXTRA_KEEPALIVE_TIMEOUT)
    , m_uDplusPort(DPLUS_PORT)
    , m_uDplusKeepalivePeriod(DPLUS_KEEPALIVE_PERIOD)
    , m_uDplusKeepaliveTimeout(DPLUS_KEEPALIVE_TIMEOUT)
    , m_uDcsPort(DCS_PORT)
    , m_uDcsKeepalivePeriod(DCS_KEEPALIVE_PERIOD)
    , m_uDcsKeepaliveTimeout(DCS_KEEPALIVE_TIMEOUT)
    , m_uXlxPort(XLX_PORT)
    , m_uXlxKeepalivePeriod(XLX_KEEPALIVE_PERIOD)
    , m_uXlxKeepaliveTimeout(XLX_KEEPALIVE_TIMEOUT)
    , m_uXlxReconnectPeriod(XLX_RECONNECT_PERIOD)
    , m_uDmrplusPort(DMRPLUS_PORT)
    , m_uDmrplusKeepalivePeriod(DMRPLUS_KEEPALIVE_PERIOD)
    , m_uDmrplusKeepaliveTimeout(DMRPLUS_KEEPALIVE_TIMEOUT)
    , m_uDmrmmdvmPort(DMRMMDVM_PORT)
    , m_uDmrmmdvmKeepalivePeriod(DMRMMDVM_KEEPALIVE_PERIOD)
    , m_uDmrmmdvmKeepaliveTimeout(DMRMMDVM_KEEPALIVE_TIMEOUT)
    , m_uYsfPort(YSF_PORT)
    , m_uYsfKeepalivePeriod(YSF_KEEPALIVE_PERIOD)
    , m_uYsfKeepaliveTimeout(YSF_KEEPALIVE_TIMEOUT)
    , m_uYsfDefaultTxFreq(YSF_DEFAULT_NODE_TX_FREQ)
    , m_uYsfDefaultRxFreq(YSF_DEFAULT_NODE_RX_FREQ)
    , m_bYsfAutolink(YSF_AUTOLINK_ENABLE != 0)
    , m_cYsfAutolinkModule(YSF_AUTOLINK_MODULE)
    , m_uG3PresencePort(G3_PRESENCE_PORT)
    , m_uG3ConfigPort(G3_CONFIG_PORT)
    , m_uG3DvPort(G3_DV_PORT)
    , m_uG3KeepalivePeriod(G3_KEEPALIVE_PERIOD)
    , m_uG3KeepaliveTimeout(G3_KEEPALIVE_TIMEOUT)
    , m_uImrsPort(IMRS_PORT)
    , m_uImrsKeepalivePeriod(IMRS_KEEPALIVE_PERIOD)
    , m_uImrsKeepaliveTimeout(IMRS_KEEPALIVE_TIMEOUT)
    , m_cImrsDefaultModule(IMRS_DEFAULT_MODULE)
    , m_bDmridDbHttp(DMRIDDB_USE_RLX_SERVER == 1)
    , m_DmridDbPath(DMRIDDB_PATH)
    , m_uDmridDbRefreshMin(DMRIDDB_REFRESH_RATE)
    , m_bYsfNodeDbHttp(YSFNODEDB_USE_RLX_SERVER == 1)
    , m_YsfNodeDbPath(YSFNODEDB_PATH)
    , m_uYsfNodeDbRefreshMin(YSFNODEDB_REFRESH_RATE)
    , m_XmlPath(XML_PATH)
    , m_WhitelistPath(WHITELIST_PATH)
    , m_BlacklistPath(BLACKLIST_PATH)
    , m_InterlinkPath(INTERLINKLIST_PATH)
    , m_TerminalPath(TERMINALOPTIONS_PATH)
    , m_uXmlUpdatePeriod(XML_UPDATE_PERIOD)
    , m_uJsonPort(JSON_PORT)
    , m_uLastheardSize(LASTHEARD_USERS_MAX_SIZE)
{
}

////////////////////////////////////////////////////////////////////////////////////////
// loading

bool CConfig::LoadFromFile(const std::string &path, bool required)
{
    std::ifstream file(path.c_str());
    if ( !file.is_open() )
    {
        if ( required )
        {
            std::cout << "Config error: cannot open " << path << std::endl;
            return false;
        }
        std::cout << "Config file " << path << " not found, using built-in defaults" << std::endl;
        return true;
    }
    return LoadFromStream(file, path);
}

bool CConfig::LoadFromStream(std::istream &stream, const std::string &name)
{
    std::string line, section;
    int lineno = 0;

    while ( std::getline(stream, line) )
    {
        lineno++;
        // strip comments
        size_t pos = line.find_first_of(";#");
        if ( pos != std::string::npos )
        {
            line.erase(pos);
        }
        line = Trim(line);
        if ( line.empty() )
        {
            continue;
        }
        // section header ?
        if ( line[0] == '[' )
        {
            if ( line[line.size()-1] != ']' )
            {
                std::cout << "Config error: " << name << ":" << lineno
                          << " malformed section header" << std::endl;
                return false;
            }
            section = ToLower(Trim(line.substr(1, line.size()-2)));
            continue;
        }
        // key = value
        pos = line.find('=');
        if ( pos == std::string::npos )
        {
            std::cout << "Config error: " << name << ":" << lineno
                      << " expected 'key = value'" << std::endl;
            return false;
        }
        std::string key = ToLower(Trim(line.substr(0, pos)));
        std::string value = Trim(line.substr(pos+1));

        switch ( Apply(section, key, value) )
        {
        case APPLY_OK:
            break;
        case APPLY_UNKNOWN:
            std::cout << "Config warning: " << name << ":" << lineno
                      << " unknown setting '" << section << "." << key << "' ignored" << std::endl;
            break;
        case APPLY_INVALID:
            std::cout << "Config error: " << name << ":" << lineno
                      << " invalid value '" << value << "' for '" << section << "." << key << "'" << std::endl;
            return false;
        }
    }
    return Validate(name);
}

////////////////////////////////////////////////////////////////////////////////////////
// apply & validate

// NOTE: each APPLY_* macro expands to a `return ...;` — it exits Apply()
// entirely, not just the enclosing if. Keep them single-statement.
#define APPLY_UINT(field, min, max)  return SetUintField(&(field), value, (min), (max)) ? APPLY_OK : APPLY_INVALID
#define APPLY_PORT(field)            return SetPortField(&(field), value) ? APPLY_OK : APPLY_INVALID
#define APPLY_BOOL(field)            return SetBoolField(&(field), value) ? APPLY_OK : APPLY_INVALID
#define APPLY_MODULE(field)          return SetModuleField(&(field), value) ? APPLY_OK : APPLY_INVALID
#define APPLY_SOURCE(field)          return SetSourceField(&(field), value) ? APPLY_OK : APPLY_INVALID
#define APPLY_STR(field)             do { (field) = value; return APPLY_OK; } while (0)

CConfig::ApplyResult CConfig::Apply(const std::string &section, const std::string &key, const std::string &value)
{
    if ( section == "reflector" )
    {
        if ( key == "callsign" )     { SetCallsign(value); return APPLY_OK; }
        if ( key == "listen_ip" )    APPLY_STR(m_ListenIp);
        if ( key == "modules" )      APPLY_UINT(m_uModules, 1, NB_MODULES_MAX);
        if ( key == "daemon" )       APPLY_BOOL(m_bDaemon);
    }
    else if ( section == "transcoder" )
    {
        if ( key == "ip" )                   APPLY_STR(m_TranscoderIp);
        if ( key == "port" )                 APPLY_PORT(m_uTranscoderPort);
        if ( key == "keepalive" )            APPLY_UINT(m_uTranscoderKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )              APPLY_UINT(m_uTranscoderKeepaliveTimeout, 1, 36000);
        if ( key == "ambepacket_timeout_ms" ) APPLY_UINT(m_uTranscoderAmbePacketTimeout, 1, 10000);
    }
    else if ( section == "dextra" )
    {
        if ( key == "port" )      APPLY_PORT(m_uDextraPort);
        if ( key == "keepalive" ) APPLY_UINT(m_uDextraKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )   APPLY_UINT(m_uDextraKeepaliveTimeout, 1, 36000);
    }
    else if ( section == "dplus" )
    {
        if ( key == "port" )      APPLY_PORT(m_uDplusPort);
        if ( key == "keepalive" ) APPLY_UINT(m_uDplusKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )   APPLY_UINT(m_uDplusKeepaliveTimeout, 1, 36000);
    }
    else if ( section == "dcs" )
    {
        if ( key == "port" )      APPLY_PORT(m_uDcsPort);
        if ( key == "keepalive" ) APPLY_UINT(m_uDcsKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )   APPLY_UINT(m_uDcsKeepaliveTimeout, 1, 36000);
    }
    else if ( section == "xlx" )
    {
        if ( key == "port" )      APPLY_PORT(m_uXlxPort);
        if ( key == "keepalive" ) APPLY_UINT(m_uXlxKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )   APPLY_UINT(m_uXlxKeepaliveTimeout, 1, 36000);
        if ( key == "reconnect" ) APPLY_UINT(m_uXlxReconnectPeriod, 1, 3600);
    }
    else if ( section == "dmrplus" )
    {
        if ( key == "port" )      APPLY_PORT(m_uDmrplusPort);
        if ( key == "keepalive" ) APPLY_UINT(m_uDmrplusKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )   APPLY_UINT(m_uDmrplusKeepaliveTimeout, 1, 36000);
    }
    else if ( section == "dmrmmdvm" )
    {
        if ( key == "port" )      APPLY_PORT(m_uDmrmmdvmPort);
        if ( key == "keepalive" ) APPLY_UINT(m_uDmrmmdvmKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )   APPLY_UINT(m_uDmrmmdvmKeepaliveTimeout, 1, 36000);
    }
    else if ( section == "ysf" )
    {
        if ( key == "port" )            APPLY_PORT(m_uYsfPort);
        if ( key == "keepalive" )       APPLY_UINT(m_uYsfKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )         APPLY_UINT(m_uYsfKeepaliveTimeout, 1, 36000);
        if ( key == "default_tx_freq" ) APPLY_UINT(m_uYsfDefaultTxFreq, 1000000, 1300000000);
        if ( key == "default_rx_freq" ) APPLY_UINT(m_uYsfDefaultRxFreq, 1000000, 1300000000);
        if ( key == "autolink" )        APPLY_BOOL(m_bYsfAutolink);
        if ( key == "autolink_module" ) APPLY_MODULE(m_cYsfAutolinkModule);
    }
    else if ( section == "g3" )
    {
        if ( key == "presence_port" ) APPLY_PORT(m_uG3PresencePort);
        if ( key == "config_port" )   APPLY_PORT(m_uG3ConfigPort);
        if ( key == "dv_port" )       APPLY_PORT(m_uG3DvPort);
        if ( key == "keepalive" )     APPLY_UINT(m_uG3KeepalivePeriod, 1, 3600);
        if ( key == "timeout" )       APPLY_UINT(m_uG3KeepaliveTimeout, 1, 36000);
    }
    else if ( section == "imrs" )
    {
        if ( key == "port" )           APPLY_PORT(m_uImrsPort);
        if ( key == "keepalive" )      APPLY_UINT(m_uImrsKeepalivePeriod, 1, 3600);
        if ( key == "timeout" )        APPLY_UINT(m_uImrsKeepaliveTimeout, 1, 36000);
        if ( key == "default_module" ) APPLY_MODULE(m_cImrsDefaultModule);
    }
    else if ( section == "dmriddb" )
    {
        if ( key == "source" )      APPLY_SOURCE(m_bDmridDbHttp);
        if ( key == "path" )        APPLY_STR(m_DmridDbPath);
        if ( key == "refresh_min" ) APPLY_UINT(m_uDmridDbRefreshMin, 1, 100000);
    }
    else if ( section == "ysfnodedb" )
    {
        if ( key == "source" )      APPLY_SOURCE(m_bYsfNodeDbHttp);
        if ( key == "path" )        APPLY_STR(m_YsfNodeDbPath);
        if ( key == "refresh_min" ) APPLY_UINT(m_uYsfNodeDbRefreshMin, 1, 100000);
    }
    else if ( section == "files" )
    {
        if ( key == "xml" )       APPLY_STR(m_XmlPath);
        if ( key == "whitelist" ) APPLY_STR(m_WhitelistPath);
        if ( key == "blacklist" ) APPLY_STR(m_BlacklistPath);
        if ( key == "interlink" ) APPLY_STR(m_InterlinkPath);
        if ( key == "terminal" )  APPLY_STR(m_TerminalPath);
    }
    else if ( section == "reporting" )
    {
        if ( key == "xml_update_period" ) APPLY_UINT(m_uXmlUpdatePeriod, 1, 3600);
        if ( key == "json_port" )         APPLY_PORT(m_uJsonPort);
        if ( key == "lastheard_size" )    APPLY_UINT(m_uLastheardSize, 10, 1000);
    }
    return APPLY_UNKNOWN;
}

bool CConfig::SetUintField(unsigned *field, const std::string &value, unsigned min, unsigned max)
{
    unsigned u;
    if ( !ParseUint(value, &u) || (u < min) || (u > max) )
    {
        return false;
    }
    *field = u;
    return true;
}

bool CConfig::SetBoolField(bool *field, const std::string &value)
{
    return ParseBool(value, field);
}

bool CConfig::SetModuleField(char *field, const std::string &value)
{
    if ( (value.size() != 1) || !::isalpha((unsigned char)value[0]) )
    {
        return false;
    }
    *field = (char)::toupper(value[0]);
    return true;
}

bool CConfig::SetSourceField(bool *httpfield, const std::string &value)
{
    std::string s = ToLower(value);
    if ( s == "http" )  { *httpfield = true;  return true; }
    if ( s == "file" )  { *httpfield = false; return true; }
    return false;
}

bool CConfig::Validate(const std::string &name) const
{
    bool ok = true;
    if ( (int)(m_cYsfAutolinkModule - 'A') >= GetModulesCount() )
    {
        std::cout << "Config error: " << name << " ysf.autolink_module '" << m_cYsfAutolinkModule
                  << "' is outside the configured " << GetModulesCount() << " module(s)" << std::endl;
        ok = false;
    }
    if ( (int)(m_cImrsDefaultModule - 'A') >= GetModulesCount() )
    {
        std::cout << "Config error: " << name << " imrs.default_module '" << m_cImrsDefaultModule
                  << "' is outside the configured " << GetModulesCount() << " module(s)" << std::endl;
        ok = false;
    }
    return ok;
}

////////////////////////////////////////////////////////////////////////////////////////
// setters & dump

void CConfig::SetCallsign(const std::string &value)
{
    m_Callsign = value;
    std::transform(m_Callsign.begin(), m_Callsign.end(), m_Callsign.begin(), ::toupper);
}

void CConfig::Dump(void) const
{
    std::cout << "Configuration:" << std::endl;
    std::cout << "  reflector: callsign " << m_Callsign
              << ", listen " << m_ListenIp
              << ", " << m_uModules << " modules"
              << ", daemon " << (m_bDaemon ? "yes" : "no") << std::endl;
    std::cout << "  transcoder: " << m_TranscoderIp << ":" << m_uTranscoderPort << std::endl;
    std::cout << "  ports: dextra " << m_uDextraPort << ", dplus " << m_uDplusPort
              << ", dcs " << m_uDcsPort << ", xlx " << m_uXlxPort
              << ", dmrplus " << m_uDmrplusPort << ", dmrmmdvm " << m_uDmrmmdvmPort
              << ", ysf " << m_uYsfPort
              << ", g3 " << m_uG3PresencePort << "/" << m_uG3ConfigPort << "/" << m_uG3DvPort
              << ", imrs " << m_uImrsPort
              << ", json " << m_uJsonPort << std::endl;
    std::cout << "  ysf: tx " << m_uYsfDefaultTxFreq << " Hz, rx " << m_uYsfDefaultRxFreq
              << " Hz, autolink " << (m_bYsfAutolink ? std::string(1, m_cYsfAutolinkModule) : "off") << std::endl;
    std::cout << "  dmriddb: " << (m_bDmridDbHttp ? "http" : m_DmridDbPath)
              << ", refresh " << m_uDmridDbRefreshMin << " min" << std::endl;
    std::cout << "  ysfnodedb: " << (m_bYsfNodeDbHttp ? "http" : m_YsfNodeDbPath)
              << ", refresh " << m_uYsfNodeDbRefreshMin << " min" << std::endl;
    std::cout << "  files: xml " << m_XmlPath
              << ", whitelist " << m_WhitelistPath
              << ", blacklist " << m_BlacklistPath
              << ", interlink " << m_InterlinkPath
              << ", terminal " << m_TerminalPath << std::endl;
}

////////////////////////////////////////////////////////////////////////////////////////
// parse helpers

std::string CConfig::Trim(const std::string &str)
{
    const char *whitespace = " \t\r\n";
    size_t begin = str.find_first_not_of(whitespace);
    if ( begin == std::string::npos )
    {
        return "";
    }
    size_t end = str.find_last_not_of(whitespace);
    return str.substr(begin, end - begin + 1);
}

std::string CConfig::ToLower(const std::string &str)
{
    std::string result(str);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c){ return (char)::tolower(c); });
    return result;
}

bool CConfig::ParseBool(const std::string &str, bool *value)
{
    std::string s = ToLower(str);
    if ( (s == "true") || (s == "yes") || (s == "on") || (s == "1") )
    {
        *value = true;
        return true;
    }
    if ( (s == "false") || (s == "no") || (s == "off") || (s == "0") )
    {
        *value = false;
        return true;
    }
    return false;
}

bool CConfig::ParseUint(const std::string &str, unsigned *value)
{
    // require a leading digit: rejects empty, sign chars, and leading
    // whitespace (all of which strtoul would otherwise silently accept)
    if ( str.empty() || !::isdigit((unsigned char)str[0]) )
    {
        return false;
    }
    errno = 0;
    char *end = NULL;
    unsigned long v = ::strtoul(str.c_str(), &end, 10);
    if ( (*end != '\0') || (errno == ERANGE) || (v > UINT_MAX) )
    {
        return false;
    }
    *value = (unsigned)v;
    return true;
}
