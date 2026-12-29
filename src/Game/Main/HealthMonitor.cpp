/* RECON: partial 33:1076 */ #line 1 "Game/Main/HealthMonitor.cpp"
#include <iostream>
#line 1
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../Platform/NumericPolicyCheck.h"
#endif

 
#include "HealthMonitor.h"
#include "BF2Engine.h"
#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "../../Core/System.h"
#include "../../Core/SystemInfo.h"
#include "../IGame.h"
#include "../IGameServer.h"
#include "../Objects/IObjectTemplate.h"
#include "../Objects/IPlayer.h"
#include "../../IO/Network/NetworkManager.h"
#include "../../Scene/Object/ObjectManager.h"
#include "../../Scene/Object/PlayerManager.h"
#if !defined(_MSC_VER) || defined(BF2_NATIVE_X87)
#include "../../Platform/X87Compat.h"  
#endif
#include <algorithm>
#include <numeric>
#include <sstream>

namespace dice { namespace hfe {
extern BF2Engine* bf2Engine;

namespace io {
extern IFileManager* fileManager;

inline File::File(const std::string& name, FileMode mode, FileAccess access, unsigned int flags)
/* RECON: unverified */ {
    *reinterpret_cast<IStream**>(this) = fileManager->open(name, mode, access, flags);
}

inline File::~File()
/* RECON: unverified */ {
    // the stream pointer is the only member, at offset 0
    IStream*& stream = *reinterpret_cast<IStream**>(this);
    if (stream)
        stream->release();
}
}

// io::File holds only its stream pointer, at offset 0.
static inline io::IStream* logStream(io::File& file)
/* RECON: unverified */ {
    return *reinterpret_cast<io::IStream**>(&file);
}

// Collects formatted text and writes it to the stream at the end of its scope.
struct LogWriter
{
    explicit LogWriter(io::IStream* stream) : stream(stream) /* RECON: unverified */ {}

    ~LogWriter()
    /* RECON: unverified */ {
        if (stream) {
            const std::string value = text.str();
            stream->write(value.c_str(), static_cast<unsigned int>(value.length()));
        }
    }

    io::IStream* stream;
    std::ostringstream text;
};

 
HealthMonitor::HealthMonitor()
    : m_log("@ROOT@/health_log.txt", static_cast<io::FileMode>(0), io::FILEACCESS_2, 0),
      m_frames(0), m_droppedFrames(0), m_overshotFrames(0),
      m_fps("fps", 128), m_players("players", 128), m_ghosts("ghosts", 128),
      m_soldiers("soldiers", 128), m_alive("alive", 128), m_objects("objects", 128),
      m_netwobj("netwobj", 128), m_dframe("dframe", 128), m_oframe("oframe", 128)
{
    if (!logStream(m_log)) {
        Debug(DebugTypeError, "Game/Main/HealthMonitor.cpp", 70, "").getStream()
            << "failed to create health monitor log";
    } else {
        LogWriter writer(logStream(m_log));
        writer.text << "# Health log generated at " << systemInfo()->getDateTimeString() << std::endl;
    }
}

 
HealthMonitor::~HealthMonitor()
{
}

 
void HealthMonitor::sampleFrame()
{
    if (!logStream(m_log) || !game)
        return;
    IGameServer* server = static_cast<IGameServer*>(game->queryInterface(IID_IGameServer));
    if (!server)
        return;

#if !defined(_MSC_VER)
     
    m_fps.sample(((float)(float(1.0L) / bf2Engine->frameTime)));
#else
    m_fps.sample(static_cast<float>(1.0L / bf2Engine->frameTime));
#endif
    m_players.sample(server->getNumberOfConnectedClients());
    m_ghosts.sample(server->getTotalActiveGhosts());

    int soldiers = 0;
    int alive = 0;
    const std::list<world::IPlayer*> players = world::playerManager->getPlayers();
    for (std::list<world::IPlayer*>::const_iterator it = players.begin(); it != players.end(); ++it) {
        world::IPlayer* player = *it;
        if (player->getVehicle()) {
            if (player->getVehicle()->getTemplate()->getClassID() == world::CID_SoldierTemplate)
                ++soldiers;
            if (player->getIsAlive())
                ++alive;
        }
    }
    m_soldiers.sample(soldiers);
    m_alive.sample(alive);

    if (++m_frames == 128) {
        flushAndClear();
        logStream(m_log)->flushWrite();
        m_frames = 0;
    }
    const int objects = static_cast<int>(world::objectManager->getAllRegisteredObjects().size());
    m_objects.sample(objects);
    m_netwobj.sample(static_cast<int>(io::networkManager->getObjectMap().size()));
    const int overshot = server->getNumOvershotFrames();
    const int dropped = server->getNumDroppedFrames();
    m_oframe.sample(overshot - m_overshotFrames);
    m_dframe.sample(dropped - m_droppedFrames);
    m_overshotFrames = overshot;
    m_droppedFrames = dropped;
}

 
void HealthMonitor::flushAndClear()
/* RECON: different 33:52320 */ {
    io::IStream* stream = logStream(m_log);
    std::ostringstream text;
    text << static_cast<unsigned int>(WorldPref::getTickCount()) << " - ";
    text << m_fps << " " << m_players << " " << m_ghosts << " " << m_soldiers << " "
         << m_alive << " " << m_objects << " " << m_netwobj << " " << m_dframe << " "
         << m_oframe << std::endl;

    m_fps.clear();
    m_players.clear();
    m_ghosts.clear();
    m_soldiers.clear();
    m_alive.clear();
    m_objects.clear();
    m_netwobj.clear();
    m_oframe.clear();
    m_dframe.clear();
    if (stream) {
        const std::string value = text.str();
        stream->write(value.c_str(), static_cast<unsigned int>(value.length()));
    }
}

 
 
template<class T>
static inline const T& minSample(const running_average<T>& average)
/* RECON: unverified */ {
    return *std::min_element(average.samples.begin(), average.samples.begin() + average.count);
}

template<class T>
static inline const T& maxSample(const running_average<T>& average)
/* RECON: unverified */ {
    return *std::max_element(average.samples.begin(), average.samples.begin() + average.count);
}

template<class T> std::ostream& operator<<(std::ostream& out, const running_average<T>& average)
{
    const T sum = std::accumulate(average.samples.begin(), average.samples.begin() + average.count, T());
    const double mean = static_cast<double>(sum) / average.count;
    out << average.name << ": " << mean << " [l:"
        << minSample(average)
        << "/h:" << maxSample(average)
        << "]";
    return out;
}
} }
