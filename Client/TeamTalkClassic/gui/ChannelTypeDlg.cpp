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
#include "ChannelTypeDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace {
    const struct { int nCtrlID; UINT32 uType; } g_ChannelTypes[] =
    {
        { IDC_CHECK_CHANTYPE_PERMANENT, CHANNEL_PERMANENT },
        { IDC_CHECK_CHANTYPE_SOLO, CHANNEL_SOLO_TRANSMIT },
        { IDC_CHECK_CHANTYPE_CLASSROOM, CHANNEL_CLASSROOM },
        { IDC_CHECK_CHANTYPE_OPRECVONLY, CHANNEL_OPERATOR_RECVONLY },
        { IDC_CHECK_CHANTYPE_NOVOICEACT, CHANNEL_NO_VOICEACTIVATION },
        { IDC_CHECK_CHANTYPE_NORECORD, CHANNEL_NO_RECORDING },
        { IDC_CHECK_CHANTYPE_HIDDEN, CHANNEL_HIDDEN },
    };
}

IMPLEMENT_DYNAMIC(CChannelTypeDlg, CDialog)

CChannelTypeDlg::CChannelTypeDlg(UINT32 uChannelType, CWnd* pParent /*=NULL*/)
    : CDialog(CChannelTypeDlg::IDD, pParent)
    , m_uChannelType(uChannelType)
{
}

CChannelTypeDlg::~CChannelTypeDlg()
{
}

void CChannelTypeDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CChannelTypeDlg, CDialog)
END_MESSAGE_MAP()

BOOL CChannelTypeDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    for (const auto& ct : g_ChannelTypes)
        CheckDlgButton(ct.nCtrlID, (m_uChannelType & ct.uType) ? BST_CHECKED : BST_UNCHECKED);

    return TRUE;
}

void CChannelTypeDlg::OnOK()
{
    m_uChannelType = 0;
    for (const auto& ct : g_ChannelTypes)
    {
        if (IsDlgButtonChecked(ct.nCtrlID) == BST_CHECKED)
            m_uChannelType |= ct.uType;
    }
    CDialog::OnOK();
}

CString CChannelTypeDlg::ChannelTypeText(UINT32 uChannelType)
{
    const struct { UINT32 uType; UINT nID; LPCTSTR szDefault; } names[] =
    {
        { CHANNEL_PERMANENT, IDS_CHANTYPE_PERMANENT, _T("Permanent") },
        { CHANNEL_SOLO_TRANSMIT, IDS_CHANTYPE_SOLO, _T("No interruptions") },
        { CHANNEL_CLASSROOM, IDS_CHANTYPE_CLASSROOM, _T("Classroom") },
        { CHANNEL_OPERATOR_RECVONLY, IDS_CHANTYPE_OPRECVONLY, _T("Operator receive only") },
        { CHANNEL_NO_VOICEACTIVATION, IDS_CHANTYPE_NOVOICEACT, _T("No voice activation") },
        { CHANNEL_NO_RECORDING, IDS_CHANTYPE_NORECORD, _T("No recording") },
        { CHANNEL_HIDDEN, IDS_CHANTYPE_HIDDEN, _T("Hidden") },
    };
    CString szText;
    for (const auto& n : names)
    {
        if (uChannelType & n.uType)
        {
            if (szText.GetLength())
                szText += _T(", ");
            szText += LoadText(n.nID, n.szDefault);
        }
    }
    if (szText.IsEmpty())
        szText = LoadText(IDS_CHANTYPE_DEFAULT, _T("Default"));
    return szText;
}
