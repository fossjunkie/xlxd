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
