/* RECON: partial */ #line 1 "Game/Objects/Projectiles/GrenadeTrace.h"
 
 
 
 
#pragma once

#include <cstdarg>
#include <cstdio>
#include <cstdlib>

#include "../IObject.h"
#include "../IObjectTemplate.h"
#include "../../../Core/System.h"
#include "../../../IO/Network/INetworkable.h"

namespace dice {
namespace hfe {
namespace world {
namespace grenade_trace {

namespace detail {

struct Entry
{
    const IObject* object;
    unsigned int objectId;
    unsigned int serial;
    bool active;
};

struct State
{
    Entry entries[16];
    unsigned int launches;
    unsigned int lines;
    std::FILE* file;
    bool triedOpen;
};

 
inline State& state()
/* RECON: unverified */ {
    static State value = {};
    return value;
}

inline bool enabledByEnvironment()
/* RECON: unverified */ {
    const char* value = std::getenv("BF2_TRACE_GRENADES");
    return value && value[0] == '1' && value[1] == '\0';
}

inline bool isM67(const char* name)
/* RECON: unverified */ {
    const char* expected = "ushgr_m67_projectile";
    while (*name && *expected)
    {
        const char c = *name >= 'A' && *name <= 'Z'
            ? static_cast<char>(*name + ('a' - 'A')) : *name;
        if (c != *expected)
            return false;
        ++name;
        ++expected;
    }
    return *name == '\0' && *expected == '\0';
}

inline Entry* find(const IObject* object)
/* RECON: unverified */ {
    State& s = state();
    const unsigned int objectId = object->getObjectId();
    for (unsigned int i = 0; i < s.launches; ++i)
    {
        Entry& entry = s.entries[i];
        if (entry.active && entry.object == object && entry.objectId == objectId)
            return &entry;
    }
    return 0;
}

}  

inline bool armed()
/* RECON: unverified */ {
    static const bool enabled = detail::enabledByEnvironment();
    return enabled;
}

inline bool selected(const IObject* object)
/* RECON: unverified */ {
    return armed() && object && detail::find(object) != 0;
}

 
inline bool begin(const IObject* object)
/* RECON: unverified */ {
    if (!armed() || !object)
        return false;
    if (detail::find(object))
        return true;
    detail::State& s = detail::state();
    if (s.launches == 16 || s.lines == 8192)
        return false;
    const IObjectTemplate* objectTemplate = object->getTemplate();
    if (!objectTemplate || !detail::isM67(objectTemplate->getName().c_str()))
        return false;
    detail::Entry& entry = s.entries[s.launches];
    entry.object = object;
    entry.objectId = object->getObjectId();
    entry.serial = ++s.launches;
    entry.active = true;
    return true;
}

 
inline void log(const IObject* object, const char* event, const char* format, ...)
/* RECON: unverified */ {
    if (!armed() || !object)
        return;
    detail::Entry* entry = detail::find(object);
    detail::State& s = detail::state();
    if (!entry || s.lines == 8192)
        return;
    if (!s.triedOpen)
    {
        s.triedOpen = true;
        const char* path = std::getenv("BF2_GRENADE_TRACE_FILE");
        if (!path || !*path)
        {
#if DEDICATED
            path = "bf2-grenades-server.log";
#else
            path = "bf2-grenades-client.log";
#endif
        }
        s.file = std::fopen(path, "a");
        if (!s.file)
        {
            std::fprintf(stderr, "[GRENADETRACE] Cannot open trace file: %s\n", path);
            std::fflush(stderr);
        }
    }
    if (!s.file)
        return;

    char payload[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(payload, sizeof(payload), format, args);
    va_end(args);
     
    const io::INetworkable* net = object->IObject::getNetworkable();
    ++s.lines;
    std::fprintf(s.file,
        "[GRENADETRACE] tick=%u object=%u net=%u serial=%u event=%s %s%s\n",
        WorldPref::mTickCount, entry->objectId,
        net ? static_cast<unsigned int>(net->m_networkableId) : 0u,
        entry->serial, event, payload,
        s.lines == 8192 ? " trace_line_limit_reached=1" : "");
    std::fflush(s.file);
}

inline void retire(const IObject* object)
/* RECON: unverified */ {
    if (!armed() || !object)
        return;
    if (detail::Entry* entry = detail::find(object))
        entry->active = false;
}

}  
}  
}  
}  
