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
#include "UserInfoDlg.h"
#include <AppInfo.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern TTInstance* ttInst;

// CUserInfoDlg dialog

IMPLEMENT_DYNAMIC(CUserInfoDlg, CDialog)
CUserInfoDlg::CUserInfoDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CUserInfoDlg::IDD, pParent)
    , m_nUserID(0)
    , m_szNick(_T(""))
    , m_szPacketloss(_T(""))
    , m_nPortNumber(0)
    , m_szVersion(_T(""))
    , m_szUsername(_T(""))
    , m_szUserType(_T(""))
    , m_szIPAddr(_T(""))
    , m_szMFVideoLoss(_T(""))
    , m_szMFAudioLoss(_T(""))
    , m_szClientName(_T(""))
{
}

CUserInfoDlg::~CUserInfoDlg()
{
}

void CUserInfoDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT_USERID, m_nUserID);
    DDX_Text(pDX, IDC_EDIT_NICKNAME, m_szNick);
    DDX_Text(pDX, IDC_STATIC_VOICELOSS, m_szPacketloss);
    DDX_Text(pDX, IDC_EDIT_CLIENTVER, m_szVersion);
    DDX_Text(pDX, IDC_EDIT_USERNAME, m_szUsername);
    DDX_Text(pDX, IDC_EDIT_USERTYPE, m_szUserType);
    DDX_Text(pDX, IDC_EDIT_IPADDR, m_szIPAddr);
    DDX_Text(pDX, IDC_STATIC_MFVIDEOLOSS, m_szMFVideoLoss);
    DDX_Text(pDX, IDC_STATIC_MFAUDIOLOSS, m_szMFAudioLoss);
    DDX_Control(pDX, IDC_STATIC_VOICELOSS, m_wndVoiceLoss);
    DDX_Control(pDX, IDC_STATIC_MFAUDIOLOSS, m_wndMFAudioLoss);
    DDX_Control(pDX, IDC_STATIC_MFVIDEOLOSS, m_wndMFVideoLoss);
    DDX_Text(pDX, IDC_EDIT_CLIENTNAME, m_szClientName);
}

BEGIN_MESSAGE_MAP(CUserInfoDlg, CDialog)
    ON_BN_CLICKED(IDOK, &CUserInfoDlg::OnBnClickedOk)
    ON_BN_CLICKED(IDC_BUTTON_COPYUSERINFO, &CUserInfoDlg::OnBnClickedButtonCopyuserinfo)
    ON_WM_TIMER()
END_MESSAGE_MAP()

// CUserInfoDlg message handlers

BOOL CUserInfoDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    // only show available info, i.e. IP-address requires ban-right
    if (m_szIPAddr.IsEmpty())
        HideRow(IDC_STATIC_IPADDR, IDC_EDIT_IPADDR, IDC_EDIT_CLIENTNAME);

    UpdateStats();

    SetTimer(0, 1000, NULL);

    return TRUE;
}

void CUserInfoDlg::HideRow(UINT nLabelID, UINT nValueID, UINT nNextValueID)
{
    CWnd* pLabel = GetDlgItem(nLabelID);
    CWnd* pValue = GetDlgItem(nValueID);
    CWnd* pNext = GetDlgItem(nNextValueID);
    if (!pLabel || !pValue || !pNext)
        return;

    CRect rcValue, rcNext;
    pValue->GetWindowRect(rcValue);
    pNext->GetWindowRect(rcNext);
    int nRowHeight = rcNext.top - rcValue.top;
    int nRowTop = rcValue.top;

    pLabel->ShowWindow(SW_HIDE);
    pValue->ShowWindow(SW_HIDE);

    // move all controls below hidden row up
    for (CWnd* pChild = GetWindow(GW_CHILD); pChild; pChild = pChild->GetNextWindow())
    {
        if (pChild == pLabel || pChild == pValue)
            continue;
        CRect rc;
        pChild->GetWindowRect(rc);
        if (rc.top > nRowTop)
        {
            ScreenToClient(rc);
            rc.OffsetRect(0, -nRowHeight);
            pChild->MoveWindow(rc);
        }
    }

    CRect rcWnd;
    GetWindowRect(rcWnd);
    SetWindowPos(NULL, 0, 0, rcWnd.Width(), rcWnd.Height() - nRowHeight, SWP_NOMOVE | SWP_NOZORDER);
}

void CUserInfoDlg::OnBnClickedButtonCopyuserinfo()
{
    // copy all visible info as "Label: value" lines
    static const UINT rows[][2] = {
        { IDC_STATIC_USERID, IDC_EDIT_USERID },
        { IDC_STATIC_NICKNAME, IDC_EDIT_NICKNAME },
        { IDC_STATIC_USERNAME, IDC_EDIT_USERNAME },
        { IDC_STATIC_USERTYPE, IDC_EDIT_USERTYPE },
        { IDC_STATIC_IPADDR, IDC_EDIT_IPADDR },
        { IDC_STATIC_CLIENTNAME, IDC_EDIT_CLIENTNAME },
        { IDC_STATIC_CLIENTVER, IDC_EDIT_CLIENTVER },
        { IDC_STATIC_PACKETLOSS, IDC_STATIC_VOICELOSS },
        { IDC_STATIC_SMFAUDIO, IDC_STATIC_MFAUDIOLOSS },
        { IDC_STATIC_MFVFLOSS, IDC_STATIC_MFVIDEOLOSS },
    };

    CString szText;
    for (const auto& row : rows)
    {
        CWnd* pLabel = GetDlgItem(row[0]);
        CWnd* pValue = GetDlgItem(row[1]);
        if (!pLabel || !pValue || !pValue->IsWindowVisible())
            continue;
        CString szLabel, szValue;
        pLabel->GetWindowText(szLabel);
        pValue->GetWindowText(szValue);
        if (szText.GetLength())
            szText += _T("\r\n");
        szText += StripAmpersand(szLabel) + _T(": ") + szValue;
    }
    CopyTextToClipboard(this, szText);
}

void CUserInfoDlg::OnBnClickedOk()
{
    CDialog::OnOK();
}

void CUserInfoDlg::OnTimer(UINT_PTR nIDEvent)
{
    CDialog::OnTimer(nIDEvent);

    UpdateStats();
}

void CUserInfoDlg::UpdateStats()
{
    CString s;
    UserStatistics stats;
    if(TT_GetUserStatistics(ttInst, m_nUserID, &stats))
    {
        s.Format(_T("%I64d/%I64d"), stats.nVoicePacketsLost, stats.nVoicePacketsRecv + stats.nVoicePacketsLost);
        m_wndVoiceLoss.SetWindowText(s);
        s.Format(_T("%I64d/%I64d"), stats.nMediaFileAudioPacketsLost, stats.nMediaFileAudioPacketsRecv + stats.nMediaFileAudioPacketsLost);
        m_wndMFAudioLoss.SetWindowText(s);
        s.Format(_T("%I64d/%I64d"), stats.nMediaFileVideoFramesLost, stats.nMediaFileVideoFramesRecv + stats.nMediaFileVideoFramesLost);
        m_wndMFVideoLoss.SetWindowText(s);
    }
}
