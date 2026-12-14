#include "fmod.hpp"

extern "C" {

FMOD_RESULT F_API FMOD_System_Create(FMOD_SYSTEM **system)
{
    if (system) *system = nullptr;
    return FMOD_ERR_OUTPUT_INIT;
}

FMOD_RESULT F_API FMOD_Memory_GetStats(int *currentalloced, int *maxalloced, FMOD_BOOL blocking)
{
    (void)blocking;
    if (currentalloced) *currentalloced = 0;
    if (maxalloced) *maxalloced = 0;
    return FMOD_OK;
}

FMOD_RESULT F_API FMOD_Channel_GetUserData(FMOD_CHANNEL *channel, void **userdata)
{
    (void)channel;
    if (userdata) *userdata = nullptr;
    return FMOD_OK;
}

} // extern "C"

namespace FMOD {

FMOD_RESULT F_API System::release() { return FMOD_OK; }
FMOD_RESULT F_API System::getNumDrivers(int *numdrivers) { if (numdrivers) *numdrivers = 0; return FMOD_OK; }
FMOD_RESULT F_API System::getDriverInfo(int id, char *name, int namelen, FMOD_GUID *guid, int *systemrate, FMOD_SPEAKERMODE *speakermode, int *speakermodechannels)
{
    (void)id; (void)guid;
    if (name && namelen > 0) name[0] = '\0';
    if (systemrate) *systemrate = 48000;
    if (speakermode) *speakermode = FMOD_SPEAKERMODE_STEREO;
    if (speakermodechannels) *speakermodechannels = 2;
    return FMOD_OK;
}
FMOD_RESULT F_API System::setDriver(int driver) { (void)driver; return FMOD_OK; }
FMOD_RESULT F_API System::getDriver(int *driver) { if (driver) *driver = 0; return FMOD_OK; }
FMOD_RESULT F_API System::setSoftwareFormat(int samplerate, FMOD_SPEAKERMODE speakermode, int numrawspeakers) { (void)samplerate; (void)speakermode; (void)numrawspeakers; return FMOD_OK; }
FMOD_RESULT F_API System::getSoftwareFormat(int *samplerate, FMOD_SPEAKERMODE *speakermode, int *numrawspeakers)
{
    if (samplerate) *samplerate = 48000;
    if (speakermode) *speakermode = FMOD_SPEAKERMODE_STEREO;
    if (numrawspeakers) *numrawspeakers = 2;
    return FMOD_OK;
}
FMOD_RESULT F_API System::init(int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata) { (void)maxchannels; (void)flags; (void)extradriverdata; return FMOD_ERR_OUTPUT_INIT; }
FMOD_RESULT F_API System::update() { return FMOD_OK; }
FMOD_RESULT F_API System::set3DSettings(float dopplerscale, float distancefactor, float rolloffscale) { (void)dopplerscale; (void)distancefactor; (void)rolloffscale; return FMOD_OK; }
FMOD_RESULT F_API System::set3DListenerAttributes(int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up) { (void)listener; (void)pos; (void)vel; (void)forward; (void)up; return FMOD_OK; }
FMOD_RESULT F_API System::setReverbProperties(int instance, const FMOD_REVERB_PROPERTIES *prop) { (void)instance; (void)prop; return FMOD_OK; }
FMOD_RESULT F_API System::createSound(const char *name_or_data, FMOD_MODE mode, FMOD_CREATESOUNDEXINFO *exinfo, Sound **sound) { (void)name_or_data; (void)mode; (void)exinfo; if (sound) *sound = nullptr; return FMOD_ERR_UNINITIALIZED; }
FMOD_RESULT F_API System::createStream(const char *name_or_data, FMOD_MODE mode, FMOD_CREATESOUNDEXINFO *exinfo, Sound **sound) { (void)name_or_data; (void)mode; (void)exinfo; if (sound) *sound = nullptr; return FMOD_ERR_UNINITIALIZED; }
FMOD_RESULT F_API System::createDSP(const FMOD_DSP_DESCRIPTION *description, DSP **dsp) { (void)description; if (dsp) *dsp = nullptr; return FMOD_ERR_UNINITIALIZED; }
FMOD_RESULT F_API System::createChannelGroup(const char *name, ChannelGroup **channelgroup) { (void)name; if (channelgroup) *channelgroup = nullptr; return FMOD_ERR_UNINITIALIZED; }
FMOD_RESULT F_API System::playSound(Sound *sound, ChannelGroup *channelgroup, bool paused, Channel **channel) { (void)sound; (void)channelgroup; (void)paused; if (channel) *channel = nullptr; return FMOD_ERR_UNINITIALIZED; }
FMOD_RESULT F_API System::getMasterChannelGroup(ChannelGroup **channelgroup) { if (channelgroup) *channelgroup = nullptr; return FMOD_ERR_UNINITIALIZED; }
FMOD_RESULT F_API System::getVersion(unsigned int *version) { if (version) *version = FMOD_VERSION; return FMOD_OK; }
FMOD_RESULT F_API System::getChannelsPlaying(int *channels) { if (channels) *channels = 0; return FMOD_OK; }
FMOD_RESULT F_API System::getCPUUsage(float *dsp, float *stream, float *geometry, float *update, float *total) { if (dsp) *dsp = 0; if (stream) *stream = 0; if (geometry) *geometry = 0; if (update) *update = 0; if (total) *total = 0; return FMOD_OK; }

FMOD_RESULT F_API Sound::release() { return FMOD_OK; }
FMOD_RESULT F_API Sound::getDefaults(float *frequency, int *priority) { if (frequency) *frequency = 48000.0f; if (priority) *priority = 128; return FMOD_OK; }
FMOD_RESULT F_API Sound::getLength(unsigned int *length, FMOD_TIMEUNIT lengthtype) { (void)lengthtype; if (length) *length = 0; return FMOD_OK; }

FMOD_RESULT F_API ChannelControl::getSystemObject(System **system) { if (system) *system = nullptr; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::stop() { return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::setPaused(bool paused) { (void)paused; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::getPaused(bool *paused) { if (paused) *paused = false; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::setVolume(float volume) { (void)volume; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::getVolume(float *volume) { if (volume) *volume = 1.0f; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::setMute(bool mute) { (void)mute; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::getMute(bool *mute) { if (mute) *mute = false; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::isPlaying(bool *isplaying) { if (isplaying) *isplaying = false; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::setMode(FMOD_MODE mode) { (void)mode; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::getMode(FMOD_MODE *mode) { if (mode) *mode = 0; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::setCallback(FMOD_CHANNELCONTROL_CALLBACK callback) { (void)callback; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::set3DAttributes(const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *alt_pan_pos) { (void)pos; (void)vel; (void)alt_pan_pos; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::set3DMinMaxDistance(float mindistance, float maxdistance) { (void)mindistance; (void)maxdistance; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::addDSP(int index, DSP *dsp) { (void)index; (void)dsp; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::setUserData(void *userdata) { (void)userdata; return FMOD_OK; }
FMOD_RESULT F_API ChannelControl::getUserData(void **userdata) { if (userdata) *userdata = nullptr; return FMOD_OK; }

FMOD_RESULT F_API Channel::setFrequency(float frequency) { (void)frequency; return FMOD_OK; }
FMOD_RESULT F_API Channel::setPriority(int priority) { (void)priority; return FMOD_OK; }
FMOD_RESULT F_API Channel::setPosition(unsigned int position, FMOD_TIMEUNIT postype) { (void)position; (void)postype; return FMOD_OK; }
FMOD_RESULT F_API Channel::getPosition(unsigned int *position, FMOD_TIMEUNIT postype) { (void)postype; if (position) *position = 0; return FMOD_OK; }
FMOD_RESULT F_API Channel::setChannelGroup(ChannelGroup *channelgroup) { (void)channelgroup; return FMOD_OK; }
FMOD_RESULT F_API Channel::setLoopCount(int loopcount) { (void)loopcount; return FMOD_OK; }

FMOD_RESULT F_API DSP::release() { return FMOD_OK; }
FMOD_RESULT F_API DSP::setBypass(bool bypass) { (void)bypass; return FMOD_OK; }

} // namespace FMOD
