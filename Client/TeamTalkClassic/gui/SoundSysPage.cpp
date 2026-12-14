/*
 * Copyright (c) 2005-2018, BearWare.dk
 * 
 * Contact Information:
 *
 * Bjoern D. Rasmussen
 * Kirketoften 5
 * DK-8260 Viby J
 * Denmark
 * Email: contact@bearware.dk
 * Phone: +45 20 20 54 59
 * Web: http://www.bearware.dk
 *
 * This source code is part of the TeamTalk SDK owned by
 * BearWare.dk. Use of this file, or its compiled unit, requires a
 * TeamTalk SDK License Key issued by BearWare.dk.
 *
 * The TeamTalk SDK License Agreement along with its Terms and
 * Conditions are outlined in the file License.txt included with the
 * TeamTalk SDK distribution.
 *
 */

#include "stdafx.h"
#include "Resource.h"
#include "SoundSysPage.h"
#include <set>


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

using namespace std;
extern TTInstance* ttInst;

// CSoundSysPage dialog

IMPLEMENT_DYNAMIC(CSoundSysPage, CPropertyPage)
CSoundSysPage::CSoundSysPage()
: CPropertyPage(CSoundSysPage::IDD)
, m_nInputDevice(UNDEFINED)
, m_nOutputDevice(UNDEFINED)
, m_bPositioning(FALSE)
, m_bTesting(FALSE)
, m_bDenoise(FALSE)
, m_bEchoCancel(DEFAULT_ECHO_ENABLE)
, m_nEchoCancelAlgo(ECHOCANCEL_WEBRTC_AEC3)
, m_SndLoopBack(NULL)
, m_bAGC(DEFAULT_AGC_ENABLE)
, m_nMediaVsVoice(DEFAULT_MEDIA_VS_VOICE)
, m_bCommunicationDevice(FALSE)
, m_bRestartOnDeviceRemoved(TRUE)
{
    TT_GetDefaultSoundDevices(&m_nInputDevice, &m_nOutputDevice);
}

CSoundSysPage::~CSoundSysPage()
{
}

void CSoundSysPage::DoDataExchange(CDataExchange* pDX)
{
    CPropertyPage::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_INPUTDRIVER, m_InputDriversCombo);
    DDX_Control(pDX, IDC_COMBO_OUTPUTDRIVER, m_OutputDriversCombo);
    DDX_Control(pDX, IDC_COMBO_SOUNDSYSTEM, m_wndSoundSystem);
    DDX_Control(pDX, IDC_BUTTON_TEST, m_wndTestBtn);
    DDX_Control(pDX, IDC_STATIC_INPUT, m_wndInputText);
    DDX_Control(pDX, IDC_STATIC_OUTPUT, m_wndOutputText);
    DDX_Check(pDX, IDC_CHECK_POSITIONING, m_bPositioning);
    DDX_Control(pDX, IDC_CHECK_POSITIONING, m_wndPositionBtn);
    DDX_Check(pDX, IDC_CHECK_DENOISE, m_bDenoise);
    DDX_Control(pDX, IDC_CHECK_DENOISE, m_btnDenoiseBtn);
    DDX_Control(pDX, IDC_BUTTON_DEFAULT, m_wndDefaultBtn);
    DDX_Control(pDX, IDC_CHECK_ECHOCANCEL, m_btnEchoCancel);
    DDX_Check(pDX, IDC_CHECK_ECHOCANCEL, m_bEchoCancel);
    DDX_Control(pDX, IDC_COMBO_ECHOCANCEL_ALGO, m_wndEchoCancelAlgo);
    DDX_CBIndex(pDX, IDC_COMBO_ECHOCANCEL_ALGO, m_nEchoCancelAlgo);
    DDX_Control(pDX, IDC_STATIC_INPUT_SAMPLERATES, m_wndInputSampleRates);
    DDX_Control(pDX, IDC_STATIC_OUTPUT_SAMPLERATES, m_wndOutputSampleRates);
    DDX_Check(pDX, IDC_CHECK_AGC, m_bAGC);
    DDX_Control(pDX, IDC_CHECK_AGC, m_wndAGC);
    DDX_Control(pDX, IDC_BUTTON_REFRESHSND, m_wndRefreshDevs);
    DDV_MinMaxInt(pDX, m_nMediaVsVoice, 0, 200);
    DDX_Slider(pDX, IDC_SLIDER_MEDIASTREAM_VOL, m_nMediaVsVoice);
    DDX_Control(pDX, IDC_SLIDER_MEDIASTREAM_VOL, m_wndMediaVsVoice);
    DDX_Check(pDX, IDC_CHECK_COMDEVICE, m_bCommunicationDevice);
    DDX_Control(pDX, IDC_CHECK_COMDEVICE, m_wndCommunicationDevice);
    DDX_Check(pDX, IDC_CHECK_SNDDEVREMOVED, m_bRestartOnDeviceRemoved);
}


BEGIN_MESSAGE_MAP(CSoundSysPage, CPropertyPage)
    ON_CBN_SELCHANGE(IDC_COMBO_SOUNDSYSTEM, OnCbnSelchangeComboSoundSystem)
    ON_CBN_SELCHANGE(IDC_COMBO_INPUTDRIVER, OnCbnSelchangeComboInputdriver)
    ON_CBN_SELCHANGE(IDC_COMBO_OUTPUTDRIVER, OnCbnSelchangeComboOutputdriver)
    ON_BN_CLICKED(IDC_BUTTON_TEST, OnBnClickedButtonTest)
    ON_BN_CLICKED(IDC_BUTTON_DEFAULT, OnBnClickedDefault)
    ON_BN_CLICKED(IDC_CHECK_ECHOCANCEL, &CSoundSysPage::OnBnClickedCheckEchochannel)
    ON_BN_CLICKED(IDC_CHECK_DENOISE, &CSoundSysPage::OnBnClickedCheckDenoise)
    ON_BN_CLICKED(IDC_BUTTON_REFRESHSND, &CSoundSysPage::OnBnClickedButtonRefreshsnd)
    ON_BN_CLICKED(IDC_CHECK_AGC, &CSoundSysPage::OnBnClickedCheckAgc)
END_MESSAGE_MAP()


// CSoundSysPage message handlers
BOOL CSoundSysPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();

    TRANSLATE(*this, IDD);

    CString szSoundSys = _T("Windows Audio Session");
    TRANSLATE_ITEM(IDC_RADIO_WASAPI, szSoundSys);
    AddString(m_wndSoundSystem, szSoundSys, SOUNDSYSTEM_WASAPI);
    szSoundSys = _T("DirectSound");
    TRANSLATE_ITEM(IDC_RADIO_DIRECTSOUND, szSoundSys);
    AddString(m_wndSoundSystem, szSoundSys, SOUNDSYSTEM_DSOUND);

    m_nOrgInputDevice = m_nInputDevice;
    m_nOrgOutputDevice = m_nOutputDevice;

    RefreshSoundDevices();

    m_wndEchoCancelAlgo.AddString(LoadText(IDS_ECHOCANCEL_WEBRTC, _T("WebRTC AEC3 (Modern)")));
    m_wndEchoCancelAlgo.AddString(LoadText(IDS_ECHOCANCEL_SPEEXDSP, _T("SpeexDSP")));
    m_wndEchoCancelAlgo.AddString(LoadText(IDS_ECHOCANCEL_HARDWARE, _T("Windows / Hardware AEC")));
    if (m_nEchoCancelAlgo < 0 || m_nEchoCancelAlgo > ECHOCANCEL_HARDWARE)
        m_nEchoCancelAlgo = ECHOCANCEL_WEBRTC_AEC3;
    m_wndEchoCancelAlgo.SetCurSel(m_nEchoCancelAlgo);
    m_wndEchoCancelAlgo.EnableWindow(m_bEchoCancel);

    m_wndMediaVsVoice.SetRange(0, 200, TRUE);
    m_wndMediaVsVoice.SetPos(m_nMediaVsVoice);
    
    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

void CSoundSysPage::OnCbnSelchangeComboSoundSystem()
{
    int nSel = m_wndSoundSystem.GetCurSel();
    if (nSel >= 0)
        ShowDrivers(SoundSystem(m_wndSoundSystem.GetItemData(nSel)));
}

void CSoundSysPage::ShowDrivers(SoundSystem nSoundSystem)
{
    m_OutputDriversCombo.ResetContent();
    BOOL bFoundNoDev = FALSE;
    sounddevs_t::const_iterator ii = m_SoundDevices.begin();
    for(;ii != m_SoundDevices.end();ii++)
    {
        bFoundNoDev |= ii->second.nDeviceID == TT_SOUNDDEVICE_ID_TEAMTALK_VIRTUAL;
        if(ii->second.nSoundSystem != nSoundSystem ||
           ii->second.nMaxOutputChannels == 0)
            continue;
        int index = m_OutputDriversCombo.AddString(ii->second.szDeviceName);
        m_OutputDriversCombo.SetItemData(index, ii->second.nDeviceID);
    }

    CString szNoDev = _T("No Sound Device");
    TRANSLATE_ITEM(IDS_NOSOUNDDEVICE, szNoDev);
    if(bFoundNoDev)
    {
        int index = m_OutputDriversCombo.AddString(szNoDev);
        m_OutputDriversCombo.SetItemData(index, TT_SOUNDDEVICE_ID_TEAMTALK_VIRTUAL);
    }

    bool bFound = false;
    for(int i=0;i<m_OutputDriversCombo.GetCount() && m_szOutputDeviceID.GetLength() && !bFound;++i)
    {
        if(m_szOutputDeviceID == m_SoundDevices[int(m_OutputDriversCombo.GetItemData(i))].szDeviceID)
        {
            m_OutputDriversCombo.SetCurSel(i);
            bFound = true;
        }
    }

    for(int i=0;i<m_OutputDriversCombo.GetCount() && !bFound;i++)
    {
        if(m_OutputDriversCombo.GetItemData(i) == m_nOutputDevice)
        {
            m_OutputDriversCombo.SetCurSel(i);
            bFound = true;
            break;
        }
    }

    if(!bFound && m_OutputDriversCombo.GetCount())
    {
        m_OutputDriversCombo.SetCurSel(0);
        m_nOutputDevice = int(m_OutputDriversCombo.GetItemData(0));
    }

    //fill input
    m_InputDriversCombo.ResetContent();
    ii = m_SoundDevices.begin();
    for(;ii != m_SoundDevices.end();ii++)
    {
        if(ii->second.nSoundSystem != nSoundSystem ||
           ii->second.nMaxInputChannels == 0)
            continue;
        int index = m_InputDriversCombo.AddString( ii->second.szDeviceName );
        m_InputDriversCombo.SetItemData(index, ii->second.nDeviceID);
    }

    if(bFoundNoDev)
    {
        int index = m_InputDriversCombo.AddString(szNoDev);
        m_InputDriversCombo.SetItemData(index, TT_SOUNDDEVICE_ID_TEAMTALK_VIRTUAL);
    }

    bFound = false;
    for(int i=0;i<m_InputDriversCombo.GetCount() && m_szInputDeviceID.GetLength() && !bFound;++i)
    {
        if(m_szInputDeviceID == m_SoundDevices[int(m_InputDriversCombo.GetItemData(i))].szDeviceID)
        {
            m_InputDriversCombo.SetCurSel(i);
            bFound = true;
        }
    }

    for(int i=0;i<m_InputDriversCombo.GetCount() && !bFound;i++)
    {
        if(m_InputDriversCombo.GetItemData(i) == m_nInputDevice)
        {
            m_InputDriversCombo.SetCurSel(i);
            bFound = true;
        }
    }
    if(!bFound && m_InputDriversCombo.GetCount())
    {
        m_InputDriversCombo.SetCurSel(0);
        m_nInputDevice = int(m_InputDriversCombo.GetItemData(0));
    }

    SetCurSelItemData(m_wndSoundSystem, nSoundSystem);

    OnCbnSelchangeComboOutputdriver();
    OnCbnSelchangeComboInputdriver();
}

void CSoundSysPage::OnCbnSelchangeComboInputdriver()
{
    m_nInputDevice = int(m_InputDriversCombo.GetItemData(m_InputDriversCombo.GetCurSel()));
    if(m_SoundDevices.find(m_nInputDevice) != m_SoundDevices.end())
        m_szInputDeviceID = m_SoundDevices[m_nInputDevice].szDeviceID;
    else
        m_szInputDeviceID.Empty();

    UpdateSoundControls();
}

void CSoundSysPage::OnCbnSelchangeComboOutputdriver()
{
    m_nOutputDevice = int(m_OutputDriversCombo.GetItemData(m_OutputDriversCombo.GetCurSel()));
    if(m_SoundDevices.find(m_nOutputDevice) != m_SoundDevices.end())
        m_szOutputDeviceID = m_SoundDevices[m_nOutputDevice].szDeviceID;
    else
        m_szOutputDeviceID.Empty();

    UpdateSoundControls();
}

void CSoundSysPage::OnBnClickedButtonTest()
{
    if(m_nInputDevice == UNDEFINED)
    {
        MessageBox(LoadText(IDS_SOUNDSYSTEMNOINPUTDEVICESEL, _T("No input device selected")),
                   LoadText(IDS_TESTSELECTED, _T("Start")));
        return;
    }
    if(m_nOutputDevice == UNDEFINED)
    {
        MessageBox(LoadText(IDS_SOUNDSYSTEMNOOUTPUTDEVICESEL, _T("No output device selected")),
                   LoadText(IDS_TESTSELECTED, _T("Start")));
        return;
    }

    CString szTest;
    if(!m_bTesting)
    {
        m_bTesting = StartTest();
        if(m_bTesting)
        {
            szTest = LoadText(IDS_STOP, _T("Stop"));
            m_wndTestBtn.SetWindowText(szTest);
            m_wndSoundSystem.EnableWindow(FALSE);
            m_OutputDriversCombo.EnableWindow(FALSE);
            m_InputDriversCombo.EnableWindow(FALSE);
        }
    }
    else
    {
        StopTest();
        szTest = LoadText(IDS_TESTSELECTED, _T("Start"));
        m_wndTestBtn.SetWindowText(szTest);
        m_wndSoundSystem.EnableWindow(TRUE);
        m_OutputDriversCombo.EnableWindow(TRUE);
        m_InputDriversCombo.EnableWindow(TRUE);
        m_bTesting = FALSE;
    }
}

BOOL CSoundSysPage::OnKillActive()
{
    if(m_bTesting)
        StopTest();

    TRACE(_T("Input device ID: %s\n"), m_szInputDeviceID);
    TRACE(_T("Output device ID: %s\n"), m_szOutputDeviceID);

    return CPropertyPage::OnKillActive();
}

void CSoundSysPage::OnCancel()
{
    if(m_bTesting)
        StopTest();

    CPropertyPage::OnCancel();
}

BOOL CSoundSysPage::StartTest()
{
    if(m_bTesting)
        return FALSE;

    sounddevs_t::const_iterator ii = m_SoundDevices.find(m_nInputDevice),
        io = m_SoundDevices.find(m_nOutputDevice);
    if(ii == m_SoundDevices.end() || io == m_SoundDevices.end())
        return FALSE;

    int nChannels = 1;
    const SoundDevice& in_dev = ii->second, out_dev = io->second;
    ASSERT(in_dev.nSoundSystem == out_dev.nSoundSystem);
    int nSampleRate = GetSoundDuplexSampleRate(in_dev, out_dev);

    int nAlgo = m_wndEchoCancelAlgo.GetCurSel();
    if (nAlgo < 0) nAlgo = ECHOCANCEL_WEBRTC_AEC3;

    AudioPreprocessor ap = {};
    if (m_bEchoCancel && nAlgo == ECHOCANCEL_SPEEXDSP)
    {
        ap = InitDefaultAudioPreprocessor(SPEEXDSP_AUDIOPREPROCESSOR);
        ap.speexdsp.bEnableAGC = m_bAGC;
        ap.speexdsp.bEnableDenoise = m_bDenoise;
        ap.speexdsp.bEnableEchoCancellation = (nSampleRate > 0);
    }
    else
    {
        ap = InitDefaultAudioPreprocessor(WEBRTC_AUDIOPREPROCESSOR);
        ap.webrtc.gaincontroller2.bEnable = m_bAGC;
        ap.webrtc.noisesuppression.bEnable = m_bDenoise;
        ap.webrtc.echocanceller.bEnable = (m_bEchoCancel && nAlgo == ECHOCANCEL_WEBRTC_AEC3 && nSampleRate > 0);
    }

    if (m_bEchoCancel && nAlgo == ECHOCANCEL_HARDWARE && (in_dev.uSoundDeviceFeatures & SOUNDDEVICEFEATURE_AEC))
    {
        SoundDeviceEffects sde = {};
        sde.bEnableEchoCancellation = TRUE;
        m_SndLoopBack = TT_StartSoundLoopbackTestEx(in_dev.nDeviceID, out_dev.nDeviceID,
                                                    nSampleRate > 0 ? nSampleRate : out_dev.nDefaultSampleRate,
                                                    nChannels, TRUE, &ap, &sde);
    }
    else if (nSampleRate > 0)
    {
        m_SndLoopBack = TT_StartSoundLoopbackTestEx(in_dev.nDeviceID, out_dev.nDeviceID,
                                                    nSampleRate, nChannels, TRUE, &ap, nullptr);
    }
    else if (m_bEchoCancel && (in_dev.uSoundDeviceFeatures & SOUNDDEVICEFEATURE_AEC))
    {
        MessageBox(LoadText(IDS_SUBOPTECHOCANCEL, _T("This sound device configuration gives suboptimal echo cancellation")),
                   LoadText(IDS_TESTSELECTED, _T("Start")));

        SoundDeviceEffects sde = {};
        sde.bEnableEchoCancellation = m_bEchoCancel;
        m_SndLoopBack = TT_StartSoundLoopbackTestEx(in_dev.nDeviceID, out_dev.nDeviceID,
                                                    out_dev.nDefaultSampleRate, nChannels, TRUE,
                                                    &ap, &sde);
    }
    else
    {
        m_SndLoopBack = TT_StartSoundLoopbackTestEx(in_dev.nDeviceID, out_dev.nDeviceID,
                                                    out_dev.nDefaultSampleRate, nChannels,
                                                    FALSE, &ap, nullptr);
    }

    if (!m_SndLoopBack)
    {
        MessageBox(LoadText(IDS_SOUNDSYSTEMFAILEDTOINITIALIZE, _T("Failed to initialize sound devices. Check your selected input and output devices.")),
                   LoadText(IDS_TESTSELECTED, _T("Start")));
        return FALSE;
    }

    return TRUE;
}

void CSoundSysPage::StopTest()
{
    TT_CloseSoundLoopbackTest(m_SndLoopBack);
}

void CSoundSysPage::RefreshSoundDevices()
{
    m_SoundDevices.clear();

    int count = 0;
    std::vector<SoundDevice> devices;
    TT_GetSoundDevices(NULL, &count);
    if(count)
    {
        devices.resize(count);
        TT_GetSoundDevices(&devices[0], &count);
    }
    for(int i=0; i<count; i++)
        m_SoundDevices[devices[i].nDeviceID] = devices[i];

    sounddevs_t::const_iterator ii = m_SoundDevices.find(m_nOutputDevice);
    if(ii != m_SoundDevices.end())
    {
        ShowDrivers(ii->second.nSoundSystem != SOUNDSYSTEM_NONE?
            ii->second.nSoundSystem : SOUNDSYSTEM_WASAPI);
    }
    UpdateSoundControls();
}

void CSoundSysPage::UpdateSoundControls()
{
    sounddevs_t::const_iterator ii;
    CString szInputSampleRates, szOutputSampleRates;
    SoundDevice in_dev = {};
    ii = m_SoundDevices.find(m_nInputDevice);
    if(ii != m_SoundDevices.end())
    {
        in_dev = ii->second;
        szInputSampleRates.Format(_T("%d"), in_dev.inputSampleRates[0]);
        for(int i=1;i<TT_SAMPLERATES_MAX && in_dev.inputSampleRates[i]>0;i++)
        {
            CString s;
            s.Format(_T(", %d"), in_dev.inputSampleRates[i]);
            szInputSampleRates += s;
        }
    }

    CString sound3d;
    SoundDevice out_dev = {};
    ii = m_SoundDevices.find(m_nOutputDevice);
    if(ii != m_SoundDevices.end())
    {
        out_dev = ii->second;
        if(out_dev.bSupports3D)
        {
            sound3d = LoadText(IDS_SUPPORTS3D, _T("Output device supports 3D sound"));
            m_wndPositionBtn.EnableWindow(TRUE);
        }
        else
        {
            sound3d = LoadText(IDS_NOSUPPORTS3D, _T("Output device does not support 3D sound"));
            m_wndPositionBtn.EnableWindow(TRUE);
        }
        szOutputSampleRates.Format(_T("%d"), out_dev.outputSampleRates[0]);
        for(int i=1;i<TT_SAMPLERATES_MAX && out_dev.outputSampleRates[i]>0;i++)
        {
            CString s;
            s.Format(_T(", %d"), out_dev.outputSampleRates[i]);
            szOutputSampleRates += s;
        }
    }
    
    //
    std::set<int> output_rates(out_dev.outputSampleRates,
                               out_dev.outputSampleRates + TT_SAMPLERATES_MAX);

    m_wndInputSampleRates.SetWindowText(szInputSampleRates);
    m_wndOutputSampleRates.SetWindowText(szOutputSampleRates);

    m_wndPositionBtn.EnableWindow(out_dev.nSoundSystem == SOUNDSYSTEM_DSOUND);
    m_wndPositionBtn.SetCheck(m_wndPositionBtn.GetCheck() == BST_CHECKED);
}

void CSoundSysPage::OnBnClickedDefault()
{
    GetDefaultSoundDevices(m_wndCommunicationDevice.GetCheck() == BST_CHECKED, &m_nInputDevice, &m_nOutputDevice);
    m_szInputDeviceID.Empty();
    m_szOutputDeviceID.Empty();
    
    sounddevs_t::const_iterator ii = m_SoundDevices.find(m_nOutputDevice);
    if(ii != m_SoundDevices.end())
        ShowDrivers(ii->second.nSoundSystem);

    m_btnDenoiseBtn.SetCheck(DEFAULT_DENOISE_ENABLE? BST_CHECKED : BST_UNCHECKED);
    m_btnEchoCancel.SetCheck(DEFAULT_ECHO_ENABLE? BST_CHECKED : BST_UNCHECKED);
    m_wndEchoCancelAlgo.SetCurSel(ECHOCANCEL_WEBRTC_AEC3);
    m_wndEchoCancelAlgo.EnableWindow(DEFAULT_ECHO_ENABLE);
    m_wndAGC.SetCheck(DEFAULT_AGC_ENABLE? BST_CHECKED : BST_UNCHECKED);
    m_wndMediaVsVoice.SetPos(DEFAULT_MEDIA_VS_VOICE);
}

void CSoundSysPage::OnBnClickedCheckEchochannel()
{
    m_bEchoCancel = m_btnEchoCancel.GetCheck() == BST_CHECKED;
    m_wndEchoCancelAlgo.EnableWindow(m_bEchoCancel);
}

void CSoundSysPage::OnBnClickedCheckDenoise()
{
    m_bDenoise = m_btnDenoiseBtn.GetCheck() == BST_CHECKED;
}

void CSoundSysPage::OnBnClickedCheckAgc()
{
    m_bAGC = m_wndAGC.GetCheck() == BST_CHECKED;
}

void CSoundSysPage::OnBnClickedButtonRefreshsnd()
{
    ClientFlags uFlags = TT_GetFlags(ttInst);

    TT_CloseSoundInputDevice(ttInst);
    TT_CloseSoundOutputDevice(ttInst);
    TT_CloseSoundDuplexDevices(ttInst);

    TT_RestartSoundSystem();

    BOOL bDuplex = (uFlags & CLIENT_SNDINOUTPUT_DUPLEX) == CLIENT_SNDINOUTPUT_DUPLEX;

    BOOL bSuccess = TRUE;
    if (m_nOrgInputDevice != UNDEFINED && !bDuplex &&
        ((uFlags & CLIENT_SNDINPUT_READY) == CLIENT_SNDINPUT_READY))
        bSuccess &= TT_InitSoundInputDevice(ttInst, m_nOrgInputDevice);

    if (m_nOrgOutputDevice != UNDEFINED && !bDuplex &&
        ((uFlags & CLIENT_SNDOUTPUT_READY) == CLIENT_SNDOUTPUT_READY))
        bSuccess &= TT_InitSoundOutputDevice(ttInst, m_nOrgOutputDevice);

    if (bDuplex)
        bSuccess &= TT_InitSoundDuplexDevices(ttInst, m_nOrgInputDevice, m_nOutputDevice);
    
    if (!bSuccess)
    {
        CString szError = LoadText(IDS_RESTARTAPPLICATION);
        CString szCaption = LoadText(IDS_SNDINITFAILED);
        MessageBox(szError, szCaption, MB_OK);
    }
    RefreshSoundDevices();
}
