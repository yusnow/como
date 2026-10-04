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

#ifndef __COMO_TEST_DEVICE_DEVICE_CAPABILITY_IMPL_H__
#define __COMO_TEST_DEVICE_DEVICE_CAPABILITY_IMPL_H__

#include <comoapi.h>
#include <comoobj.h>

#include "_como_test_device_CAudioEffect.h"
#include "_como_test_device_CAudioPlayer.h"
#include "_como_test_device_CDeviceInfo.h"
#include "_como_test_device_CDisplayManager.h"
#include "_como_test_device_CNetworkEndpoint.h"
#include "_como_test_device_CNetworkManager.h"
#include "_como_test_device_CNotificationManager.h"
#include "_como_test_device_CPowerManager.h"
#include "_como_test_device_CSensorService.h"
#include "_como_test_device_CStorageManager.h"

namespace como {
namespace test {
namespace device {

const Integer kMaxPlaylist = 64;
const Integer kMaxNotifications = 64;

Coclass(CDeviceInfo)
    , public Object
    , public IDeviceInfo
{
public:
    CDeviceInfo();

    ~CDeviceInfo();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetModel(
        /* [out] */ String& model) override;

    ECode GetSerialNumber(
        /* [out] */ String& serial) override;

    ECode GetFirmwareVersion(
        /* [out] */ String& firmwareVersion) override;

    ECode GetUptimeMs(
        /* [out] */ Long& uptimeMs) override;

    ECode GetBootCount(
        /* [out] */ Integer& count) override;

    ECode GetCapabilityNames(
        /* [out, callee] */ Array<String>** names) override;

private:
    /**
     * The array a capability answers with is one it keeps: for an argument
     * declared [out, callee] what is handed over belongs to whoever answers,
     * so it is made once and filled again, rather than made afresh for every
     * call with nobody ever giving it back.
     */
    Array<String>* mTexts;
};

Coclass(CPowerManager)
    , public Object
    , public IPowerManager
{
public:
    CPowerManager();

    ~CPowerManager();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetBatteryLevel(
        /* [out] */ Integer& percent) override;

    ECode IsCharging(
        /* [out] */ Boolean& charging) override;

    ECode SetPowerSaveMode(
        /* [in] */ Boolean on) override;

    ECode GetPowerSaveMode(
        /* [out] */ Boolean& on) override;

    ECode RequestReboot(
        /* [in] */ const String& reason,
        /* [out] */ Boolean& accepted) override;

private:
    Integer mBatteryLevel;
    Boolean mCharging;
    Boolean mPowerSaveMode;
    Integer mReboots;
};

Coclass(CStorageManager)
    , public Object
    , public IStorageManager
{
public:
    CStorageManager();

    ~CStorageManager();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetTotalBytes(
        /* [out] */ Long& bytes) override;

    ECode GetFreeBytes(
        /* [out] */ Long& bytes) override;

    ECode ListFiles(
        /* [in] */ const String& directory,
        /* [out, callee] */ Array<String>** names) override;

    ECode GetFileSize(
        /* [in] */ const String& path,
        /* [out] */ Long& size) override;

    ECode DeleteFile(
        /* [in] */ const String& path,
        /* [out] */ Boolean& deleted) override;

    ECode GetUsagePercent(
        /* [out] */ Float& percent) override;

private:
    Array<String>* mTexts;
};

Coclass(CAudioEffect)
    , public Object
    , public IAudioEffect
{
public:
    CAudioEffect();

    ~CAudioEffect();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ const String& name);

    ECode SetGain(
        /* [in] */ Integer gain) override;

    ECode GetGain(
        /* [out] */ Integer& gain) override;

    ECode GetName(
        /* [out] */ String& name) override;

private:
    String   mName;
    Integer  mGain;
};

Coclass(CAudioPlayer)
    , public Object
    , public IAudioPlayer
{
public:
    CAudioPlayer();

    ~CAudioPlayer();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Play(
        /* [in] */ const String& track) override;

    ECode Pause() override;

    ECode Stop() override;

    ECode SetVolume(
        /* [in] */ Integer volume) override;

    ECode GetVolume(
        /* [out] */ Integer& volume) override;

    ECode GetState(
        /* [out] */ AudioPlaybackState& state) override;

    ECode SetPlayMode(
        /* [in] */ AudioPlayMode mode) override;

    ECode GetPlayMode(
        /* [out] */ AudioPlayMode& mode) override;

    ECode AddToPlaylist(
        /* [in] */ const String& track,
        /* [out] */ Integer& index) override;

    ECode GetPlaylist(
        /* [out, callee] */ Array<String>** tracks) override;

    ECode SetEffect(
        /* [in] */ IAudioEffect* effect) override;

    ECode GetEffect(
        /* [out] */ AutoPtr<IAudioEffect>& effect) override;

private:
    Integer                  mVolume;
    AudioPlaybackState       mState;
    AudioPlayMode            mMode;
    Integer                  mTrackNumber;
    String                   mTracks[kMaxPlaylist];
    AutoPtr<IAudioEffect>    mEffect;
    Array<String>*           mTexts;
};

Coclass(CDisplayManager)
    , public Object
    , public IDisplayManager
{
public:
    CDisplayManager();

    ~CDisplayManager();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetBrightness(
        /* [out] */ Integer& level) override;

    ECode SetBrightness(
        /* [in] */ Integer level) override;

    ECode SetResolution(
        /* [in] */ Integer width,
        /* [in] */ Integer height) override;

    ECode GetResolution(
        /* [out] */ Integer& width,
        /* [out] */ Integer& height) override;

    ECode GetSupportedResolutions(
        /* [out, callee] */ Array<String>** resolutions) override;

    ECode GetRefreshRateHz(
        /* [out] */ Float& rate) override;

private:
    Integer           mBrightness;
    Integer           mWidth;
    Integer           mHeight;
    Array<String>*    mTexts;
};

Coclass(CSensorService)
    , public Object
    , public ISensorService
{
public:
    CSensorService();

    ~CSensorService();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode GetSensorNames(
        /* [out, callee] */ Array<String>** names) override;

    ECode ReadSensor(
        /* [in] */ const String& name,
        /* [out] */ Double& value) override;

    ECode SetSamplingPeriodMs(
        /* [in] */ const String& name,
        /* [in] */ Integer periodMs) override;

    ECode GetSamplingPeriodMs(
        /* [in] */ const String& name,
        /* [out] */ Integer& periodMs) override;

    ECode ReadSamples(
        /* [in] */ const String& name,
        /* [in] */ Integer count,
        /* [out, callee] */ Array<Double>** values) override;

private:
    Array<String>*    mTexts;
    Array<Double>*    mValues;
};

Coclass(CNetworkEndpoint)
    , public Object
    , public INetworkEndpoint
{
public:
    CNetworkEndpoint();

    ~CNetworkEndpoint();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ const String& address,
        /* [in] */ Integer rssiDbm);

    ECode GetAddress(
        /* [out] */ String& address) override;

    ECode GetRssiDbm(
        /* [out] */ Integer& rssiDbm) override;

private:
    String   mAddress;
    Integer  mRssiDbm;
};

Coclass(CNetworkManager)
    , public Object
    , public INetworkManager
{
public:
    CNetworkManager();

    ~CNetworkManager();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode IsConnected(
        /* [out] */ Boolean& connected) override;

    ECode GetSignalStrength(
        /* [out] */ Integer& percent) override;

    ECode Scan(
        /* [out, callee] */ Array<String>** ssids) override;

    ECode Connect(
        /* [in] */ const String& ssid,
        /* [in] */ const String& password,
        /* [out] */ Boolean& accepted) override;

    ECode Disconnect() override;

    ECode GetDefaultEndpoint(
        /* [out] */ AutoPtr<INetworkEndpoint>& endpoint) override;

private:
    Boolean                      mConnected;
    Integer                      mSignalStrength;
    AutoPtr<INetworkEndpoint>    mEndpoint;
    Array<String>*               mTexts;
};

Coclass(CNotificationManager)
    , public Object
    , public INotificationManager
{
public:
    CNotificationManager();

    ~CNotificationManager();

    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ const String& defaultTitle);

    ECode Notify(
        /* [in] */ const String& title,
        /* [in] */ const String& body,
        /* [out] */ Integer& id) override;

    ECode Cancel(
        /* [in] */ Integer id) override;

    ECode GetPendingCount(
        /* [out] */ Integer& count) override;

    ECode CancelAll() override;

private:
    String           mDefaultTitle;
    Integer          mNextId;
    Integer          mPendingNumber;
    Integer          mPending[kMaxNotifications];
};

}
}
}

#endif // __COMO_TEST_DEVICE_DEVICE_CAPABILITY_IMPL_H__
