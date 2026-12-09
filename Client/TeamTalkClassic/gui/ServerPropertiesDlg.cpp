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

// ServerPropertiesDlg.cpp : implementation file
//

#include "stdafx.h"
#include "../Resource.h"
#include "ServerPropertiesDlg.h"


// CServerPropertiesDlg dialog

IMPLEMENT_DYNAMIC(CServerPropertiesDlg, CDialog)

CServerPropertiesDlg::CServerPropertiesDlg(BOOL bReadOnly, CWnd* pParent /*=NULL*/)
	: CDialog(CServerPropertiesDlg::IDD, pParent)
    , m_bReadOnly(bReadOnly)
    , m_szSrvName(_T(""))
    , m_nMaxUsers(0)
    , m_szMOTD(_T(""))
    , m_nTcpPort(0)
    , m_nUdpPort(0)
    , m_nUserTimeout(0)
    , m_bAutoSave(FALSE)
    , m_szVersion(_T(""))
    , m_nAudioTx(0)
    , m_nVideoTx(0)
    , m_nTotalTx(0)
    , m_nDesktopTxMax(0)
    , m_bShowMOTD(FALSE)
    , m_nMediaFileTx(0)
    , m_nMaxIPLogins(0)
    , m_nLoginsBan(0)
    , m_uServerLogEvents(SERVERLOGEVENT_NONE)
    , m_bServerLogEvents(FALSE)
{
}

CServerPropertiesDlg::~CServerPropertiesDlg()
{
}

void CServerPropertiesDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_EDIT_SRVNAME, m_szSrvName);
    DDX_Text(pDX, IDC_EDIT_MAXUSERS, m_nMaxUsers);
    DDX_Text(pDX, IDC_EDIT_MOTD, m_szMOTD);
    DDX_Text(pDX, IDC_EDIT_TCPPORT, m_nTcpPort);
    DDV_MinMaxInt(pDX, m_nTcpPort, 1, 65535);
    DDX_Text(pDX, IDC_EDIT_UDPPORT, m_nUdpPort);
    DDV_MinMaxInt(pDX, m_nUdpPort, 1, 65535);
    DDX_Text(pDX, IDC_EDIT_USERTIMEOUT, m_nUserTimeout);
    DDV_MinMaxInt(pDX, m_nUserTimeout, 1, 900);
    DDX_Check(pDX, IDC_CHECK_AUTOSAVE, m_bAutoSave);
    DDX_Control(pDX, IDOK, m_btnOk);
    DDX_Control(pDX, IDCANCEL, m_btnCancel);
    DDX_Control(pDX, IDC_EDIT_SRVNAME, m_wndSrvName);
    DDX_Control(pDX, IDC_EDIT_MAXUSERS, m_wndMaxUsers);
    DDX_Control(pDX, IDC_EDIT_MOTD, m_wndMOTD);
    DDX_Control(pDX, IDC_EDIT_TCPPORT, m_wndTcpPort);
    DDX_Control(pDX, IDC_EDIT_UDPPORT, m_wndUdpPort);
    DDX_Control(pDX, IDC_EDIT_USERTIMEOUT, m_wndUserTimeout);
    DDX_Control(pDX, IDC_CHECK_AUTOSAVE, m_wndAutoSave);
    DDX_Text(pDX, IDC_EDIT_SRVVERSION, m_szVersion);
    DDX_Text(pDX, IDC_EDIT_AUDIOTX, m_nAudioTx);
    DDV_MinMaxInt(pDX, m_nAudioTx, 0, 1000000);
    DDX_Text(pDX, IDC_EDIT_VIDEOTX, m_nVideoTx);
    DDV_MinMaxInt(pDX, m_nVideoTx, 0, 1000000);
    DDX_Text(pDX, IDC_EDIT_TOTALTX, m_nTotalTx);
    DDV_MinMaxInt(pDX, m_nTotalTx, 0, 1000000);
    DDX_Control(pDX, IDC_EDIT_AUDIOTX, m_wndAudioTX);
    DDX_Control(pDX, IDC_EDIT_VIDEOTX, m_wndVideoTX);
    DDX_Control(pDX, IDC_EDIT_TOTALTX, m_wndTotalTX);
    DDX_Control(pDX, IDC_EDIT_DESKTOPTX, m_wndDesktopTx);
    DDX_Text(pDX, IDC_EDIT_DESKTOPTX, m_nDesktopTxMax);
    DDX_Check(pDX, IDC_CHECK_SHOWMOTD, m_bShowMOTD);
    DDX_Control(pDX, IDC_CHECK_SHOWMOTD, m_wndShowMOTD);
    DDX_Control(pDX, IDC_EDIT_MEDIAFILETX, m_wndMediaFileTx);
    DDX_Text(pDX, IDC_EDIT_MEDIAFILETX, m_nMediaFileTx);
    DDX_Text(pDX, IDC_EDIT_IPLOGINS, m_nMaxIPLogins);
    DDX_Text(pDX, IDC_EDIT_LOGINBAN, m_nLoginsBan);
    DDX_Control(pDX, IDC_EDIT_LOGINBAN, m_wndLoginBan);
    DDX_Control(pDX, IDC_EDIT_IPLOGINS, m_wndIPLogins);
    DDX_Control(pDX, IDC_LIST_SERVERLOGEVENTS, m_wndServerLogEvents);
    DDX_Control(pDX, IDC_STATIC_SERVERLOGGRP, m_wndServerLogGroup);

    if (pDX->m_bSaveAndValidate && m_bServerLogEvents)
    {
        m_uServerLogEvents = SERVERLOGEVENT_NONE;
        for (int i=0;i<m_wndServerLogEvents.GetItemCount();++i)
        {
            if (m_wndServerLogEvents.GetCheck(i))
                m_uServerLogEvents |= ServerLogEvents(m_wndServerLogEvents.GetItemData(i));
        }
    }
}


BEGIN_MESSAGE_MAP(CServerPropertiesDlg, CDialog)
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDC_CHECK_SHOWMOTD, &CServerPropertiesDlg::OnBnClickedCheckShowmotd)
    ON_BN_CLICKED(IDC_BUTTON_MOTDVARS, &CServerPropertiesDlg::OnBnClickedButtonMotdVars)
END_MESSAGE_MAP()


// CServerPropertiesDlg message handlers

void CServerPropertiesDlg::OnDestroy()
{
    SaveDialogPlacement(this, "serverproperties");
    CDialog::OnDestroy();
}

BOOL CServerPropertiesDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    RestoreDialogPlacement(this, "serverproperties");

    TRANSLATE(*this, IDD);
    CString ANameLoginBan = LoadText(IDC_STATIC_MAXLOGINSBAN, _T("Max login attempts before ban")) + _T(" (") + LoadText(IDC_STATIC_DISABLED0, _T("0=disabled")) + _T(")");
    SetAccessibleName(m_wndLoginBan, ANameLoginBan);
    CString ANameMaxIP = LoadText(IDC_STATIC_MAXLOGINSIP, _T("Max logins per IP-address")) + _T(" (") + LoadText(IDC_STATIC_DISABLED0, _T("0=disabled")) + _T(")");
    SetAccessibleName(m_wndIPLogins, ANameMaxIP);
    // include the unit of the bandwidth limits
    SetAccessibleLabelSuffix(*this, IDC_EDIT_AUDIOTX, IDC_STATIC_AUDTX, IDC_STATIC_KBYPS1);
    SetAccessibleLabelSuffix(*this, IDC_EDIT_VIDEOTX, IDC_STATIC_VIDTX, IDC_STATIC_KBYPS2);
    SetAccessibleLabelSuffix(*this, IDC_EDIT_MEDIAFILETX, IDC_STATIC_MEDIAFILETX, IDC_STATIC_KBYPS5);
    SetAccessibleLabelSuffix(*this, IDC_EDIT_DESKTOPTX, IDC_STATIC_DESKTOPTX, IDC_STATIC_KBYPS4);
    SetAccessibleLabelSuffix(*this, IDC_EDIT_TOTALTX, IDC_STATIC_TOTALTX, IDC_STATIC_KBYPS3);

    m_wndSrvName.SetReadOnly(m_bReadOnly);
    m_wndMaxUsers.SetReadOnly(m_bReadOnly);
    m_wndMOTD.SetReadOnly(m_bReadOnly);
    m_wndShowMOTD.EnableWindow(!m_bReadOnly);
    GetDlgItem(IDC_BUTTON_MOTDVARS)->ShowWindow(m_bReadOnly ? SW_HIDE : SW_SHOW);
    m_wndTcpPort.SetReadOnly(m_bReadOnly);
    m_wndUdpPort.SetReadOnly(m_bReadOnly);
    m_wndUserTimeout.SetReadOnly(m_bReadOnly);
    m_wndAutoSave.EnableWindow(!m_bReadOnly);
    m_wndAudioTX.SetReadOnly(m_bReadOnly);
    m_wndVideoTX.SetReadOnly(m_bReadOnly);
    m_wndDesktopTx.SetReadOnly(m_bReadOnly);
    m_wndMediaFileTx.SetReadOnly(m_bReadOnly);
    m_wndTotalTX.SetReadOnly(m_bReadOnly);
    m_wndIPLogins.SetReadOnly(m_bReadOnly);
    m_wndLoginBan.SetReadOnly(m_bReadOnly);

    m_wndServerLogGroup.ShowWindow(m_bServerLogEvents ? SW_SHOW : SW_HIDE);
    m_wndServerLogEvents.ShowWindow(m_bServerLogEvents ? SW_SHOW : SW_HIDE);
    if (m_bServerLogEvents)
    {
        const std::pair<ServerLogEvent, UINT> logevents[] = {
            { SERVERLOGEVENT_USER_CONNECTED, IDS_SRVLOG_USER_CONNECTED },
            { SERVERLOGEVENT_USER_DISCONNECTED, IDS_SRVLOG_USER_DISCONNECTED },
            { SERVERLOGEVENT_USER_LOGGEDIN, IDS_SRVLOG_USER_LOGGEDIN },
            { SERVERLOGEVENT_USER_LOGGEDOUT, IDS_SRVLOG_USER_LOGGEDOUT },
            { SERVERLOGEVENT_USER_LOGINFAILED, IDS_SRVLOG_USER_LOGINFAILED },
            { SERVERLOGEVENT_USER_TIMEDOUT, IDS_SRVLOG_USER_TIMEDOUT },
            { SERVERLOGEVENT_USER_KICKED, IDS_SRVLOG_USER_KICKED },
            { SERVERLOGEVENT_USER_BANNED, IDS_SRVLOG_USER_BANNED },
            { SERVERLOGEVENT_USER_UNBANNED, IDS_SRVLOG_USER_UNBANNED },
            { SERVERLOGEVENT_USER_UPDATED, IDS_SRVLOG_USER_UPDATED },
            { SERVERLOGEVENT_USER_JOINEDCHANNEL, IDS_SRVLOG_USER_JOINEDCHANNEL },
            { SERVERLOGEVENT_USER_LEFTCHANNEL, IDS_SRVLOG_USER_LEFTCHANNEL },
            { SERVERLOGEVENT_USER_MOVED, IDS_SRVLOG_USER_MOVED },
            { SERVERLOGEVENT_USER_TEXTMESSAGE_PRIVATE, IDS_SRVLOG_USER_TEXTMSG_PRIVATE },
            { SERVERLOGEVENT_USER_TEXTMESSAGE_CUSTOM, IDS_SRVLOG_USER_TEXTMSG_CUSTOM },
            { SERVERLOGEVENT_USER_TEXTMESSAGE_CHANNEL, IDS_SRVLOG_USER_TEXTMSG_CHANNEL },
            { SERVERLOGEVENT_USER_TEXTMESSAGE_BROADCAST, IDS_SRVLOG_USER_TEXTMSG_BROADCAST },
            { SERVERLOGEVENT_CHANNEL_CREATED, IDS_SRVLOG_CHANNEL_CREATED },
            { SERVERLOGEVENT_CHANNEL_UPDATED, IDS_SRVLOG_CHANNEL_UPDATED },
            { SERVERLOGEVENT_CHANNEL_REMOVED, IDS_SRVLOG_CHANNEL_REMOVED },
            { SERVERLOGEVENT_FILE_UPLOADED, IDS_SRVLOG_FILE_UPLOADED },
            { SERVERLOGEVENT_FILE_DOWNLOADED, IDS_SRVLOG_FILE_DOWNLOADED },
            { SERVERLOGEVENT_FILE_DELETED, IDS_SRVLOG_FILE_DELETED },
            { SERVERLOGEVENT_SERVER_UPDATED, IDS_SRVLOG_SERVER_UPDATED },
            { SERVERLOGEVENT_SERVER_SAVECONFIG, IDS_SRVLOG_SERVER_SAVECONFIG },
        };

        m_wndServerLogEvents.SetExtendedStyle(m_wndServerLogEvents.GetExtendedStyle() | LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT);
        CRect rc;
        m_wndServerLogEvents.GetClientRect(&rc);
        m_wndServerLogEvents.InsertColumn(0, LoadText(IDC_STATIC_SERVERLOGGRP, _T("Server Logging")), LVCFMT_LEFT, rc.Width() - ::GetSystemMetrics(SM_CXVSCROLL));
        for (const auto& e : logevents)
        {
            int i = m_wndServerLogEvents.InsertItem(m_wndServerLogEvents.GetItemCount(), LoadText(e.second));
            m_wndServerLogEvents.SetItemData(i, e.first);
            m_wndServerLogEvents.SetCheck(i, (m_uServerLogEvents & e.first) ? TRUE : FALSE);
        }
        m_wndServerLogEvents.SetItemState(0, LVIS_FOCUSED | LVIS_SELECTED, LVIS_FOCUSED | LVIS_SELECTED);
        m_wndServerLogEvents.EnableWindow(!m_bReadOnly);
        SetAccessibleName(m_wndServerLogEvents, LoadText(IDC_STATIC_SERVERLOGGRP, _T("Server Logging")));
    }

    // show MOTD variables by default when MOTD can be edited
    if(!m_bReadOnly)
    {
        m_wndShowMOTD.SetCheck(BST_CHECKED);
        OnBnClickedCheckShowmotd();
    }
    
    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

void CServerPropertiesDlg::OnBnClickedCheckShowmotd()
{
    if(m_wndShowMOTD.GetCheck() == BST_CHECKED)
        m_wndMOTD.SetWindowText(m_szMOTDRaw);
    else
        m_wndMOTD.SetWindowText(m_szMOTD);
}

void CServerPropertiesDlg::OnBnClickedButtonMotdVars()
{
    const std::pair<LPCTSTR, CString> variables[] = {
        { _T("%users%"), LoadText(IDS_MOTDVAR_USERS, _T("Number of users on server")) },
        { _T("%admins%"), LoadText(IDS_MOTDVAR_ADMINS, _T("Number of admins on server")) },
        { _T("%uptime%"), LoadText(IDS_MOTDVAR_UPTIME, _T("Server's time online")) },
        { _T("%voicerx%"), LoadText(IDS_MOTDVAR_VOICERX, _T("KBytes received")) },
        { _T("%voicetx%"), LoadText(IDS_MOTDVAR_VOICETX, _T("KBytes sent")) },
        { _T("%lastuser%"), LoadText(IDS_MOTDVAR_LASTUSER, _T("Last user to log on")) },
    };

    CMenu menu;
    menu.CreatePopupMenu();
    for (int i = 0; i < int(std::size(variables)); ++i)
        menu.AppendMenu(MF_STRING, i + 1, variables[i].second + _T("\t") + variables[i].first);

    CRect rc;
    GetDlgItem(IDC_BUTTON_MOTDVARS)->GetWindowRect(&rc);
    UINT nCmd = menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, rc.left, rc.bottom, this);
    if (nCmd == 0 || nCmd > std::size(variables))
        return;

    // variables are only visible in the raw MOTD
    if (m_wndShowMOTD.GetCheck() != BST_CHECKED)
    {
        m_wndShowMOTD.SetCheck(BST_CHECKED);
        OnBnClickedCheckShowmotd();
        m_wndMOTD.SetSel(-1, -1);
    }
    m_wndMOTD.SetFocus();
    m_wndMOTD.ReplaceSel(variables[nCmd - 1].first, TRUE);
}
