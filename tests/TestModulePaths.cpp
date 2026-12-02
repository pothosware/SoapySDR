// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

// Check which paths listModules treats as module files.

#include <SoapySDR/Modules.hpp>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#ifdef _WIN32
static const std::string ext = ".dll";
#else
#include <unistd.h>
static const std::string ext = ".so";
#endif

#define CHECK(cond) do { if (!(cond)) { printf("FAIL: %s (line %d)\n", #cond, __LINE__); return false; } } while (0)

static bool contains(const std::vector<std::string> &v, const std::string &s)
{
    return std::find(v.begin(), v.end(), s) != v.end();
}

static bool checkModuleFileNames(void)
{
    printf("Check module file names are recognized by their extension...\n");
    const auto direct = SoapySDR::listModules("/nonexistent/libFoo" + ext);
    CHECK(direct.size() == 1);

    // Ends in the extension's letters but not in the extension.
    CHECK(SoapySDR::listModules("/nonexistent/i" + ext.substr(1)).empty());

    // Shorter than the extension: must not be treated as a module file.
    CHECK(!contains(SoapySDR::listModules("."), "."));
    CHECK(!contains(SoapySDR::listModules("s"), "s"));
    CHECK(SoapySDR::listModules(ext).empty());
    return true;
}

#ifndef _WIN32
static bool checkDirectorySearch(void)
{
    printf("Check a directory search only lists files with the extension...\n");
    char dirTemplate[] = "/tmp/SoapySDRTestModulePathsXXXXXX";
    const char *dir = mkdtemp(dirTemplate);
    CHECK(dir != nullptr);
    const std::string base(dir);
    const std::vector<std::string> names = {"libReal" + ext, "notamodule.i" + ext.substr(1), "also" + ext.substr(1)};
    for (const auto &name : names) std::ofstream(base + "/" + name).put('x');

    const auto found = SoapySDR::listModules(base);

    for (const auto &name : names) std::remove((base + "/" + name).c_str());
    rmdir(dir);

    CHECK(found.size() == 1);
    CHECK(found[0] == base + "/libReal" + ext);
    return true;
}
#endif

int main(void)
{
    bool ok = checkModuleFileNames();
#ifndef _WIN32
    ok = checkDirectorySearch() && ok;
#endif
    printf(ok ? "DONE!\n" : "FAILED\n");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
