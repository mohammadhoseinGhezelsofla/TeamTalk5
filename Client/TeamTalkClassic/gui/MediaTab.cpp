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
    if (WM_KEYFIRST <= pMsg->message && pMsg->message <= WM_KEYLAST)
        if (m_hAccel && ::TranslateAccelerator(AfxGetMainWnd()->m_hWnd, m_hAccel, pMsg))
            return TRUE;

    return CMyTab::PreTranslateMessage(pMsg);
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

    BOOL bUserSeeking = m_bSeekPending || ::GetCapture() == m_wndPosition.m_hWnd;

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
            // step by a fixed duration regardless of file length, i.e.
            // 250 msec per arrow key and 1 second per page key
            m_wndPosition.SetLineSize(max(1, int(INT64(MEDIAFILE_SLIDER_MAXIMUM) * 250 / mfi.uDurationMSec)));
            m_wndPosition.SetPageSize(max(1, int(INT64(MEDIAFILE_SLIDER_MAXIMUM) * 1000 / mfi.uDurationMSec)));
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
    if (m_wndPosition.IsWindowEnabled() != bPlaying)
        m_wndPosition.EnableWindow(bPlaying);
    m_wndStop.EnableWindow(bActive);
    m_wndPlay.EnableWindow(bActive || bAuthorized);
    m_wndOpen.EnableWindow(bAuthorized);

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
    m_wndVolume.EnableWindow(bVolume);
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
        UpdateElapsed(UINT32(m_mfi.uDurationMSec * percent));
        m_bSeekPending = TRUE;
        SetTimer(TIMER_MEDIAFILE_POSITION_ID, 500, NULL);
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
        if (m_bActive && m_pMainDlg)
        {
            double percent = m_wndPosition.GetPos() / double(MEDIAFILE_SLIDER_MAXIMUM);
            m_pMainDlg->SetMediaFilePosition(UINT32(m_mfi.uDurationMSec * percent));
        }
    }
}

void CMediaTab::OnBnClickedButtonPlay()
{
    if (m_bSeekPending)
    {
        KillTimer(TIMER_MEDIAFILE_POSITION_ID);
        m_bSeekPending = FALSE;
        if (m_bActive && m_pMainDlg)
        {
            double percent = m_wndPosition.GetPos() / double(MEDIAFILE_SLIDER_MAXIMUM);
            m_pMainDlg->SetMediaFilePosition(UINT32(m_mfi.uDurationMSec * percent));
        }
    }
    if (m_pMainDlg)
        m_pMainDlg->MediaPlayPause();
}

void CMediaTab::OnBnClickedButtonStop()
{
    if (m_pMainDlg)
        m_pMainDlg->MediaStop();
}

void CMediaTab::OnBnClickedButtonOpen()
{
    if (m_pMainDlg)
        m_pMainDlg->MediaOpen();
}
