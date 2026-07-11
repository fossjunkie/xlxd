//
//  test_cconfig.cpp
//  xlxd — unit tests for CConfig
//
#include "../cconfig.h"
#include <iostream>
#include <sstream>

static int g_Failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::cout << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond << std::endl; \
    g_Failures++; } } while (0)

static void TestTrim(void)
{
    CHECK(CConfig::Trim("  a b  ") == "a b");
    CHECK(CConfig::Trim("\t\r") == "");
    CHECK(CConfig::Trim("") == "");
    CHECK(CConfig::Trim("x") == "x");
}

static void TestToLower(void)
{
    CHECK(CConfig::ToLower("MixEd") == "mixed");
    CHECK(CConfig::ToLower("") == "");
    CHECK(CConfig::ToLower("abc") == "abc");
    CHECK(CConfig::ToLower("ABC123") == "abc123");
}

static void TestParseBool(void)
{
    bool b = false;
    CHECK(CConfig::ParseBool("true", &b) && b);
    CHECK(CConfig::ParseBool("ON", &b) && b);
    CHECK(CConfig::ParseBool("Yes", &b) && b);
    CHECK(CConfig::ParseBool("1", &b) && b);
    CHECK(CConfig::ParseBool("false", &b) && !b);
    CHECK(CConfig::ParseBool("off", &b) && !b);
    CHECK(CConfig::ParseBool("no", &b) && !b);
    CHECK(CConfig::ParseBool("0", &b) && !b);
    CHECK(!CConfig::ParseBool("maybe", &b));
    CHECK(!CConfig::ParseBool("", &b));
}

static void TestParseUint(void)
{
    unsigned u = 0;
    CHECK(CConfig::ParseUint("42", &u) && u == 42);
    CHECK(CConfig::ParseUint("0", &u) && u == 0);
    CHECK(!CConfig::ParseUint("", &u));
    CHECK(!CConfig::ParseUint("12x", &u));
    CHECK(!CConfig::ParseUint("-1", &u));
    CHECK(!CConfig::ParseUint("4294967296", &u));          // 2^32, overflow
    CHECK(!CConfig::ParseUint("99999999999999999999", &u)); // way overflow
    CHECK(!CConfig::ParseUint(" 42", &u));                  // leading space
    CHECK(!CConfig::ParseUint(" -1", &u));                  // space then sign
    CHECK(!CConfig::ParseUint("+5", &u));                   // leading plus
}

static void TestDefaults(void)
{
    CConfig cfg;
    CHECK(cfg.GetCallsign() == "");
    CHECK(cfg.GetListenIp() == "0.0.0.0");
    CHECK(cfg.GetModulesCount() == 10);
    CHECK(cfg.IsDaemon());
    CHECK(cfg.GetTranscoderIp() == "127.0.0.1");
    CHECK(cfg.GetTranscoderPort() == 10100);
    CHECK(cfg.GetTranscoderKeepalivePeriod() == 5);
    CHECK(cfg.GetTranscoderKeepaliveTimeout() == 30);
    CHECK(cfg.GetTranscoderAmbePacketTimeout() == 400);
    CHECK(cfg.GetDextraPort() == 30001);
    CHECK(cfg.GetDextraKeepalivePeriod() == 3);
    CHECK(cfg.GetDextraKeepaliveTimeout() == 30);
    CHECK(cfg.GetDplusPort() == 20001);
    CHECK(cfg.GetDplusKeepalivePeriod() == 1);
    CHECK(cfg.GetDplusKeepaliveTimeout() == 10);
    CHECK(cfg.GetDcsPort() == 30051);
    CHECK(cfg.GetDcsKeepalivePeriod() == 1);
    CHECK(cfg.GetDcsKeepaliveTimeout() == 30);
    CHECK(cfg.GetXlxPort() == 10002);
    CHECK(cfg.GetXlxKeepalivePeriod() == 1);
    CHECK(cfg.GetXlxKeepaliveTimeout() == 30);
    CHECK(cfg.GetXlxReconnectPeriod() == 5);
    CHECK(cfg.GetDmrplusPort() == 8880);
    CHECK(cfg.GetDmrplusKeepalivePeriod() == 1);
    CHECK(cfg.GetDmrplusKeepaliveTimeout() == 10);
    CHECK(cfg.GetDmrmmdvmPort() == 62030);
    CHECK(cfg.GetDmrmmdvmKeepalivePeriod() == 10);
    CHECK(cfg.GetDmrmmdvmKeepaliveTimeout() == 100);
    CHECK(cfg.GetYsfPort() == 42000);
    CHECK(cfg.GetYsfKeepalivePeriod() == 3);
    CHECK(cfg.GetYsfKeepaliveTimeout() == 30);
    CHECK(cfg.GetYsfDefaultTxFreq() == 437000000);
    CHECK(cfg.GetYsfDefaultRxFreq() == 437000000);
    CHECK(!cfg.IsYsfAutolinkEnabled());
    CHECK(cfg.GetYsfAutolinkModule() == 'B');
    CHECK(cfg.GetG3PresencePort() == 12346);
    CHECK(cfg.GetG3ConfigPort() == 12345);
    CHECK(cfg.GetG3DvPort() == 40000);
    CHECK(cfg.GetG3KeepalivePeriod() == 10);
    CHECK(cfg.GetG3KeepaliveTimeout() == 3600);
    CHECK(cfg.GetImrsPort() == 21110);
    CHECK(cfg.GetImrsKeepalivePeriod() == 30);
    CHECK(cfg.GetImrsKeepaliveTimeout() == 150);
    CHECK(cfg.GetImrsDefaultModule() == 'B');
    CHECK(cfg.IsDmridDbHttp());
    CHECK(cfg.GetDmridDbPath() == "/xlxd/dmrid.dat");
    CHECK(cfg.GetDmridDbRefreshMin() == 180);
    CHECK(cfg.IsYsfNodeDbHttp());
    CHECK(cfg.GetYsfNodeDbPath() == "/xlxd/ysfnode.dat");
    CHECK(cfg.GetYsfNodeDbRefreshMin() == 180);
    CHECK(cfg.GetXmlPath() == "/var/log/xlxd.xml");
    CHECK(cfg.GetWhitelistPath() == "/xlxd/xlxd.whitelist");
    CHECK(cfg.GetBlacklistPath() == "/xlxd/xlxd.blacklist");
    CHECK(cfg.GetInterlinkPath() == "/xlxd/xlxd.interlink");
    CHECK(cfg.GetTerminalPath() == "/xlxd/xlxd.terminal");
    CHECK(cfg.GetXmlUpdatePeriod() == 10);
    CHECK(cfg.GetJsonPort() == 10001);
    CHECK(cfg.GetLastheardSize() == 100);
}

static void TestLoadAndOverride(void)
{
    std::istringstream ini(
        "; full-line comment\n"
        "[reflector]\n"
        "callsign = xlx432   # inline comment\n"
        "listen_ip = 10.0.0.1\n"
        "modules = 26\n"
        "daemon = off\n"
        "\n"
        "[transcoder]\n"
        "ip = 10.0.0.2\n"
        "[dextra]\n"
        "port = 31001\n"
        "keepalive = 5\n"
        "timeout = 60\n"
        "[ysf]\n"
        "autolink = on\n"
        "autolink_module = Z\n"
        "default_tx_freq = 438000000\n"
        "[dmriddb]\n"
        "source = file\n"
        "path = /tmp/dmrid.dat\n"
        "refresh_min = 60\n"
        "[files]\n"
        "xml = /tmp/xlxd.xml\n"
        "[reporting]\n"
        "lastheard_size = 250\n");
    CConfig cfg;
    CHECK(cfg.LoadFromStream(ini, "test"));
    CHECK(cfg.GetCallsign() == "XLX432");           // uppercased
    CHECK(cfg.GetListenIp() == "10.0.0.1");
    CHECK(cfg.GetModulesCount() == 26);
    CHECK(!cfg.IsDaemon());
    CHECK(cfg.GetTranscoderIp() == "10.0.0.2");
    CHECK(cfg.GetDextraPort() == 31001);
    CHECK(cfg.GetDextraKeepalivePeriod() == 5);
    CHECK(cfg.GetDextraKeepaliveTimeout() == 60);
    CHECK(cfg.IsYsfAutolinkEnabled());
    CHECK(cfg.GetYsfAutolinkModule() == 'Z');
    CHECK(cfg.GetYsfDefaultTxFreq() == 438000000);
    CHECK(!cfg.IsDmridDbHttp());
    CHECK(cfg.GetDmridDbPath() == "/tmp/dmrid.dat");
    CHECK(cfg.GetDmridDbRefreshMin() == 60);
    CHECK(cfg.GetXmlPath() == "/tmp/xlxd.xml");
    CHECK(cfg.GetLastheardSize() == 250);
    // untouched keys keep defaults
    CHECK(cfg.GetDplusPort() == 20001);
}

static void TestInvalidValues(void)
{
    { std::istringstream i("[reflector]\nmodules = 0\n");  CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    { std::istringstream i("[reflector]\nmodules = 27\n"); CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    { std::istringstream i("[dextra]\nport = 0\n");        CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    { std::istringstream i("[dextra]\nport = 65536\n");    CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    { std::istringstream i("[reflector]\ndaemon = maybe\n"); CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    { std::istringstream i("[dmriddb]\nsource = ftp\n");   CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    { std::istringstream i("[ysf]\nautolink_module = 7\n"); CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    { std::istringstream i("no equals sign\n");            CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
    // cross-field: autolink module outside configured module range
    { std::istringstream i("[reflector]\nmodules = 4\n[ysf]\nautolink_module = Z\n");
      CConfig c; CHECK(!c.LoadFromStream(i, "t")); }
}

static void TestUnknownKeysWarnOnly(void)
{
    std::istringstream ini("[reflector]\nfrobnicate = 1\n[nosuchsection]\nkey = value\n");
    CConfig cfg;
    CHECK(cfg.LoadFromStream(ini, "test"));
}

static void TestMissingFile(void)
{
    CConfig cfg;
    CHECK(cfg.LoadFromFile("/nonexistent/xlxd.ini", false));   // optional -> defaults, ok
    CHECK(!cfg.LoadFromFile("/nonexistent/xlxd.ini", true));   // required (-c given) -> error
}

static void TestLegacySetters(void)
{
    CConfig cfg;
    cfg.SetCallsign("xlx777");
    cfg.SetListenIp("192.168.1.1");
    cfg.SetTranscoderIp("192.168.1.2");
    CHECK(cfg.GetCallsign() == "XLX777");
    CHECK(cfg.GetListenIp() == "192.168.1.1");
    CHECK(cfg.GetTranscoderIp() == "192.168.1.2");
}

int main(void)
{
    TestTrim();
    TestToLower();
    TestParseBool();
    TestParseUint();
    TestDefaults();
    TestLoadAndOverride();
    TestInvalidValues();
    TestUnknownKeysWarnOnly();
    TestMissingFile();
    TestLegacySetters();
    if ( g_Failures == 0 )
    {
        std::cout << "All tests passed" << std::endl;
        return 0;
    }
    std::cout << g_Failures << " check(s) FAILED" << std::endl;
    return 1;
}
