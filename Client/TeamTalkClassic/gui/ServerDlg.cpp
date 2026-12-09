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

// ServerDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Resource.h"
#include "ServerDlg.h"
#include "ChannelTypeDlg.h"
#include "EncryptionSetupDlg.h"
#include "AppInfo.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

using namespace teamtalk;

IMPLEMENT_DYNAMIC(CServerDlg, CDialog)

CServerDlg::CServerDlg(ServerDlgType type, const HostEntry& entry,
                       ClientXML* xmlSettings, CWnd* pParent /*=NULL*/)
    : CDialog(CServerDlg::IDD, pParent)
    , m_hostentry(entry)
    , m_type(type)
    , m_pSettings(xmlSettings)
{
    m_encryption = entry.bEncrypted ? entry.encryption : HostEncryption();
    m_szOrigName = STR_UTF8(entry.szEntryName.c_str());
}

CServerDlg::~CServerDlg()
{
}

void CServerDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_ENTRYNAME, m_wndEntryName);
    DDX_Control(pDX, IDC_EDIT_HOSTADDR, m_wndHostAddress);
    DDX_Control(pDX, IDC_EDIT_HOSTTCPPORT, m_wndHostPort);
    DDX_Control(pDX, IDC_EDIT_HOSTUDPPORT, m_wndHostUdpPort);
    DDX_Control(pDX, IDC_CHECK_ENCRYPTED, m_wndEncrypted);
    DDX_Control(pDX, IDC_BUTTON_ENCSETUP, m_wndEncSetup);
    DDX_Control(pDX, IDC_COMBO_USERNAME, m_wndUsername);
    DDX_Control(pDX, IDC_EDIT_PASSWORD, m_wndPassword);
    DDX_Control(pDX, IDC_CHECK_SHOWPASSWORD, m_wndShowPassword);
    DDX_Control(pDX, IDC_EDIT_NICKNAME, m_wndNickname);
    DDX_Control(pDX, IDC_EDIT_SRVSTATUSMSG, m_wndStatusMsg);
    DDX_Control(pDX, IDC_EDIT_CHANNEL, m_wndChannel);
    DDX_Control(pDX, IDC_EDIT_CHPASSWD, m_wndChPasswd);
    DDX_Control(pDX, IDC_CHECK_SHOWCHPASSWORD, m_wndShowChPassword);
    DDX_Control(pDX, IDC_CHECK_CONNECTSERVER, m_wndConnect);
    DDX_Control(pDX, IDC_CHECK_JOINLASTCHANNEL, m_wndJoinLastChannel);
    DDX_Control(pDX, IDC_BUTTON_SRVCHANTYPE, m_wndChannelType);
}

BEGIN_MESSAGE_MAP(CServerDlg, CDialog)
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDC_CHECK_ENCRYPTED, &CServerDlg::OnBnClickedCheckEncrypted)
    ON_BN_CLICKED(IDC_BUTTON_ENCSETUP, &CServerDlg::OnBnClickedButtonEncsetup)
    ON_CBN_EDITCHANGE(IDC_COMBO_USERNAME, &CServerDlg::OnCbnEditchangeComboUsername)
    ON_CBN_SELCHANGE(IDC_COMBO_USERNAME, &CServerDlg::OnCbnEditchangeComboUsername)
    ON_CBN_KILLFOCUS(IDC_COMBO_USERNAME, &CServerDlg::OnCbnEditchangeComboUsername)
    ON_BN_CLICKED(IDC_CHECK_SHOWPASSWORD, &CServerDlg::OnBnClickedCheckShowpassword)
    ON_BN_CLICKED(IDC_CHECK_SHOWCHPASSWORD, &CServerDlg::OnBnClickedCheckShowpassword)
    ON_EN_SETFOCUS(IDC_EDIT_ENTRYNAME, &CServerDlg::OnEnSetfocusEditEntryname)
    ON_BN_CLICKED(IDC_CHECK_JOINLASTCHANNEL, &CServerDlg::OnBnClickedJoinLastChannel)
    ON_BN_CLICKED(IDC_BUTTON_SRVCHANTYPE, &CServerDlg::OnBnClickedChannelType)
END_MESSAGE_MAP()

BOOL CServerDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);
    RestoreDialogPlacement(this, "serverdlg");

    m_cPasswordChar = m_wndPassword.GetPasswordChar();
    m_wndUsername.AddString(_T(WEBLOGIN_BEARWARE_USERNAME));

    switch (m_type)
    {
    case SERVER_CREATE :
        SetWindowText(LoadText(IDS_SERVERDLGADD, _T("Add Server")));
        break;
    case SERVER_UPDATE :
        SetWindowText(LoadText(IDS_SERVERDLGEDIT, _T("Edit Server")));
        break;
    case SERVER_READONLY :
        SetWindowText(LoadText(IDS_SERVERDLGVIEW, _T("View Server Information")));
        break;
    }

    if (m_type == SERVER_READONLY)
    {
        m_wndEntryName.SetReadOnly(TRUE);
        m_wndHostAddress.SetReadOnly(TRUE);
        m_wndHostPort.SetReadOnly(TRUE);
        m_wndHostUdpPort.SetReadOnly(TRUE);
        m_wndEncrypted.EnableWindow(FALSE);
        m_wndUsername.EnableWindow(FALSE);
        m_wndPassword.SetReadOnly(TRUE);
        m_wndNickname.SetReadOnly(TRUE);
        m_wndStatusMsg.SetReadOnly(TRUE);
        m_wndChannel.SetReadOnly(TRUE);
        m_wndChPasswd.SetReadOnly(TRUE);
        m_wndJoinLastChannel.EnableWindow(FALSE);
        m_wndConnect.EnableWindow(FALSE);
        GetDlgItem(IDOK)->ShowWindow(SW_HIDE);
        GetDlgItem(IDCANCEL)->SetWindowText(LoadText(IDS_HOSTMANAGERCLOSE, _T("&Close")));
    }
    else
    {
        GetDlgItem(IDOK)->SetWindowText(LoadText(IDS_SERVERDLGSAVE, _T("&Save and Close")));
        GetDlgItem(IDCANCEL)->SetWindowText(LoadText(IDS_SERVERDLGCLOSENOSAVE, _T("&Close without saving")));
    }

    int nTcpPort = m_hostentry.nTcpPort ? m_hostentry.nTcpPort : DEFAULT_TEAMTALK_TCPPORT;
    int nUdpPort = m_hostentry.nUdpPort ? m_hostentry.nUdpPort : DEFAULT_TEAMTALK_UDPPORT;
    m_wndEntryName.SetWindowText(STR_UTF8(m_hostentry.szEntryName.c_str()));
    m_wndHostAddress.SetWindowText(STR_UTF8(m_hostentry.szAddress.c_str()));
    SetWindowNumber(m_wndHostPort, nTcpPort);
    SetWindowNumber(m_wndHostUdpPort, nUdpPort);
    m_wndEncrypted.SetCheck(m_hostentry.bEncrypted ? BST_CHECKED : BST_UNCHECKED);
    m_wndUsername.SetWindowText(STR_UTF8(m_hostentry.szUsername.c_str()));
    m_wndPassword.SetWindowText(STR_UTF8(m_hostentry.szPassword.c_str()));
    m_wndNickname.SetWindowText(STR_UTF8(m_hostentry.szNickname.c_str()));
    m_wndStatusMsg.SetWindowText(STR_UTF8(m_hostentry.szStatusMsg.c_str()));
    m_wndChannel.SetWindowText(STR_UTF8(m_hostentry.szChannel.c_str()));
    m_wndChPasswd.SetWindowText(STR_UTF8(m_hostentry.szChPasswd.c_str()));
    m_wndJoinLastChannel.SetCheck(m_hostentry.bJoinLastChannel ? BST_CHECKED : BST_UNCHECKED);
    m_uChannelType = m_hostentry.uChannelType;
    UpdateChannelTypeText();

    OnBnClickedCheckEncrypted();
    UpdateChannelControls();
    OnCbnEditchangeComboUsername();

    // join code is only shown for servers published with join code
    SetDlgItemText(IDC_EDIT_JOINCODE, STR_UTF8(m_hostentry.szJoinCode.c_str()));
    if (m_hostentry.szJoinCode.empty())
    {
        CRect rcCode, rcGroup;
        GetDlgItem(IDC_EDIT_JOINCODE)->GetWindowRect(rcCode);
        GetDlgItem(IDC_STATIC_OPTAUTH)->GetWindowRect(rcGroup);
        int dy = rcGroup.top - rcCode.top;
        GetDlgItem(IDC_STATIC_JOINCODE)->ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_JOINCODE)->ShowWindow(SW_HIDE);
        for (CWnd* pChild = GetWindow(GW_CHILD); pChild; pChild = pChild->GetWindow(GW_HWNDNEXT))
        {
            CRect rc;
            pChild->GetWindowRect(rc);
            if (rc.top >= rcGroup.top)
            {
                ScreenToClient(rc);
                rc.OffsetRect(0, -dy);
                pChild->MoveWindow(rc);
            }
        }
        CRect rcWnd;
        GetWindowRect(rcWnd);
        SetWindowPos(NULL, 0, 0, rcWnd.Width(), rcWnd.Height() - dy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    return TRUE;  // return TRUE unless you set the focus to a control
}

void CServerDlg::OnDestroy()
{
    SaveDialogPlacement(this, "serverdlg");
    CDialog::OnDestroy();
}

void CServerDlg::GetHostEntry(HostEntry& entry)
{
    CString szText;
    m_wndEntryName.GetWindowText(szText);
    szText.Trim();
    entry.szEntryName = STR_UTF8(szText);
    m_wndHostAddress.GetWindowText(szText);
    szText.Trim();
    entry.szAddress = STR_UTF8(szText);
    entry.nTcpPort = GetWindowNumber(m_wndHostPort);
    entry.nUdpPort = GetWindowNumber(m_wndHostUdpPort);
    entry.bEncrypted = m_wndEncrypted.GetCheck() == BST_CHECKED;
    entry.encryption = entry.bEncrypted ? m_encryption : HostEncryption();
    m_wndUsername.GetWindowText(szText);
    szText.Trim();
    entry.szUsername = STR_UTF8(szText);
    if (IsWebLogin(szText))
        entry.szPassword.clear();
    else
    {
        m_wndPassword.GetWindowText(szText);
        entry.szPassword = STR_UTF8(szText);
    }
    m_wndNickname.GetWindowText(szText);
    entry.szNickname = STR_UTF8(szText);
    m_wndStatusMsg.GetWindowText(szText);
    entry.szStatusMsg = STR_UTF8(szText);
    m_wndChannel.GetWindowText(szText);
    szText.Trim();
    entry.szChannel = STR_UTF8(szText);
    m_wndChPasswd.GetWindowText(szText);
    entry.szChPasswd = STR_UTF8(szText);
    entry.bJoinLastChannel = m_wndJoinLastChannel.GetCheck() == BST_CHECKED;
    entry.uChannelType = m_uChannelType;
}

void CServerDlg::UpdateChannelControls()
{
    // channel is updated with last joined channel on disconnect
    BOOL bLastChannel = m_wndJoinLastChannel.GetCheck() == BST_CHECKED;
    m_wndChannel.SetReadOnly(bLastChannel || m_type == SERVER_READONLY);
    m_wndChPasswd.SetReadOnly(bLastChannel || m_type == SERVER_READONLY);
    m_wndChannelType.EnableWindow(!bLastChannel && m_type != SERVER_READONLY);
}

void CServerDlg::UpdateChannelTypeText()
{
    CString szText = CChannelTypeDlg::ChannelTypeText(m_uChannelType);
    m_wndChannelType.SetWindowText(szText);
    // button text is the channel types so include label for screen readers
    CString szLabel;
    GetDlgItemText(IDC_STATIC_SRVCHANTYPE, szLabel);
    SetAccessibleName(m_wndChannelType, szLabel + _T(": ") + szText);
}

void CServerDlg::OnBnClickedChannelType()
{
    // channel type used when creating a missing channel
    CChannelTypeDlg dlg(m_uChannelType, this);
    if (dlg.DoModal() == IDOK)
    {
        m_uChannelType = dlg.m_uChannelType;
        UpdateChannelTypeText();
    }
}

void CServerDlg::OnBnClickedJoinLastChannel()
{
    if (m_wndJoinLastChannel.GetCheck() != BST_CHECKED)
    {
        m_wndChannel.SetWindowText(_T(""));
        m_wndChPasswd.SetWindowText(_T(""));
    }
    UpdateChannelControls();
}

CString CServerDlg::GenerateEntryName()
{
    CString szName, szHost, szUsername, szPort;
    m_wndHostAddress.GetWindowText(szHost);
    m_wndUsername.GetWindowText(szUsername);
    m_wndHostPort.GetWindowText(szPort);
    szHost.Trim();
    szUsername.Trim();
    if (szHost.IsEmpty())
        return szName;
    if (szUsername.GetLength())
        szName.Format(_T("%s@%s:%s"), szUsername, szHost, szPort);
    else
        szName.Format(_T("%s:%s"), szHost, szPort);
    return szName;
}

void CServerDlg::OnOK()
{
    CString szName;
    m_wndEntryName.GetWindowText(szName);
    szName.Trim();
    if (szName.IsEmpty())
    {
        m_wndEntryName.SetWindowText(GenerateEntryName());
        m_wndEntryName.SetFocus();
        return;
    }

    HostEntry entry = m_hostentry;
    GetHostEntry(entry);
    if (entry.szAddress.empty() ||
        entry.nTcpPort <= 0 || entry.nTcpPort > 65535 ||
        entry.nUdpPort <= 0 || entry.nUdpPort > 65535)
    {
        AfxMessageBox(LoadText(IDS_HOSTMANAGERFILLALLFIELDS, _T("Please fill in all the required fields.\r\n- Entry name\r\n- Host address\r\n- TCP port\r\n- UDP port\r\n")));
        return;
    }

    // name must be unique unless an existing entry keeps its name
    HostEntry existing;
    bool bRename = m_type != SERVER_UPDATE || szName.CompareNoCase(m_szOrigName) != 0;
    if (bRename && m_pSettings && m_pSettings->GetHostManagerEntry(entry.szEntryName, existing))
    {
        MessageBox(LoadText(IDS_SERVERDLGNAMEUSED, _T("Another server with this name already exists. Please use a different name.")),
                   LoadText(IDS_SERVERDLGNAMEUSEDTITLE, _T("Name already used")), MB_ICONERROR);
        return;
    }

    m_hostentry = entry;
    m_bConnect = m_wndConnect.GetCheck() == BST_CHECKED;
    CDialog::OnOK();
}

void CServerDlg::OnCancel()
{
    // "Connect to server on exit" also works when closing without saving
    if (m_type != SERVER_READONLY)
        GetHostEntry(m_hostentry);
    m_bConnect = m_wndConnect.GetCheck() == BST_CHECKED && m_hostentry.szAddress.size();
    CDialog::OnCancel();
}

void CServerDlg::OnBnClickedCheckEncrypted()
{
    m_wndEncSetup.EnableWindow(m_wndEncrypted.GetCheck() == BST_CHECKED && m_type != SERVER_READONLY);
}

void CServerDlg::OnBnClickedButtonEncsetup()
{
    CEncryptionSetupDlg dlg(m_encryption, this);
    if(dlg.DoModal() == IDOK)
        m_encryption = dlg.m_encryption;
}

void CServerDlg::OnCbnEditchangeComboUsername()
{
    CString szUsername;
    int nSel = m_wndUsername.GetCurSel();
    if (nSel != CB_ERR && GetFocus() == &m_wndUsername)
        m_wndUsername.GetLBText(nSel, szUsername);
    else
        m_wndUsername.GetWindowText(szUsername);
    BOOL bWebLogin = IsWebLogin(szUsername);
    m_wndPassword.EnableWindow(!bWebLogin);
    m_wndShowPassword.EnableWindow(!bWebLogin);
    if (bWebLogin)
        m_wndPassword.SetWindowText(_T(""));
}

void CServerDlg::OnBnClickedCheckShowpassword()
{
    m_wndPassword.SetPasswordChar(m_wndShowPassword.GetCheck() == BST_CHECKED ? 0 : m_cPasswordChar);
    m_wndPassword.Invalidate();
    m_wndChPasswd.SetPasswordChar(m_wndShowChPassword.GetCheck() == BST_CHECKED ? 0 : m_cPasswordChar);
    m_wndChPasswd.Invalidate();
}

void CServerDlg::OnEnSetfocusEditEntryname()
{
    if (m_type == SERVER_READONLY)
        return;
    CString szName;
    m_wndEntryName.GetWindowText(szName);
    if (szName.IsEmpty())
    {
        CString szUsername;
        m_wndUsername.GetWindowText(szUsername);
        // same rule as before: only generate when username is set
        if (szUsername.GetLength())
            m_wndEntryName.SetWindowText(GenerateEntryName());
    }
}
