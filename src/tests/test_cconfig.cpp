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

int main(void)
{
    TestTrim();
    TestToLower();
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
