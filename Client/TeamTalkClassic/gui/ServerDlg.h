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

#include "settings/ClientXML.h"

// CServerDlg dialog: add, edit or view a single server entry

class CServerDlg : public CDialog
{
    DECLARE_DYNAMIC(CServerDlg)

public:
    enum ServerDlgType
    {
        SERVER_CREATE,
        SERVER_UPDATE,
        SERVER_READONLY,
    };

    CServerDlg(ServerDlgType type, const teamtalk::HostEntry& entry,
               teamtalk::ClientXML* xmlSettings, CWnd* pParent = NULL);
    virtual ~CServerDlg();

    enum { IDD = IDD_DIALOG_SERVER };

    // in: entry to show, out: entry entered by user (both IDOK and IDCANCEL)
    teamtalk::HostEntry m_hostentry;
    // user wants to connect to server when dialog closes
    BOOL m_bConnect = FALSE;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual void OnCancel();

    DECLARE_MESSAGE_MAP()

    void GetHostEntry(teamtalk::HostEntry& entry);
    CString GenerateEntryName();

    ServerDlgType m_type;
    teamtalk::ClientXML* m_pSettings;
    teamtalk::HostEncryption m_encryption;
    TCHAR m_cPasswordChar = 0;
    CString m_szOrigName;

public:
    CEdit m_wndEntryName;
    CEdit m_wndHostAddress;
    CEdit m_wndHostPort;
    CEdit m_wndHostUdpPort;
    CButton m_wndEncrypted;
    CButton m_wndEncSetup;
    CComboBox m_wndUsername;
    CEdit m_wndPassword;
    CButton m_wndShowPassword;
    CEdit m_wndNickname;
    CEdit m_wndStatusMsg;
    CEdit m_wndChannel;
    CEdit m_wndChPasswd;
    CButton m_wndShowChPassword;
    CButton m_wndConnect;
    CButton m_wndJoinLastChannel;
    CButton m_wndChannelType;
    UINT32 m_uChannelType = 0;

    afx_msg void OnBnClickedCheckEncrypted();
    afx_msg void OnBnClickedButtonEncsetup();
    afx_msg void OnCbnEditchangeComboUsername();
    afx_msg void OnBnClickedCheckShowpassword();
    afx_msg void OnEnSetfocusEditEntryname();
    afx_msg void OnBnClickedJoinLastChannel();
    afx_msg void OnBnClickedChannelType();
    void UpdateChannelTypeText();
    void UpdateChannelControls();
    afx_msg void OnDestroy();
};
