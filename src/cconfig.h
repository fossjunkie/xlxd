//
//  cconfig.h
//  xlxd
//
//  Runtime configuration, loaded from an INI file at startup.
//  Defaults are the historical compile-time values from main.h, so running
//  without a config file behaves exactly like the pre-config binary.
//
//  This file is part of xlxd; published under GPLv3 (see license.txt).
//
#ifndef cconfig_h
#define cconfig_h

#include <string>
#include <istream>

class CConfig
{
public:
    // constructor (sets built-in defaults)
    CConfig();

    // loading; 'required' controls behaviour when file is missing:
    //   false (default path)  -> keep defaults, return true
    //   true  (-c was given)  -> print error, return false
    bool LoadFromFile(const std::string &path, bool required);
    bool LoadFromStream(std::istream &stream, const std::string &name);

    // legacy argv overrides
    void SetCallsign(const std::string &value);
    void SetListenIp(const std::string &value)          { m_ListenIp = value; }
    void SetTranscoderIp(const std::string &value)      { m_TranscoderIp = value; }

    // dump effective configuration to stdout
    void Dump(void) const;

    // [reflector]
    const std::string &GetCallsign(void) const          { return m_Callsign; }
    const std::string &GetListenIp(void) const          { return m_ListenIp; }
    int      GetModulesCount(void) const                { return (int)m_uModules; }
    bool     IsDaemon(void) const                       { return m_bDaemon; }

    // [transcoder]
    const std::string &GetTranscoderIp(void) const      { return m_TranscoderIp; }
    unsigned GetTranscoderPort(void) const              { return m_uTranscoderPort; }
    unsigned GetTranscoderKeepalivePeriod(void) const   { return m_uTranscoderKeepalivePeriod; }
    unsigned GetTranscoderKeepaliveTimeout(void) const  { return m_uTranscoderKeepaliveTimeout; }
    unsigned GetTranscoderAmbePacketTimeout(void) const { return m_uTranscoderAmbePacketTimeout; }

    // [dextra] [dplus] [dcs] [xlx] [dmrplus] [dmrmmdvm]
    unsigned GetDextraPort(void) const                  { return m_uDextraPort; }
    unsigned GetDextraKeepalivePeriod(void) const       { return m_uDextraKeepalivePeriod; }
    unsigned GetDextraKeepaliveTimeout(void) const      { return m_uDextraKeepaliveTimeout; }
    unsigned GetDplusPort(void) const                   { return m_uDplusPort; }
    unsigned GetDplusKeepalivePeriod(void) const        { return m_uDplusKeepalivePeriod; }
    unsigned GetDplusKeepaliveTimeout(void) const       { return m_uDplusKeepaliveTimeout; }
    unsigned GetDcsPort(void) const                     { return m_uDcsPort; }
    unsigned GetDcsKeepalivePeriod(void) const          { return m_uDcsKeepalivePeriod; }
    unsigned GetDcsKeepaliveTimeout(void) const         { return m_uDcsKeepaliveTimeout; }
    unsigned GetXlxPort(void) const                     { return m_uXlxPort; }
    unsigned GetXlxKeepalivePeriod(void) const          { return m_uXlxKeepalivePeriod; }
    unsigned GetXlxKeepaliveTimeout(void) const         { return m_uXlxKeepaliveTimeout; }
    unsigned GetXlxReconnectPeriod(void) const          { return m_uXlxReconnectPeriod; }
    unsigned GetDmrplusPort(void) const                 { return m_uDmrplusPort; }
    unsigned GetDmrplusKeepalivePeriod(void) const      { return m_uDmrplusKeepalivePeriod; }
    unsigned GetDmrplusKeepaliveTimeout(void) const     { return m_uDmrplusKeepaliveTimeout; }
    unsigned GetDmrmmdvmPort(void) const                { return m_uDmrmmdvmPort; }
    unsigned GetDmrmmdvmKeepalivePeriod(void) const     { return m_uDmrmmdvmKeepalivePeriod; }
    unsigned GetDmrmmdvmKeepaliveTimeout(void) const    { return m_uDmrmmdvmKeepaliveTimeout; }

    // [ysf]
    unsigned GetYsfPort(void) const                     { return m_uYsfPort; }
    unsigned GetYsfKeepalivePeriod(void) const          { return m_uYsfKeepalivePeriod; }
    unsigned GetYsfKeepaliveTimeout(void) const         { return m_uYsfKeepaliveTimeout; }
    unsigned GetYsfDefaultTxFreq(void) const            { return m_uYsfDefaultTxFreq; }
    unsigned GetYsfDefaultRxFreq(void) const            { return m_uYsfDefaultRxFreq; }
    bool     IsYsfAutolinkEnabled(void) const           { return m_bYsfAutolink; }
    char     GetYsfAutolinkModule(void) const           { return m_cYsfAutolinkModule; }

    // [g3]
    unsigned GetG3PresencePort(void) const              { return m_uG3PresencePort; }
    unsigned GetG3ConfigPort(void) const                { return m_uG3ConfigPort; }
    unsigned GetG3DvPort(void) const                    { return m_uG3DvPort; }
    unsigned GetG3KeepalivePeriod(void) const           { return m_uG3KeepalivePeriod; }
    unsigned GetG3KeepaliveTimeout(void) const          { return m_uG3KeepaliveTimeout; }

    // [imrs]
    unsigned GetImrsPort(void) const                    { return m_uImrsPort; }
    unsigned GetImrsKeepalivePeriod(void) const         { return m_uImrsKeepalivePeriod; }
    unsigned GetImrsKeepaliveTimeout(void) const        { return m_uImrsKeepaliveTimeout; }
    char     GetImrsDefaultModule(void) const           { return m_cImrsDefaultModule; }

    // [dmriddb] [ysfnodedb]
    bool     IsDmridDbHttp(void) const                  { return m_bDmridDbHttp; }
    const std::string &GetDmridDbPath(void) const       { return m_DmridDbPath; }
    unsigned GetDmridDbRefreshMin(void) const           { return m_uDmridDbRefreshMin; }
    bool     IsYsfNodeDbHttp(void) const                { return m_bYsfNodeDbHttp; }
    const std::string &GetYsfNodeDbPath(void) const     { return m_YsfNodeDbPath; }
    unsigned GetYsfNodeDbRefreshMin(void) const         { return m_uYsfNodeDbRefreshMin; }

    // [files]
    const std::string &GetXmlPath(void) const           { return m_XmlPath; }
    const std::string &GetWhitelistPath(void) const     { return m_WhitelistPath; }
    const std::string &GetBlacklistPath(void) const     { return m_BlacklistPath; }
    const std::string &GetInterlinkPath(void) const     { return m_InterlinkPath; }
    const std::string &GetTerminalPath(void) const      { return m_TerminalPath; }

    // [reporting]
    unsigned GetXmlUpdatePeriod(void) const             { return m_uXmlUpdatePeriod; }
    unsigned GetJsonPort(void) const                    { return m_uJsonPort; }
    unsigned GetLastheardSize(void) const               { return m_uLastheardSize; }

    // parse helpers (public for unit tests)
    static std::string Trim(const std::string &);
    static std::string ToLower(const std::string &);
    static bool ParseBool(const std::string &, bool *);
    static bool ParseUint(const std::string &, unsigned *);

protected:
    enum ApplyResult { APPLY_OK, APPLY_UNKNOWN, APPLY_INVALID };
    ApplyResult Apply(const std::string &section, const std::string &key, const std::string &value);
    bool SetUintField(unsigned *field, const std::string &value, unsigned min, unsigned max);
    bool SetPortField(unsigned *field, const std::string &value)   { return SetUintField(field, value, 1, 65535); }
    bool SetBoolField(bool *field, const std::string &value);
    bool SetModuleField(char *field, const std::string &value);
    bool SetSourceField(bool *httpfield, const std::string &value);
    bool Validate(const std::string &name) const;

protected:
    // [reflector]
    std::string m_Callsign;
    std::string m_ListenIp;
    unsigned    m_uModules;
    bool        m_bDaemon;
    // [transcoder]
    std::string m_TranscoderIp;
    unsigned    m_uTranscoderPort;
    unsigned    m_uTranscoderKeepalivePeriod;
    unsigned    m_uTranscoderKeepaliveTimeout;
    unsigned    m_uTranscoderAmbePacketTimeout;
    // protocols
    unsigned    m_uDextraPort, m_uDextraKeepalivePeriod, m_uDextraKeepaliveTimeout;
    unsigned    m_uDplusPort, m_uDplusKeepalivePeriod, m_uDplusKeepaliveTimeout;
    unsigned    m_uDcsPort, m_uDcsKeepalivePeriod, m_uDcsKeepaliveTimeout;
    unsigned    m_uXlxPort, m_uXlxKeepalivePeriod, m_uXlxKeepaliveTimeout, m_uXlxReconnectPeriod;
    unsigned    m_uDmrplusPort, m_uDmrplusKeepalivePeriod, m_uDmrplusKeepaliveTimeout;
    unsigned    m_uDmrmmdvmPort, m_uDmrmmdvmKeepalivePeriod, m_uDmrmmdvmKeepaliveTimeout;
    unsigned    m_uYsfPort, m_uYsfKeepalivePeriod, m_uYsfKeepaliveTimeout;
    unsigned    m_uYsfDefaultTxFreq, m_uYsfDefaultRxFreq;
    bool        m_bYsfAutolink;
    char        m_cYsfAutolinkModule;
    unsigned    m_uG3PresencePort, m_uG3ConfigPort, m_uG3DvPort;
    unsigned    m_uG3KeepalivePeriod, m_uG3KeepaliveTimeout;
    unsigned    m_uImrsPort, m_uImrsKeepalivePeriod, m_uImrsKeepaliveTimeout;
    char        m_cImrsDefaultModule;
    // databases
    bool        m_bDmridDbHttp;
    std::string m_DmridDbPath;
    unsigned    m_uDmridDbRefreshMin;
    bool        m_bYsfNodeDbHttp;
    std::string m_YsfNodeDbPath;
    unsigned    m_uYsfNodeDbRefreshMin;
    // files
    std::string m_XmlPath, m_WhitelistPath, m_BlacklistPath, m_InterlinkPath, m_TerminalPath;
    // reporting
    unsigned    m_uXmlUpdatePeriod, m_uJsonPort, m_uLastheardSize;
};

extern CConfig g_Config;

////////////////////////////////////////////////////////////////////////////////////////
#endif /* cconfig_h */
