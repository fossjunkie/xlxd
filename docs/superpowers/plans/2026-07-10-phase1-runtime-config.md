# Phase 1: Runtime Configuration File — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace xlxd's compile-time `#define` configuration with an INI file loaded at startup (`xlxd [-c /etc/xlxd/xlxd.ini] [-f]`), keeping the legacy `xlxd CALLSIGN LISTENIP AMBEDIP` invocation working as an override.

**Architecture:** A new dependency-free `CConfig` class (INI parser + typed getters) exposed as global `g_Config` (same pattern as `g_Reflector`). All `#define` reads in the code are replaced by `g_Config` getter calls; the `#define`s in `main.h` remain only as the source of default values. `NB_OF_MODULES` becomes runtime (`modules` key): arrays are sized at the existing `NB_MODULES_MAX` (26) and all loops/validation use the configured count. `RUN_AS_DAEMON` becomes runtime (`daemon` key + `-f` flag). The DMR-ID / YSF-node database source (`#if DMRIDDB_USE_RLX_SERVER`) becomes runtime polymorphism through a base-class pointer.

**Tech Stack:** C++11, no new dependencies. Assert-style unit tests (no framework — the repo has none). Existing `src/makefile` extended with a `test` target.

**Spec:** `docs/superpowers/specs/2026-07-10-xlxd-modernization-design.md` (Phase 1 section).

**Deviations from spec (intentional):**
- No `pid` key under `[files]`: the daemon never writes a PID file (the init script does). A config key the daemon ignores would mislead operators.
- No `json_update_period` key: `JSON_UPDATE_PERIOD` is defined in `main.h` but never used by any code.

**Two hard-won facts — read before executing:**
1. **Static-initialization order.** `g_Reflector` (and its `CUsers` member) are global objects whose constructors run before `main()`. They MUST NOT call `g_Config` getters (order across translation units is undefined). Constructors/destructor of `CReflector` use `NB_MODULES_MAX`; `CUsers::CUsers()` keeps the compile-time `reserve`. Only code that runs after `main()` starts may use `g_Config`.
2. **Smoke tests need root.** `CG3Protocol::Init()` opens a raw ICMP socket; as non-root, `Start()` fails with "Error starting reflector". Run smoke tests with `sudo`.

---

### Task 1: CConfig parse helpers (TDD)

**Files:**
- Create: `src/cconfig.h`
- Create: `src/cconfig.cpp`
- Create: `src/tests/test_cconfig.cpp`
- Modify: `src/makefile`

- [ ] **Step 1: Write the failing test**

Create `src/tests/test_cconfig.cpp`:

```cpp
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
}

int main(void)
{
    TestTrim();
    TestParseBool();
    TestParseUint();
    if ( g_Failures == 0 )
    {
        std::cout << "All tests passed" << std::endl;
        return 0;
    }
    std::cout << g_Failures << " check(s) FAILED" << std::endl;
    return 1;
}
```

- [ ] **Step 2: Add the test target to the makefile**

In `src/makefile`, replace the `clean:` rule and append a `test` target so the file ends like this (keep the existing `all`, `$(EXECUTABLE)`, `.cpp.o`, `install` rules untouched):

```makefile
clean:
	$(RM) $(EXECUTABLE) *.o tests/test_cconfig

test: tests/test_cconfig
	./tests/test_cconfig

tests/test_cconfig: tests/test_cconfig.cpp cconfig.cpp cconfig.h
	$(CC) $(LDFLAGS) -I. tests/test_cconfig.cpp cconfig.cpp -o tests/test_cconfig

.PHONY: all clean install test
```

- [ ] **Step 3: Run test to verify it fails**

Run: `cd src && make test`
Expected: FAIL — compiler error, `../cconfig.h: No such file or directory`.

- [ ] **Step 4: Write the minimal implementation**

Create `src/cconfig.h`:

```cpp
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

    // parse helpers (public for unit tests)
    static std::string Trim(const std::string &);
    static std::string ToLower(const std::string &);
    static bool ParseBool(const std::string &, bool *);
    static bool ParseUint(const std::string &, unsigned *);
};

extern CConfig g_Config;

////////////////////////////////////////////////////////////////////////////////////////
#endif /* cconfig_h */
```

Create `src/cconfig.cpp`:

```cpp
//
//  cconfig.cpp
//  xlxd
//
//  This file is part of xlxd; published under GPLv3 (see license.txt).
//
#include "main.h"
#include "cconfig.h"   // main.h does not include us until Task 3
#include <cstdlib>

CConfig g_Config;

////////////////////////////////////////////////////////////////////////////////////////
// constructor

CConfig::CConfig()
{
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
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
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
    if ( str.empty() )
    {
        return false;
    }
    char *end = NULL;
    unsigned long v = ::strtoul(str.c_str(), &end, 10);
    if ( (*end != '\0') || (str[0] == '-') )
    {
        return false;
    }
    *value = (unsigned)v;
    return true;
}
```

Note: `main.h` already includes `<algorithm>`, `<cctype>`, `<iostream>` — no extra includes needed beyond `<cstdlib>`.

- [ ] **Step 5: Run test to verify it passes**

Run: `cd src && make test`
Expected: `All tests passed`, exit 0.

- [ ] **Step 6: Commit**

```bash
git add src/cconfig.h src/cconfig.cpp src/tests/test_cconfig.cpp src/makefile
git commit -m "feat: add CConfig parse helpers with unit tests"
```

---

### Task 2: CConfig full class — defaults, INI loading, validation, getters (TDD)

**Files:**
- Modify: `src/cconfig.h` (replace class body)
- Modify: `src/cconfig.cpp` (add loading/apply/validate/dump)
- Modify: `src/tests/test_cconfig.cpp` (add tests)

- [ ] **Step 1: Extend the test file (failing tests first)**

In `src/tests/test_cconfig.cpp`, add these functions after `TestParseUint` and call them from `main()` (calls listed at the end of this step):

```cpp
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
```

And extend `main()` (keep the existing three calls first):

```cpp
    TestDefaults();
    TestLoadAndOverride();
    TestInvalidValues();
    TestUnknownKeysWarnOnly();
    TestMissingFile();
    TestLegacySetters();
```

- [ ] **Step 2: Run test to verify it fails**

Run: `cd src && make test`
Expected: FAIL — compiler errors (`GetCallsign` etc. not members of `CConfig`).

- [ ] **Step 3: Implement the full class — header**

Replace the class body in `src/cconfig.h` with (keep the file header comment, guard, includes, and trailing `extern CConfig g_Config;`):

```cpp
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
```

- [ ] **Step 4: Implement the full class — source**

In `src/cconfig.cpp`, add `#include <fstream>` under `#include <cstdlib>`, replace the empty constructor, and append the new methods (keep the Task 1 helpers unchanged):

```cpp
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
    if ( (value.size() != 1) || !::isalpha(value[0]) )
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
```

Note: `NB_OF_MODULES` is still `10` at this point (define removed in Task 9; after Task 9 the constructor uses the literal default written in that task). `main.h`'s other defines are the defaults and stay permanently.

- [ ] **Step 5: Run test to verify it passes**

Run: `cd src && make test`
Expected: `All tests passed`, exit 0. (Missing-file test prints two config messages — that's expected output, not failure.)

- [ ] **Step 6: Commit**

```bash
git add src/cconfig.h src/cconfig.cpp src/tests/test_cconfig.cpp
git commit -m "feat: CConfig INI loading, validation, typed getters"
```

---

### Task 3: Hook CConfig into the project build

**Files:**
- Modify: `src/main.h` (global objects section)

- [ ] **Step 1: Add the include + extern to main.h**

In `src/main.h`, in the "global objects" section, insert immediately after the line `// global objects` comment block start (before `class CReflector;`):

```cpp
#include "cconfig.h"
```

(`cconfig.h` declares `extern CConfig g_Config;` itself. The include guard makes the `main.h` ↔ `cconfig.cpp` circularity harmless.)

- [ ] **Step 2: Full project build to verify**

Run: `cd src && make clean && make -j$(nproc)`
Expected: builds `xlxd` with no errors; `cconfig.o` is linked in (the makefile wildcards `*.cpp`).

- [ ] **Step 3: Commit**

```bash
git add src/main.h
git commit -m "feat: expose g_Config globally via main.h"
```

---

### Task 4: main.cpp — CLI parsing, config load, runtime daemonization

**Files:**
- Modify: `src/main.cpp` (full rewrite of `main()`)
- Modify: `src/main.h` (delete `#define RUN_AS_DAEMON`)

- [ ] **Step 1: Delete the RUN_AS_DAEMON define**

In `src/main.h` remove the line:

```cpp
#define RUN_AS_DAEMON
```

(keep `#define JSON_MONITOR` — still compile-time, out of scope).

- [ ] **Step 2: Rewrite main.cpp**

Replace the entire contents of `src/main.cpp` from `#include "main.h"` down (keep the original GPL header comment block) with:

```cpp
#include "main.h"
#include "creflector.h"

#include "syslog.h"
#include <sys/stat.h>


////////////////////////////////////////////////////////////////////////////////////////
// global objects

CReflector  g_Reflector;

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
```

(The `DEBUG_DUMPFILE` non-daemon branch of the old `main()` is dropped — it was dead code duplicating the same sleep loop.)

- [ ] **Step 3: Build**

Run: `cd src && make -j$(nproc)`
Expected: clean build.

- [ ] **Step 4: Smoke test**

```bash
cat > /tmp/xlxd-smoke.ini <<'EOF'
[reflector]
callsign = xlx999
daemon = off
EOF
cd src && sudo timeout 5 ./xlxd -c /tmp/xlxd-smoke.ini ; echo "exit=$?"
```

Expected output includes: `Configuration:` dump, `Starting xlxd 2.5.3`, `Reflector XLX999 started and listening on 0.0.0.0`, then killed by timeout (`exit=124`). Also verify help and the deprecation path:

```bash
./xlxd -h                                   # usage text, exit 0
sudo timeout 5 ./xlxd XLX998 0.0.0.0 127.0.0.1   # prints deprecation warning, starts
./xlxd -c /nonexistent.ini                  # "Config error: cannot open", exit 1
./xlxd -f                                   # no callsign -> error message, exit 1 (no /etc/xlxd/xlxd.ini yet)
```

- [ ] **Step 5: Commit**

```bash
git add src/main.h src/main.cpp
git commit -m "feat: config-file driven startup, runtime daemonization, legacy argv compat"
```

---

### Task 5: Replace D-Star protocol constants (DExtra, DPlus, DCS)

**Files:**
- Modify: `src/cdextraprotocol.cpp`, `src/cdextraclient.cpp`
- Modify: `src/cdplusprotocol.cpp`, `src/cdplusclient.cpp`
- Modify: `src/cdcsprotocol.cpp`, `src/cdcsclient.cpp`

- [ ] **Step 1: Apply the replacements**

```bash
cd src
sed -i 's/\bDEXTRA_PORT\b/g_Config.GetDextraPort()/g'                        cdextraprotocol.cpp
sed -i 's/\bDEXTRA_KEEPALIVE_PERIOD\b/g_Config.GetDextraKeepalivePeriod()/g' cdextraprotocol.cpp
sed -i 's/\bDEXTRA_KEEPALIVE_TIMEOUT\b/g_Config.GetDextraKeepaliveTimeout()/g' cdextraclient.cpp
sed -i 's/\bDPLUS_PORT\b/g_Config.GetDplusPort()/g'                          cdplusprotocol.cpp
sed -i 's/\bDPLUS_KEEPALIVE_PERIOD\b/g_Config.GetDplusKeepalivePeriod()/g'   cdplusprotocol.cpp
sed -i 's/\bDPLUS_KEEPALIVE_TIMEOUT\b/g_Config.GetDplusKeepaliveTimeout()/g' cdplusclient.cpp
sed -i 's/\bDCS_PORT\b/g_Config.GetDcsPort()/g'                              cdcsprotocol.cpp
sed -i 's/\bDCS_KEEPALIVE_PERIOD\b/g_Config.GetDcsKeepalivePeriod()/g'       cdcsprotocol.cpp
sed -i 's/\bDCS_KEEPALIVE_TIMEOUT\b/g_Config.GetDcsKeepaliveTimeout()/g'     cdcsclient.cpp
```

Affected sites (verify with `git diff`): `cdextraprotocol.cpp:47,50,218`, `cdextraclient.cpp:54`, `cdplusprotocol.cpp:47,50,184`, `cdplusclient.cpp:54`, `cdcsprotocol.cpp:46,49,192`, `cdcsclient.cpp:51`.

- [ ] **Step 2: Build**

Run: `make -j$(nproc)`
Expected: clean build.

- [ ] **Step 3: Verify a custom port takes effect**

```bash
printf '[reflector]\ncallsign = xlx999\ndaemon = off\n[dextra]\nport = 31001\n' > /tmp/xlxd-smoke.ini
sudo ./xlxd -c /tmp/xlxd-smoke.ini & sleep 2
sudo ss -ulnp | grep -c ':31001'   # expect 1
sudo ss -ulnp | grep -c ':30001'   # expect 0
sudo kill %1
```

- [ ] **Step 4: Commit**

```bash
git add cdextraprotocol.cpp cdextraclient.cpp cdplusprotocol.cpp cdplusclient.cpp cdcsprotocol.cpp cdcsclient.cpp
git commit -m "feat: DExtra/DPlus/DCS ports and keepalives from config"
```

---

### Task 6: Replace XLX-interlink and DMR protocol constants

**Files:**
- Modify: `src/cxlxprotocol.cpp`, `src/cxlxclient.cpp`, `src/cxlxpeer.cpp`, `src/cbmclient.cpp`, `src/cbmpeer.cpp`
- Modify: `src/cdmrplusprotocol.cpp`, `src/cdmrplusclient.cpp`
- Modify: `src/cdmrmmdvmprotocol.cpp`, `src/cdmrmmdvmclient.cpp`

- [ ] **Step 1: Apply the replacements**

```bash
cd src
sed -i 's/\bXLX_PORT\b/g_Config.GetXlxPort()/g'                                   cxlxprotocol.cpp
sed -i 's/\bXLX_KEEPALIVE_PERIOD\b/g_Config.GetXlxKeepalivePeriod()/g'            cxlxprotocol.cpp
sed -i 's/\bXLX_RECONNECT_PERIOD\b/g_Config.GetXlxReconnectPeriod()/g'            cxlxprotocol.cpp
sed -i 's/\bXLX_KEEPALIVE_TIMEOUT\b/g_Config.GetXlxKeepaliveTimeout()/g'          cxlxclient.cpp cxlxpeer.cpp cbmclient.cpp cbmpeer.cpp
sed -i 's/\bDMRPLUS_PORT\b/g_Config.GetDmrplusPort()/g'                           cdmrplusprotocol.cpp
sed -i 's/\bDMRPLUS_KEEPALIVE_PERIOD\b/g_Config.GetDmrplusKeepalivePeriod()/g'    cdmrplusprotocol.cpp
sed -i 's/\bDMRPLUS_KEEPALIVE_TIMEOUT\b/g_Config.GetDmrplusKeepaliveTimeout()/g'  cdmrplusclient.cpp
sed -i 's/\bDMRMMDVM_PORT\b/g_Config.GetDmrmmdvmPort()/g'                         cdmrmmdvmprotocol.cpp
sed -i 's/\bDMRMMDVM_KEEPALIVE_PERIOD\b/g_Config.GetDmrmmdvmKeepalivePeriod()/g'  cdmrmmdvmprotocol.cpp
sed -i 's/\bDMRMMDVM_KEEPALIVE_TIMEOUT\b/g_Config.GetDmrmmdvmKeepaliveTimeout()/g' cdmrmmdvmclient.cpp
```

Affected sites: `cxlxprotocol.cpp:48,51,223,233,386`, `cxlxclient.cpp:76`, `cxlxpeer.cpp:86`, `cbmclient.cpp:52`, `cbmpeer.cpp:81`, `cdmrplusprotocol.cpp:60,195`, `cdmrplusclient.cpp:51`, `cdmrmmdvmprotocol.cpp:70,265`, `cdmrmmdvmclient.cpp:51`.

- [ ] **Step 2: Build**

Run: `make -j$(nproc)` — Expected: clean build.

- [ ] **Step 3: Commit**

```bash
git add cxlxprotocol.cpp cxlxclient.cpp cxlxpeer.cpp cbmclient.cpp cbmpeer.cpp cdmrplusprotocol.cpp cdmrplusclient.cpp cdmrmmdvmprotocol.cpp cdmrmmdvmclient.cpp
git commit -m "feat: XLX interlink and DMR ports/keepalives from config"
```

---

### Task 7: Replace YSF, G3 and IMRS constants (incl. YSF frequencies & autolink)

**Files:**
- Modify: `src/cysfprotocol.cpp`, `src/cysfclient.cpp`, `src/cysfnodedir.cpp`
- Modify: `src/cg3protocol.cpp`, `src/cg3client.cpp`
- Modify: `src/cimrsprotocol.cpp`, `src/cimrsclient.cpp`

- [ ] **Step 1: Mechanical replacements**

```bash
cd src
sed -i 's/\bYSF_PORT\b/g_Config.GetYsfPort()/g'                              cysfprotocol.cpp
sed -i 's/\bYSF_KEEPALIVE_PERIOD\b/g_Config.GetYsfKeepalivePeriod()/g'       cysfprotocol.cpp
sed -i 's/\bYSF_KEEPALIVE_TIMEOUT\b/g_Config.GetYsfKeepaliveTimeout()/g'     cysfclient.cpp
sed -i 's/\bYSF_DEFAULT_NODE_TX_FREQ\b/g_Config.GetYsfDefaultTxFreq()/g'     cysfnodedir.cpp
sed -i 's/\bYSF_DEFAULT_NODE_RX_FREQ\b/g_Config.GetYsfDefaultRxFreq()/g'     cysfnodedir.cpp
sed -i 's/\bG3_PRESENCE_PORT\b/g_Config.GetG3PresencePort()/g'               cg3protocol.cpp
sed -i 's/\bG3_CONFIG_PORT\b/g_Config.GetG3ConfigPort()/g'                   cg3protocol.cpp
sed -i 's/\bG3_DV_PORT\b/g_Config.GetG3DvPort()/g'                           cg3protocol.cpp
sed -i 's/\bG3_KEEPALIVE_PERIOD\b/g_Config.GetG3KeepalivePeriod()/g'         cg3protocol.cpp
sed -i 's/\bG3_KEEPALIVE_TIMEOUT\b/g_Config.GetG3KeepaliveTimeout()/g'       cg3client.cpp
sed -i 's/\bIMRS_PORT\b/g_Config.GetImrsPort()/g'                            cimrsprotocol.cpp
sed -i 's/\bIMRS_KEEPALIVE_PERIOD\b/g_Config.GetImrsKeepalivePeriod()/g'     cimrsprotocol.cpp
sed -i 's/\bIMRS_KEEPALIVE_TIMEOUT\b/g_Config.GetImrsKeepaliveTimeout()/g'   cimrsclient.cpp
sed -i 's/\bIMRS_DEFAULT_MODULE\b/g_Config.GetImrsDefaultModule()/g'         cimrsprotocol.cpp
```

Note: one G3 comment line mentions `G3_KEEPALIVE_PERIOD` (`cg3protocol.cpp:485`) — the sed rewrites the comment too, which is fine (or fix the comment text manually).

- [ ] **Step 2: Convert YSF autolink from preprocessor to runtime**

In `src/cysfprotocol.cpp` (around line 179), replace:

```cpp
                    // aautolink, if enabled
                    #if YSF_AUTOLINK_ENABLE
                        newclient->SetReflectorModule(YSF_AUTOLINK_MODULE);
                    #endif
```

with:

```cpp
                    // autolink, if enabled
                    if ( g_Config.IsYsfAutolinkEnabled() )
                    {
                        newclient->SetReflectorModule(g_Config.GetYsfAutolinkModule());
                    }
```

- [ ] **Step 3: Build**

Run: `make -j$(nproc)` — Expected: clean build.

- [ ] **Step 4: Commit**

```bash
git add cysfprotocol.cpp cysfclient.cpp cysfnodedir.cpp cg3protocol.cpp cg3client.cpp cimrsprotocol.cpp cimrsclient.cpp
git commit -m "feat: YSF/G3/IMRS settings from config, runtime YSF autolink"
```

---

### Task 8: Transcoder, reporting, gatekeeper and file paths

**Files:**
- Modify: `src/ctranscoder.cpp`, `src/ccodecstream.cpp`
- Modify: `src/creflector.cpp` (XML path/period, JSON port, stations buffer)
- Modify: `src/cusers.cpp` (last-heard cap)
- Modify: `src/cgatekeeper.cpp` (list paths)
- Modify: `src/cg3protocol.cpp` (terminal options path)

- [ ] **Step 1: Mechanical replacements**

```bash
cd src
sed -i 's/\bTRANSCODER_PORT\b/g_Config.GetTranscoderPort()/g'                          ctranscoder.cpp
sed -i 's/\bTRANSCODER_KEEPALIVE_PERIOD\b/g_Config.GetTranscoderKeepalivePeriod()/g'   ctranscoder.cpp
sed -i 's/\bTRANSCODER_KEEPALIVE_TIMEOUT\b/g_Config.GetTranscoderKeepaliveTimeout()/g' ctranscoder.cpp
sed -i 's/\bTRANSCODER_AMBEPACKET_TIMEOUT\b/g_Config.GetTranscoderAmbePacketTimeout()/g' ccodecstream.cpp
sed -i 's/\bJSON_PORT\b/g_Config.GetJsonPort()/g'                                      creflector.cpp
sed -i 's/\bXML_UPDATE_PERIOD\b/g_Config.GetXmlUpdatePeriod()/g'                       creflector.cpp
sed -i 's/\bTERMINALOPTIONS_PATH\b/g_Config.GetTerminalPath().c_str()/g'               cg3protocol.cpp
```

- [ ] **Step 2: Path edits (need `.c_str()` / string-safety, do by hand)**

`src/creflector.cpp:395` — replace:
```cpp
        xmlFile.open(XML_PATH, std::ios::out | std::ios::trunc);
```
with:
```cpp
        xmlFile.open(g_Config.GetXmlPath().c_str(), std::ios::out | std::ios::trunc);
```

`src/creflector.cpp:407` — replace:
```cpp
            std::cout << "Failed to open " << XML_PATH  << std::endl;
```
with:
```cpp
            std::cout << "Failed to open " << g_Config.GetXmlPath() << std::endl;
```

`src/cgatekeeper.cpp:65-67` — replace:
```cpp
    m_NodeWhiteList.LoadFromFile(WHITELIST_PATH);
    m_NodeBlackList.LoadFromFile(BLACKLIST_PATH);
    m_PeerList.LoadFromFile(INTERLINKLIST_PATH);
```
with:
```cpp
    m_NodeWhiteList.LoadFromFile(g_Config.GetWhitelistPath().c_str());
    m_NodeBlackList.LoadFromFile(g_Config.GetBlacklistPath().c_str());
    m_PeerList.LoadFromFile(g_Config.GetInterlinkPath().c_str());
```

Note on the Step 1 sed for `TERMINALOPTIONS_PATH`: it appears at `cg3protocol.cpp:790,819,860,865` — `std::ifstream file(...)` accepts `const char*`, `::stat(...)` needs it, and `<<` prints it; `.c_str()` is correct at every site.

- [ ] **Step 3: Runtime last-heard size**

`src/cusers.cpp:49` — replace:
```cpp
    if ( m_Users.size() >= (LASTHEARD_USERS_MAX_SIZE-1) )
```
with:
```cpp
    if ( m_Users.size() >= (g_Config.GetLastheardSize()-1) )
```

**Leave `cusers.cpp:34` (`m_Users.reserve(LASTHEARD_USERS_MAX_SIZE);`) untouched** — `CUsers` is constructed inside global `g_Reflector` before `main()`; calling `g_Config` there is a static-init-order bug. The reserve is only a capacity hint.

`src/creflector.cpp:720` — replace:
```cpp
	char Buffer[15+(LASTHEARD_USERS_MAX_SIZE*94)];
```
with:
```cpp
	std::vector<char> BufferVec(15+(g_Config.GetLastheardSize()*94));
	char *Buffer = BufferVec.data();
```

(The following `::sprintf(Buffer, ...)`/`::strcat(Buffer, ...)` calls work unchanged.)

- [ ] **Step 4: Build**

Run: `make -j$(nproc)` — Expected: clean build.

- [ ] **Step 5: Commit**

```bash
git add ctranscoder.cpp ccodecstream.cpp creflector.cpp cusers.cpp cgatekeeper.cpp cg3protocol.cpp
git commit -m "feat: transcoder, reporting and file paths from config"
```

---

### Task 9: NB_OF_MODULES becomes runtime

**Files:**
- Modify: `src/main.h` (delete `NB_OF_MODULES` define)
- Modify: `src/creflector.h`, `src/creflector.cpp`
- Modify: `src/cdextraprotocol.h`, `src/cdplusprotocol.h`, `src/cdcsprotocol.h`, `src/cdmrplusprotocol.h`, `src/cdmrmmdvmprotocol.h`, `src/cimrsprotocol.h`
- Modify: `src/cprotocol.cpp`, `src/ccallsignlistitem.cpp`, `src/cdmrplusprotocol.cpp`, `src/cdmrmmdvmprotocol.cpp`, `src/cimrsprotocol.cpp`
- Modify: `src/cconfig.cpp` (default no longer references the define)

**CRITICAL:** `CReflector`'s constructors/destructor run during static initialization (global `g_Reflector`) and MUST use `NB_MODULES_MAX`, not `g_Config`. All other sites run after `main()` and use `g_Config.GetModulesCount()`.

- [ ] **Step 1: Fix the CConfig default**

In `src/cconfig.cpp`, constructor init list, replace:
```cpp
    , m_uModules(NB_OF_MODULES)
```
with:
```cpp
    , m_uModules(10)
```

- [ ] **Step 2: Delete the define from main.h**

Remove these lines from `src/main.h`:
```cpp
#define NB_OF_MODULES                   10
//#define NB_OF_MODULES                   NB_MODULES_MAX
```

- [ ] **Step 3: Array sizes → NB_MODULES_MAX (compile-time), in headers**

Apply in each header (these are `std::array` sizes and static-init loops — they must stay compile-time):

```bash
cd src
sed -i 's/\bNB_OF_MODULES\b/NB_MODULES_MAX/g' creflector.h cdextraprotocol.h cdplusprotocol.h cdcsprotocol.h cdmrplusprotocol.h cdmrmmdvmprotocol.h cimrsprotocol.h
```

Sites: `creflector.h:137,141`; `cdextraprotocol.h:115`; `cdplusprotocol.h:102`; `cdcsprotocol.h:96`; `cdmrplusprotocol.h:118`; `cdmrmmdvmprotocol.h:135`; `cimrsprotocol.h:113`.

- [ ] **Step 4: creflector.cpp — split static-init sites from runtime sites**

Static-init sites → `NB_MODULES_MAX`. In `src/creflector.cpp` replace `NB_OF_MODULES` with `NB_MODULES_MAX` at exactly these three loops:
- line 43 (`CReflector::CReflector()` constructor)
- line 61 (callsign constructor)
- line 85 (destructor)

Runtime sites → `g_Config.GetModulesCount()` at:
- line 125 (`Start()`: router-thread creation loop)
- line 165 (`Stop()`: router-thread join loop)
- line 562 (`GetModuleIndex()` bounds check)
- lines 675, 679 (`WriteXmlFile()` module loop)

Then confirm none remain: `grep -n NB_OF_MODULES creflector.cpp` → no output.

- [ ] **Step 5: Remaining runtime sites in .cpp files**

```bash
sed -i 's/\bNB_OF_MODULES\b/g_Config.GetModulesCount()/g' cprotocol.cpp ccallsignlistitem.cpp cdmrplusprotocol.cpp cdmrmmdvmprotocol.cpp cimrsprotocol.cpp
```

Sites: `cprotocol.cpp:39` (reserve — `CProtocol` objects are created in `CProtocols::Init()` at runtime, safe); `ccallsignlistitem.cpp:48,59,78,89`; `cdmrplusprotocol.cpp:720`; `cdmrmmdvmprotocol.cpp:1032`; `cimrsprotocol.cpp:672,684,917,928`.

- [ ] **Step 6: Build — the compiler finds anything missed**

Run: `make clean && make -j$(nproc)`
Expected: clean build. Any `NB_OF_MODULES undeclared` error = a missed site; convert it using the static-init rule above.

- [ ] **Step 7: Smoke test module count**

```bash
printf '[reflector]\ncallsign = xlx999\ndaemon = off\nmodules = 26\n' > /tmp/xlxd-smoke.ini
sudo timeout 5 ./xlxd -c /tmp/xlxd-smoke.ini
```
Expected: config dump shows `26 modules`; reflector starts. Repeat with `modules = 1`; also `modules = 27` must fail with a config error before starting.

- [ ] **Step 8: Commit**

```bash
git add main.h cconfig.cpp creflector.h creflector.cpp cdextraprotocol.h cdplusprotocol.h cdcsprotocol.h cdmrplusprotocol.h cdmrmmdvmprotocol.h cimrsprotocol.h cprotocol.cpp ccallsignlistitem.cpp cdmrplusprotocol.cpp cdmrmmdvmprotocol.cpp cimrsprotocol.cpp
git commit -m "feat: runtime-configurable module count (1..26)"
```

---

### Task 10: Runtime DMR-ID / YSF-node database source selection

**Files:**
- Modify: `src/main.h` (replace `#if` extern blocks; delete the two `_USE_RLX_SERVER` defines)
- Modify: `src/cdmriddirhttp.cpp`, `src/cdmriddirfile.cpp`, `src/cysfnodedirhttp.cpp`, `src/cysfnodedirfile.cpp` (drop `#if` guards + global defs)
- Modify: `src/main.cpp` (define pointer globals, instantiate from config)
- Modify: `src/ccallsign.cpp`, `src/creflector.cpp`, `src/cwiresxcmdhandler.cpp` (`.` → `->`)
- Modify: `src/cdmriddir.cpp`, `src/cysfnodedir.cpp` (refresh rate)
- Modify: `src/cdmriddirfile.cpp`, `src/cysfnodedirfile.cpp` (file paths)
- Modify: `src/cconfig.cpp` (defaults no longer reference deleted defines)

- [ ] **Step 1: Fix CConfig defaults**

In `src/cconfig.cpp` constructor, replace:
```cpp
    , m_bDmridDbHttp(DMRIDDB_USE_RLX_SERVER == 1)
```
with
```cpp
    , m_bDmridDbHttp(true)
```
and
```cpp
    , m_bYsfNodeDbHttp(YSFNODEDB_USE_RLX_SERVER == 1)
```
with
```cpp
    , m_bYsfNodeDbHttp(true)
```

- [ ] **Step 2: main.h — pointer externs, drop the defines**

Delete from `src/main.h`:
```cpp
#define DMRIDDB_USE_RLX_SERVER          1                                   // 1 = use http, 0 = use local file
```
```cpp
#define YSFNODEDB_USE_RLX_SERVER        1                                   // 1 = use http, 0 = use local file
```

Replace the two `#if` extern blocks:
```cpp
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
```
with:
```cpp
class CDmridDir;
extern CDmridDir    *g_DmridDir;

class CYsfNodeDir;
extern CYsfNodeDir  *g_YsfNodeDir;
```

- [ ] **Step 3: Remove the guarded global definitions**

In `src/cdmriddirhttp.cpp` (lines ~30-34) delete:
```cpp
#if (DMRIDDB_USE_RLX_SERVER == 1)
CDmridDirHttp g_DmridDir;
#endif
```
Do the same in `src/cdmriddirfile.cpp` (`#if (DMRIDDB_USE_RLX_SERVER == 0)` / `CDmridDirFile g_DmridDir;`), `src/cysfnodedirhttp.cpp` and `src/cysfnodedirfile.cpp` (the `g_YsfNodeDir` equivalents). Also delete any now-dangling matching `#endif` — each file wraps its whole body in the `#if`; remove BOTH the `#if` line at the top AND the `#endif` at the bottom of each of the four files so the classes are always compiled.

- [ ] **Step 4: Convert object syntax to pointer syntax**

```bash
cd src
sed -i 's/g_DmridDir\./g_DmridDir->/g'     ccallsign.cpp creflector.cpp
sed -i 's/g_YsfNodeDir\./g_YsfNodeDir->/g' creflector.cpp cwiresxcmdhandler.cpp
```

Sites: `ccallsign.cpp` (18 uses), `creflector.cpp:110,113,185,186`, `cwiresxcmdhandler.cpp:152`.

- [ ] **Step 5: Instantiate from config in main.cpp**

In `src/main.cpp`, add below the existing includes:
```cpp
#include "cdmriddirfile.h"
#include "cdmriddirhttp.h"
#include "cysfnodedirfile.h"
#include "cysfnodedirhttp.h"
```

In the "global objects" section, add after `CReflector g_Reflector;`:
```cpp
CDmridDir   *g_DmridDir = NULL;
CYsfNodeDir *g_YsfNodeDir = NULL;
```

In `main()`, insert immediately before `// initialize reflector`:
```cpp
    // instantiate the callsign databases per config
    g_DmridDir = g_Config.IsDmridDbHttp()
               ? (CDmridDir *)new CDmridDirHttp : (CDmridDir *)new CDmridDirFile;
    g_YsfNodeDir = g_Config.IsYsfNodeDbHttp()
               ? (CYsfNodeDir *)new CYsfNodeDirHttp : (CYsfNodeDir *)new CYsfNodeDirFile;
```

- [ ] **Step 6: Refresh rates and file paths from config**

`src/cdmriddir.cpp:89` — replace:
```cpp
        CTimePoint::TaskSleepFor(DMRIDDB_REFRESH_RATE * 60000);
```
with:
```cpp
        CTimePoint::TaskSleepFor(g_Config.GetDmridDbRefreshMin() * 60000);
```

`src/cysfnodedir.cpp:88` — same change with `g_Config.GetYsfNodeDbRefreshMin()`.

File paths:
```bash
sed -i 's/\bDMRIDDB_PATH\b/g_Config.GetDmridDbPath().c_str()/g'       cdmriddirfile.cpp
sed -i 's/\bYSFNODEDB_PATH\b/g_Config.GetYsfNodeDbPath().c_str()/g'   cysfnodedirfile.cpp
```
Sites: `cdmriddirfile.cpp:75,147,159`; `cysfnodedirfile.cpp:74,149,161` (`open`, log print, `::stat` — `.c_str()` valid at all).

- [ ] **Step 7: Build**

Run: `make clean && make -j$(nproc)` — Expected: clean build (all four dir classes now always compiled).

- [ ] **Step 8: Smoke test source selection**

```bash
printf '[reflector]\ncallsign = xlx999\ndaemon = off\n[dmriddb]\nsource = file\npath = /tmp/dmrid.dat\n' > /tmp/xlxd-smoke.ini
touch /tmp/dmrid.dat
sudo timeout 5 ./xlxd -c /tmp/xlxd-smoke.ini
```
Expected: dump shows `dmriddb: /tmp/dmrid.dat`; log shows `Read 0 DMR ids from file /tmp/dmrid.dat`; reflector starts.

- [ ] **Step 9: Commit**

```bash
git add main.h main.cpp cconfig.cpp cdmriddirhttp.cpp cdmriddirfile.cpp cysfnodedirhttp.cpp cysfnodedirfile.cpp ccallsign.cpp creflector.cpp cwiresxcmdhandler.cpp cdmriddir.cpp cysfnodedir.cpp
git commit -m "feat: runtime selection of DMR-ID / YSF-node database source"
```

---

### Task 11: Sample config, install target, systemd unit, init script, README

**Files:**
- Create: `config/xlxd.ini`
- Create: `scripts/xlxd.service`
- Modify: `src/makefile` (install rule)
- Modify: `scripts/xlxd` (init script arguments)
- Modify: `README.md`

- [ ] **Step 1: Write the sample config**

Create `config/xlxd.ini` (every value shown equals the built-in default except the placeholders in `[reflector]`):

```ini
; xlxd configuration file
; Copy to /etc/xlxd/xlxd.ini and adjust. Any key you omit keeps its
; built-in default (the values this project historically compiled in).
; Booleans accept: true/false, yes/no, on/off, 1/0.

[reflector]
callsign = XLX999          ; your reflector callsign (REQUIRED)
listen_ip = 0.0.0.0        ; IP to bind all protocol sockets to
modules = 10               ; number of active modules: 1..26 (A..Z)
daemon = true              ; false = stay in foreground (or use -f)

[transcoder]
ip = 127.0.0.1             ; ambed transcoder address
;port = 10100
;keepalive = 5             ; seconds
;timeout = 30              ; seconds
;ambepacket_timeout_ms = 400

; --- protocol tuning: defaults shown; uncomment to change ---------------

;[dextra]
;port = 30001
;keepalive = 3
;timeout = 30

;[dplus]
;port = 20001
;keepalive = 1
;timeout = 10

;[dcs]
;port = 30051
;keepalive = 1
;timeout = 30

;[xlx]                     ; XLX interlink
;port = 10002
;keepalive = 1
;timeout = 30
;reconnect = 5

;[dmrplus]
;port = 8880
;keepalive = 1
;timeout = 10

;[dmrmmdvm]
;port = 62030
;keepalive = 10
;timeout = 100

[ysf]
;port = 42000
;keepalive = 3
;timeout = 30
default_tx_freq = 437000000   ; Hz - set to your hotspot frequency!
default_rx_freq = 437000000   ; Hz
autolink = off                ; link new YSF clients automatically
autolink_module = B

;[g3]                      ; Icom G3 terminal mode
;presence_port = 12346
;config_port = 12345
;dv_port = 40000
;keepalive = 10
;timeout = 3600

;[imrs]
;port = 21110
;keepalive = 30
;timeout = 150
;default_module = B

[dmriddb]
source = http              ; http = xlxapi.rlx.lu, file = local file
;path = /xlxd/dmrid.dat    ; used when source = file
;refresh_min = 180

[ysfnodedb]
source = http
;path = /xlxd/ysfnode.dat
;refresh_min = 180

;[files]
;xml = /var/log/xlxd.xml
;whitelist = /xlxd/xlxd.whitelist
;blacklist = /xlxd/xlxd.blacklist
;interlink = /xlxd/xlxd.interlink
;terminal = /xlxd/xlxd.terminal

;[reporting]
;xml_update_period = 10    ; seconds
;json_port = 10001
;lastheard_size = 100
```

- [ ] **Step 2: Extend `make install`**

In `src/makefile`, append to the `install:` recipe (same don't-clobber pattern as the list files):

```makefile
	mkdir -p /etc/xlxd
	[ -f /etc/xlxd/xlxd.ini ] && \
		cp ../config/xlxd.ini /etc/xlxd/xlxd.ini.sample || \
		cp ../config/xlxd.ini /etc/xlxd/xlxd.ini
```

- [ ] **Step 3: systemd unit**

Create `scripts/xlxd.service`:

```ini
[Unit]
Description=XLX Multiprotocol Reflector
Documentation=https://github.com/LX3JL/xlxd
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
ExecStart=/xlxd/xlxd -f -c /etc/xlxd/xlxd.ini
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
```

- [ ] **Step 4: Update the sysvinit script**

In `scripts/xlxd`, replace:
```sh
ARGUMENTS="XLX999 192.168.1.240 127.0.0.1"
```
with:
```sh
ARGUMENTS="-c /etc/xlxd/xlxd.ini"
```

- [ ] **Step 5: README section**

In `README.md`, directly after the `# Usage` section's existing paragraphs, add:

```markdown
# Configuration

Since v2.6.0 xlxd reads its settings from an INI file (default
`/etc/xlxd/xlxd.ini`, installed by `make install`; see `config/xlxd.ini`
for a fully commented sample). All settings that previously required
editing `src/main.h` and recompiling — UDP ports, number of modules,
YSF default frequencies and autolink, keepalive timing, database
sources, file paths — are now runtime options.

    xlxd [-c /etc/xlxd/xlxd.ini] [-f]

`-f` keeps the process in the foreground (for systemd or Docker; see
`scripts/xlxd.service`). The historical invocation
`xlxd XLX999 <listenip> <ambedip>` still works and overrides the
config file, but is deprecated.
```

Also bump `VERSION_MINOR` in `src/main.h` from `5` to `6` and set `VERSION_REVISION` to `0` (this feature set is 2.6.0).

- [ ] **Step 6: Verify install into a scratch root is not possible** — `make install` writes to `/` and needs root; just re-run the build and unit tests instead:

Run: `cd src && make -j$(nproc) && make test`
Expected: build OK, `All tests passed`.

- [ ] **Step 7: Commit**

```bash
git add config/xlxd.ini scripts/xlxd.service scripts/xlxd src/makefile src/main.h README.md
git commit -m "feat: sample xlxd.ini, systemd unit, install target, docs; version 2.6.0"
```

---

### Task 12: Final verification sweep

**Files:** none (verification only)

- [ ] **Step 1: No stale constant reads remain**

```bash
cd src
grep -rn 'NB_OF_MODULES\|RUN_AS_DAEMON\|USE_RLX_SERVER' --include='*.cpp' --include='*.h' .
```
Expected: no output.

```bash
for c in DEXTRA_PORT DPLUS_PORT DCS_PORT XLX_PORT DMRPLUS_PORT DMRMMDVM_PORT YSF_PORT IMRS_PORT TRANSCODER_PORT JSON_PORT XML_PATH WHITELIST_PATH; do
  grep -rln "\b$c\b" --include='*.cpp' . ; done
```
Expected: only `./cconfig.cpp` (defaults), never protocol files.

- [ ] **Step 2: Clean build + unit tests**

```bash
make clean && make -j$(nproc) && make test
```
Expected: clean build, `All tests passed`.

- [ ] **Step 3: Full-feature smoke test**

```bash
cat > /tmp/xlxd-final.ini <<'EOF'
[reflector]
callsign = xlx432
daemon = off
modules = 6
[dextra]
port = 31001
[ysf]
autolink = on
autolink_module = C
default_tx_freq = 438800000
[reporting]
json_port = 11001
EOF
sudo ./xlxd -c /tmp/xlxd-final.ini & sleep 3
sudo ss -ulnp | grep xlxd
sudo kill %1
```
Expected: dump shows 6 modules, autolink C, tx 438800000; sockets on 31001 (not 30001) and 11001 (not 10001); all other defaults (20001, 30051, 10002, 8880, 62030, 42000, 21110, 40000, 12345, 12346) present.

- [ ] **Step 4: Legacy invocation still works**

```bash
sudo timeout 5 ./xlxd XLX998 0.0.0.0 127.0.0.1
```
Expected: deprecation warning, then `Reflector XLX998 started and listening on 0.0.0.0`.

- [ ] **Step 5: Daemon mode**

```bash
printf '[reflector]\ncallsign = xlx999\ndaemon = on\n' > /tmp/xlxd-daemon.ini
sudo ./xlxd -c /tmp/xlxd-daemon.ini
pidof xlxd                      # expect a pid; process detached
sudo journalctl -t xlxd -n 20 --no-pager   # syslog output present
sudo kill $(pidof xlxd)
```

- [ ] **Step 6: Commit any fixes found, then finish**

If steps 1–5 surfaced fixes, commit them (`git commit -m "fix: ..."`). Phase 1 done — use superpowers:finishing-a-development-branch / proceed to Phase 2 planning.
