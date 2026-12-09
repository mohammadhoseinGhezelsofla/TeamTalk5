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
#include "LoginInfoDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CLoginInfoDlg, CDialog)

CLoginInfoDlg::CLoginInfoDlg(const CString& szTitle, const CString& szDescription,
                             const CString& szUsername, const CString& szPassword,
                             bool bPasswordOnly, CWnd* pParent /*=NULL*/)
    : CDialog(CLoginInfoDlg::IDD, pParent)
    , m_szUsername(szUsername)
    , m_szPassword(szPassword)
    , m_szTitle(szTitle)
    , m_szDescription(szDescription)
    , m_bPasswordOnly(bPasswordOnly)
{
}

CLoginInfoDlg::~CLoginInfoDlg()
{
}

void CLoginInfoDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_LOGINUSERNAME, m_wndUsername);
    DDX_Control(pDX, IDC_EDIT_LOGINPASSWORD, m_wndPassword);
    DDX_Control(pDX, IDC_CHECK_LOGINSHOWPASSWORD, m_wndShowPassword);
    DDX_Text(pDX, IDC_EDIT_LOGINUSERNAME, m_szUsername);
    DDX_Text(pDX, IDC_EDIT_LOGINPASSWORD, m_szPassword);
}

BEGIN_MESSAGE_MAP(CLoginInfoDlg, CDialog)
    ON_BN_CLICKED(IDC_CHECK_LOGINSHOWPASSWORD, &CLoginInfoDlg::OnBnClickedShowPassword)
END_MESSAGE_MAP()

BOOL CLoginInfoDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    SetWindowText(m_szTitle);
    SetDlgItemText(IDC_STATIC_LOGINDESC, m_szDescription);
    m_cPasswordChar = m_wndPassword.GetPasswordChar();

    if (m_bPasswordOnly)
    {
        // move password controls to where username controls are
        CRect rcLabel, rcEdit, rcPwLabel, rcPwEdit;
        GetDlgItem(IDC_STATIC_LOGINUSERNAME)->GetWindowRect(rcLabel);
        m_wndUsername.GetWindowRect(rcEdit);
        ScreenToClient(rcLabel);
        ScreenToClient(rcEdit);
        GetDlgItem(IDC_STATIC_LOGINUSERNAME)->ShowWindow(SW_HIDE);
        m_wndUsername.ShowWindow(SW_HIDE);
        m_wndUsername.EnableWindow(FALSE);
        GetDlgItem(IDC_STATIC_LOGINPASSWORD)->GetWindowRect(rcPwLabel);
        ScreenToClient(rcPwLabel);
        int dy = rcPwLabel.top - rcLabel.top;
        for (int id : { IDC_STATIC_LOGINPASSWORD, IDC_EDIT_LOGINPASSWORD, IDC_CHECK_LOGINSHOWPASSWORD })
        {
            CRect rc;
            GetDlgItem(id)->GetWindowRect(rc);
            ScreenToClient(rc);
            rc.OffsetRect(0, -dy);
            GetDlgItem(id)->MoveWindow(rc);
        }
        m_wndPassword.SetFocus();
        m_wndPassword.SetSel(0, -1);
        return FALSE;
    }

    return TRUE;
}

void CLoginInfoDlg::OnBnClickedShowPassword()
{
    m_wndPassword.SetPasswordChar(m_wndShowPassword.GetCheck() == BST_CHECKED ? 0 : m_cPasswordChar);
    m_wndPassword.Invalidate();
}
