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

// MediaTab.cpp : implementation file
//

#include "stdafx.h"
#include "Resource.h"
#include "MediaTab.h"
#include "../TeamTalkDlg.h"

extern TTInstance* ttInst;

#define TIMER_MEDIAFILE_POSITION_ID 1
#define MEDIAFILE_VOLUME_TT_MAX 8000

static CString DurationToString(UINT32 uMSec)
{
    UINT32 uHours = uMSec / (60 * 60 * 1000);
    UINT32 uRemain = uMSec - (60 * 60 * 1000 * uHours);
    UINT32 uMinutes = uRemain / (60 * 1000);
    uRemain -= 60 * 1000 * uMinutes;
    UINT32 uSeconds = uRemain / 1000;
    UINT32 uRemainMSec = uRemain % 1000;

    CString szDuration;
    szDuration.Format(_T("%u:%02u:%02u.%03u"), uHours, uMinutes, uSeconds, uRemainMSec);
    return szDuration;
}

// CMediaTab dialog

IMPLEMENT_DYNAMIC(CMediaTab, CMyTab)
CMediaTab::CMediaTab(CWnd* pParent /*=NULL*/)
    : CMyTab(CMediaTab::IDD, pParent)
    , m_pMainDlg(NULL)
    , m_hAccel(0)
    , m_bActive(FALSE)
    , m_mfi()
    , m_bSeekPending(FALSE)
    , m_uSeekTargetMSec(0)
    , m_uSeekLockUntil(0)
{
}

CMediaTab::~CMediaTab()
{
}

void CMediaTab::DoDataExchange(CDataExchange* pDX)
{
    CMyTab::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_BUTTON_MEDIAPLAY, m_wndPlay);
    DDX_Control(pDX, IDC_BUTTON_MEDIASTOP, m_wndStop);
    DDX_Control(pDX, IDC_BUTTON_MEDIAOPEN, m_wndOpen);
    DDX_Control(pDX, IDC_SLIDER_MEDIAPOSITION, m_wndPosition);
    DDX_Control(pDX, IDC_EDIT_MEDIAELAPSED, m_wndElapsed);
    DDX_Control(pDX, IDC_SLIDER_MEDIAVOLUME, m_wndVolume);
    DDX_Control(pDX, IDC_EDIT_MEDIAVOLUME, m_wndVolumeLevel);
    DDX_Control(pDX, IDC_EDIT_MEDIAFILENAME, m_wndFileName);
    DDX_Control(pDX, IDC_EDIT_MEDIADURATION, m_wndDuration);
    DDX_Control(pDX, IDC_EDIT_MEDIAAUDIOFMT, m_wndAudioFormat);
    DDX_Control(pDX, IDC_EDIT_MEDIAVIDEOFMT, m_wndVideoFormat);
}

BEGIN_MESSAGE_MAP(CMediaTab, CMyTab)
    ON_WM_SIZE()
    ON_WM_HSCROLL()
    ON_WM_TIMER()
    ON_BN_CLICKED(IDC_BUTTON_MEDIAPLAY, &CMediaTab::OnBnClickedButtonPlay)
    ON_BN_CLICKED(IDC_BUTTON_MEDIASTOP, &CMediaTab::OnBnClickedButtonStop)
    ON_BN_CLICKED(IDC_BUTTON_MEDIAOPEN, &CMediaTab::OnBnClickedButtonOpen)
END_MESSAGE_MAP()

// CMediaTab message handlers

BOOL CMediaTab::OnInitDialog()
{
    CMyTab::OnInitDialog();

#define RESIZE_FULLWIDTH(id) \
        {id, {CResizer::eFixed, IDC_MAIN, CResizer::eLeft}, \
             {CResizer::eFixed, IDC_MAIN, CResizer::eTop}, \
             {CResizer::eFixed, IDC_MAIN, CResizer::eRight}, \
             {CResizer::eHeight, IDC_MAIN, CResizer::eTop}}
#define RESIZE_RIGHT(id) \
        {id, {CResizer::eWidth, IDC_MAIN, CResizer::eRight}, \
             {CResizer::eFixed, IDC_MAIN, CResizer::eTop}, \
             {CResizer::eFixed, IDC_MAIN, CResizer::eRight}, \
             {CResizer::eHeight, IDC_MAIN, CResizer::eTop}}

    static CResizer::CBorderInfo s_bi[] = {
        RESIZE_FULLWIDTH(IDC_SLIDER_MEDIAPOSITION),
        RESIZE_RIGHT(IDC_EDIT_MEDIAELAPSED),
        RESIZE_FULLWIDTH(IDC_SLIDER_MEDIAVOLUME),
        RESIZE_RIGHT(IDC_EDIT_MEDIAVOLUME),
        RESIZE_FULLWIDTH(IDC_EDIT_MEDIAFILENAME),
        RESIZE_FULLWIDTH(IDC_EDIT_MEDIADURATION),
        RESIZE_FULLWIDTH(IDC_EDIT_MEDIAAUDIOFMT),
        RESIZE_FULLWIDTH(IDC_EDIT_MEDIAVIDEOFMT),
    };
    const int nSize = sizeof(s_bi)/sizeof(s_bi[0]);
    m_resizer.Init(m_hWnd, NULL, s_bi, nSize);

    TRANSLATE(*this, IDD);

    m_wndPosition.SetRange(0, MEDIAFILE_SLIDER_MAXIMUM);

    SetAccessibleName(m_wndPosition, LoadText(IDC_STATIC_MEDIAPOSITION, _T("Position")));
    SetAccessibleName(m_wndElapsed, LoadText(IDC_STATIC_MEDIAPOSITION, _T("Position")));
    SetAccessibleName(m_wndVolume, LoadText(IDC_STATIC_MEDIAVOLUME, _T("Volume")));
    SetAccessibleName(m_wndVolumeLevel, LoadText(IDC_STATIC_MEDIAVOLUME, _T("Volume")));

    UpdateMediaFile(FALSE, MediaFileInfo(), MediaFilePlayback(), FALSE);

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

void CMediaTab::OnSize(UINT nType, int cx, int cy)
{
    CMyTab::OnSize(nType, cx, cy);

    m_resizer.Move();
}

BOOL CMediaTab::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN && pMsg->hwnd == m_wndPosition.GetSafeHwnd() &&
        m_bActive && m_mfi.uDurationMSec > 0)
    {
        BOOL bCtrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        BOOL bShift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        BOOL bAlt = (GetKeyState(VK_MENU) & 0x8000) != 0;
        INT64 nCur = (m_bSeekPending || GetTickCount64() < m_uSeekLockUntil) ?
                     INT64(m_uSeekTargetMSec) : INT64(m_mfi.uElapsedMSec);

        switch (pMsg->wParam)
        {
        case VK_LEFT :
        case VK_RIGHT :
        case VK_DOWN :
        case VK_UP :
        {
            INT64 dir = (pMsg->wParam == VK_RIGHT || pMsg->wParam == VK_UP) ? 1 : -1;
            INT64 step = 5000; // 5 seconds
            if (bCtrl && bAlt)
                step = 60000; // 1 minute
            else if (bCtrl)
                step = 30000; // 30 seconds
            else if (bShift)
                step = 15000; // 15 seconds
            SeekToMSec(nCur + dir * step);
            return TRUE;
        }
        case VK_PRIOR : // PageUp (+5%)
        case VK_NEXT :  // PageDown (-5%)
        {
            INT64 dir = (pMsg->wParam == VK_PRIOR) ? 1 : -1;
            INT64 step = max(INT64(1000), INT64(m_mfi.uDurationMSec) / 20);
            SeekToMSec(nCur + dir * step);
            return TRUE;
        }
        case VK_HOME :
            SeekToMSec(0);
            return TRUE;
        case VK_END :
            SeekToMSec(m_mfi.uDurationMSec);
            return TRUE;
        default :
            break;
        }
    }

    if (WM_KEYFIRST <= pMsg->message && pMsg->message <= WM_KEYLAST)
        if (m_hAccel && ::TranslateAccelerator(AfxGetMainWnd()->m_hWnd, m_hAccel, pMsg))
            return TRUE;

    return CMyTab::PreTranslateMessage(pMsg);
}

void CMediaTab::SeekToMSec(INT64 nTargetMSec)
{
    if (!m_bActive || m_mfi.uDurationMSec == 0)
        return;

    if (nTargetMSec < 0)
        nTargetMSec = 0;
    else if (nTargetMSec > INT64(m_mfi.uDurationMSec))
        nTargetMSec = INT64(m_mfi.uDurationMSec);

    m_uSeekTargetMSec = UINT32(nTargetMSec);
    m_bSeekPending = TRUE;
    m_uSeekLockUntil = GetTickCount64() + 1200;

    int nPos = int(MEDIAFILE_SLIDER_MAXIMUM * (double(m_uSeekTargetMSec) / double(m_mfi.uDurationMSec)));
    if (m_wndPosition.GetPos() != nPos)
        m_wndPosition.SetPos(nPos);
    UpdateElapsed(m_uSeekTargetMSec);
    SetTimer(TIMER_MEDIAFILE_POSITION_ID, 250, NULL);
}

void CMediaTab::UpdateElapsed(UINT32 uElapsedMSec)
{
    CString szElapsed = DurationToString(uElapsedMSec);
    CString szCur;
    m_wndElapsed.GetWindowText(szCur);
    if (szCur != szElapsed)
        m_wndElapsed.SetWindowText(szElapsed);
}

void CMediaTab::UpdateMediaFile(BOOL bActive, const MediaFileInfo& mfi,
                                const MediaFilePlayback& mfp, BOOL bAuthorized)
{
    if (!m_hWnd)
        return;

    UINT32 uPrevDuration = m_mfi.uDurationMSec;
    m_bActive = bActive;
    m_mfi = mfi;

    ULONGLONG uNow = GetTickCount64();
    if (!m_bSeekPending && uNow < m_uSeekLockUntil)
    {
        // release seek lock early once playback has caught up near target
        INT64 diff = INT64(mfi.uElapsedMSec) - INT64(m_uSeekTargetMSec);
        if (diff >= -2000 && diff <= 2000)
            m_uSeekLockUntil = 0;
    }
    BOOL bUserSeeking = m_bSeekPending || ::GetCapture() == m_wndPosition.m_hWnd || uNow < m_uSeekLockUntil;

    switch (mfi.nStatus)
    {
    case MFS_PAUSED :
    case MFS_PLAYING :
    case MFS_STARTED :
    {
        m_wndPlay.SetWindowText(mfi.nStatus == MFS_PAUSED ?
                                LoadText(IDS_MEDIAPLAY, _T("Play")) :
                                LoadText(IDS_MEDIAPAUSE, _T("Pause")));
        m_wndDuration.SetWindowText(DurationToString(mfi.uDurationMSec));
        if (mfi.uDurationMSec && mfi.uDurationMSec != uPrevDuration)
        {
            m_wndPosition.SetLineSize(max(1, int(INT64(MEDIAFILE_SLIDER_MAXIMUM) * 5000 / mfi.uDurationMSec)));
            m_wndPosition.SetPageSize(MEDIAFILE_SLIDER_MAXIMUM / 20);
        }
        if (!bUserSeeking)
        {
            UpdateElapsed(mfi.uElapsedMSec);
            if (mfi.uDurationMSec)
            {
                double percent = mfi.uElapsedMSec / double(mfi.uDurationMSec);
                int nNewPos = int(MEDIAFILE_SLIDER_MAXIMUM * percent);
                if (m_wndPosition.GetPos() != nNewPos)
                    m_wndPosition.SetPos(nNewPos);
            }
        }

        CString szAudioFormat, szVideoFormat;
        if (mfi.audioFmt.nAudioFmt != AFF_NONE)
            szAudioFormat.Format(_T("%d Hz, %s"), mfi.audioFmt.nSampleRate,
                                 (mfi.audioFmt.nChannels == 2 ? LoadText(IDS_STREAMDLGSTEREO, _T("Stereo")) : LoadText(IDS_STREAMDLGMONO, _T("Mono"))).GetString());
        if (mfi.videoFmt.picFourCC != FOURCC_NONE && mfi.videoFmt.nFPS_Denominator)
        {
            double fps = (double)mfi.videoFmt.nFPS_Numerator / (double)mfi.videoFmt.nFPS_Denominator;
            szVideoFormat.Format(_T("%dx%d %d FPS"), mfi.videoFmt.nWidth, mfi.videoFmt.nHeight, (int)fps);
        }
        m_wndAudioFormat.SetWindowText(szAudioFormat);
        m_wndVideoFormat.SetWindowText(szVideoFormat);
        break;
    }
    case MFS_CLOSED :
    case MFS_ERROR :
    case MFS_ABORTED :
    case MFS_FINISHED :
    default :
        m_wndPlay.SetWindowText(LoadText(IDS_MEDIAPLAY, _T("Play")));
        m_wndDuration.SetWindowText(DurationToString(0));
        if (!bUserSeeking)
        {
            UpdateElapsed(0);
            m_wndPosition.SetPos(0);
        }
        m_wndAudioFormat.SetWindowText(_T(""));
        m_wndVideoFormat.SetWindowText(_T(""));
        break;
    }

    m_wndFileName.SetWindowText(bActive ? CString(::PathFindFileName(mfi.szFileName)) : CString());

    BOOL bPlaying = bActive && (mfi.nStatus == MFS_PLAYING || mfi.nStatus == MFS_PAUSED || mfi.nStatus == MFS_STARTED);
    BOOL bCanPlay = bActive || bAuthorized;
    auto safeEnable = [&](CWnd& wnd, BOOL bEnable)
    {
        if (!bEnable && ::GetFocus() == wnd.m_hWnd)
        {
            if (bCanPlay && wnd.m_hWnd != m_wndPlay.m_hWnd)
                m_wndPlay.SetFocus();
            else if (bAuthorized && wnd.m_hWnd != m_wndOpen.m_hWnd)
                m_wndOpen.SetFocus();
            else
                SetFocus();
        }
        if (wnd.IsWindowEnabled() != bEnable)
            wnd.EnableWindow(bEnable);
    };

    safeEnable(m_wndPlay, bCanPlay);
    safeEnable(m_wndOpen, bAuthorized);
    safeEnable(m_wndPosition, bPlaying);
    safeEnable(m_wndStop, bActive);

    // volume of media file stream depends on audio preprocessor
    int nMin = 0, nMax = 0, nPos = 0, nPercent = 100;
    BOOL bVolume = FALSE;
    switch (mfp.audioPreprocessor.nPreprocessor)
    {
    case SPEEXDSP_AUDIOPREPROCESSOR :
        bVolume = mfp.audioPreprocessor.speexdsp.bEnableAGC;
        nMin = 0;
        nMax = 0x8000;
        nPos = mfp.audioPreprocessor.speexdsp.nGainLevel;
        nPercent = 100 * nPos / DEFAULT_SPEEXDSP_AGC_GAINLEVEL;
        break;
    case TEAMTALK_AUDIOPREPROCESSOR :
        bVolume = TRUE;
        nMin = SOUND_GAIN_MIN;
        nMax = MEDIAFILE_VOLUME_TT_MAX;
        nPos = mfp.audioPreprocessor.ttpreprocessor.nGainLevel;
        nPercent = 100 * nPos / SOUND_GAIN_DEFAULT;
        break;
    default :
        break;
    }
    bVolume = bVolume && bActive;
    safeEnable(m_wndVolume, bVolume);
    if (::GetCapture() != m_wndVolume.m_hWnd)
    {
        if (m_wndVolume.GetRangeMin() != nMin || m_wndVolume.GetRangeMax() != nMax)
        {
            m_wndVolume.SetRange(nMin, nMax, TRUE);
            // the range differs per preprocessor, so step by proportion
            m_wndVolume.SetLineSize(max(1, (nMax - nMin) / 100));
            m_wndVolume.SetPageSize(max(1, (nMax - nMin) / 10));
        }
        if (m_wndVolume.GetPos() != nPos)
            m_wndVolume.SetPos(nPos);
    }
    CString szPercent;
    szPercent.Format(_T("%d %%"), nPercent);
    m_wndVolumeLevel.SetWindowText(szPercent);
}

void CMediaTab::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    CMyTab::OnHScroll(nSBCode, nPos, pScrollBar);

    if (!pScrollBar || nSBCode == TB_ENDTRACK || !m_bActive)
        return;

    if (pScrollBar->m_hWnd == m_wndPosition.m_hWnd)
    {
        // apply new position when user stops moving the slider
        double percent = m_wndPosition.GetPos() / double(MEDIAFILE_SLIDER_MAXIMUM);
        m_uSeekTargetMSec = UINT32(m_mfi.uDurationMSec * percent);
        UpdateElapsed(m_uSeekTargetMSec);
        m_bSeekPending = TRUE;
        m_uSeekLockUntil = GetTickCount64() + 1200;
        SetTimer(TIMER_MEDIAFILE_POSITION_ID, 250, NULL);
    }
    else if (pScrollBar->m_hWnd == m_wndVolume.m_hWnd && m_pMainDlg)
    {
        m_pMainDlg->SetMediaFileVolume(m_wndVolume.GetPos());
    }
}

void CMediaTab::OnTimer(UINT_PTR nIDEvent)
{
    CMyTab::OnTimer(nIDEvent);

    if (nIDEvent == TIMER_MEDIAFILE_POSITION_ID)
    {
        KillTimer(TIMER_MEDIAFILE_POSITION_ID);
        m_bSeekPending = FALSE;
        m_uSeekLockUntil = GetTickCount64() + 1200;
        if (m_bActive && m_pMainDlg)
            m_pMainDlg->SetMediaFilePosition(m_uSeekTargetMSec);
    }
}

void CMediaTab::OnBnClickedButtonPlay()
{
    if (m_bSeekPending)
    {
        KillTimer(TIMER_MEDIAFILE_POSITION_ID);
        m_bSeekPending = FALSE;
        m_uSeekLockUntil = GetTickCount64() + 1200;
        if (m_bActive && m_pMainDlg)
            m_pMainDlg->SetMediaFilePosition(m_uSeekTargetMSec);
    }
    if (m_pMainDlg)
        m_pMainDlg->MediaPlayPause();
}

void CMediaTab::OnBnClickedButtonStop()
{
    KillTimer(TIMER_MEDIAFILE_POSITION_ID);
    m_bSeekPending = FALSE;
    m_uSeekLockUntil = 0;
    if (::GetFocus() == m_wndStop.m_hWnd && m_wndPlay.IsWindowEnabled())
        m_wndPlay.SetFocus();
    if (m_pMainDlg)
        m_pMainDlg->MediaStop();
}

void CMediaTab::OnBnClickedButtonOpen()
{
    if (m_pMainDlg)
        m_pMainDlg->MediaOpen();
}
