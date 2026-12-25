#pragma once
#include "host.h"

#include <string>
#include <vector>

namespace shvi::engine {

struct Plugin {
    std::string path;
    void* handle = nullptr;
    void* owner = nullptr;
    int status = SHVI_E_NOT_READY;
    std::string error;
};

class PluginSet {
public:
    explicit PluginSet(Host& host) : host_(host) {}
    ~PluginSet();
    PluginSet(const PluginSet&) = delete;
    PluginSet& operator=(const PluginSet&) = delete;

    int LoadFile(const std::string& path);
    int LoadDir(const std::string& dir, const std::string& ext);
    void UnloadAll();

    const std::vector<Plugin>& List() const { return plugins_; }

private:
    Host& host_;
    std::vector<Plugin> plugins_;
};

const char* DefaultPluginExtension();

}
