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
