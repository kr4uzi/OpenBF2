/* RECON: partial */ #line 1 "Game/Objects/Projectiles/TVMissileTrace.h"
 
 
 
#pragma once

#include <sys/time.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

#include "../IObject.h"
#include "../IObjectTemplate.h"
#include "../../../Core/System.h"
#include "../../../IO/Network/INetworkable.h"

namespace dice { namespace hfe { namespace world { namespace tv_missile_trace {

inline bool armedFromEnvironment()
/* RECON: unverified */ {
    const char* value = std::getenv("BF2_TRACE_TV_MISSILES");
    return value && value[0] == '1' && value[1] == '\0';
}

inline bool armed()
/* RECON: unverified */ {
    static const bool enabled = armedFromEnvironment();
    return enabled;
}

namespace detail {

inline bool selected(const IObject* object)
/* RECON: unverified */ {
    if (!object)
        return false;
    const IObjectTemplate* objectTemplate = object->getTemplate();
    if (!objectTemplate)
        return false;
    const char* name = objectTemplate->getName().c_str();
    const char* expected = "agm114_hellfire_tv";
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

struct State
{
    std::FILE* file;
    bool triedOpen;
    unsigned int lines;
    char buffer[65536];
    long long start;

    ~State() /* RECON: unverified */ { if (file) std::fclose(file); }
};

 
inline State& state()
/* RECON: unverified */ {
    static State value;
    return value;
}

}  

 
 
inline void log(const IObject* object, const char* event, const char* format, ...)
/* RECON: unverified */ {
    if (!armed() || !detail::selected(object))
        return;
    detail::State& state = detail::state();
    if (state.lines == 8192)
        return;
    if (!state.triedOpen)
    {
        state.triedOpen = true;
        const char* path = std::getenv("BF2_TV_MISSILE_TRACE_FILE");
        if (!path || !*path)
            path = "bf2-tv-missiles.log";
        state.file = std::fopen(path, "a");
        if (!state.file)
        {
            std::fprintf(stderr, "[TVTRACE] Cannot open trace file: %s\n", path);
            std::fflush(stderr);
            return;
        }
        std::setvbuf(state.file, state.buffer, _IOFBF, sizeof(state.buffer));
        std::fprintf(state.file, "[TVTRACE] begin version=1 dedicated=%d limit=8192\n", DEDICATED);
    }
    if (!state.file)
        return;

    char payload[768];
    va_list args;
    va_start(args, format);
    vsnprintf(payload, sizeof(payload), format, args);
    va_end(args);
    struct timeval now;
    gettimeofday(&now, 0);
    const long long micros = (long long)now.tv_sec * 1000000LL + (long long)now.tv_usec - state.start;
    const io::INetworkable* net = object->IObject::getNetworkable();
    ++state.lines;
    std::fprintf(state.file,
        "[TVTRACE] us=%lld tick=%u object=%u net=%u event=%s %s%s\n",
        micros, WorldPref::mTickCount, object->getObjectId(),
        net ? static_cast<unsigned int>(net->m_networkableId) : 0u,
        event, payload, state.lines == 8192 ? " trace_line_limit_reached=1" : "");
    if ((state.lines & 63u) == 0)
        std::fflush(state.file);
}

} } } }  
