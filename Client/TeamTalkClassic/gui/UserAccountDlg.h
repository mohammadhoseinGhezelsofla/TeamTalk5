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
#include "afxwin.h"

#include "MyTabCtrl.h"
#include "ChannelOpTab.h"
#include "CodecLimitTab.h"
#include "AbuseTab.h"

// CUserAccountDlg dialog: create, edit or view a single user account

class CUserAccountDlg : public CDialog
{
    DECLARE_DYNAMIC(CUserAccountDlg)

public:
    enum UserAccountDlgType
    {
        USER_CREATE,
        USER_UPDATE,
        USER_READONLY,
    };

    CUserAccountDlg(UserAccountDlgType type, const UserAccount& account, CWnd* pParent = NULL);
    virtual ~CUserAccountDlg();

    enum { IDD = IDD_DIALOG_USERACCOUNT };

    // in: account to show, out: account entered by user (on IDOK)
    UserAccount m_account;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL OnInitDialog();
    virtual void OnOK();

    DECLARE_MESSAGE_MAP()

    void UpdateControls();
    void ShowUserAccount(const UserAccount& useraccount);

    UserAccountDlgType m_type;
public:
    CEdit m_wndUsername;
    CEdit m_wndPassword;
    CButton m_wndAdminUser;
    CButton m_wndDefaultUser;
    CButton m_wndDisabledUser;
    CComboBox m_wndInitChannel;
    CEdit m_wndNote;
    CEdit m_wndLastModified;
    CEdit m_wndLastLogin;

    CButton m_wndDoubleLogin;
    CButton m_wndTempChannels;
    CButton m_wndViewAllUsers;
    CButton m_wndUserBcast;
    CButton m_wndTextMsgUser;
    CButton m_wndTextMsgChannel;
    CButton m_wndTransmitVoice;
    CButton m_wndTransmitVideo;
    CButton m_wndTransmitDesktops;
    CButton m_wndTransmitDesktopInput;
    CButton m_wndPermChannels;
    CButton m_wndKickUsers;
    CButton m_wndBanUsers;
    CButton m_wndMoveUsers;
    CButton m_wndChannelOp;
    CButton m_wndUploadFiles;
    CButton m_wndDownloadFiles;
    CButton m_wndSrvProp;
    CButton m_wndTransmitAudFiles;
    CButton m_wndTransmitVidFiles;
    CButton m_wndChangeNickname;
    CButton m_wndRecordVoice;
    CButton m_wndHiddenChan;
    CMyTabCtrl m_wndTabCtrl;
    CChannelOpTab m_wndChanOpTab;
    CCodecLimitTab m_wndCodecTab;
    CAbuseTab m_wndAbuseTab;

    afx_msg void OnDestroy();
    afx_msg void OnUserTypeChanged();
};
