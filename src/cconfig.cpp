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
