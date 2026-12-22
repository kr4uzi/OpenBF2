/* RECON: partial 33:4124 */ #line 1 "Sound/SoundObjectTemplate.cpp"
 

#include "SoundObjectTemplate.h"
#include "BfSound.h"
#include "../Platform/X87Compat.h"

#include <cmath>
#include <sstream>
#include <vector>

#include "../Core/Ids.h"
#include "../Core/StringUtil.h"
#include "../IO/Stream/IStream.h"
#include "../Math/Mat4.h"
#include "../Math/Vec3.h"

namespace dice {
namespace hfe {

 
struct SoundEnvelopeHeader
{
    float attack;
    float sustain;
    float release;
    float scale;
    bool loop;
    unsigned int pointCount;
};

struct SoundEnvelopePoint
{
    float time;
    float value;
    float tangent;
};

std::istream& operator>>(std::istream& stream, SoundEnvelopeHeader& value)
/* RECON: different 33:29425 */ {
    char separator;
    stream >> value.attack >> separator
           >> value.sustain >> separator
           >> value.release >> separator
           >> value.scale >> separator
           >> value.loop >> separator
           >> value.pointCount >> separator;
    return stream;
}

std::ostream& operator<<(std::ostream& stream, const SoundEnvelopeHeader& value)
{
    stream << value.attack;
    stream << '/';
    stream << value.sustain;
    stream << '/';
    stream << value.release;
    stream << '/';
    stream << value.scale;
    stream << '/';
    stream << value.loop;
    stream << '/';
    stream << value.pointCount;
    stream << '/';
    return stream;
}

std::istream& operator>>(std::istream& stream, SoundEnvelopePoint& value)
/* RECON: different 33:34106 */ {
    char separator;
    stream >> value.time >> separator
           >> value.value >> separator
           >> value.tangent >> separator;
    return stream;
}

std::ostream& operator<<(std::ostream& stream, const SoundEnvelopePoint& value)
/* RECON: different 33:33467 */ {
    stream << value.time << '/' << value.value << '/' << value.tangent << '/';
    return stream;
}


 
 
 
 
 
 

 
SoundObjectTemplate::SoundObjectTemplate()
/* RECON: different 33:13100 33:22256 */ {
    m_refCount = 1;                              
    m_impl = 0;
    m_isAmbientAnimSound = 0;                    

    ISoundEngine* engine = g_bfSound->engine();  
    m_impl = engine->createTemplate();           

    m_volume             = m_impl->getVolume();              
    m_pitch              = m_impl->getPitch();               
    m_minDistance        = m_impl->getMinDistance();         
    m_halfVolumeDistance = m_impl->getHalfVolumeDistance();  
    m_reverbLevel        = m_impl->getReverbLevel();         
    m_soundRadius        = m_impl->getRadius();              

    m_volumeMultiplier             = 1.0f;
    m_pitchMultiplier              = 1.0f;
    m_minDistanceMultiplier        = 1.0f;
    m_halfVolumeDistanceMultiplier = 1.0f;
    m_reverbLevelMultiplier        = 1.0f;
    m_soundRadiusMultiplier        = 1.0f;

    updateFlags(0x2000, 0);
}


 
 
SoundObjectTemplate::~SoundObjectTemplate()
/* RECON: different 33:17087 33:37259 33:42569 */ {
    if (m_impl)
        m_impl->release();
}


 
 
 

void SoundObjectTemplate::addRef()  { ++m_refCount; }
int  SoundObjectTemplate::getRef()  { return m_refCount; }

int SoundObjectTemplate::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0)
        delete this;                              
    return r;
}

void* SoundObjectTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:50487 */ {
    SoundObjectTemplate* self = const_cast<SoundObjectTemplate*>(this);
    if (iid == IID_IBase || iid == world::IID_IObjectTemplate)
        return static_cast<world::IObjectTemplate*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    if (iid == 9986002u)                          
        return static_cast<ISoundObjectTemplate*>(self);
    return 0;
}

unsigned int SoundObjectTemplate::getClassID() const { return 9986001u; }    


 
 

static bool endsWithIgnoreCase(const std::string& name, const std::string& suffix)
/* RECON: unverified */ {
     
    if (name.length() <= suffix.length())
        return false;
    return compareIgnoreCase(name.c_str() + (name.length() - suffix.length()),
                             suffix.c_str()) == 0;
}

void SoundObjectTemplate::templateInitialize()
/* RECON: different 33:17682 */ {
    ISoundEngine* engine = g_bfSound->engine();
    if (engine->getQualityLevel() != 2)
        return;

    static const std::string suffixes[2] = { "_Reload3P", "_Deploy3P" };
    const std::string& name = getName();
    for (int i = 0; i < 2; ++i)
    {
        if (endsWithIgnoreCase(name, suffixes[i]))
        {
            m_isAmbientAnimSound = 1;
            break;
        }
    }

    static const std::string fire1pSuffix = "_Fire1P_Outdoor";
    if (endsWithIgnoreCase(name, fire1pSuffix))
        m_impl->setFlags(m_impl->getFlags() | 2);
}

 
bool SoundObjectTemplate::writeBinary(io::IStream*) const /* RECON: different 33:60291 */ { return false; }
bool SoundObjectTemplate::readBinary(io::IStream*)        /* RECON: different 33:55737 */ { return false; }

 
void* SoundObjectTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:40697 */ {
    if (classId == 9986001u || classId == world::CID_ObjectTemplate)
        return this;
    return 0;
}

 
world::IObject* SoundObjectTemplate::createObject() const
{
    const_cast<SoundObjectTemplate*>(this)->setIsUsed();
    return 0;
}

void SoundObjectTemplate::preCache() const
{
    const_cast<SoundObjectTemplate*>(this)->setIsUsed();
}


 
 

namespace {

bool soundVecIsZero(const Vec3& value)
/* RECON: unverified */ {
    return std::fabs(value.x) <= 0.00000011920929f
        && std::fabs(value.y) <= 0.00000011920929f
        && std::fabs(value.z) <= 0.00000011920929f;
}

void writeSoundVec(std::ostream& stream, const Vec3& value)
/* RECON: unverified */ {
    stream << value.x << '/' << value.y << '/' << value.z;
}

}  

bool SoundObjectTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:51538 */ {
    if (!m_impl)
        return false;

    if (!world::ObjectTemplate::makeScript(stream))
        return false;

    const char* const firstFilename = impl()->getFilename();
    if (firstFilename && *impl()->getFilename() == '\0')
        return true;

    std::ostringstream script;
    const std::string prefix("ObjectTemplate");

    if (getLowSamples() >= 0)
        script << prefix << ".lowSamples " << getLowSamples() << std::endl;
    if (getMediumSamples() >= 0)
        script << prefix << ".mediumSamples " << getMediumSamples() << std::endl;

    script << prefix << ".soundFilename \"" << getFilename() << "\"" << std::endl;
    script << prefix << ".loopCount " << impl()->getLoopCount() << std::endl;
    script << prefix << ".is3dSound " << impl()->getIs3dSound() << std::endl;
    script << prefix << ".stopType " << impl()->getStopType() << std::endl;
    script << prefix << ".volume " << impl()->getVolume() << std::endl;
    script << prefix << ".pitch " << impl()->getPitch() << std::endl;

    if (!impl()->getIs3dSound())
        script << prefix << ".pan " << impl()->getPan() << std::endl;

    script << prefix << ".reverbLevel " << impl()->getReverbLevel() << std::endl;

    if (impl()->getPitchEnvelope(0, 0, 0, 0, 0, 0))
        script << prefix << ".pitchEnvelope " << getPitchEnvelope() << std::endl;
    if (impl()->getVolumeEnvelope(0, 0, 0, 0, 0, 0))
        script << prefix << ".volumeEnvelope " << getVolumeEnvelope() << std::endl;

    const Vec3& position = impl()->getPosition();
    if (!soundVecIsZero(position))
    {
        script << prefix << ".position ";
        writeSoundVec(script, impl()->getPosition());
        script << std::endl;
    }

    if (impl()->getMinDistance() != 1.0f)
        script << prefix << ".minDistance " << impl()->getMinDistance() << std::endl;

    if (impl()->getIs3dSound())
    {
        script << prefix << ".halfVolumeDistance "
               << impl()->getHalfVolumeDistance() << std::endl;

        if (impl()->getConeInnerAngle() < 360.0f)
        {
            const Vec3& direction = impl()->getDirection();
            if (!soundVecIsZero(direction))
            {
                script << prefix << ".coneDirection ";
                writeSoundVec(script, impl()->getDirection());
                script << std::endl;
            }

            script << prefix << ".coneInnerAngle "
                   << impl()->getConeInnerAngle() << std::endl;

            if (impl()->getConeOuterAngle() != 360.0f)
                script << prefix << ".coneOuterAngle "
                       << impl()->getConeOuterAngle() << std::endl;

            if (impl()->getConeOuterVolume() != 1.0f)
                script << prefix << ".coneOuterVolume "
                       << impl()->getConeOuterVolume() << std::endl;
        }
    }

    if (impl()->getRadius() > 0.0f)
        script << prefix << ".soundRadius " << impl()->getRadius() << std::endl;

    if (impl()->getGlobalEffectLevel() != 1.0f)
        script << prefix << ".globalEffectLevel "
               << impl()->getGlobalEffectLevel() << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}


 
 
 
 
 
 

void SoundObjectTemplate::setIsUsed()
{
    if (m_isAmbientAnimSound)
        return;
    if (m_impl)
        m_impl->setIsUsed();
    updateFlags(0x20, 0);
}

 
void SoundObjectTemplate::setFilename(const std::string& filenames)
{
    setTemplateFilenames(m_impl, filenames);
}

 
 
 
std::string SoundObjectTemplate::getFilename() const
/* RECON: different 33:22703 */ {
    std::ostringstream value;
    int count = 0;
    const char** const filenames = m_impl->getFilenames(&count);
    for (int index = 0; index < count; ++index)
    {
        if (filenames[index])
            value << filenames[index];
        if (index != count - 1)
            value << ',';
    }
    return value.str();
}

 
 
 
void SoundObjectTemplate::setVolumeEnvelope(const std::string& text)
/* RECON: different 33:62808 */ {
    std::istringstream input(text);
    SoundEnvelopeHeader header = {};
    input >> header;

    if (header.pointCount)
    {
        std::vector<SoundEnvelopePoint> points(header.pointCount);
        for (unsigned int index = 0; index < points.size(); ++index)
            input >> points[index];

        if (!input.fail())
        {
            m_impl->setVolumeEnvelope(header.attack, header.sustain, header.release, header.scale,
                                      header.loop, header.pointCount, &points[0]);
        }
        return;
    }

    m_impl->setVolumeEnvelope(header.attack, header.sustain, header.release, header.scale,
                              header.loop, 0, 0);
}

std::string SoundObjectTemplate::getVolumeEnvelope() const
/* RECON: different 33:67996 */ {
    SoundEnvelopeHeader header;
    const SoundEnvelopePoint* const points = m_impl->getVolumeEnvelope(
        &header.attack, &header.sustain, &header.release, &header.scale,
        &header.loop, &header.pointCount);

    if (points)
    {
        std::ostringstream text;
        text << header;
        for (unsigned int index = 0; index < header.pointCount; ++index)
            text << points[index];
        return text.str();
    }
    return "0/1/0/1/0/0/";
}

void SoundObjectTemplate::setPitchEnvelope(const std::string& text)
/* RECON: different 33:20860 */ {
    std::istringstream input(text);
    SoundEnvelopeHeader header = {};
    input >> header;

    if (header.pointCount)
    {
        std::vector<SoundEnvelopePoint> points(header.pointCount);
        for (unsigned int index = 0; index < points.size(); ++index)
            input >> points[index];

        if (!input.fail())
        {
            m_impl->setPitchEnvelope(header.attack, header.sustain, header.release, header.scale,
                                     header.loop, header.pointCount, &points[0]);
        }
        return;
    }

    m_impl->setPitchEnvelope(header.attack, header.sustain, header.release, header.scale,
                             header.loop, 0, 0);
}

std::string SoundObjectTemplate::getPitchEnvelope() const
/* RECON: different 33:47207 */ {
    SoundEnvelopeHeader header;
    const SoundEnvelopePoint* const points = m_impl->getPitchEnvelope(
        &header.attack, &header.sustain, &header.release, &header.scale,
        &header.loop, &header.pointCount);

    if (points)
    {
        std::ostringstream text;
        text << header;
        for (unsigned int index = 0; index < header.pointCount; ++index)
            text << points[index];
        return text.str();
    }
    return "0/1/0.1/3.0/0/0/";
}

void SoundObjectTemplate::setLoopCount(int count) { m_impl->setLoopCount(count); }   
int  SoundObjectTemplate::getLoopCount() const    { return m_impl->getLoopCount(); }

void SoundObjectTemplate::setVolume(float v)
{
    m_volume = v;
    m_impl->setVolume(v * m_volumeMultiplier);
}
float SoundObjectTemplate::getVolume() const { return m_volume; }

void SoundObjectTemplate::setPitch(float v)
{
    m_pitch = v;
    m_impl->setPitch(v * m_pitchMultiplier);
}
float SoundObjectTemplate::getPitch() const { return m_pitch; }

void SoundObjectTemplate::setMinDistance(float v)
{
    m_minDistance = v;
    m_impl->setMinDistance(v * m_minDistanceMultiplier);
}
float SoundObjectTemplate::getMinDistance() const { return m_minDistance; }

 
 
void SoundObjectTemplate::setHalfVolumeDistance(float v)
/* RECON: different 33:12053 */ {
    m_halfVolumeDistance = v;
#if DEDICATED && !defined(_MSC_VER)
     
    __typeof__((v)) forwarded = (v);
    if (std::fabs(v) <= 0.00000011920929f)
    {
        const __typeof__((getMinDistance())) minimum = (getMinDistance());
        forwarded = ((((minimum)+(minimum)))*((m_minDistanceMultiplier)));
    }
    m_impl->setHalfVolumeDistance(((float)(((forwarded)*((m_halfVolumeDistanceMultiplier))))));
#else
    float forwarded = v;
    float av = v < 0.0f ? -v : v;                 
    if (av <= 0.00000011920929f)                  
    {
         
        const float minimum = getMinDistance();
         
#if !DEDICATED || defined(_WIN32)
        forwarded = (minimum * m_minDistanceMultiplier) * 2.0f;
#else
        forwarded = (minimum + minimum) * m_minDistanceMultiplier;
#endif
    }
    m_impl->setHalfVolumeDistance(forwarded * m_halfVolumeDistanceMultiplier);
#endif
}
float SoundObjectTemplate::getHalfVolumeDistance() const { return m_halfVolumeDistance; }

void SoundObjectTemplate::setReverbLevel(float v)
{
    m_reverbLevel = v;
    m_impl->setReverbLevel(v * m_reverbLevelMultiplier);
}
float SoundObjectTemplate::getReverbLevel() const { return m_reverbLevel; }

void SoundObjectTemplate::setSoundRadius(float v)
{
    m_soundRadius = v;
    m_impl->setRadius(v * m_soundRadiusMultiplier);
}
float SoundObjectTemplate::getSoundRadius() const { return m_soundRadius; }

 
void SoundObjectTemplate::setLowSamples(int n)    { m_impl->setMaxSamples(SoundQuality(2), n); }
int  SoundObjectTemplate::getLowSamples() const   { return m_impl->getMaxSamples(SoundQuality(2)); }
void SoundObjectTemplate::setMediumSamples(int n) { m_impl->setMaxSamples(SoundQuality(1), n); }
int  SoundObjectTemplate::getMediumSamples() const{ return m_impl->getMaxSamples(SoundQuality(1)); }

 
 
void SoundObjectTemplate::setRelativeTransformation(const Mat4* m)
/* RECON: different 33:55882 */ {
    if (!m)
        return;
    m_impl->setPosition(*reinterpret_cast<const Vec3*>(&m->m[12]));
    m_impl->setDirection(*reinterpret_cast<const Vec3*>(&m->m[8]));
}

ISoundTemplate* SoundObjectTemplate::impl() const { return m_impl; }         

 
void SoundObjectTemplate::tweak(float volume, float pitch, float minDistance,
                                float halfVolumeDistance, float reverbLevel, float soundRadius)
{
    m_volumeMultiplier             = volume;
    m_pitchMultiplier              = pitch;
    m_minDistanceMultiplier        = minDistance;
    m_halfVolumeDistanceMultiplier = halfVolumeDistance;
    m_reverbLevelMultiplier        = reverbLevel;
    m_soundRadiusMultiplier        = soundRadius;
    setVolume(m_volume);
    setPitch(m_pitch);
    setMinDistance(m_minDistance);
    setHalfVolumeDistance(m_halfVolumeDistance);
    setReverbLevel(m_reverbLevel);
    setSoundRadius(m_soundRadius);
}


 
 

void parseTemplateFilenames(std::vector<const char*>* out, std::string* scratch,
                            const std::string& filenames)
/* RECON: different 33:62903 */ {
    out->clear();                                 
    scratch->assign(filenames);

    std::string::size_type pos = 0;
    for (;;)
    {
        const std::string::size_type comma = scratch->find(',', pos);
        out->push_back(scratch->data() + pos);    
        if (comma == std::string::npos)
            break;
        (*scratch)[comma] = '\0';                 
        pos = comma + 1;
        if (pos == scratch->length())             
            break;                                
    }
}

void setTemplateFilenames(ISoundTemplate* impl, const std::string& filenames)
/* RECON: different 33:33270 */ {
    if (!impl)
        return;
    static std::string s_scratch;
     
    std::vector<const char*> pieces;
    parseTemplateFilenames(&pieces, &s_scratch, filenames);
    impl->setFilenames(pieces.empty() ? 0 : &pieces[0], int(pieces.size()));
}

}  
}  
/* RECON: missing 33:10754 _ZNSt6vectorIN4dice3hfe18SoundEnvelopePointESaIS2_EE5eraseEN9__gnu_cxx17__normal_iteratorIPS2_S4_EES8_ */
/* RECON: missing 33:15051 _ZNSt6vectorIN4dice3hfe18SoundEnvelopePointESaIS2_EE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPS2_S4_EEjRKS2_ */
/* RECON: missing 33:15765 _ZSt24__uninitialized_copy_auxIPN4dice3hfe18SoundEnvelopePointES3_ET0_T_S5_S4_12__false_type */
/* RECON: missing 33:24753 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe18SoundEnvelopePointESt6vectorIS4_SaIS4_EEEES5_ET0_T_SB_SA_12__false_type */
/* RECON: missing 33:36532 _ZSt26__uninitialized_fill_n_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe18SoundEnvelopePointESt6vectorIS4_SaIS4_EEEEjS4_ET_SA_T0_RKT1_12__false_type */
/* RECON: missing 33:40667 _ZSt24__uninitialized_copy_auxIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe18SoundEnvelopePointESt6vectorIS4_SaIS4_EEEES9_ET0_T_SB_SA_12__false_type */
/* RECON: missing 33:60100 _ZSt4fillIN9__gnu_cxx17__normal_iteratorIPN4dice3hfe18SoundEnvelopePointESt6vectorIS4_SaIS4_EEEES4_EvT_SA_RKT0_ */
