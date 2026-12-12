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

#pragma once
#include "afxcmn.h"

#include "Resizer.h"
#include "MyTab.h"

#define MEDIAFILE_SLIDER_MAXIMUM 10000

class CTeamTalkDlg;

// CMediaTab dialog - controls streaming of media file to channel

class CMediaTab : public CMyTab
{
    DECLARE_DYNAMIC(CMediaTab)

public:
    CMediaTab(CWnd* pParent = NULL);   // standard constructor
    virtual ~CMediaTab();

// Dialog Data
    enum { IDD = IDD_TAB_MEDIA };

    // update controls from state of media file stream
    void UpdateMediaFile(BOOL bActive, const MediaFileInfo& mfi,
                         const MediaFilePlayback& mfp, BOOL bAuthorized);

    CTeamTalkDlg* m_pMainDlg;
    HACCEL m_hAccel; // accelerator table

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

    DECLARE_MESSAGE_MAP()

    void UpdateElapsed(UINT32 uElapsedMSec);
    void SeekToMSec(INT64 nTargetMSec);

    CResizer m_resizer;
    BOOL m_bActive;
    MediaFileInfo m_mfi;
    BOOL m_bSeekPending;
    UINT32 m_uSeekTargetMSec;
    ULONGLONG m_uSeekLockUntil;

public:
    virtual BOOL OnInitDialog();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnBnClickedButtonPlay();
    afx_msg void OnBnClickedButtonStop();
    afx_msg void OnBnClickedButtonOpen();

    CButton m_wndPlay;
    CButton m_wndStop;
    CButton m_wndOpen;
    CSliderCtrl m_wndPosition;
    CEdit m_wndElapsed;
    CSliderCtrl m_wndVolume;
    CEdit m_wndVolumeLevel;
    CEdit m_wndFileName;
    CEdit m_wndDuration;
    CEdit m_wndAudioFormat;
    CEdit m_wndVideoFormat;
};
