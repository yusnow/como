//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

// What the capabilities of the device do. Nothing here reaches a piece of
// hardware: what is here is the shape a device has, which is what an agent
// that has only just found the device has to make its way through - a state
// the order of the calls decides, values with an end on both sides, names
// that are only names of something, and objects that are handed out and
// then asked about on their own.

#include "DeviceCapabilityImpl.h"

#include <cstdio>
#include <ctime>

namespace como {
namespace test {
namespace device {

static Long NowMs()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (Long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/**
 * The array this capability answers with, made the size it is needed at and
 * given the old one back first.
 *
 * An argument declared [out, callee] is one whose memory belongs to the side
 * that answers, so the object keeps one array and fills it again every time
 * it is asked: making a new one for every question leaves each caller's array
 * standing with nobody ever to give it back, which is what a device doing
 * this thousands of times would show as a device that slowly fills up.
 */
template <typename T>
static Array<T>* RefillArray(
    /* [in, out] */ Array<T>*& held,
    /* [in] */ Integer size)
{
    if (nullptr != held) {
        delete held;
        held = nullptr;
    }
    held = new Array<T>(size);
    return held;
}

//------------------------------------------------------------ CDeviceInfo --

static const char* CAPABILITY_NAMES[] = {
    "device.info", "power", "storage", "audio",
    "display", "sensor", "network", "notification"
};

CDeviceInfo::CDeviceInfo()
    : mTexts(nullptr)
{}

CDeviceInfo::~CDeviceInfo()
{
    if (nullptr != mTexts) {
        delete mTexts;
        mTexts = nullptr;
    }
}

COMO_INTERFACE_IMPL_1(CDeviceInfo, Object, IDeviceInfo);

COMO_OBJECT_IMPL(CDeviceInfo);

ECode CDeviceInfo::GetModel(
    /* [out] */ String& model)
{
    model = String("ComoHome Hub 2");
    return NOERROR;
}

ECode CDeviceInfo::GetSerialNumber(
    /* [out] */ String& serial)
{
    serial = String("CH2-2026-000417");
    return NOERROR;
}

ECode CDeviceInfo::GetFirmwareVersion(
    /* [out] */ String& firmwareVersion)
{
    firmwareVersion = String("2.4.1-release");
    return NOERROR;
}

ECode CDeviceInfo::GetUptimeMs(
    /* [out] */ Long& uptimeMs)
{
    static const Long bootedAt = NowMs();
    uptimeMs = NowMs() - bootedAt;
    return NOERROR;
}

ECode CDeviceInfo::GetBootCount(
    /* [out] */ Integer& count)
{
    count = 1;
    return NOERROR;
}

ECode CDeviceInfo::GetCapabilityNames(
    /* [out, callee] */ Array<String>** names)
{
    if (nullptr == names) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer n = (Integer)(sizeof(CAPABILITY_NAMES) / sizeof(CAPABILITY_NAMES[0]));
    Array<String>* made = RefillArray(mTexts, n);
    if (made->IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < n; i++) {
        (*made)[i] = String(CAPABILITY_NAMES[i]);
    }
    *names = made;
    return NOERROR;
}

//---------------------------------------------------------- CPowerManager --

CPowerManager::CPowerManager()
    : mBatteryLevel(78)
    , mCharging(false)
    , mPowerSaveMode(false)
    , mReboots(0)
{}

CPowerManager::~CPowerManager()
{}

COMO_INTERFACE_IMPL_1(CPowerManager, Object, IPowerManager);

COMO_OBJECT_IMPL(CPowerManager);

ECode CPowerManager::GetBatteryLevel(
    /* [out] */ Integer& percent)
{
    percent = mBatteryLevel;
    return NOERROR;
}

ECode CPowerManager::IsCharging(
    /* [out] */ Boolean& charging)
{
    charging = mCharging;
    return NOERROR;
}

ECode CPowerManager::SetPowerSaveMode(
    /* [in] */ Boolean on)
{
    mPowerSaveMode = on;
    return NOERROR;
}

ECode CPowerManager::GetPowerSaveMode(
    /* [out] */ Boolean& on)
{
    on = mPowerSaveMode;
    return NOERROR;
}

ECode CPowerManager::RequestReboot(
    /* [in] */ const String& reason,
    /* [out] */ Boolean& accepted)
{
    Integer len = 0;
    len = reason.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mReboots++;
    accepted = true;
    return NOERROR;
}

//-------------------------------------------------------- CStorageManager --

struct StoredFile
{
    const char* path;
    Long        size;
};

static const StoredFile FILES[] = {
    { "/music/a.mp3",        4 * 1024 * 1024 },
    { "/music/b.flac",      31 * 1024 * 1024 },
    { "/photos/p1.jpg",      2 * 1024 * 1024 },
    { "/photos/p2.jpg",      3 * 1024 * 1024 },
    { "/video/clip.mp4",   120 * 1024 * 1024 },
    { "/logs/system.log",    1 * 1024 * 1024 }
};

static const Integer FILE_NUMBER = (Integer)(sizeof(FILES) / sizeof(FILES[0]));
static const Long TOTAL_BYTES = 64LL * 1024 * 1024 * 1024;

static Integer IndexOfFile(
    /* [in] */ const String& path,
    /* [in] */ Boolean* present)
{
    Integer found = -1;
    for (Integer i = 0; i < FILE_NUMBER; i++) {
        if (path.Equals(FILES[i].path)) {
            found = i;
            break;
        }
    }

    // A file that has been taken away is one that is not there any more.
    if ((nullptr != present) && (found >= 0)) {
        *present = true;
    }
    return found;
}

CStorageManager::CStorageManager()
    : mTexts(nullptr)
{}

CStorageManager::~CStorageManager()
{
    if (nullptr != mTexts) {
        delete mTexts;
        mTexts = nullptr;
    }
}

COMO_INTERFACE_IMPL_1(CStorageManager, Object, IStorageManager);

COMO_OBJECT_IMPL(CStorageManager);

static Boolean gDeleted[sizeof(FILES) / sizeof(FILES[0])] = { false };

ECode CStorageManager::GetTotalBytes(
    /* [out] */ Long& bytes)
{
    bytes = TOTAL_BYTES;
    return NOERROR;
}

ECode CStorageManager::GetFreeBytes(
    /* [out] */ Long& bytes)
{
    Long used = 0;
    for (Integer i = 0; i < FILE_NUMBER; i++) {
        if (! gDeleted[i]) {
            used += FILES[i].size;
        }
    }
    bytes = TOTAL_BYTES - used;
    return NOERROR;
}

ECode CStorageManager::ListFiles(
    /* [in] */ const String& directory,
    /* [out, callee] */ Array<String>** names)
{
    if (nullptr == names) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer dirLen = 0;
    dirLen = directory.GetLength();
    String prefix = directory;
    if ((dirLen > 0) && !directory.Equals("/")) {
        char last = directory[dirLen - 1];
        if ('/' != last) {
            char withSlash[512];
            Integer n = dirLen < 500 ? dirLen : 500;
            for (Integer i = 0; i < n; i++) {
                withSlash[i] = directory[i];
            }
            withSlash[n] = '/';
            withSlash[n + 1] = '\0';
            prefix = String(withSlash);
            dirLen = n + 1;
        }
    }

    Integer matched = 0;
    for (Integer i = 0; i < FILE_NUMBER; i++) {
        if (gDeleted[i]) {
            continue;
        }
        String path(FILES[i].path);
        if (path.StartsWith(prefix)) {
            matched++;
        }
    }

    Array<String>* made = RefillArray(mTexts, matched);
    if ((matched > 0) && made->IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    Integer at = 0;
    for (Integer i = 0; i < FILE_NUMBER; i++) {
        if (gDeleted[i]) {
            continue;
        }
        String path(FILES[i].path);
        if (path.StartsWith(prefix)) {
            (*made)[at++] = path;
        }
    }

    *names = made;
    return NOERROR;
}

ECode CStorageManager::GetFileSize(
    /* [in] */ const String& path,
    /* [out] */ Long& size)
{
    Integer at = IndexOfFile(path, nullptr);
    if ((at < 0) || gDeleted[at]) {
        return E_NOT_FOUND_EXCEPTION;
    }

    size = FILES[at].size;
    return NOERROR;
}

ECode CStorageManager::DeleteFile(
    /* [in] */ const String& path,
    /* [out] */ Boolean& deleted)
{
    /**
     * A file that is not there is answered with a refusal, as it is asked
     * about above: answering nothing was deleted instead mixes the two things
     * this call can mean - "there was one and it is gone", and "there was
     * nothing to do" - and leaves whoever asked no way to tell them apart.
     */
    Integer at = IndexOfFile(path, nullptr);
    if ((at < 0) || gDeleted[at]) {
        return E_NOT_FOUND_EXCEPTION;
    }

    gDeleted[at] = true;
    deleted = true;
    return NOERROR;
}

ECode CStorageManager::GetUsagePercent(
    /* [out] */ Float& percent)
{
    Long used = 0;
    for (Integer i = 0; i < FILE_NUMBER; i++) {
        if (! gDeleted[i]) {
            used += FILES[i].size;
        }
    }
    percent = (Float)((Double)used * 100.0 / (Double)TOTAL_BYTES);
    return NOERROR;
}

//----------------------------------------------------------- CAudioEffect --

CAudioEffect::CAudioEffect()
    : mGain(50)
{}

CAudioEffect::~CAudioEffect()
{}

COMO_INTERFACE_IMPL_1(CAudioEffect, Object, IAudioEffect);

COMO_OBJECT_IMPL(CAudioEffect);

ECode CAudioEffect::Constructor()
{
    mName = String("effect");
    return NOERROR;
}

ECode CAudioEffect::Constructor(
    /* [in] */ const String& name)
{
    Integer len = 0;
    len = name.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mName = name;
    return NOERROR;
}

ECode CAudioEffect::SetGain(
    /* [in] */ Integer gain)
{
    if ((gain < 0) || (gain > 100)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mGain = gain;
    return NOERROR;
}

ECode CAudioEffect::GetGain(
    /* [out] */ Integer& gain)
{
    gain = mGain;
    return NOERROR;
}

ECode CAudioEffect::GetName(
    /* [out] */ String& name)
{
    name = mName;
    return NOERROR;
}

//----------------------------------------------------------- CAudioPlayer --

CAudioPlayer::CAudioPlayer()
    : mVolume(40)
    , mState(AudioPlaybackState::IDLE)
    , mMode(AudioPlayMode::REPEAT_NONE)
    , mTrackNumber(0)
    , mTexts(nullptr)
{}

CAudioPlayer::~CAudioPlayer()
{
    if (nullptr != mTexts) {
        delete mTexts;
        mTexts = nullptr;
    }
}

COMO_INTERFACE_IMPL_1(CAudioPlayer, Object, IAudioPlayer);

COMO_OBJECT_IMPL(CAudioPlayer);

ECode CAudioPlayer::Play(
    /* [in] */ const String& track)
{
    Integer len = 0;
    len = track.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (mTrackNumber < kMaxPlaylist) {
        mTracks[mTrackNumber++] = track;
    }
    mState = AudioPlaybackState::PLAYING;
    return NOERROR;
}

ECode CAudioPlayer::Pause()
{
    if (AudioPlaybackState::PLAYING != mState) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    mState = AudioPlaybackState::PAUSED;
    return NOERROR;
}

ECode CAudioPlayer::Stop()
{
    mState = AudioPlaybackState::STOPPED;
    return NOERROR;
}

ECode CAudioPlayer::SetVolume(
    /* [in] */ Integer volume)
{
    fprintf(stderr, "[dev] SetVolume(%d)\n", (int)volume);
    if ((volume < 0) || (volume > 100)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mVolume = volume;
    return NOERROR;
}

ECode CAudioPlayer::GetVolume(
    /* [out] */ Integer& volume)
{
    volume = mVolume;
    return NOERROR;
}

ECode CAudioPlayer::GetState(
    /* [out] */ AudioPlaybackState& state)
{
    state = mState;
    return NOERROR;
}

ECode CAudioPlayer::SetPlayMode(
    /* [in] */ AudioPlayMode mode)
{
    Integer asInt = (Integer)mode;
    if ((asInt < (Integer)AudioPlayMode::REPEAT_NONE) ||
                                    (asInt > (Integer)AudioPlayMode::SHUFFLE)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mMode = mode;
    return NOERROR;
}

ECode CAudioPlayer::GetPlayMode(
    /* [out] */ AudioPlayMode& mode)
{
    mode = mMode;
    return NOERROR;
}

ECode CAudioPlayer::AddToPlaylist(
    /* [in] */ const String& track,
    /* [out] */ Integer& index)
{
    Integer len = 0;
    len = track.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (mTrackNumber >= kMaxPlaylist) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    mTracks[mTrackNumber] = track;
    index = mTrackNumber;
    mTrackNumber++;
    return NOERROR;
}

ECode CAudioPlayer::GetPlaylist(
    /* [out, callee] */ Array<String>** tracks)
{
    if (nullptr == tracks) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Array<String>* made = RefillArray(mTexts, mTrackNumber);
    if ((mTrackNumber > 0) && made->IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    for (Integer i = 0; i < mTrackNumber; i++) {
        (*made)[i] = mTracks[i];
    }

    *tracks = made;
    return NOERROR;
}

ECode CAudioPlayer::SetEffect(
    /* [in] */ IAudioEffect* effect)
{
    mEffect = effect;
    return NOERROR;
}

ECode CAudioPlayer::GetEffect(
    /* [out] */ AutoPtr<IAudioEffect>& effect)
{
    effect = mEffect;
    return NOERROR;
}

//-------------------------------------------------------- CDisplayManager --

static const char* RESOLUTIONS[] = {
    "1280x720", "1920x1080", "2560x1440", "3840x2160"
};

CDisplayManager::CDisplayManager()
    : mBrightness(120)
    , mWidth(1920)
    , mHeight(1080)
    , mTexts(nullptr)
{}

CDisplayManager::~CDisplayManager()
{
    if (nullptr != mTexts) {
        delete mTexts;
        mTexts = nullptr;
    }
}

COMO_INTERFACE_IMPL_1(CDisplayManager, Object, IDisplayManager);

COMO_OBJECT_IMPL(CDisplayManager);

ECode CDisplayManager::GetBrightness(
    /* [out] */ Integer& level)
{
    level = mBrightness;
    return NOERROR;
}

ECode CDisplayManager::SetBrightness(
    /* [in] */ Integer level)
{
    fprintf(stderr, "[dev] SetBrightness level=%d\n", (int)level);
    if ((level < 0) || (level > 255)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mBrightness = level;
    return NOERROR;
}

ECode CDisplayManager::SetResolution(
    /* [in] */ Integer width,
    /* [in] */ Integer height)
{
    char asked[64];
    snprintf(asked, sizeof(asked), "%dx%d", (int)width, (int)height);

    Integer n = (Integer)(sizeof(RESOLUTIONS) / sizeof(RESOLUTIONS[0]));
    for (Integer i = 0; i < n; i++) {
        if (String(asked).Equals(RESOLUTIONS[i])) {
            mWidth = width;
            mHeight = height;
            return NOERROR;
        }
    }

    return E_ILLEGAL_ARGUMENT_EXCEPTION;
}

ECode CDisplayManager::GetResolution(
    /* [out] */ Integer& width,
    /* [out] */ Integer& height)
{
    width = mWidth;
    height = mHeight;
    return NOERROR;
}

ECode CDisplayManager::GetSupportedResolutions(
    /* [out, callee] */ Array<String>** resolutions)
{
    if (nullptr == resolutions) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer n = (Integer)(sizeof(RESOLUTIONS) / sizeof(RESOLUTIONS[0]));
    Array<String>* made = RefillArray(mTexts, n);
    if (made->IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < n; i++) {
        (*made)[i] = String(RESOLUTIONS[i]);
    }

    *resolutions = made;
    return NOERROR;
}

ECode CDisplayManager::GetRefreshRateHz(
    /* [out] */ Float& rate)
{
    rate = 60.0f;
    return NOERROR;
}

//--------------------------------------------------------- CSensorService --

struct Sensor
{
    const char* name;
    Double      value;
    Integer     periodMs;
};

static Sensor SENSORS[] = {
    { "accelerometer",  9.81,  100 },
    { "gyroscope",      0.02,  100 },
    { "ambient_light",  312.5, 1000 },
    { "temperature",    26.4,  5000 }
};

static const Integer SENSOR_NUMBER = (Integer)(sizeof(SENSORS) / sizeof(SENSORS[0]));

CSensorService::CSensorService()
    : mTexts(nullptr)
    , mValues(nullptr)
{}

CSensorService::~CSensorService()
{
    if (nullptr != mTexts) {
        delete mTexts;
        mTexts = nullptr;
    }
    if (nullptr != mValues) {
        delete mValues;
        mValues = nullptr;
    }
}

COMO_INTERFACE_IMPL_1(CSensorService, Object, ISensorService);

COMO_OBJECT_IMPL(CSensorService);

ECode CSensorService::GetSensorNames(
    /* [out, callee] */ Array<String>** names)
{
    if (nullptr == names) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Array<String>* made = RefillArray(mTexts, SENSOR_NUMBER);
    if (made->IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < SENSOR_NUMBER; i++) {
        (*made)[i] = String(SENSORS[i].name);
    }

    *names = made;
    return NOERROR;
}

ECode CSensorService::ReadSensor(
    /* [in] */ const String& name,
    /* [out] */ Double& value)
{
    for (Integer i = 0; i < SENSOR_NUMBER; i++) {
        if (name.Equals(SENSORS[i].name)) {
            value = SENSORS[i].value;
            return NOERROR;
        }
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode CSensorService::SetSamplingPeriodMs(
    /* [in] */ const String& name,
    /* [in] */ Integer periodMs)
{
    if (periodMs <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    for (Integer i = 0; i < SENSOR_NUMBER; i++) {
        if (name.Equals(SENSORS[i].name)) {
            SENSORS[i].periodMs = periodMs;
            return NOERROR;
        }
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode CSensorService::GetSamplingPeriodMs(
    /* [in] */ const String& name,
    /* [out] */ Integer& periodMs)
{
    for (Integer i = 0; i < SENSOR_NUMBER; i++) {
        if (name.Equals(SENSORS[i].name)) {
            periodMs = SENSORS[i].periodMs;
            return NOERROR;
        }
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode CSensorService::ReadSamples(
    /* [in] */ const String& name,
    /* [in] */ Integer count,
    /* [out, callee] */ Array<Double>** values)
{
    if (nullptr == values) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if ((count < 0) || (count > 1024)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer at = -1;
    for (Integer i = 0; i < SENSOR_NUMBER; i++) {
        if (name.Equals(SENSORS[i].name)) {
            at = i;
            break;
        }
    }
    if (at < 0) {
        return E_NOT_FOUND_EXCEPTION;
    }

    Array<Double>* made = RefillArray(mValues, count);
    if ((count > 0) && made->IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    for (Integer i = 0; i < count; i++) {
        (*made)[i] = SENSORS[at].value + (Double)i * 0.5;
    }

    *values = made;
    return NOERROR;
}

//------------------------------------------------------ CNetworkEndpoint --

CNetworkEndpoint::CNetworkEndpoint()
    : mRssiDbm(0)
{}

CNetworkEndpoint::~CNetworkEndpoint()
{}

COMO_INTERFACE_IMPL_1(CNetworkEndpoint, Object, INetworkEndpoint);

COMO_OBJECT_IMPL(CNetworkEndpoint);

ECode CNetworkEndpoint::Constructor()
{
    mAddress = String("0.0.0.0");
    mRssiDbm = 0;
    return NOERROR;
}

ECode CNetworkEndpoint::Constructor(
    /* [in] */ const String& address,
    /* [in] */ Integer rssiDbm)
{
    Integer len = 0;
    len = address.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mAddress = address;
    mRssiDbm = rssiDbm;
    return NOERROR;
}

ECode CNetworkEndpoint::GetAddress(
    /* [out] */ String& address)
{
    address = mAddress;
    return NOERROR;
}

ECode CNetworkEndpoint::GetRssiDbm(
    /* [out] */ Integer& rssiDbm)
{
    rssiDbm = mRssiDbm;
    return NOERROR;
}

//------------------------------------------------------- CNetworkManager --

static const char* SSIDS[] = {
    "HomeNet-2G", "HomeNet-5G", "Neighbour-4", "CoffeeBar-Free"
};

CNetworkManager::CNetworkManager()
    : mConnected(true)
    , mSignalStrength(72)
    , mTexts(nullptr)
{
    /**
     * A device that says it is connected is connected through something:
     * without this an answer of "no endpoint" is all anyone could get, which
     * is not what being connected means.
     */
    AutoPtr<INetworkEndpoint> home;
    (void)CNetworkEndpoint::New(String("10.0.0.7"), -61,
                                    IID_INetworkEndpoint, (IInterface**)&home);
    mEndpoint = home;
}

CNetworkManager::~CNetworkManager()
{
    if (nullptr != mTexts) {
        delete mTexts;
        mTexts = nullptr;
    }
}

COMO_INTERFACE_IMPL_1(CNetworkManager, Object, INetworkManager);

COMO_OBJECT_IMPL(CNetworkManager);

ECode CNetworkManager::IsConnected(
    /* [out] */ Boolean& connected)
{
    connected = mConnected;
    return NOERROR;
}

ECode CNetworkManager::GetSignalStrength(
    /* [out] */ Integer& percent)
{
    percent = mSignalStrength;
    return NOERROR;
}

ECode CNetworkManager::Scan(
    /* [out, callee] */ Array<String>** ssids)
{
    if (nullptr == ssids) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer n = (Integer)(sizeof(SSIDS) / sizeof(SSIDS[0]));
    Array<String>* made = RefillArray(mTexts, n);
    if (made->IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < n; i++) {
        (*made)[i] = String(SSIDS[i]);
    }

    *ssids = made;
    return NOERROR;
}

ECode CNetworkManager::Connect(
    /* [in] */ const String& ssid,
    /* [in] */ const String& password,
    /* [out] */ Boolean& accepted)
{
    Integer len = 0;
    len = ssid.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer passwordLen = 0;
    passwordLen = password.GetLength();
    if (passwordLen < 8) {
        accepted = false;
        return NOERROR;
    }

    AutoPtr<INetworkEndpoint> endpoint;
    CNetworkEndpoint::New(String("10.0.0.1"), -57,
                                        IID_INetworkEndpoint, (IInterface**)&endpoint);
    mEndpoint = endpoint;
    mConnected = true;
    mSignalStrength = 84;
    accepted = true;
    return NOERROR;
}

ECode CNetworkManager::Disconnect()
{
    mConnected = false;
    mEndpoint = nullptr;
    return NOERROR;
}

ECode CNetworkManager::GetDefaultEndpoint(
    /* [out] */ AutoPtr<INetworkEndpoint>& endpoint)
{
    if ((! mConnected) || (nullptr == mEndpoint)) {
        endpoint = nullptr;
        return NOERROR;
    }

    endpoint = mEndpoint;
    return NOERROR;
}

//--------------------------------------------------- CNotificationManager --

CNotificationManager::CNotificationManager()
    : mNextId(1)
    , mPendingNumber(0)
{}

CNotificationManager::~CNotificationManager()
{}

COMO_INTERFACE_IMPL_1(CNotificationManager, Object, INotificationManager);

COMO_OBJECT_IMPL(CNotificationManager);

ECode CNotificationManager::Constructor()
{
    mDefaultTitle = String("device");
    return NOERROR;
}

ECode CNotificationManager::Constructor(
    /* [in] */ const String& defaultTitle)
{
    Integer len = 0;
    len = defaultTitle.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mDefaultTitle = defaultTitle;
    return NOERROR;
}

ECode CNotificationManager::Notify(
    /* [in] */ const String& title,
    /* [in] */ const String& body,
    /* [out] */ Integer& id)
{
    Integer len = 0;
    len = title.GetLength();
    if (len <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (mPendingNumber >= kMaxNotifications) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    id = mNextId++;
    mPending[mPendingNumber++] = id;
    return NOERROR;
}

ECode CNotificationManager::Cancel(
    /* [in] */ Integer id)
{
    for (Integer i = 0; i < mPendingNumber; i++) {
        if (mPending[i] == id) {
            for (Integer j = i; j < mPendingNumber - 1; j++) {
                mPending[j] = mPending[j + 1];
            }
            mPendingNumber--;
            return NOERROR;
        }
    }

    return E_NOT_FOUND_EXCEPTION;
}

ECode CNotificationManager::GetPendingCount(
    /* [out] */ Integer& count)
{
    count = mPendingNumber;
    return NOERROR;
}

ECode CNotificationManager::CancelAll()
{
    mPendingNumber = 0;
    return NOERROR;
}

}
}
}
