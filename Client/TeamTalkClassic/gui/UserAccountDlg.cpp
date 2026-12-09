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

// UserAccountDlg.cpp : implementation file
//

#include "stdafx.h"
#include "../Resource.h"
#include "UserAccountDlg.h"
#include "AppInfo.h"
#include <vector>

using namespace std;

extern TTInstance* ttInst;

// CUserAccountDlg dialog

IMPLEMENT_DYNAMIC(CUserAccountDlg, CDialog)

CUserAccountDlg::CUserAccountDlg(UserAccountDlgType type, const UserAccount& account, CWnd* pParent /*=NULL*/)
    : CDialog(CUserAccountDlg::IDD, pParent)
    , m_account(account)
    , m_type(type)
{
}

CUserAccountDlg::~CUserAccountDlg()
{
}

void CUserAccountDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_USERNAME, m_wndUsername);
    DDX_Control(pDX, IDC_EDIT_PASSWORD, m_wndPassword);
    DDX_Control(pDX, IDC_RADIO_ADMIN, m_wndAdminUser);
    DDX_Control(pDX, IDC_RADIO_DEFAULTUSER, m_wndDefaultUser);
    DDX_Control(pDX, IDC_RADIO_DISABLEDUSER, m_wndDisabledUser);
    DDX_Control(pDX, IDC_COMBO_INITCHANNEL, m_wndInitChannel);
    DDX_Control(pDX, IDC_EDIT_NOTE, m_wndNote);
    DDX_Control(pDX, IDC_EDIT_LASTMODIFIED, m_wndLastModified);
    DDX_Control(pDX, IDC_EDIT_LASTLOGIN, m_wndLastLogin);
    DDX_Control(pDX, IDC_CHECK_DOUBLELOGIN, m_wndDoubleLogin);
    DDX_Control(pDX, IDC_CHECK_CHANNELSTEMP, m_wndTempChannels);
    DDX_Control(pDX, IDC_CHECK_VIEWALLUSERS, m_wndViewAllUsers);
    DDX_Control(pDX, IDC_CHECK_USERBCAST, m_wndUserBcast);
    DDX_Control(pDX, IDC_CHECK_TEXTMSGUSER, m_wndTextMsgUser);
    DDX_Control(pDX, IDC_CHECK_TEXTMSGCHANNEL, m_wndTextMsgChannel);
    DDX_Control(pDX, IDC_CHECK_TRANSMITVOICE, m_wndTransmitVoice);
    DDX_Control(pDX, IDC_CHECK_TRANSMITVIDEOCAPTURE, m_wndTransmitVideo);
    DDX_Control(pDX, IDC_CHECK_TRANSMITDESKTOP, m_wndTransmitDesktops);
    DDX_Control(pDX, IDC_CHECK_TRANSMITDESKTOPINPUT, m_wndTransmitDesktopInput);
    DDX_Control(pDX, IDC_CHECK_CHANNELSPERMANENT, m_wndPermChannels);
    DDX_Control(pDX, IDC_CHECK_KICKUSERS, m_wndKickUsers);
    DDX_Control(pDX, IDC_CHECK_BANUSERS, m_wndBanUsers);
    DDX_Control(pDX, IDC_CHECK_MOVEUSERS, m_wndMoveUsers);
    DDX_Control(pDX, IDC_CHECK_CHANNELOP, m_wndChannelOp);
    DDX_Control(pDX, IDC_CHECK_UPLOADFILES, m_wndUploadFiles);
    DDX_Control(pDX, IDC_CHECK_DOWNLOADFILES, m_wndDownloadFiles);
    DDX_Control(pDX, IDC_CHECK_UPDATESERVER, m_wndSrvProp);
    DDX_Control(pDX, IDC_CHECK_TRANSMITAUDIOFILE, m_wndTransmitAudFiles);
    DDX_Control(pDX, IDC_CHECK_TRANSMITVIDEOFILE, m_wndTransmitVidFiles);
    DDX_Control(pDX, IDC_TAB_USERACCOUNT, m_wndTabCtrl);
    DDX_Control(pDX, IDC_CHECK_CHANGENICKNAME, m_wndChangeNickname);
    DDX_Control(pDX, IDC_CHECK_RECORDVOICE, m_wndRecordVoice);
    DDX_Control(pDX, IDC_CHECK_HIDDENCHAN, m_wndHiddenChan);
}

BEGIN_MESSAGE_MAP(CUserAccountDlg, CDialog)
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDC_RADIO_DEFAULTUSER, &CUserAccountDlg::OnUserTypeChanged)
    ON_BN_CLICKED(IDC_RADIO_ADMIN, &CUserAccountDlg::OnUserTypeChanged)
    ON_BN_CLICKED(IDC_RADIO_DISABLEDUSER, &CUserAccountDlg::OnUserTypeChanged)
END_MESSAGE_MAP()

void CUserAccountDlg::OnDestroy()
{
    SaveDialogPlacement(this, "useraccount");
    CDialog::OnDestroy();
}

BOOL CUserAccountDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    RestoreDialogPlacement(this, "useraccount");

    m_wndTabCtrl.SetOrientation(e_tabTop);
    VERIFY(m_wndChanOpTab.Create(IDD_TAB_CHANNELOP, &m_wndTabCtrl));
    VERIFY(m_wndCodecTab.Create(IDD_TAB_CODECLIMIT, &m_wndTabCtrl));
    VERIFY(m_wndAbuseTab.Create(IDD_TAB_ABUSE, &m_wndTabCtrl));

    CString szTabTitle = _T("Channel Operator");
    TRANSLATE_ITEM(IDD_TAB_CHANNELOP, szTabTitle);
    m_wndTabCtrl.AddTab(&m_wndChanOpTab, szTabTitle, 0);
    szTabTitle = _T("Codec Limitations");
    TRANSLATE_ITEM(IDD_TAB_CODECLIMIT, szTabTitle);
    m_wndTabCtrl.AddTab(&m_wndCodecTab, szTabTitle, 0);
    szTabTitle = _T("Abuse Prevention");
    TRANSLATE_ITEM(IDD_TAB_ABUSE, szTabTitle);
    m_wndTabCtrl.AddTab(&m_wndAbuseTab, szTabTitle, 0);

    TRANSLATE(*this, IDD);

    switch (m_type)
    {
    case USER_CREATE :
        SetWindowText(LoadText(IDS_USERACCOUNTCREATE, _T("Add User")));
        break;
    case USER_UPDATE :
        SetWindowText(LoadText(IDS_USERACCOUNTEDIT, _T("Edit User")));
        break;
    case USER_READONLY :
        SetWindowText(LoadText(IDS_USERACCOUNTVIEW, _T("View User Information")));
        break;
    }

    if (m_type == USER_READONLY)
    {
        GetDlgItem(IDOK)->ShowWindow(SW_HIDE);
        GetDlgItem(IDCANCEL)->SetWindowText(LoadText(IDS_HOSTMANAGERCLOSE, _T("&Close")));
    }
    else
    {
        GetDlgItem(IDOK)->SetWindowText(LoadText(IDS_SERVERDLGSAVE, _T("&Save and Close")));
        GetDlgItem(IDCANCEL)->SetWindowText(LoadText(IDS_SERVERDLGCLOSENOSAVE, _T("&Close without saving")));
    }

    m_wndInitChannel.AddString(_T(""));

    int nCount = 0;
    TT_GetServerChannels(ttInst, NULL, &nCount);
    if(nCount)
    {
        vector<Channel> channels;
        channels.resize(nCount);
        TT_GetServerChannels(ttInst, &channels[0], &nCount);
        for(int i=0;i<nCount;i++)
        {
            TTCHAR szPath[TT_STRLEN];
            if((channels[i].uChannelType & CHANNEL_PERMANENT) &&
               TT_GetChannelPath(ttInst, channels[i].nChannelID, szPath))
            {
                int index = m_wndChanOpTab.m_wndAvailChannels.AddString(szPath);
                m_wndChanOpTab.m_wndAvailChannels.SetItemData(index, channels[i].nChannelID);
                index = m_wndInitChannel.AddString(szPath);
                m_wndInitChannel.SetItemData(index, channels[i].nChannelID);
            }
        }
    }

    ShowUserAccount(m_account);

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

void CUserAccountDlg::OnOK()
{
    CString szUsername, szChannel;
    m_wndUsername.GetWindowText(szUsername);
    szUsername.Trim();
    m_wndUsername.SetWindowText(szUsername);

    UserAccount account = {};
    m_wndUsername.GetWindowText(account.szUsername, TT_STRLEN);
    m_wndPassword.GetWindowText(account.szPassword, TT_STRLEN);

    if(_tcslen(account.szUsername) == 0 &&
       MessageBox(LoadText(IDS_USERACCOUNTCREATEANONYMOUS, _T("Create anonymous user account?")),
                  LoadText(IDS_USERACCOUNTADDUPDATE, _T("Add/Update User Account")), MB_YESNO) != IDYES)
        return;

    if (m_wndAdminUser.GetCheck() == BST_CHECKED)
        account.uUserType = USERTYPE_ADMIN;
    else if (m_wndDefaultUser.GetCheck() == BST_CHECKED)
        account.uUserType = USERTYPE_DEFAULT;
    else // m_wndDisabledUser
        account.uUserType = USERTYPE_NONE;

    if(m_wndDoubleLogin.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_MULTI_LOGIN;
    if(m_wndChangeNickname.GetCheck() == BST_UNCHECKED)
        account.uUserRights |= USERRIGHT_LOCKED_NICKNAME;
    if(m_wndViewAllUsers.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_VIEW_ALL_USERS;
    if (m_wndHiddenChan.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_VIEW_HIDDEN_CHANNELS;
    if(m_wndPermChannels.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_MODIFY_CHANNELS;
    if(m_wndTempChannels.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_CREATE_TEMPORARY_CHANNEL;
    if(m_wndUserBcast.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TEXTMESSAGE_BROADCAST;
    if(m_wndTextMsgUser.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TEXTMESSAGE_USER;
    if(m_wndTextMsgChannel.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TEXTMESSAGE_CHANNEL;
    if(m_wndKickUsers.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_KICK_USERS;
    if(m_wndBanUsers.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_BAN_USERS;
    if(m_wndMoveUsers.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_MOVE_USERS;
    if(m_wndChannelOp.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_OPERATOR_ENABLE;
    if(m_wndUploadFiles.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_UPLOAD_FILES;
    if(m_wndDownloadFiles.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_DOWNLOAD_FILES;
    if(m_wndSrvProp.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_UPDATE_SERVERPROPERTIES;
    if(m_wndTransmitVoice.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TRANSMIT_VOICE;
    if(m_wndTransmitVideo.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TRANSMIT_VIDEOCAPTURE;
    if(m_wndTransmitAudFiles.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TRANSMIT_MEDIAFILE_AUDIO;
    if(m_wndTransmitVidFiles.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TRANSMIT_MEDIAFILE_VIDEO;
    if(m_wndTransmitDesktops.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TRANSMIT_DESKTOP;
    if(m_wndTransmitDesktopInput.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_TRANSMIT_DESKTOPINPUT;
    if(m_wndRecordVoice.GetCheck() == BST_CHECKED)
        account.uUserRights |= USERRIGHT_RECORD_VOICE;

    m_wndInitChannel.GetWindowText(szChannel);
    szChannel.Trim();
    m_wndInitChannel.SetWindowText(szChannel);
    m_wndInitChannel.GetWindowText(account.szInitChannel, TT_STRLEN);

    m_wndNote.GetWindowText(account.szNote, TT_STRLEN);

    for(int i=0;i<TT_CHANNELS_OPERATOR_MAX;i++)
    {
        if(i<m_wndChanOpTab.m_wndSelChannels.GetCount())
        {
            ASSERT(m_wndChanOpTab.m_wndSelChannels.GetItemData(i));
            account.autoOperatorChannels[i] = INT32(m_wndChanOpTab.m_wndSelChannels.GetItemData(i));
        }
        else
            account.autoOperatorChannels[i] = 0;
    }

    account.nAudioCodecBpsLimit = GetWindowNumber(m_wndCodecTab.m_wndBitrate) * 1000;

    account.abusePrevent = m_wndAbuseTab.m_abuse;

    // keep server provided information
    _tcsncpy_s(account.szLastModified, m_account.szLastModified, _TRUNCATE);
    _tcsncpy_s(account.szLastLoginTime, m_account.szLastLoginTime, _TRUNCATE);

    m_account = account;

    CDialog::OnOK();
}

void CUserAccountDlg::OnUserTypeChanged()
{
    UpdateControls();
}

void CUserAccountDlg::UpdateControls()
{
    CString szUsername;
    m_wndUsername.GetWindowText(szUsername);

    BOOL bWrite = m_type != USER_READONLY;
    BOOL bCheck = (m_wndDefaultUser.GetCheck() == BST_CHECKED || m_wndDisabledUser.GetCheck() == BST_CHECKED) && bWrite;
    m_wndDoubleLogin.EnableWindow(bCheck);
    m_wndChangeNickname.EnableWindow(bCheck);
    m_wndViewAllUsers.EnableWindow(bCheck);
    m_wndHiddenChan.EnableWindow(bCheck);
    m_wndPermChannels.EnableWindow(bCheck);
    m_wndTempChannels.EnableWindow(bCheck);
    m_wndUserBcast.EnableWindow(bCheck);
    m_wndTextMsgUser.EnableWindow(bCheck);
    m_wndTextMsgChannel.EnableWindow(bCheck);
    m_wndKickUsers.EnableWindow(bCheck);
    m_wndBanUsers.EnableWindow(bCheck);
    m_wndMoveUsers.EnableWindow(bCheck);
    m_wndChannelOp.EnableWindow(bCheck);
    m_wndUploadFiles.EnableWindow(bCheck);
    m_wndDownloadFiles.EnableWindow(bCheck);
    m_wndSrvProp.EnableWindow(bCheck);
    m_wndTransmitVoice.EnableWindow(bCheck);
    m_wndTransmitVideo.EnableWindow(bCheck);
    m_wndTransmitAudFiles.EnableWindow(bCheck);
    m_wndTransmitVidFiles.EnableWindow(bCheck);
    m_wndTransmitDesktops.EnableWindow(bCheck);
    m_wndTransmitDesktopInput.EnableWindow(bCheck);
    m_wndRecordVoice.EnableWindow(bCheck);

    m_wndUsername.SetReadOnly(!bWrite);
    m_wndPassword.SetReadOnly(!bWrite || IsWebLogin(szUsername));
    m_wndNote.SetReadOnly(!bWrite);
    m_wndAdminUser.EnableWindow(bWrite);
    m_wndDefaultUser.EnableWindow(bWrite);
    m_wndDisabledUser.EnableWindow(bWrite);
    m_wndInitChannel.EnableWindow(bWrite);
    m_wndChanOpTab.m_btnAddChan.EnableWindow(bWrite);
    m_wndChanOpTab.m_btnRmChan.EnableWindow(bWrite);
    m_wndCodecTab.m_wndBitrate.EnableWindow(bWrite);
    m_wndAbuseTab.m_wndCmdLimit.EnableWindow(bWrite);
}

void CUserAccountDlg::ShowUserAccount(const UserAccount& useraccount)
{
    m_wndUsername.SetWindowText(useraccount.szUsername);
    m_wndPassword.SetWindowText(useraccount.szPassword);
    m_wndAdminUser.SetCheck((useraccount.uUserType & USERTYPE_ADMIN) ? BST_CHECKED : BST_UNCHECKED);
    m_wndDefaultUser.SetCheck((useraccount.uUserType & USERTYPE_DEFAULT) ? BST_CHECKED : BST_UNCHECKED);
    m_wndDisabledUser.SetCheck((useraccount.uUserType == USERTYPE_NONE) ? BST_CHECKED : BST_UNCHECKED);

    m_wndDoubleLogin.SetCheck((useraccount.uUserRights & USERRIGHT_MULTI_LOGIN)?BST_CHECKED:BST_UNCHECKED);
    m_wndChangeNickname.SetCheck((useraccount.uUserRights & USERRIGHT_LOCKED_NICKNAME) ? BST_UNCHECKED : BST_CHECKED);
    m_wndViewAllUsers.SetCheck((useraccount.uUserRights & USERRIGHT_VIEW_ALL_USERS)?BST_CHECKED:BST_UNCHECKED);
    m_wndHiddenChan.SetCheck((useraccount.uUserRights & USERRIGHT_VIEW_HIDDEN_CHANNELS) ? BST_CHECKED : BST_UNCHECKED);
    m_wndPermChannels.SetCheck((useraccount.uUserRights & USERRIGHT_MODIFY_CHANNELS)?BST_CHECKED:BST_UNCHECKED);
    m_wndTempChannels.SetCheck((useraccount.uUserRights & USERRIGHT_CREATE_TEMPORARY_CHANNEL)?BST_CHECKED:BST_UNCHECKED);
    m_wndUserBcast.SetCheck((useraccount.uUserRights & USERRIGHT_TEXTMESSAGE_BROADCAST)?BST_CHECKED:BST_UNCHECKED);
    m_wndTextMsgUser.SetCheck((useraccount.uUserRights & USERRIGHT_TEXTMESSAGE_USER)?BST_CHECKED:BST_UNCHECKED);
    m_wndTextMsgChannel.SetCheck((useraccount.uUserRights & USERRIGHT_TEXTMESSAGE_CHANNEL)?BST_CHECKED:BST_UNCHECKED);
    m_wndKickUsers.SetCheck((useraccount.uUserRights & USERRIGHT_KICK_USERS)?BST_CHECKED:BST_UNCHECKED);
    m_wndBanUsers.SetCheck((useraccount.uUserRights & USERRIGHT_BAN_USERS)?BST_CHECKED:BST_UNCHECKED);
    m_wndMoveUsers.SetCheck((useraccount.uUserRights & USERRIGHT_MOVE_USERS)?BST_CHECKED:BST_UNCHECKED);
    m_wndChannelOp.SetCheck((useraccount.uUserRights & USERRIGHT_OPERATOR_ENABLE)?BST_CHECKED:BST_UNCHECKED);
    m_wndUploadFiles.SetCheck((useraccount.uUserRights & USERRIGHT_UPLOAD_FILES)?BST_CHECKED:BST_UNCHECKED);
    m_wndDownloadFiles.SetCheck((useraccount.uUserRights & USERRIGHT_DOWNLOAD_FILES)?BST_CHECKED:BST_UNCHECKED);
    m_wndSrvProp.SetCheck((useraccount.uUserRights & USERRIGHT_UPDATE_SERVERPROPERTIES)?BST_CHECKED:BST_UNCHECKED);
    m_wndTransmitVoice.SetCheck((useraccount.uUserRights & USERRIGHT_TRANSMIT_VOICE)?BST_CHECKED:BST_UNCHECKED);
    m_wndTransmitVideo.SetCheck((useraccount.uUserRights & USERRIGHT_TRANSMIT_VIDEOCAPTURE)?BST_CHECKED:BST_UNCHECKED);
    m_wndTransmitAudFiles.SetCheck((useraccount.uUserRights & USERRIGHT_TRANSMIT_MEDIAFILE_AUDIO)?BST_CHECKED:BST_UNCHECKED);
    m_wndTransmitVidFiles.SetCheck((useraccount.uUserRights & USERRIGHT_TRANSMIT_MEDIAFILE_VIDEO)?BST_CHECKED:BST_UNCHECKED);
    m_wndTransmitDesktops.SetCheck((useraccount.uUserRights & USERRIGHT_TRANSMIT_DESKTOP)?BST_CHECKED:BST_UNCHECKED);
    m_wndTransmitDesktopInput.SetCheck((useraccount.uUserRights & USERRIGHT_TRANSMIT_DESKTOPINPUT) ? BST_CHECKED : BST_UNCHECKED);
    m_wndRecordVoice.SetCheck((useraccount.uUserRights & USERRIGHT_RECORD_VOICE)?BST_CHECKED:BST_UNCHECKED);

    m_wndNote.SetWindowText(useraccount.szNote);
    m_wndLastModified.SetWindowText(_tcslen(useraccount.szLastModified) ? FormatServerDateTime(useraccount.szLastModified) : CString());
    m_wndLastLogin.SetWindowText(_tcslen(useraccount.szLastLoginTime) ? FormatServerDateTime(useraccount.szLastLoginTime) : CString());
    int nChan = m_wndInitChannel.FindString(-1, useraccount.szInitChannel);
    if(nChan>=0)
        m_wndInitChannel.SetCurSel(nChan);
    else
        m_wndInitChannel.SetCurSel(0);

    // Channel Operator - tab control
    m_wndChanOpTab.m_wndSelChannels.ResetContent();
    TTCHAR szChannel[TT_STRLEN];
    for(int i=0;i<TT_CHANNELS_OPERATOR_MAX;i++)
    {
        if(TT_GetChannelPath(ttInst,
                             useraccount.autoOperatorChannels[i],
                             szChannel))
        {
             int ii = m_wndChanOpTab.m_wndSelChannels.AddString(szChannel);
             m_wndChanOpTab.m_wndSelChannels.SetItemData(ii, useraccount.autoOperatorChannels[i]);
        }
    }

    // Audio Codec - tab control
    SetWindowNumber(m_wndCodecTab.m_wndBitrate, useraccount.nAudioCodecBpsLimit / 1000);

    // Abuse - tab control
    m_wndAbuseTab.m_abuse = useraccount.abusePrevent;
    m_wndAbuseTab.ShowAbuseInfo();

    UpdateControls();
}
