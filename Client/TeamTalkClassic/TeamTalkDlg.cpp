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
#include "TeamTalkApp.h"
#include "TeamTalkDlg.h"

#include "gui/AboutBox.h"
#include "gui/HostManagerDlg.h"
#include "gui/ChangeStatusDlg.h"
#include "gui/InputDlg.h"
#include "gui/PositionUsersDlg.h"
#include "gui/UserInfoDlg.h"
#include "gui/UserVolumeDlg.h"
#include "gui/ChannelDlg.h"
#include "gui/GeneralPage.h"
#include "gui/WindowPage.h"
#include "gui/ClientPage.h"
#include "gui/SoundSysPage.h"
#include "gui/SoundEventsPage.h"
#include "gui/VideoCapturePage.h"
#include "gui/AdvancedPage.h"
#include "gui/ShortcutsPage.h"
#include "gui/TextToSpeechPage.h"
#include "gui/MyPropertySheet.h"
#include "gui/KeyCompDlg.h"
#include "gui/FileTransferDlg.h"
#include "gui/UserVideoDlg.h"
#include "gui/ServerPropertiesDlg.h"
#include "gui/UserAccountsDlg.h"
#include "gui/UserAccountDlg.h"
#include "gui/LoginInfoDlg.h"
#include "gui/BannedDlg.h"
#include "gui/MoveToChannelDlg.h"
#include "gui/ServerStatisticsDlg.h"
#include "gui/OnlineUsersDlg.h"
#include "gui/MediaStorageDlg.h"
#include "gui/UserDesktopDlg.h"
#include "gui/DesktopShareDlg.h"
#include "gui/StreamMediaDlg.h"
#include "gui/BanTypeDlg.h"
#include "gui/BearWareLoginDlg.h"

#include "wizard/WizMasterSheet.h"
#include "wizard/WizWelcomePage.h"
#include "wizard/WizGeneralPage.h"
#include "wizard/WizSoundSysPage.h"
#include "wizard/WizCompletionPage.h"

#include "Helper.h"
#include "AppInfo.h"
#include "gui/CustomMessagesDlg.h"

#include <string>
#include <iterator>
#include <regex>

using namespace std;
using namespace teamtalk;

TTInstance* ttInst = NULL;
BOOL g_bSpeech = FALSE;
teamtalk::ClientXML* g_pClientXML = nullptr;

//Limit text lengths for nickname, etc.
extern int nTextLimit;
extern int nUserDisplayMode;

enum : UINT_PTR
{
    TIMER_VOICELEVEL_ID = 1,
    TIMER_ONESECOND_ID,
    TIMER_CONNECT_TIMEOUT_ID,
    TIMER_STATUSMSG_ID,
    TIMER_RECONNECT_ID,
    TIMER_DESKTOPSHARE_ID,
    TIMER_APPUPDATE_ID,
    TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID,
    TIMER_HTTPREQUEST_APPUPDATE_TIMEOUT_ID,
    TIMER_HTTPREQUEST_WEBLOGIN_ID,
    TIMER_HTTPREQUEST_WEBLOGIN_TIMEOUT_ID,
};

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// CTeamTalkDlg dialog

IMPLEMENT_DYNAMIC(CTeamTalkDlg, CDialogExx);
CTeamTalkDlg::CTeamTalkDlg(CWnd* pParent /*=NULL*/)
: CDialogExx(CTeamTalkDlg::IDD, pParent)
, m_bTwoPanes(TRUE)
, m_bIgnoreResize(FALSE)
, m_bHotKey(FALSE)
, m_nLastRecvBytes(0)
, m_nLastSentBytes(0)
, m_pTray(NULL)
, m_pPlaySndThread(NULL)
, m_bMinimized(FALSE)
, m_nConnectTimerID(0)
, m_nReconnectTimerID(0)
, m_nStatusTimerID(0)
, m_bResizeReady(FALSE)
, m_bIdledOut(FALSE)
, m_bPreferencesOpen(FALSE)
, m_xmlSettings(TT_XML_ROOTNAME)
, m_nLastMoveChannel(0)
, m_nStatusMode(STATUSMODE_AVAILABLE)
, m_bSendDesktopOnCompletion(FALSE)
, m_hShareWnd(NULL)
, m_nCurrentCmdID(0)
, m_bResetSettings(FALSE)
{
#ifndef _WIN32_WCE
    EnableActiveAccessibility();
#endif

    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    m_host.nTcpPort = DEFAULT_TEAMTALK_TCPPORT;
    m_host.nUdpPort = DEFAULT_TEAMTALK_UDPPORT;
}

CTeamTalkDlg::~CTeamTalkDlg()
{
}


void CTeamTalkDlg::EnableVoiceActivation(BOOL bEnable,
                                         SoundEvent on /*= SOUNDEVENT_ENABLE_VOICEACTIVATION*/,
                                         SoundEvent off /*= SOUNDEVENT_DISABLE_VOICEACTIVATION*/)
{
    m_wndVoiceSlider.EnableWindow(bEnable);
    UpdateMainWindowElements();

    TT_SetVoiceActivationLevel(ttInst, m_wndVoiceSlider.GetPos());
    TT_EnableVoiceActivation(ttInst, bEnable);
    PlaySoundEvent(bEnable? on :  off);
}

#if defined(ENABLE_PRISM)
PrismContext* g_prismContext = nullptr;
PrismBackend* g_prismBackend = nullptr;
#endif

void CTeamTalkDlg::EnableSpeech(BOOL bEnable)
{
#if defined(ENABLE_PRISM)
    if (g_prismBackend)
    {
        prism_backend_free(g_prismBackend);
        g_prismBackend = nullptr;
    }
    if (g_prismContext)
    {
        prism_shutdown(g_prismContext);
        g_prismContext = nullptr;
    }

    if (bEnable)
    {
        PrismConfig cfg = prism_config_init();
        g_prismContext = prism_init(&cfg);
        if (g_prismContext)
        {
            PrismBackendId id = static_cast<PrismBackendId>(m_xmlSettings.GetTTSPrismBackend());
            if (id != PRISM_BACKEND_INVALID)
                g_prismBackend = prism_registry_create(g_prismContext, id);
            else
                g_prismBackend = prism_registry_create_best(g_prismContext);
            if (g_prismBackend)
            {
                // prism_registry_create_best() initializes the backend it picks
                PrismError err = prism_backend_initialize(g_prismBackend);
                if (err != PRISM_OK && err != PRISM_ERROR_ALREADY_INITIALIZED)
                {
                    prism_backend_free(g_prismBackend);
                    g_prismBackend = nullptr;
                }
            }
        }
    }
#endif
    g_bSpeech = bEnable;
}

BOOL CTeamTalkDlg::SetupEncryption(const teamtalk::HostEncryption& encryption)
{
    // certificates are stored as PEM data so write them to temporary
    // files which are loaded by TT_SetEncryptionContext()
    CString szTempDir;
    GetTempPath(MAX_PATH, szTempDir.GetBufferSetLength(MAX_PATH));
    szTempDir.ReleaseBuffer();

    std::vector<CString> files;
    auto writeTemp = [&](const std::string& data, TTCHAR* szPath) -> bool
    {
        if(data.empty())
            return true;
        CString szFile;
        if(!GetTempFileName(szTempDir, _T("tt"), 0, szFile.GetBufferSetLength(MAX_PATH)))
            return false;
        szFile.ReleaseBuffer();
        files.push_back(szFile);
        CFile f;
        if(!f.Open(szFile, CFile::modeWrite | CFile::modeCreate))
            return false;
        f.Write(data.c_str(), UINT(data.size()));
        f.Close();
        // library converts path to ANSI so prefer short path
        CString szShort;
        if(GetShortPathName(szFile, szShort.GetBufferSetLength(MAX_PATH), MAX_PATH))
        {
            szShort.ReleaseBuffer();
            szFile = szShort;
        }
        _tcsncpy_s(szPath, TT_STRLEN, szFile, _TRUNCATE);
        return true;
    };

    EncryptionContext context = {};
    context.bVerifyPeer = encryption.bVerifyPeer;
    if(!context.bVerifyPeer)
        context.nVerifyDepth = -1;

    bool ok = writeTemp(encryption.szCACertData, context.szCAFile) &&
              writeTemp(encryption.szCertData, context.szCertificateFile) &&
              writeTemp(encryption.szPrivKeyData, context.szPrivateKeyFile);

    ok = ok && TT_SetEncryptionContext(ttInst, &context);

    for(const auto& f : files)
        DeleteFile(f);
    return ok;
}

BOOL CTeamTalkDlg::Connect(LPCTSTR szAddress, UINT nTcpPort, UINT nUdpPort, BOOL bEncrypted)
{
    if( TT_GetFlags(ttInst) & CLIENT_CONNECTION)
    {
        ASSERT(FALSE);
        return FALSE;
    }
    ASSERT(szAddress);
    ASSERT(nTcpPort);
    ASSERT(nUdpPort);

    UINT nLocalTcpPort = m_xmlSettings.GetClientTcpPort(0);
    UINT nLocalUdpPort = m_xmlSettings.GetClientUdpPort(0);

    //clear session tree
    m_wndTree.ClearChannels();

    TT_SetVoiceActivationLevel(ttInst, m_xmlSettings.GetVoiceActivationLevel());

    if(bEncrypted && !SetupEncryption(m_host.encryption))
    {
        AddStatusText(LoadText(IDS_ENCRYPTIONSETUPFAILED, _T("Failed to setup encryption settings")));
        return FALSE;
    }

    BOOL bSuccess = FALSE;
    bSuccess = TT_Connect(ttInst, szAddress, nTcpPort, nUdpPort, nLocalTcpPort, nLocalUdpPort, bEncrypted);

    if(!bSuccess)
    {
        //cleanup
        Disconnect();
        return FALSE;
    }
    else
    {
        SetTimer(TIMER_ONESECOND_ID, 1000, NULL);
        m_nConnectTimerID = SetTimer(TIMER_CONNECT_TIMEOUT_ID, CONNECT_TIMEOUT, NULL);
        if(m_xmlSettings.GetVuMeterUpdate())
            SetTimer(TIMER_VOICELEVEL_ID, VUMETER_UPDATE_TIMEOUT, NULL);

        CString szText;
        szText.Format(LoadText(IDS_CONNECTING), szAddress, nTcpPort, nUdpPort);
        AddStatusText(szText);

        return TRUE;
    }
}

void CTeamTalkDlg::Disconnect()
{
    KillTimer(TIMER_VOICELEVEL_ID);

    if(m_nConnectTimerID)
        KillTimer(TIMER_CONNECT_TIMEOUT_ID);
    m_nConnectTimerID = 0;

    KillTimer(TIMER_ONESECOND_ID);

    // sync to cache
    auto users = m_wndTree.GetUsers();
    for (auto um : users)
    {
        if (!UserCacheID(um.second).IsEmpty())
            m_UserCache[UserCacheID(um.second)] = UserCached(um.second);
    }

    // store last joined channel in saved server entry with "join last channel"
    int nMyChannelID = TT_GetMyChannelID(ttInst);
    HostEntry savedEntry;
    if (nMyChannelID > 0 && m_host.szEntryName.size() &&
        m_xmlSettings.GetHostManagerEntry(m_host.szEntryName, savedEntry) &&
        savedEntry.bJoinLastChannel && savedEntry.szAddress == m_host.szAddress &&
        savedEntry.nTcpPort == m_host.nTcpPort)
    {
        TTCHAR szChannelPath[TT_STRLEN] = _T("");
        TT_GetChannelPath(ttInst, nMyChannelID, szChannelPath);
        savedEntry.szChannel = STR_UTF8(szChannelPath);
        auto ite = m_channelPasswords.find(nMyChannelID);
        if (savedEntry.szChannel == m_host.szChannel)
            savedEntry.szChPasswd = m_host.szChPasswd;
        else if (ite != m_channelPasswords.end())
            savedEntry.szChPasswd = STR_UTF8(ite->second);
        else
            savedEntry.szChPasswd.clear();
        m_xmlSettings.UpdateHostManagerEntry(savedEntry.szEntryName, savedEntry);
        m_xmlSettings.SaveFile();
    }

    TT_Disconnect(ttInst);

    TTMessage msg;
    INT32 nZero = 0;
    while(TT_GetMessage(ttInst, &msg, &nZero));

    if (m_bMediaStreamActive)
        StopMediaStream();
    UpdateMediaTab();

    m_nLastRecvBytes = m_nLastSentBytes = 0;

    //clear channels view?
    if(m_xmlSettings.GetQuitClearChannels())
        m_wndTree.ClearChannels();

    //close video sessions
    while(m_videodlgs.size())
        CloseVideoSession(m_videodlgs.begin()->first);
    m_videoignore.clear();

    //close desktop sessions
    while(m_desktopdlgs.size())
        CloseDesktopSession(m_desktopdlgs.begin()->first);
    m_desktopignore.clear();

    if (m_pOnlineUsersDlg)
        m_pOnlineUsersDlg->ResetUsers();

    //add to stopped talking (for event)
    m_Talking.clear();
    m_users.clear();
    m_useraccounts.clear();
    m_bannedusers.clear();
    m_moveusers.clear();
    RelayAudioStream(0, STREAMTYPE_NONE, FALSE);

    // reset files list and its label
    if (m_tabFiles.GetSafeHwnd())
        m_tabFiles.UpdateFiles(-1);

    UpdateWindowTitle();
}

void CTeamTalkDlg::Login()
{
    // nickname specified for the server takes precedence
    std::string szNickname = m_host.szNickname.size() ? m_host.szNickname : m_xmlSettings.GetNickname();
    // client name includes operating system, e.g. "TeamTalk5Classic (Windows 11 Version 24H2)"
    CString szClientName = APPTITLE_SHORT;
    if (m_xmlSettings.GetSendOSInfo())
        szClientName.AppendFormat(_T(" (%s)"), LPCTSTR(GetOSName()));
    int cmd = TT_DoLoginEx(ttInst,
        STR_UTF8(szNickname.c_str()),
        STR_UTF8(m_host.szUsername.c_str()),
        STR_UTF8(m_host.szPassword.c_str()), szClientName);

    m_commands[cmd] = CMD_COMPLETE_LOGIN;

    AddStatusText(LoadText(IDS_CONLOGIN, _T("Connected... logging in")));
}

void CTeamTalkDlg::UpdateWindowTitle()
{
    CString szProfileName = STR_UTF8(m_xmlSettings.GetProfileName());

    Channel chan = {};
    TT_GetChannel(ttInst, TT_GetMyChannelID(ttInst), &chan);

    //set window title
    ServerProperties prop = {};
    CString szTitle = APPTITLE;
    if(chan.nChannelID>0 && TT_GetRootChannelID(ttInst) != chan.nChannelID)
    {
        if(m_xmlSettings.GetDisplayServerName())
        {
            TT_GetServerProperties(ttInst, &prop);
            szTitle.Format(_T("%s/%s - %s"), LimitText(prop.szServerName), LimitText(chan.szName), APPTITLE);
        }
        else
        {
            szTitle.Format(_T("%s - %s"), LimitText(chan.szName), APPTITLE);
        }
    }
    else if (TT_GetServerProperties(ttInst, &prop))
    {
        szTitle.Format(_T("%s - %s"), LimitText(prop.szServerName), APPTITLE);
    }

    if(szProfileName.GetLength())
        szTitle += _T(" - ") + szProfileName;

    SetWindowText(szTitle);
}

LRESULT CTeamTalkDlg::OnMessageDlgClosed(WPARAM wParam, LPARAM lParam)
{
    mapuserdlg_t::iterator ite = m_mUserDlgs.find(int(wParam));
    if(ite != m_mUserDlgs.end())
    {
        m_wndTree.SetUserMessages(int(wParam), ite->second->m_messages);
        m_mUserDlgs.erase(ite);
    }
    m_wndTree.SetUserMessage(int(wParam), FALSE);

    return TRUE;
}

void CTeamTalkDlg::CloseMessageSessions()
{
    for(mapuserdlg_t::iterator ite = m_mUserDlgs.begin();ite != m_mUserDlgs.end();ite++)
        (*ite).second->SetAlive(FALSE);

    m_mUserDlgs.clear();
}

CMessageDlg* CTeamTalkDlg::GetUsersMessageSession(int nUserID, BOOL bCreateNew, BOOL* lpbNew)
{
    //wParam contains user id
    mapuserdlg_t::iterator ite = m_mUserDlgs.find(nUserID);

    if(ite != m_mUserDlgs.end())
    {
        if(lpbNew)
            *lpbNew = FALSE;
        return (*ite).second;
    }
    else if(bCreateNew)
    {
        User user = {}, myself = {};
        TT_GetUser(ttInst, nUserID, &user);
        TT_GetUser(ttInst, TT_GetMyUserID(ttInst), &myself);

        CString szLogFolder = STR_UTF8(m_xmlSettings.GetUserTextLogStorage());

        CMessageDlg* pMsgDlg = new CMessageDlg(m_xmlSettings, this, myself, user, szLogFolder);
        pMsgDlg->m_messages = m_wndTree.GetUserMessages(nUserID);
        m_mUserDlgs[user.nUserID] = pMsgDlg;
        MyFont font;
        string szFaceName;
        int nSize;
        bool bBold, bUnderline, bItalic;
        if(m_xmlSettings.GetFont(szFaceName, nSize, bBold, bUnderline, bItalic))
        {
            font.nSize = nSize;
            font.bBold = bBold;
            font.bUnderline = bUnderline;
            font.bItalic = bItalic;
            font.szFaceName = STR_UTF8( szFaceName.c_str() );
            ConvertFont(font, pMsgDlg->m_lf);
        }
        VERIFY(pMsgDlg->Create(CMessageDlg::IDD, GetDesktopWindow()));

        if(lpbNew)
            *lpbNew = TRUE;
        return pMsgDlg;
    }
    return NULL;
}

void CTeamTalkDlg::OpenVideoSession(int nUserID)
{
    ASSERT(nUserID & VIDEOTYPE_MASK);

    CUserVideoDlg* dlg = new CUserVideoDlg(nUserID, this);
    BOOL b = dlg->Create(CUserVideoDlg::IDD, GetDesktopWindow());
    ASSERT(b);
    dlg->ShowWindow(SW_SHOW);
    m_videodlgs[nUserID] = dlg;
    PlaySoundEvent(SOUNDEVENT_USER_VIDEOSESSION_NEW);
}

void CTeamTalkDlg::CloseVideoSession(int nUserID)
{
    ASSERT(nUserID & VIDEOTYPE_MASK);
    mapvideodlg_t::iterator ii = m_videodlgs.find(nUserID);
    if(ii != m_videodlgs.end())
    {
        ii->second->DestroyWindow();
        delete ii->second;
        m_videodlgs.erase(nUserID);
    }
}

void CTeamTalkDlg::CloseDesktopSession(int nUserID)
{
    ASSERT(nUserID>0);
    mapdesktopdlg_t::iterator ii = m_desktopdlgs.find(nUserID);
    if(ii != m_desktopdlgs.end())
    {
        ii->second->DestroyWindow();
        delete ii->second;
        m_desktopdlgs.erase(nUserID);
    }
}

void CTeamTalkDlg::StartMediaStream()
{
    if (m_xmlSettings.GetLastMediaFiles().empty())
        return;

    CString szFileName = STR_UTF8(m_xmlSettings.GetLastMediaFiles().front());
    VideoCodec vidcodec = m_xmlSettings.GetVideoCodec();
    MediaFilePlayback mfp = m_xmlSettings.GetMediaFilePlayback();

    if (!TT_StartStreamingMediaFileToChannelEx(ttInst, szFileName, &mfp, &vidcodec))
    {
        MessageBox(LoadText(IDS_STREAMFAILEDBOX, _T("Failed to stream media file.")),
            LoadText(IDD_DIALOG_STREAMMEDIA, _T("Stream Media File")), MB_OK);
        return;
    }

    // keep playback settings so the stream can be updated (pause, seek, volume)
    m_bMediaStreamActive = TRUE;
    m_mfp = mfp;
    m_mfp.uOffsetMSec = TT_MEDIAPLAYBACK_OFFSET_IGNORE;
    m_mfpVidCodec = vidcodec;
    m_mfi = {};
    _tcsncpy_s(m_mfi.szFileName, szFileName, _TRUNCATE);

    m_szStreamFileName = szFileName;
    m_nStatusMode &= ~STATUSMODE_STREAM_MEDIAFILE_PAUSED;
    m_nStatusMode |= STATUSMODE_STREAM_MEDIAFILE;
    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
    TransmitOn(STREAMTYPE_MEDIAFILE);
    UpdateMediaTab();
}

void CTeamTalkDlg::PauseResumeMediaStream()
{
    if (!m_bMediaStreamActive)
        return;

    BOOL bPause = !m_mfp.bPaused;
    m_mfp.bPaused = bPause;
    if (bPause)
        m_mfp.uOffsetMSec = TT_MEDIAPLAYBACK_OFFSET_IGNORE;
    if (!TT_UpdateStreamingMediaFileToChannel(ttInst, &m_mfp, &m_mfpVidCodec))
    {
        m_mfp.uOffsetMSec = TT_MEDIAPLAYBACK_OFFSET_IGNORE;
        MessageBox(bPause ? LoadText(IDS_STREAMPAUSEFAILED, _T("Failed to pause the stream")) :
                            LoadText(IDS_STREAMRESUMEFAILED, _T("Failed to resume the stream")),
                   LoadText(IDD_DIALOG_STREAMMEDIA, _T("Stream Media File")), MB_OK);
        StopMediaStream();
        return;
    }
    m_mfp.uOffsetMSec = TT_MEDIAPLAYBACK_OFFSET_IGNORE;

    if (bPause)
    {
        m_nStatusMode |= STATUSMODE_STREAM_MEDIAFILE_PAUSED;
        m_nStatusMode &= ~STATUSMODE_STREAM_MEDIAFILE;
    }
    else
    {
        m_nStatusMode |= STATUSMODE_STREAM_MEDIAFILE;
        m_nStatusMode &= ~STATUSMODE_STREAM_MEDIAFILE_PAUSED;
    }
    if (m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS)
    {
        AddTextToSpeechMessage(bPause ? LoadText(IDS_MEDIASTREAMPAUSED, _T("Media file paused")) :
                               LoadText(IDS_MEDIASTREAMRESUMED, _T("Media file resumed")));
    }
    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
    UpdateMediaTab();
}

// variables for customized TTS/chat history messages related to 'user'
static msgvars_t UserMsgVars(const User& user)
{
    msgvars_t vars;
    vars[_T("{user}")] = GetDisplayName(user);
    vars[_T("{username}")] = user.szUsername;
    ServerProperties srvprop = {};
    TT_GetServerProperties(ttInst, &srvprop);
    vars[_T("{server}")] = LimitText(srvprop.szServerName);
    return vars;
}

static bool UserCanTx(int nUserID, StreamTypes uStreamType, const Channel& chan)
{
    transmitusers_t users;
    GetTransmitUsers(chan, users);
    auto i = users.find(nUserID);
    bool bListed = i != users.end() && (i->second & uStreamType);
    // classroom channel lists who can transmit, otherwise the list is who is blocked
    return (chan.uChannelType & CHANNEL_CLASSROOM) ? bListed : !bListed;
}

void CTeamTalkDlg::TransmitOn(StreamTypes uStreamType)
{
    Channel chan;
    if (!m_wndTree.GetChannel(TT_GetMyChannelID(ttInst), chan))
        return;

    if (UserCanTx(TT_GetMyUserID(ttInst), uStreamType, chan) ||
        UserCanTx(TT_CLASSROOM_FREEFORALL, uStreamType, chan))
        return;

    CString szMsg;
    switch (uStreamType)
    {
    case STREAMTYPE_CHANNELMSG :
        szMsg = LoadText(IDS_TXBLOCKED_CHANMSG, _T("Text messages blocked by channel operator"));
        break;
    case STREAMTYPE_VOICE :
        szMsg = LoadText(IDS_TXBLOCKED_VOICE, _T("Voice transmission blocked by channel operator"));
        break;
    case STREAMTYPE_MEDIAFILE :
        szMsg = LoadText(IDS_TXBLOCKED_MEDIAFILE, _T("Media file transmission blocked by channel operator"));
        break;
    case STREAMTYPE_VIDEOCAPTURE :
        szMsg = LoadText(IDS_TXBLOCKED_VIDEO, _T("Video transmission blocked by channel operator"));
        break;
    case STREAMTYPE_DESKTOP :
        szMsg = LoadText(IDS_TXBLOCKED_DESKTOP, _T("Desktop transmission blocked by channel operator"));
        break;
    default :
        return;
    }

    if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_TRANSMISSION_BLOCKED)
        AddStatusText(szMsg);
}

CString CTeamTalkDlg::GetMyStatusMessage()
{
    if (m_bIdledOut)
    {
        CString szIdleMsg = STR_UTF8(m_xmlSettings.GetIdleStatusMessage());
        if (szIdleMsg.GetLength())
            return szIdleMsg;
    }
    if ((m_nStatusMode & (STATUSMODE_STREAM_MEDIAFILE | STATUSMODE_STREAM_MEDIAFILE_PAUSED)) &&
        m_szStreamFileName.GetLength() &&
        m_xmlSettings.GetStreamingStatusMessage())
    {
        return CString(::PathFindFileName(m_szStreamFileName));
    }
    // status message specified for the server takes precedence
    if ((TT_GetFlags(ttInst) & CLIENT_CONNECTION) && m_host.szStatusMsg.size())
        return CString(STR_UTF8(m_host.szStatusMsg.c_str()));
    return m_szAwayMessage;
}

void CTeamTalkDlg::StopMediaStream()
{
    TT_StopStreamingMediaFileToChannel(ttInst);

    m_bMediaStreamActive = FALSE;
    m_mfp = {};
    m_mfi = {};

    m_nStatusMode &= ~(STATUSMODE_STREAM_MEDIAFILE | STATUSMODE_STREAM_MEDIAFILE_PAUSED);
    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
    UpdateMediaTab();
}

void CTeamTalkDlg::AddStatusText(LPCTSTR szText)
{
    m_qStatusMsgs.push(szText);
	
	while(m_qStatusMsgs.size()>10)
	    m_qStatusMsgs.pop();
	
    if(m_qStatusMsgs.size() == 1)
        if(!m_nStatusTimerID)
            m_nStatusTimerID = SetTimer(TIMER_STATUSMSG_ID, 500, NULL);
    AddLogMessage(szText);
}

void CTeamTalkDlg::AddLogMessage(LPCTSTR szMsg)
{
    m_tabChat.AddLogMessage(szMsg);
}

void CTeamTalkDlg::RunWizard()
{
    CString szTitle;
    szTitle.LoadString(IDS_WIZCAPTION);
    TRANSLATE_ITEM(IDS_WIZCAPTION, szTitle);
    CWizMasterSheet dlg(szTitle);
    CWizWelcomePage welcomepage;
    CWizGeneralPage generalpage;
    CWizSoundSysPage soundpage;
    CWizCompletionPage completepage;

    /// Welcome page
    welcomepage.m_bLanguage = !m_xmlSettings.GetLanguageFile().empty();
    welcomepage.m_szLanguage = STR_UTF8( m_xmlSettings.GetLanguageFile().c_str() );

    /// General page
    generalpage.m_sNickname = STR_UTF8( m_xmlSettings.GetNickname().c_str() );
    generalpage.m_bPush = m_xmlSettings.GetPushToTalk();
    HotKey hotkey;

    m_xmlSettings.GetPushToTalkKey(hotkey);

    generalpage.m_Hotkey = hotkey;
    generalpage.m_bVoiceAct = m_xmlSettings.GetVoiceActivated();
    generalpage.m_nInactivity = m_xmlSettings.GetInactivityDelay();

    /// Sound system
    soundpage.m_nInputDevice = m_xmlSettings.GetSoundInputDevice(UNDEFINED);
    soundpage.m_nOutputDevice = m_xmlSettings.GetSoundOutputDevice(UNDEFINED);

    dlg.AddPage(&welcomepage);
    dlg.AddPage(&generalpage);
    dlg.AddPage(&soundpage);
    dlg.AddPage(&completepage);

    if(dlg.DoModal() == ID_WIZFINISH)
    {
        /// Welcome page
        if(welcomepage.m_bLanguage)
            m_xmlSettings.SetLanguageFile( STR_UTF8( welcomepage.m_szLanguage.GetBuffer() ) );

        Translate();
        TRANSLATE(*this, IDD);

        /// General page
        m_xmlSettings.SetNickname( STR_UTF8( generalpage.m_sNickname.GetBuffer() ));
        m_xmlSettings.SetPushToTalk(generalpage.m_bPush);
        HotKey hotkey = generalpage.m_Hotkey;
        if(generalpage.m_bPush && hotkey.size())
        {
            m_xmlSettings.SetPushToTalkKey(hotkey);
            TT_HotKey_Register(ttInst, HOTKEY_PUSHTOTALK_ID, &hotkey[0], INT32(hotkey.size()));
            m_szHotKey = CKeyCompDlg::GetHotkeyString(hotkey);
        }
        else
        {
            m_szHotKey.Empty();
        }
        m_xmlSettings.SetVoiceActivated(generalpage.m_bVoiceAct);
        m_xmlSettings.SetInactivityDelay(generalpage.m_nInactivity);

        /// Sound system
        m_xmlSettings.SetSoundInputDevice(soundpage.m_nInputDevice);
        m_xmlSettings.SetSoundOutputDevice(soundpage.m_nOutputDevice);

        if(completepage.m_bWebsite)
            OnHelpWebsite();
        if(completepage.m_bManual)
            OnHelpManual();
    }
}

void CTeamTalkDlg::UpdateHotKeys()
{
    TT_HotKey_Unregister(ttInst, HOTKEY_VOICEACT_ID);
    TT_HotKey_Unregister(ttInst, HOTKEY_VOLUME_PLUS);
    TT_HotKey_Unregister(ttInst, HOTKEY_VOLUME_MINUS);
    TT_HotKey_Unregister(ttInst, HOTKEY_MUTEALL);
    TT_HotKey_Unregister(ttInst, HOTKEY_VOICEGAIN_PLUS);
    TT_HotKey_Unregister(ttInst, HOTKEY_VOICEGAIN_MINUS);
    TT_HotKey_Unregister(ttInst, HOTKEY_MIN_RESTORE);
    TT_HotKey_Unregister(ttInst, HOTKEY_REINIT_SOUNDDEVS);

    HotKey hk;
    m_xmlSettings.GetHotKeyVoiceAct(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_VOICEACT_ID, &hk[0], INT32(hk.size()));
    hk.clear();

    m_xmlSettings.GetHotKeyVolumePlus(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_VOLUME_PLUS, &hk[0], INT32(hk.size()));
    hk.clear();

    m_xmlSettings.GetHotKeyVolumeMinus(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_VOLUME_MINUS, &hk[0], INT32(hk.size()));
    hk.clear();

    m_xmlSettings.GetHotKeyMuteAll(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_MUTEALL, &hk[0], INT32(hk.size()));
    hk.clear();

    m_xmlSettings.GetHotKeyVoiceGainPlus(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_VOICEGAIN_PLUS, &hk[0], INT32(hk.size()));
    hk.clear();

    m_xmlSettings.GetHotKeyVoiceGainMinus(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_VOICEGAIN_MINUS, &hk[0], INT32(hk.size()));
    hk.clear();

    m_xmlSettings.GetHotKeyMinRestore(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_MIN_RESTORE, &hk[0], INT32(hk.size()));
    hk.clear();

    m_xmlSettings.GetHotKeyReinitSoundDevs(hk);
    if(hk.size())
        TT_HotKey_Register(ttInst, HOTKEY_REINIT_SOUNDDEVS, &hk[0], INT32(hk.size()));
}

BOOL CTeamTalkDlg::PreTranslateMessage(MSG* pMsg)
{
    if (WM_KEYFIRST <= pMsg->message && pMsg->message <= WM_KEYLAST)
        if (m_hAccel && ::TranslateAccelerator(m_hWnd, m_hAccel, pMsg))
        {
            return TRUE;
        }

        return CDialogExx::PreTranslateMessage(pMsg);
}

void CTeamTalkDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogExx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TREE_SESSION, m_wndTree);
    DDX_Control(pDX, IDC_SLIDER_VOLUME, m_wndVolSlider);
    DDX_Control(pDX, IDC_SLIDER_VOICEACT, m_wndVoiceSlider);
    DDX_Control(pDX, IDC_SLIDER_GAINLEVEL, m_wndGainSlider);
    DDX_Control(pDX, IDC_PROGRESS_VOICEACT, m_wndVUProgress);
    DDX_Control(pDX, IDC_STATIC_VU, m_wndVU);
    DDX_Control(pDX, IDC_TAB_CTRL, m_wndTabCtrl);
}

BEGIN_MESSAGE_MAP(CTeamTalkDlg, CDialogExx)
    ON_WM_SYSCOMMAND()
    ON_WM_CLOSE()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_SIZE()
    ON_WM_CTLCOLOR()

    ON_MESSAGE(WM_TEAMTALK_CLIENTEVENT, OnClientEvent)
    ON_MESSAGE(WM_FILETRANSFERDLG_CLOSED, OnFileTransferDlgClosed)
    ON_MESSAGE(WM_FILESLISTCTRL_FILESDROPPED, OnFilesDropped)
    ON_MESSAGE(WM_SESSIONTREECTRL_MOVEUSER, OnMoveUser)

    ON_MESSAGE(WM_TRAY_MSG, OnTrayMessage)
    ON_MESSAGE(WM_MESSAGEDLG_CLOSED, OnMessageDlgClosed)
    ON_MESSAGE(WM_USERVIDEODLG_CLOSED, OnVideoDlgClosed)
    ON_MESSAGE(WM_USERVIDEODLG_ENDED, OnVideoDlgEnded)
    ON_MESSAGE(WM_USERDESKTOPDLG_CLOSED, OnDesktopDlgClosed)
    ON_MESSAGE(WM_USERDESKTOPDLG_ENDED, OnDesktopDlgEnded)
    ON_MESSAGE(WM_ONLINEUSERSDLG_CLOSED, OnOnlineUsersDlgClosed)

    ON_COMMAND(ID_POPUP_RESTORE, OnWindowRestore)
    ON_MESSAGE(WM_SPLITTER_MOVED, OnSplitterMoved)

    ON_MESSAGE(WM_TEAMTALKDLG_TTFILE, OnTeamTalkFile)
    ON_MESSAGE(WM_TEAMTALKDLG_TTLINK, OnTeamTalkLink)

    //tool tips
    ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTW, 0, 0xFFFF, OnToolTipText)
    ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTA, 0, 0xFFFF, OnToolTipText)

    ON_UPDATE_COMMAND_UI(ID_INDICATOR_STATS, OnUpdateStats)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_VIEWCHANNELMESSAGES, OnUpdateChannelsViewchannelmessages)
    ON_COMMAND(ID_CHANNELS_VIEWCHANNELMESSAGES, OnChannelsViewchannelmessages)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_GENERATETTURL, OnUpdateChannelsGeneratettUrl)
    ON_COMMAND(ID_CHANNELS_GENERATETTURL, OnChannelsGeneratettUrl)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SORT_ITEM1, ID_SORT_ITEM5, OnUpdateSortItem)
    ON_UPDATE_COMMAND_UI(ID_FILE_CONNECT, OnUpdateFileConnect)
    ON_COMMAND(ID_FILE_CONNECT, OnFileConnect)
    ON_COMMAND(ID_FILE_EXIT, OnFileExit)
    ON_COMMAND(ID_ME_CHANGENICK, OnMeChangenick)
    ON_UPDATE_COMMAND_UI(ID_ME_CHANGENICK, OnUpdateMeChangenick)
    ON_COMMAND(ID_ME_CHANGESTATUS, OnMeChangestatus)
    ON_UPDATE_COMMAND_UI(ID_ME_CHANGESTATUS, OnUpdateMeChangestatus)
    ON_COMMAND(ID_ME_TOGGLEQUESTIONMODE, OnMeTogglequestionmode)
    ON_UPDATE_COMMAND_UI(ID_ME_TOGGLEQUESTIONMODE, OnUpdateMeTogglequestionmode)
    ON_COMMAND(ID_ME_ENABLEHOTKEY, OnMeEnablehotkey)
    ON_UPDATE_COMMAND_UI(ID_ME_ENABLEHOTKEY, OnUpdateMeEnablehotkey)
    ON_COMMAND(ID_ME_ENABLEVOICEACTIVATION, OnMeEnablevoiceactivation)
    ON_UPDATE_COMMAND_UI(ID_ME_ENABLEVOICEACTIVATION, OnUpdateMeEnablevoiceactivation)
    ON_COMMAND(ID_USERS_VIEWINFO, OnUsersViewinfo)
    ON_UPDATE_COMMAND_UI(ID_USERS_VIEWINFO, OnUpdateUsersViewinfo)
    ON_COMMAND(ID_USERS_MESSAGES, OnUsersMessages)
    ON_UPDATE_COMMAND_UI(ID_USERS_MESSAGES, OnUpdateUsersMessages)
    ON_COMMAND(ID_USERS_MUTE_VOICE, OnUsersMuteVoice)
    ON_UPDATE_COMMAND_UI(ID_USERS_MUTE_VOICE, OnUpdateUsersMuteVoice)
    ON_COMMAND(ID_USERS_VOLUME, OnUsersVolume)
    ON_UPDATE_COMMAND_UI(ID_USERS_VOLUME, OnUpdateUsersVolume)
    ON_COMMAND(ID_USERS_KICKCHANNEL, OnUsersKickFromChannel)
    ON_UPDATE_COMMAND_UI(ID_USERS_KICKANDBAN, &CTeamTalkDlg::OnUpdateUsersKickandban)
    ON_COMMAND(ID_USERS_KICKANDBAN, &CTeamTalkDlg::OnUsersKickandban)
    ON_UPDATE_COMMAND_UI(ID_USERS_KICKCHANNEL, &CTeamTalkDlg::OnUpdateUsersKickchannel)
    ON_COMMAND(ID_USERS_MUTEALL, OnUsersMuteVoiceall)
    ON_UPDATE_COMMAND_UI(ID_USERS_MUTEALL, OnUpdateUsersMuteVoiceall)
    ON_WM_INITMENUPOPUP()
    ON_COMMAND_RANGE(ID_SOUNDCONFIG_INPUTDEV_FIRST, ID_SOUNDCONFIG_INPUTDEV_LAST, OnSoundConfigInputDevice)
    ON_COMMAND_RANGE(ID_SOUNDCONFIG_OUTPUTDEV_FIRST, ID_SOUNDCONFIG_OUTPUTDEV_LAST, OnSoundConfigOutputDevice)
    ON_COMMAND(ID_SOUNDCONFIG_REFRESH, OnSoundConfigRefresh)
    ON_COMMAND_RANGE(ID_SOUNDCONFIG_ECHOCANCEL, ID_SOUNDCONFIG_DENOISE, OnSoundConfigAudioEffect)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SOUNDCONFIG_ECHOCANCEL, ID_SOUNDCONFIG_DENOISE, OnUpdateSoundConfigAudioEffect)
    ON_COMMAND(ID_USERS_POSITIONUSERS, OnUsersPositionusers)
    ON_UPDATE_COMMAND_UI(ID_USERS_POSITIONUSERS, OnUpdateUsersPositionusers)
    ON_COMMAND(ID_CHANNELS_CREATECHANNEL, OnChannelsCreatechannel)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_CREATECHANNEL, OnUpdateChannelsCreatechannel)
    ON_COMMAND(ID_CHANNELS_JOINCHANNEL, OnChannelsJoinchannel)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_JOINCHANNEL, OnUpdateChannelsJoinchannel)
    ON_COMMAND(ID_CHANNELS_VIEWCHANNELINFO, OnChannelsViewchannelinfo)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_VIEWCHANNELINFO, OnUpdateChannelsViewchannelinfo)
    ON_NOTIFY(NM_DBLCLK, IDC_TREE_SESSION, OnNMDblclkTreeSession)
    ON_WM_TIMER()
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_SLIDER_VOLUME, OnNMCustomdrawSliderVolume)
    ON_COMMAND(ID_HELP_ABOUT, OnHelpAbout)
    ON_COMMAND(ID_HELP_WEBSITE, OnHelpWebsite)
    ON_COMMAND(ID_HELP_CHECKFORUPDATE, OnHelpCheckForUpdate)
    ON_COMMAND(ID_HELP_MANUAL, OnHelpManual)
    ON_WM_SHOWWINDOW()
    ON_WM_ENDSESSION()
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_SLIDER_VOICEACT, OnNMCustomdrawSliderVoiceact)
    ON_COMMAND(ID_FILE_PREFERENCES, OnFilePreferences)
    ON_WM_COPYDATA()
    ON_WM_DROPFILES()
    ON_UPDATE_COMMAND_UI(ID_USERS_OP, OnUpdateUsersOp)
    ON_COMMAND(ID_USERS_OP, OnUsersOp)
    ON_UPDATE_COMMAND_UI(ID_ME_USESPEECHONEVENTS, OnUpdateMeUsespeechonevents)
    ON_COMMAND(ID_ME_USESPEECHONEVENTS, OnMeUsespeechonevents)
    ON_UPDATE_COMMAND_UI(ID_ME_ENABLESOUNDEVENTS, OnUpdateMeEnableSoundEvents)
    ON_COMMAND(ID_ME_ENABLESOUNDEVENTS, OnMeEnableSoundEvents)
    ON_UPDATE_COMMAND_UI(ID_ME_HEARMYSELF, OnUpdateMeHearMyself)
    ON_COMMAND(ID_ME_HEARMYSELF, OnMeHearMyself)
    ON_UPDATE_COMMAND_UI(ID_CLIENT_SPEAKCLIENTSTATS, OnUpdateClientSpeakClientStats)
    ON_COMMAND(ID_CLIENT_SPEAKCLIENTSTATS, OnClientSpeakClientStats)
    ON_COMMAND(ID_HELP_RUNWIZARD, OnHelpRunwizard)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_UPLOADFILE, OnUpdateChannelsUploadfile)
    ON_COMMAND(ID_CHANNELS_UPLOADFILE, OnChannelsUploadfile)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_DOWNLOADFILE, OnUpdateChannelsDownloadfile)
    ON_COMMAND(ID_CHANNELS_DOWNLOADFILE, OnChannelsDownloadfile)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_DELETEFILE, OnUpdateChannelsDeletefile)
    ON_COMMAND(ID_CHANNELS_DELETEFILE, OnChannelsDeletefile)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_LEAVECHANNEL, OnUpdateChannelsLeavechannel)
    ON_COMMAND(ID_CHANNELS_LEAVECHANNEL, OnChannelsLeavechannel)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_UPDATECHANNEL, &CTeamTalkDlg::OnUpdateChannelsUpdatechannel)
    ON_COMMAND(ID_CHANNELS_UPDATECHANNEL, &CTeamTalkDlg::OnChannelsUpdatechannel)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_DELETECHANNEL, &CTeamTalkDlg::OnUpdateChannelsDeletechannel)
    ON_COMMAND(ID_CHANNELS_DELETECHANNEL, &CTeamTalkDlg::OnChannelsDeletechannel)
    ON_UPDATE_COMMAND_UI(ID_SERVER_SERVERPROPERTIES, &CTeamTalkDlg::OnUpdateServerServerproperties)
    ON_COMMAND(ID_SERVER_SERVERPROPERTIES, &CTeamTalkDlg::OnServerServerproperties)
    ON_UPDATE_COMMAND_UI(ID_SERVER_LISTUSERACCOUNTS, &CTeamTalkDlg::OnUpdateServerListuseraccounts)
    ON_COMMAND(ID_SERVER_LISTUSERACCOUNTS, &CTeamTalkDlg::OnServerListuseraccounts)
    ON_UPDATE_COMMAND_UI(ID_SERVER_SAVECONFIGURATION, &CTeamTalkDlg::OnUpdateServerSaveconfiguration)
    ON_COMMAND(ID_SERVER_SAVECONFIGURATION, &CTeamTalkDlg::OnServerSaveconfiguration)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_STOREFORMOVE, &CTeamTalkDlg::OnUpdateAdvancedStoreformove)
    ON_COMMAND(ID_ADVANCED_STOREFORMOVE, &CTeamTalkDlg::OnAdvancedStoreformove)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_MOVEUSER, &CTeamTalkDlg::OnUpdateAdvancedMoveuser)
    ON_COMMAND(ID_ADVANCED_MOVEUSER, &CTeamTalkDlg::OnAdvancedMoveuser)
    ON_UPDATE_COMMAND_UI(ID_SERVER_LISTBANNEDUSERS, &CTeamTalkDlg::OnUpdateServerListbannedusers)
    ON_COMMAND(ID_SERVER_LISTBANNEDUSERS, &CTeamTalkDlg::OnServerListbannedusers)
    ON_UPDATE_COMMAND_UI(ID_USERS_STORECONVERSATIONSTODISK, &CTeamTalkDlg::OnUpdateUsersStoreconversationstodisk)
    ON_COMMAND(ID_USERS_STORECONVERSATIONSTODISK, &CTeamTalkDlg::OnUsersStoreconversationstodisk)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_MOVEUSERDIALOG, &CTeamTalkDlg::OnUpdateAdvancedMoveuserdialog)
    ON_COMMAND(ID_ADVANCED_MOVEUSERDIALOG, &CTeamTalkDlg::OnAdvancedMoveuserdialog)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_RELAYVOICESTREAM, &CTeamTalkDlg::OnUpdateAdvancedRelayvoicestream)
    ON_COMMAND(ID_ADVANCED_RELAYVOICESTREAM, &CTeamTalkDlg::OnAdvancedRelayvoicestream)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_RELAYMEDIAFILESTREAM, &CTeamTalkDlg::OnUpdateAdvancedRelaymediafilestream)
    ON_COMMAND(ID_ADVANCED_RELAYMEDIAFILESTREAM, &CTeamTalkDlg::OnAdvancedRelaymediafilestream)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_USERMESSAGES, &CTeamTalkDlg::OnUpdateSubscriptionsUsermessages)
    ON_COMMAND(ID_SUBSCRIPTIONS_USERMESSAGES, &CTeamTalkDlg::OnSubscriptionsUsermessages)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_CHANNELMESSAGES, &CTeamTalkDlg::OnUpdateSubscriptionsChannelmessages)
    ON_COMMAND(ID_SUBSCRIPTIONS_CHANNELMESSAGES, &CTeamTalkDlg::OnSubscriptionsChannelmessages)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_BROADCASTMESSAGES, &CTeamTalkDlg::OnUpdateSubscriptionsBroadcastmessages)
    ON_COMMAND(ID_SUBSCRIPTIONS_BROADCASTMESSAGES, &CTeamTalkDlg::OnSubscriptionsBroadcastmessages)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_VOICE, &CTeamTalkDlg::OnUpdateSubscriptionsAudio)
    ON_COMMAND(ID_SUBSCRIPTIONS_VOICE, &CTeamTalkDlg::OnSubscriptionsAudio)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_INTERCEPTUSERMESSAGES, &CTeamTalkDlg::OnUpdateSubscriptionsInterceptusermessages)
    ON_COMMAND(ID_SUBSCRIPTIONS_INTERCEPTUSERMESSAGES, &CTeamTalkDlg::OnSubscriptionsInterceptusermessages)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_INTERCEPTVOICE, &CTeamTalkDlg::OnUpdateSubscriptionsInterceptaudio)
    ON_COMMAND(ID_SUBSCRIPTIONS_INTERCEPTVOICE, &CTeamTalkDlg::OnSubscriptionsInterceptaudio)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_INTERCEPTCHANNELMESSAGES, &CTeamTalkDlg::OnUpdateSubscriptionsInterceptchannelmessages)
    ON_COMMAND(ID_SUBSCRIPTIONS_INTERCEPTCHANNELMESSAGES, &CTeamTalkDlg::OnSubscriptionsInterceptchannelmessages)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWVIDEOTRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowvideotransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWVIDEOTRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowvideotransmission)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWVOICETRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowvoicetransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWVOICETRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowvoicetransmission)
    ON_UPDATE_COMMAND_UI(ID_SERVER_SERVERSTATISTICS, &CTeamTalkDlg::OnUpdateServerServerstatistics)
    ON_COMMAND(ID_SERVER_SERVERSTATISTICS, &CTeamTalkDlg::OnServerServerstatistics)
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_SLIDER_GAINLEVEL, &CTeamTalkDlg::OnNMCustomdrawSliderGainlevel)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_VIDEO, &CTeamTalkDlg::OnUpdateSubscriptionsVideo)
    ON_COMMAND(ID_SUBSCRIPTIONS_VIDEO, &CTeamTalkDlg::OnSubscriptionsVideo)
    ON_UPDATE_COMMAND_UI(ID_SERVER_ONLINEUSERS, &CTeamTalkDlg::OnUpdateServerOnlineusers)
    ON_COMMAND(ID_SERVER_ONLINEUSERS, &CTeamTalkDlg::OnServerOnlineusers)
    ON_UPDATE_COMMAND_UI(ID_SERVER_BROADCASTMESSAGE, &CTeamTalkDlg::OnUpdateServerBroadcastmessage)
    ON_COMMAND(ID_SERVER_BROADCASTMESSAGE, &CTeamTalkDlg::OnServerBroadcastmessage)
    ON_UPDATE_COMMAND_UI(ID_ME_ENABLEVIDEOTRANSMISSION, &CTeamTalkDlg::OnUpdateMeEnablevideotransmission)
    ON_COMMAND(ID_ME_ENABLEVIDEOTRANSMISSION, &CTeamTalkDlg::OnMeEnablevideotransmission)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_INTERCEPTVIDEO, &CTeamTalkDlg::OnUpdateSubscriptionsInterceptvideo)
    ON_COMMAND(ID_SUBSCRIPTIONS_INTERCEPTVIDEO, &CTeamTalkDlg::OnSubscriptionsInterceptvideo)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_DESKTOP, &CTeamTalkDlg::OnUpdateSubscriptionsDesktop)
    ON_COMMAND(ID_SUBSCRIPTIONS_DESKTOP, &CTeamTalkDlg::OnSubscriptionsDesktop)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_INTERCEPTDESKTOP, &CTeamTalkDlg::OnUpdateSubscriptionsInterceptdesktop)
    ON_COMMAND(ID_SUBSCRIPTIONS_INTERCEPTDESKTOP, &CTeamTalkDlg::OnSubscriptionsInterceptdesktop)
    ON_UPDATE_COMMAND_UI(ID_ME_ENABLEDESKTOPSHARING, &CTeamTalkDlg::OnUpdateMeEnabledesktopsharing)
    ON_COMMAND(ID_ME_ENABLEDESKTOPSHARING, &CTeamTalkDlg::OnMeEnabledesktopsharing)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_STREAMMEDIAFILETOCHANNEL, &CTeamTalkDlg::OnUpdateChannelsStreamMediaFileToChannel)
    ON_COMMAND(ID_CHANNELS_STREAMMEDIAFILETOCHANNEL, &CTeamTalkDlg::OnChannelsStreamMediaFileToChannel)
    ON_UPDATE_COMMAND_UI(ID_CHANNELS_PAUSERESUMESTREAM, &CTeamTalkDlg::OnUpdateChannelsPauseResumeStream)
    ON_UPDATE_COMMAND_UI(ID_VIEW_VOICELEVELMETER, &CTeamTalkDlg::OnUpdateViewVoiceLevelMeter)
    ON_COMMAND(ID_VIEW_VOICELEVELMETER, &CTeamTalkDlg::OnViewVoiceLevelMeter)
    ON_UPDATE_COMMAND_UI(ID_VIEW_VOICEACTSLIDER, &CTeamTalkDlg::OnUpdateViewVoiceActSlider)
    ON_COMMAND(ID_VIEW_VOICEACTSLIDER, &CTeamTalkDlg::OnViewVoiceActSlider)
    ON_COMMAND(ID_CHANNELS_PAUSERESUMESTREAM, &CTeamTalkDlg::OnChannelsPauseResumeStream)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_DESKTOPACCES, &CTeamTalkDlg::OnUpdateSubscriptionsDesktopacces)
    ON_COMMAND(ID_SUBSCRIPTIONS_DESKTOPACCES, &CTeamTalkDlg::OnSubscriptionsDesktopacces)
    ON_UPDATE_COMMAND_UI(ID_USERS_ALLOWDESKTOPACCESS, &CTeamTalkDlg::OnUpdateUsersAllowdesktopaccess)
    ON_COMMAND(ID_USERS_ALLOWDESKTOPACCESS, &CTeamTalkDlg::OnUsersAllowdesktopaccess)
    ON_UPDATE_COMMAND_UI(ID_USERS_MUTE_MEDIAFILE, &CTeamTalkDlg::OnUpdateUsersMuteMediafile)
    ON_COMMAND(ID_USERS_MUTE_MEDIAFILE, &CTeamTalkDlg::OnUsersMuteMediafile)
    ON_UPDATE_COMMAND_UI(ID_USERS_KICKFROMSERVER, &CTeamTalkDlg::OnUpdateUsersKickfromserver)
    ON_COMMAND(ID_USERS_KICKFROMSERVER, &CTeamTalkDlg::OnUsersKickfromserver)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_INCVOLUMEMEDIAFILE, &CTeamTalkDlg::OnUpdateAdvancedIncvolumemediafile)
    ON_COMMAND(ID_ADVANCED_INCVOLUMEMEDIAFILE, &CTeamTalkDlg::OnAdvancedIncvolumemediafile)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_INCVOLUMEVOICE, &CTeamTalkDlg::OnUpdateAdvancedIncvolumevoice)
    ON_COMMAND(ID_ADVANCED_INCVOLUMEVOICE, &CTeamTalkDlg::OnAdvancedIncvolumevoice)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_LOWERVOLUMEMEDIAFILE, &CTeamTalkDlg::OnUpdateAdvancedLowervolumemediafile)
    ON_COMMAND(ID_ADVANCED_LOWERVOLUMEMEDIAFILE, &CTeamTalkDlg::OnAdvancedLowervolumemediafile)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_LOWERVOLUMEVOICE, &CTeamTalkDlg::OnUpdateAdvancedLowervolumevoice)
    ON_COMMAND(ID_ADVANCED_LOWERVOLUMEVOICE, &CTeamTalkDlg::OnAdvancedLowervolumevoice)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWDESKTOPTRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowdesktoptransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWDESKTOPTRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowdesktoptransmission)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWMEDIAFILETRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowmediafiletransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWMEDIAFILETRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowmediafiletransmission)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_MEDIAFILESTREAM, &CTeamTalkDlg::OnUpdateSubscriptionsMediafilestream)
    ON_COMMAND(ID_SUBSCRIPTIONS_MEDIAFILESTREAM, &CTeamTalkDlg::OnSubscriptionsMediafilestream)
    ON_UPDATE_COMMAND_UI(ID_SUBSCRIPTIONS_INTERCEPTMEDIAFILESTREAM, &CTeamTalkDlg::OnUpdateSubscriptionsInterceptmediafilestream)
    ON_COMMAND(ID_SUBSCRIPTIONS_INTERCEPTMEDIAFILESTREAM, &CTeamTalkDlg::OnSubscriptionsInterceptmediafilestream)
    ON_UPDATE_COMMAND_UI(ID_USERINFO_SPEAKUSERINFO, &CTeamTalkDlg::OnUpdateUserinfoSpeakuserinfo)
    ON_COMMAND(ID_USERINFO_SPEAKUSERINFO, &CTeamTalkDlg::OnUserinfoSpeakuserinfo)
    ON_UPDATE_COMMAND_UI(ID_CHANNELINFO_SPEAKCHANNELINFO, &CTeamTalkDlg::OnUpdateChannelinfoSpeakchannelinfo)
    ON_COMMAND(ID_CHANNELINFO_SPEAKCHANNELINFO, &CTeamTalkDlg::OnChannelinfoSpeakchannelinfo)
    ON_COMMAND(ID_HELP_RESETPREFERENCESTODEFAULT, &CTeamTalkDlg::OnHelpResetpreferencestodefault)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWALLVOICETRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowallvoicetransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWALLVOICETRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowallvoicetransmission)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWALLVIDEOTRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowallvideotransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWALLVIDEOTRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowallvideotransmission)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWALLMEDIAFILETRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowallmediafiletransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWALLMEDIAFILETRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowallmediafiletransmission)
    ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWALLDESKTOPTRANSMISSION, &CTeamTalkDlg::OnUpdateAdvancedAllowalldesktoptransmission)
    ON_COMMAND(ID_ADVANCED_ALLOWALLDESKTOPTRANSMISSION, &CTeamTalkDlg::OnAdvancedAllowalldesktoptransmission)
    ON_UPDATE_COMMAND_UI(ID_CHANNELINFO_SPEAKCHANNELSTATE, &CTeamTalkDlg::OnUpdateChannelinfoSpeakchannelstate)
    ON_COMMAND(ID_CHANNELINFO_SPEAKCHANNELSTATE, &CTeamTalkDlg::OnChannelinfoSpeakchannelstate)
        ON_UPDATE_COMMAND_UI(ID_KICK_KICKANDBANFROMCHANNEL, &CTeamTalkDlg::OnUpdateKickKickandbanfromchannel)
        ON_COMMAND(ID_KICK_KICKANDBANFROMCHANNEL, &CTeamTalkDlg::OnKickKickandbanfromchannel)
        ON_UPDATE_COMMAND_UI(ID_CHANNELS_BANNEDUSERSINCHANNEL, &CTeamTalkDlg::OnUpdateChannelsBannedusersinchannel)
        ON_COMMAND(ID_CHANNELS_BANNEDUSERSINCHANNEL, &CTeamTalkDlg::OnChannelsBannedusersinchannel)
        ON_COMMAND(ID_CLIENT_NEWCLIENTINSTANCE, &CTeamTalkDlg::OnClientNewclientinstance)
        ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWALLCHANNEL, &CTeamTalkDlg::OnUpdateAdvancedAllowallchannel)
        ON_COMMAND(ID_ADVANCED_ALLOWALLCHANNEL, &CTeamTalkDlg::OnAdvancedAllowallchannel)
        ON_UPDATE_COMMAND_UI(ID_ADVANCED_ALLOWCHANNELTEXTMESSAGE, &CTeamTalkDlg::OnUpdateAdvancedAllowchanneltextmessage)
        ON_COMMAND(ID_ADVANCED_ALLOWCHANNELTEXTMESSAGE, &CTeamTalkDlg::OnAdvancedAllowchanneltextmessage)
        END_MESSAGE_MAP()


// CTeamTalkDlg message handlers
    
LRESULT CTeamTalkDlg::OnClientEvent(WPARAM wParam, LPARAM lParam)
{
    TTMessage msg;
    ZERO_STRUCT(msg);

    int nWait = 0;
    while(TT_GetMessage(ttInst, &msg, &nWait))
    {
        switch(msg.nClientEvent)
        {
        case CLIENTEVENT_CON_SUCCESS :
            OnConnectSuccess(msg);
            break;
        case CLIENTEVENT_CON_FAILED :
            OnConnectFailed(msg);
            break;
        case CLIENTEVENT_CON_LOST :
            OnConnectionLost(msg);
            break;
        case CLIENTEVENT_SOUNDDEVICE_REMOVED :
            OnSoundDeviceRemoved(msg);
            break;
        case CLIENTEVENT_CON_CRYPT_ERROR :
            OnConnectCryptError(msg);
            break;
        case CLIENTEVENT_CMD_PROCESSING :
            OnCommandProc(msg);
            break;
        case CLIENTEVENT_CMD_ERROR :
            OnCommandError(msg);
            break;
        case CLIENTEVENT_CMD_MYSELF_LOGGEDIN :
            OnLoggedIn(msg);
            break;
        case CLIENTEVENT_CMD_MYSELF_LOGGEDOUT :
            OnLoggedOut(msg);
            break;
        case CLIENTEVENT_CMD_MYSELF_KICKED :
            OnKicked(msg);
            break;
        case CLIENTEVENT_CMD_USER_LOGGEDIN :
            OnUserLogin(msg);
            break;
        case CLIENTEVENT_CMD_USER_LOGGEDOUT :
            OnUserLogout(msg);
            break;
        case CLIENTEVENT_CMD_USER_UPDATE :
            OnUserUpdate(msg);
            break;
        case CLIENTEVENT_CMD_USER_JOINED :
            OnUserAdd(msg);
            break;
        case CLIENTEVENT_CMD_USER_LEFT :
            OnUserRemove(msg);
            break;
        case CLIENTEVENT_USER_AUDIOBLOCK :
        {
            AudioBlock* block = TT_AcquireUserAudioBlock(ttInst, msg.nStreamType, msg.nSource);
            if (block)
            {
                if ((msg.nStreamType == STREAMTYPE_VOICE && msg.nSource == m_nRelayVoiceUserID) ||
                    (msg.nStreamType == STREAMTYPE_MEDIAFILE_AUDIO && msg.nSource == m_nRelayMediaFileUserID))
                    TT_InsertAudioBlock(ttInst, block);
                TT_ReleaseUserAudioBlock(ttInst, block);
            }
            break;
        }
        case CLIENTEVENT_CMD_USER_TEXTMSG :
            OnUserMessage(msg);
            break;
        case CLIENTEVENT_CMD_CHANNEL_NEW :
            OnChannelAdd(msg);
            break;
        case CLIENTEVENT_CMD_CHANNEL_UPDATE :
            OnChannelUpdate(msg);
            break;
        case CLIENTEVENT_CMD_CHANNEL_REMOVE :
            OnChannelRemove(msg);
            break;
        case CLIENTEVENT_CMD_SERVER_UPDATE :
            OnServerUpdate(msg);
            break;
        case CLIENTEVENT_CMD_SERVERSTATISTICS :
            OnServerStatistics(msg);
            break;
        case CLIENTEVENT_CMD_FILE_NEW :
            OnFileAdd(msg);
            break;
        case CLIENTEVENT_CMD_FILE_REMOVE :
            OnFileRemove(msg);
            break;
        case CLIENTEVENT_CMD_USERACCOUNT :
            OnUserAccount(msg);
            break;
        case CLIENTEVENT_CMD_BANNEDUSER :
            OnBannedUser(msg);
            break;
        case CLIENTEVENT_USER_STATECHANGE :
            OnUserStateChange(msg);
            break;
        case CLIENTEVENT_USER_VIDEOCAPTURE :
            OnUserVideoCaptureFrame(msg);
            break;
        case CLIENTEVENT_USER_MEDIAFILE_VIDEO :
            OnUserMediaVideoFrame(msg);
            break;
        case CLIENTEVENT_USER_DESKTOPWINDOW :
            OnUserDesktopWindow(msg);
            break;
        case CLIENTEVENT_USER_RECORD_MEDIAFILE :
            OnUserAudioFile(msg);
            break;
        case CLIENTEVENT_USER_DESKTOPINPUT :
            OnUserDesktopInput(msg);
            break;
        case CLIENTEVENT_VOICE_ACTIVATION :
            OnVoiceActivated(msg);
            break;
        case CLIENTEVENT_HOTKEY :
            OnHotKey(msg);
            break;
        case CLIENTEVENT_FILETRANSFER :
            OnFileTransfer(msg);
            break;
        case CLIENTEVENT_DESKTOPWINDOW_TRANSFER :
            OnDesktopWindowTransfer(msg);
            break;
        case CLIENTEVENT_STREAM_MEDIAFILE :
            OnStreamMediaFile(msg);
            break;
        case CLIENTEVENT_INTERNAL_ERROR :
            OnInternalError(msg);
            break;
        case CLIENTEVENT_LOCAL_MEDIAFILE :
            if (m_pStreamMediaDlg)
                m_pStreamMediaDlg->ProcessTTMessage(msg);
            break;
        }
    }
    return TRUE;
}

void CTeamTalkDlg::OnConnectSuccess(const TTMessage& msg)
{
    //kill connect timeout
    if(m_nConnectTimerID)
        KillTimer(TIMER_CONNECT_TIMEOUT_ID);
    m_nConnectTimerID = 0;
    //kill reconnect timer
    if(m_nReconnectTimerID)
        KillTimer(m_nReconnectTimerID);
    m_nReconnectTimerID = 0;

    std::smatch sm;
    if (m_host.szUsername == WEBLOGIN_BEARWARE_USERNAME ||
        std::regex_search(m_host.szUsername, sm, std::regex(WEBLOGIN_BEARWARE_USERNAMEPOSTFIX "$")) && sm.size())
    {
        std::string username, token;
        m_xmlSettings.GetBearWareLogin(username, token);

        if(username.empty())
        {
            CBearWareLoginDlg dlg;
            if(dlg.DoModal() == IDOK)
            {
                username = STR_UTF8(dlg.m_szUsername);
                token = STR_UTF8(dlg.m_szToken);
                m_xmlSettings.SetBearWareLogin(STR_UTF8(dlg.m_szUsername), STR_UTF8(dlg.m_szToken));
            }
        }

        ServerProperties srvprop = {};
        TT_GetServerProperties(ttInst, &srvprop);

        CString szUsername = STR_UTF8(username), szToken = STR_UTF8(token);
        m_httpWebLogin.reset(new CHttpRequest(WEBLOGIN_BEARWARE_URLTOKEN(URLEncode(szUsername), URLEncode(szToken), URLEncode(srvprop.szAccessToken))));
        SetTimer(TIMER_HTTPREQUEST_WEBLOGIN_ID, 500, NULL);
        SetTimer(TIMER_HTTPREQUEST_WEBLOGIN_TIMEOUT_ID, 10000, NULL);
    }
    else
    {
        Login();
    }
    UpdateWindowTitle();
}

void CTeamTalkDlg::OnConnectFailed(const TTMessage& msg)
{
    Disconnect();

    CString s;
    s.Format(LoadText(IDS_CONNFAILED, _T("Failed to connect to %s TCP port %d UDP port %d")), STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort, m_host.nUdpPort);
    AddStatusText(s);

    //reconnect to latest?
    if (m_xmlSettings.GetReconnectOnDropped())
    {
        if (m_nReconnectTimerID)
            KillTimer(m_nReconnectTimerID);
        m_nReconnectTimerID = SetTimer(TIMER_RECONNECT_ID, RECONNECT_TIMEOUT, NULL);
    }
}

void CTeamTalkDlg::OnConnectCryptError(const TTMessage& msg)
{
    CString s;
    s.Format(LoadText(IDS_CONCRYPTERROR, _T("Secure connection failed due to error 0x%x: %s.")),
             msg.nSource, msg.clienterrormsg.szErrorMsg);
    AddStatusText(s);
}

void CTeamTalkDlg::OnConnectionLost(const TTMessage& msg)
{
    Disconnect();

    CString s;
    s.Format(LoadText(IDS_CONLOST, _T("Connection lost to %s TCP port %d UDP port %d")), STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort, m_host.nUdpPort);
    AddStatusText(s);
    if (m_xmlSettings.GetEventTTSEvents() & TTS_SERVER_CONNECTIVITY)
        AddTextToSpeechMessage(s);

    //reconnect to latest?
    if(m_xmlSettings.GetReconnectOnDropped())
    {
        ASSERT(m_nReconnectTimerID == 0);
        if(m_nReconnectTimerID)
            KillTimer(m_nReconnectTimerID);
        m_nReconnectTimerID = SetTimer(TIMER_RECONNECT_ID, RECONNECT_TIMEOUT, NULL);
    }

    PlaySoundEvent(SOUNDEVENT_CONNECTION_LOST);
}

void CTeamTalkDlg::OnLoggedIn(const TTMessage& msg)
{
    AddStatusText(LoadText(IDS_CONSUCCESS, _T("Successfully logged in")));
    if (m_xmlSettings.GetEventTTSEvents() & TTS_SERVER_CONNECTIVITY)
    {
        ServerProperties srvprop = {};
        TT_GetServerProperties(ttInst, &srvprop);
        CString szConnected;
        szConnected.Format(LoadText(IDS_TTSCONNECTEDTO, _T("Connected to %s")), LimitText(srvprop.szServerName));
        AddTextToSpeechMessage(szConnected);
    }

    m_nStatusMode &= ~STATUSMODE_GENDER_MASK;

    switch (m_xmlSettings.GetGender(DEFAULT_GENDER))
    {
    case GENDER_MALE :
        m_nStatusMode |= STATUSMODE_MALE;
        break;
    case GENDER_FEMALE :
        m_nStatusMode |= STATUSMODE_FEMALE;
        break;
    case GENDER_NEUTRAL :
    default :
        m_nStatusMode |= STATUSMODE_NEUTRAL;
        break;
    }
    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
    UpdateMediaTab();
}

void CTeamTalkDlg::OnLoggedOut(const TTMessage& msg)
{
    AddStatusText(LoadText(IDS_LOGOUTSUCCESS, _T("Successfully logged out")));
    UpdateMediaTab();
}

void CTeamTalkDlg::OnKicked(const TTMessage& msg)
{
    if(msg.nSource == 0)
    {
        PlaySoundEvent(SOUNDEVENT_CONNECTION_LOST);
        if(msg.ttType == __USER)
        {
            CString szMsg;
            szMsg.Format(LoadText(IDS_KICKEDFROMSERVER, _T("You have been kicked from server by %s.")), GetDisplayName(msg.user));
            AfxMessageBox(szMsg);
        }
        else
        {
            AfxMessageBox(LoadText(IDS_KICKEDFROMSERVERBYUNK, _T("You have been kicked from server by an unknown user.")));
        }
    }
    else
    {
        if (msg.ttType == __USER)
        {
            CString szMsg;
            szMsg.Format(LoadText(IDS_KICKEDFROMCHANNEL, _T("You have been kicked from channel by %s.")), GetDisplayName(msg.user));
            AfxMessageBox(szMsg);
        }
        else
        {
            AfxMessageBox(LoadText(IDS_KICKEDFROMCHANNELBYUNK, _T("You have been kicked from channel by an unknown user.")));
        }
    }
}

void CTeamTalkDlg::OnServerUpdate(const TTMessage& msg)
{
    ASSERT(msg.ttType == __SERVERPROPERTIES);

    m_wndTree.UpdServerName(msg.serverproperties);
    m_tabChat.SetServerInfo(msg.serverproperties.szServerName,
                                          msg.serverproperties.szMOTD);
    UpdateWindowTitle();

    if(m_xmlSettings.GetMotdDialog() && _tcslen(msg.serverproperties.szMOTD))
    {
        CString szMsg;
        szMsg.Format(LoadText(IDS_MOTDWELCOMEMSG, _T("Welcome to %s.\r\nMessage of the day: %s")),
                     msg.serverproperties.szServerName, msg.serverproperties.szMOTD);
        MessageBox(szMsg, LoadText(IDS_MOTDWELCOME, _T("Welcome")), MB_ICONINFORMATION);
    }
}

// RX/TX in KBytes per second for status bar, in user's locale if enabled
static CString FormatRxTx(float rxKB, float txKB, int nPingMSec, LPCTSTR szSuffix)
{
    CString szText;
    if (IsLocalFormatEnabled())
    {
        CString szRx = FormatByteSize(INT64(rxKB * 1024)), szTx = FormatByteSize(INT64(txKB * 1024));
        if (nPingMSec >= 0)
            szText.Format(LoadText(IDS_RXTXPINGSIZE, _T("RX: %s TX: %s PING: %u %s")), szRx.GetString(), szTx.GetString(), nPingMSec, szSuffix);
        else
            szText.Format(LoadText(IDS_RXTXSIZE, _T("RX: %s TX: %s %s")), szRx.GetString(), szTx.GetString(), szSuffix);
    }
    else if (nPingMSec >= 0)
        szText.Format(LoadText(IDS_RXTXPING, _T("RX: %.2fKB TX: %.2fKB PING: %u %s")), rxKB, txKB, nPingMSec, szSuffix);
    else
        szText.Format(LoadText(IDS_RXTX, _T("RX: %.2fKB TX: %.2fKB %s")), rxKB, txKB, szSuffix);
    return szText;
}

static CString FormatRxTxBytes(INT64 nRX, INT64 nTX)
{
    CString szText;
    if (IsLocalFormatEnabled())
        szText.Format(_T("%s/%s"), FormatByteSize(nRX).GetString(), FormatByteSize(nTX).GetString());
    else
        szText.Format(_T("%I64d/%I64d"), nRX/1024, nTX/1024);
    return szText;
}

void CTeamTalkDlg::OnServerStatistics(const TTMessage& msg)
{
    ASSERT(msg.ttType == __SERVERSTATISTICS);

    CServerStatisticsDlg dlg(this);
    const ServerStatistics& stats = msg.serverstatistics;
    dlg.m_szTotalRxTx = FormatRxTxBytes(stats.nTotalBytesRX, stats.nTotalBytesTX);
    dlg.m_szVoiceRxTx = FormatRxTxBytes(stats.nVoiceBytesRX, stats.nVoiceBytesTX);
    dlg.m_szVideoRxTx = FormatRxTxBytes(stats.nVideoCaptureBytesRX, stats.nVideoCaptureBytesTX);
    dlg.m_szMediaFileRXTX = FormatRxTxBytes(stats.nMediaFileBytesRX, stats.nMediaFileBytesTX);
    dlg.m_szDesktopRXTX = FormatRxTxBytes(stats.nDesktopBytesRX, stats.nDesktopBytesTX);
    dlg.m_szFilesRxTx = FormatRxTxBytes(stats.nFilesRx, stats.nFilesTx);
    dlg.m_szUsersServed.Format(_T("%I32d"), stats.nUsersServed);
    dlg.m_szUsersPeak.Format(_T("%I32d"), stats.nUsersPeak);
    dlg.DoModal();
}

void CTeamTalkDlg::OnCommandError(const TTMessage& msg)
{
    CString szError = LoadText(IDS_ERROROCCURREDCOMMAND, _T("An error occurred while perform a requested command:\r\n"));

    switch(msg.clienterrormsg.nErrorNo)
    {
    case CMDERR_SYNTAX_ERROR :
        szError += LoadText(IDS_CMDERR_SYNTAX_ERROR, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_UNKNOWN_COMMAND :
        szError += LoadText(IDS_CMDERR_UNKNOWN_COMMAND, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_MISSING_PARAMETER :
        szError += LoadText(IDS_CMDERR_MISSING_PARAMETER, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_INCOMPATIBLE_PROTOCOLS :
        szError += LoadText(IDS_CMDERR_INCOMPATIBLE_PROTOCOLS, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_UNKNOWN_AUDIOCODEC :
        szError += LoadText(IDS_CMDERR_UNKNOWN_AUDIOCODEC, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_INVALID_USERNAME :
        szError += LoadText(IDS_CMDERR_INVALID_USERNAME, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_INCORRECT_CHANNEL_PASSWORD :
        szError += LoadText(IDS_CMDERR_INCORRECT_CHANNEL_PASSWORD, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_INVALID_ACCOUNT :
        szError += LoadText(IDS_CMDERR_INVALID_ACCOUNT, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_MAX_SERVER_USERS_EXCEEDED :
        szError += LoadText(IDS_CMDERR_MAX_SERVER_USERS_EXCEEDED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_MAX_CHANNEL_USERS_EXCEEDED :
        szError += LoadText(IDS_CMDERR_MAX_CHANNEL_USERS_EXCEEDED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_SERVER_BANNED :
        szError += LoadText(IDS_CMDERR_SERVER_BANNED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_NOT_AUTHORIZED :
        szError += LoadText(IDS_CMDERR_NOT_AUTHORIZED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_MAX_DISKUSAGE_EXCEEDED :
        szError += LoadText(IDS_CMDERR_MAX_DISKUSAGE_EXCEEDED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_INCORRECT_OP_PASSWORD :
        szError += LoadText(IDS_CMDERR_INCORRECT_OP_PASSWORD, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_AUDIOCODEC_BITRATE_LIMIT_EXCEEDED :
        szError += LoadText(IDS_CMDERR_AUDIOCODEC_BITRATE_LIMIT_EXCEEDED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_MAX_LOGINS_PER_IPADDRESS_EXCEEDED :
        szError += LoadText(IDS_CMDERR_MAX_LOGINS_PER_IPADDRESS_EXCEEDED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_MAX_CHANNELS_EXCEEDED :
        szError += LoadText(IDS_CMDERR_MAX_CHANNELS_EXCEEDED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_COMMAND_FLOOD :
        szError += LoadText(IDS_CMDERR_COMMAND_FLOOD, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_CHANNEL_BANNED :
        szError += LoadText(IDS_CMDERR_CHANNEL_BANNED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_NOT_LOGGEDIN :
        szError += LoadText(IDS_CMDERR_NOT_LOGGEDIN, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_ALREADY_LOGGEDIN :
        szError += LoadText(IDS_CMDERR_ALREADY_LOGGEDIN, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_NOT_IN_CHANNEL :
        szError += LoadText(IDS_CMDERR_NOT_IN_CHANNEL, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_ALREADY_IN_CHANNEL :
        szError += LoadText(IDS_CMDERR_ALREADY_IN_CHANNEL, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_CHANNEL_ALREADY_EXISTS :
        szError += LoadText(IDS_CMDERR_CHANNEL_ALREADY_EXISTS, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_CHANNEL_NOT_FOUND :
        szError += LoadText(IDS_CMDERR_CHANNEL_NOT_FOUND, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_BAN_NOT_FOUND :
        szError += LoadText(IDS_CMDERR_BAN_NOT_FOUND, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_FILETRANSFER_NOT_FOUND :
        szError += LoadText(IDS_CMDERR_FILETRANSFER_NOT_FOUND, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_OPENFILE_FAILED :
        szError += LoadText(IDS_CMDERR_OPENFILE_FAILED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_ACCOUNT_NOT_FOUND :
        szError += LoadText(IDS_CMDERR_ACCOUNT_NOT_FOUND, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_FILE_NOT_FOUND :
        szError += LoadText(IDS_CMDERR_FILE_NOT_FOUND, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_FILE_ALREADY_EXISTS :
        szError += LoadText(IDS_CMDERR_FILE_ALREADY_EXISTS, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_FILESHARING_DISABLED :
        szError += LoadText(IDS_CMDERR_FILESHARING_DISABLED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_CHANNEL_HAS_USERS :
        szError += LoadText(IDS_CMDERR_CHANNEL_HAS_USERS, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_LOGINSERVICE_UNAVAILABLE :
        szError += LoadText(IDS_CMDERR_LOGINSERVICE_UNAVAILABLE, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_MAX_FILETRANSFERS_EXCEEDED :
        szError += LoadText(IDS_CMDERR_MAX_FILETRANSFERS_EXCEEDED, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_CHANNEL_CANNOT_BE_HIDDEN :
        szError += LoadText(IDS_CMDERR_CHANNEL_CANNOT_BE_HIDDEN, msg.clienterrormsg.szErrorMsg);
        break;
    case CMDERR_USER_NOT_FOUND :
        //just ignore if reply to unsubscribe. It's used for closing streams
        if(m_commands[m_nCurrentCmdID] == CMD_COMPLETE_UNSUBSCRIBE)
        {
            szError.Empty();
            break;
        }
        szError += LoadText(IDS_CMDERR_USER_NOT_FOUND, msg.clienterrormsg.szErrorMsg);
        break;
    default :
        //unknown error occured
        szError = LoadText(IDS_UNKNOWNERROR, _T("An unknown error occurred. Check that the action you\r\nperformed is supported by the server. This error is most\r\nlikely caused by an incompability issue between the server\r\nand your client:\r\n"));
        szError += msg.clienterrormsg.szErrorMsg;
        break;
    }

    // ask for username and password again on login error
    // and channel password again on incorrect channel password
    int cmdFailed = CMD_COMPLETE_NONE;
    auto iCmd = m_commands.find(msg.nSource);
    if (iCmd != m_commands.end())
        cmdFailed = iCmd->second;
    bool bRetryLogin = msg.clienterrormsg.nErrorNo == CMDERR_INVALID_ACCOUNT && cmdFailed == CMD_COMPLETE_LOGIN;
    bool bRetryJoin = msg.clienterrormsg.nErrorNo == CMDERR_INCORRECT_CHANNEL_PASSWORD &&
                      cmdFailed == CMD_COMPLETE_JOIN && m_nLastJoinChannelID > 0;

    if (szError.GetLength() && !bRetryLogin && !bRetryJoin)
    {
        AfxMessageBox(szError);
    }

    // remove command complete notification, since the command failed
    m_commands.erase(msg.nSource);

    if (bRetryLogin)
    {
        CLoginInfoDlg dlg(LoadText(IDS_LOGINERROR, _T("Login error")),
                          LoadText(IDS_LOGINERRORRETRY, _T("Incorrect username or password. Try again.")),
                          STR_UTF8(m_host.szUsername.c_str()), STR_UTF8(m_host.szPassword.c_str()), false, this);
        if (dlg.DoModal() == IDOK && (TT_GetFlags(ttInst) & CLIENT_CONNECTED))
        {
            m_xmlSettings.RemoveLatestHostEntry(m_host);
            m_host.szUsername = STR_UTF8(dlg.m_szUsername);
            m_host.szPassword = STR_UTF8(dlg.m_szPassword);
            m_xmlSettings.AddLatestHostEntry(m_host);
            Login();
        }
    }
    else if (bRetryJoin)
    {
        int nChannelID = m_nLastJoinChannelID;
        CLoginInfoDlg dlg(LoadText(IDS_JOINCHANNELERROR, _T("Join channel error")),
                          LoadText(IDS_JOINCHANNELERRORRETRY, _T("Incorrect channel password. Try again.")),
                          _T(""), m_channelPasswords[nChannelID], true, this);
        if (dlg.DoModal() == IDOK)
        {
            m_channelPasswords[nChannelID] = dlg.m_szPassword;
            TTCHAR szChannelPath[TT_STRLEN] = _T("");
            if (TT_GetChannelPath(ttInst, nChannelID, szChannelPath))
            {
                m_host.szChannel = STR_UTF8(szChannelPath);
                m_host.szChPasswd = STR_UTF8(dlg.m_szPassword);
            }
            int nCmdID = TT_DoJoinChannelByID(ttInst, nChannelID, dlg.m_szPassword);
            if (nCmdID > 0)
                m_commands[nCmdID] = CMD_COMPLETE_JOIN;
        }
    }
}

void CTeamTalkDlg::OnCommandProc(const TTMessage& msg)
{
    cmdreply_t::iterator ite = m_commands.find(msg.nSource);
    if(msg.bActive)
    {
        m_nCurrentCmdID = msg.nSource;
        return;
    }
    if(ite == m_commands.end())
    {
        m_nCurrentCmdID = 0;
        return;
    }

    switch(ite->second)
    {
    case CMD_COMPLETE_LOGIN :
    {
        if(m_xmlSettings.GetDefaultSubscriptions() != UNDEFINED)
        {
            vector<User> users;
            int count = 0;
            TT_GetServerUsers(ttInst, NULL, &count);
            if(count)
            {
                users.resize(count);
                TT_GetServerUsers(ttInst, &users[0], &count);
                for(size_t i=0;i<users.size();i++)
                    DefaultUnsubscribe(users[i].nUserID);
            }
        }

        UserAccount account;
        if(TT_GetMyUserAccount(ttInst, &account) && 
           !CString(account.szInitChannel).IsEmpty())
        {
            m_host.szChannel = STR_UTF8(account.szInitChannel);
            m_host.szChPasswd.clear();
        }

        if (m_host.szChannel.size())
        {
            JoinInitialChannel();
        }
        else if(m_xmlSettings.GetAutoJoinRootChannel())
        {
            int nCmdID = TT_DoJoinChannelByID(ttInst, TT_GetRootChannelID(ttInst), _T(""));
            m_commands[nCmdID] = CMD_COMPLETE_JOIN;
        }
        break;
    }
    case CMD_COMPLETE_LISTACCOUNTS :
    {
        CUserAccountsDlg dlg(this);
        dlg.m_accounts = m_useraccounts;
        dlg.m_szSort = m_xmlSettings.GetListSort("useraccounts", "username", dlg.m_bSortAscending);
        dlg.DoModal();
        m_xmlSettings.SetListSort("useraccounts", dlg.m_szSort, dlg.m_bSortAscending);
        m_useraccounts.clear();
    }
    break;
    case CMD_COMPLETE_LIST_SERVERBANS:
    case CMD_COMPLETE_LIST_CHANNELBANS :
    {
        CBannedDlg dlg;
        dlg.m_vecBanned = m_bannedusers;
        dlg.m_szSort = m_xmlSettings.GetListSort("bannedusers", "", dlg.m_bSortAscending);
        if (ite->second == CMD_COMPLETE_LIST_CHANNELBANS)
        {
            TTCHAR szChannelPath[TT_STRLEN] = _T("");
            if (TT_GetChannelPath(ttInst, m_nBanListChannelID, szChannelPath))
                dlg.m_szChannelPath = szChannelPath;
        }
        if(dlg.DoModal() == IDOK)
        {
            for(size_t i=0;i<dlg.m_vecUnBanned.size();i++)
                TT_DoUnBanUserEx(ttInst, &dlg.m_vecUnBanned[i]);
        }
        m_xmlSettings.SetListSort("bannedusers", dlg.m_szSort, dlg.m_bSortAscending);
        m_bannedusers.clear();
        break;
    }
    case CMD_COMPLETE_PING :
        SpeakClientStats();
        break;
    }

    m_commands.erase(ite);
    m_nCurrentCmdID = 0;
}

void CTeamTalkDlg::OnUserLogin(const TTMessage& msg)
{
    ASSERT(msg.ttType == __USER);
    const User& user = msg.user;
    m_users.insert(user.nUserID);
    m_wndTree.AddUser(user);

    if(m_pOnlineUsersDlg)
        m_pOnlineUsersDlg->AddUser(user);

    if(m_xmlSettings.GetAudioLogStorageMode() & AUDIOSTORAGE_SEPARATEFILES)
    {
        CString szAudioFolder = STR_UTF8(m_xmlSettings.GetAudioLogStorage());
        AudioFileFormat uAFF = (AudioFileFormat)m_xmlSettings.GetAudioLogStorageFormat();

        if(szAudioFolder.GetLength())
            TT_SetUserMediaStorageDir(ttInst, user.nUserID, szAudioFolder,
                                  NULL, uAFF);
    }

    DefaultUnsubscribe(user.nUserID);

    if (m_commands[m_nCurrentCmdID] == CMD_COMPLETE_NONE)
    {
        CString szMsg, szFormat;
        szFormat = LoadText(IDS_USERLOGIN);
        szMsg.Format(szFormat, GetDisplayName(user));
        msgvars_t vars = UserMsgVars(user);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_USER_LOGGEDIN)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_USER_LOGGEDIN, vars, szMsg));
        PlaySoundEvent(SOUNDEVENT_USER_LOGGED_IN);
        if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_LOGGEDIN)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_USER_LOGGEDIN, vars, szMsg));
    }

    // sync user settings from cache
    CString szCacheID = UserCacheID(msg.user);
    if (m_xmlSettings.GetRestoreUserFromWebLogin() && m_UserCache.find(szCacheID) != m_UserCache.end())
        m_UserCache[szCacheID].Sync(ttInst, msg.user);
}

void CTeamTalkDlg::OnUserLogout(const TTMessage& msg)
{
    ASSERT(msg.ttType == __USER);
    const User& user = msg.user;

    CMessageDlg* pDlg = GetUsersMessageSession(msg.user.nUserID, FALSE);
    if(pDlg)
    {
        pDlg->SetAlive(FALSE);
    }

    m_users.erase(user.nUserID);
    m_wndTree.RemoveUser(user);

    if (m_pOnlineUsersDlg)
        m_pOnlineUsersDlg->RemoveUser(msg.user.nUserID);

    CString szMsg, szFormat;
    szFormat = LoadText(IDS_USERLOGOUT);
    szMsg.Format(szFormat, GetDisplayName(user));
    msgvars_t vars = UserMsgVars(user);
    if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_USER_LOGGEDOUT)
        AddStatusText(GetCustomMessage(CMSG_HISTORY_USER_LOGGEDOUT, vars, szMsg));
    PlaySoundEvent(SOUNDEVENT_USER_LOGGED_OUT);
    if(m_xmlSettings.GetEventTTSEvents() & TTS_USER_LOGGEDOUT)
        AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_USER_LOGGEDOUT, vars, szMsg));

    // user settings in cache
    CString szCacheID = UserCacheID(msg.user);
    if (!szCacheID.IsEmpty())
        m_UserCache[szCacheID] = UserCached(msg.user);
}

/* SESSION_TREE UPDATES    */
void CTeamTalkDlg::OnUserAdd(const TTMessage& msg)
{
    ASSERT(msg.ttType == __USER);

    const User& user = msg.user;
    m_wndTree.AddUser(user);

    if(m_pOnlineUsersDlg)
        m_pOnlineUsersDlg->AddUser(user);

    Channel chan;
    m_wndTree.GetChannel(user.nChannelID, chan);

    if(user.nUserID != TT_GetMyUserID(ttInst))
    {
        CString szMsg, szFormat;

        if(TT_GetMyChannelID(ttInst) == user.nChannelID)
        {
            szFormat = LoadText(IDS_CHANNEL_JOINED);
            szMsg.Format(szFormat, GetDisplayName(user));
            msgvars_t vars = UserMsgVars(user);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_USER_JOINED_SAME)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_USER_JOINED_SAME, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_JOINED_SAME)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_USER_JOINED_SAME, vars, szMsg));

            //don't play sound when I join
            if(user.nUserID != TT_GetMyUserID(ttInst))
                PlaySoundEvent(SOUNDEVENT_USER_JOIN);
        }
        else if (m_commands[m_nCurrentCmdID] != CMD_COMPLETE_LOGIN)
        {
            CString szRoot;
            szRoot.LoadString(IDS_ROOTCHANNEL);
            TRANSLATE_ITEM(IDS_ROOTCHANNEL, szRoot);

            szFormat = LoadText(IDS_USERJOINEDCHANNEL);
            if(chan.nParentID == 0)
                szMsg.Format(szFormat, GetDisplayName(user), szRoot);
            else
                szMsg.Format(szFormat, GetDisplayName(user), chan.szName);

            msgvars_t vars = UserMsgVars(user);
            vars[_T("{channel}")] = chan.nParentID == 0 ? szRoot : CString(chan.szName);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_USER_JOINED)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_USER_JOINED, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_JOINED)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_USER_JOINED, vars, szMsg));
        }
    }
    else //myself joined channel
    {
        OnChannelJoined(chan);
    }

    if(m_xmlSettings.GetAudioLogStorageMode() & AUDIOSTORAGE_SEPARATEFILES)
    {
        CString szAudioFolder = STR_UTF8(m_xmlSettings.GetAudioLogStorage());
        AudioFileFormat uAFF = (AudioFileFormat)m_xmlSettings.GetAudioLogStorageFormat();
        if(szAudioFolder.GetLength())
            TT_SetUserMediaStorageDir(ttInst, user.nUserID, szAudioFolder, NULL, uAFF);
    }

    double d = m_xmlSettings.GetMediaStreamVsVoice(DEFAULT_MEDIA_VS_VOICE);
    d /= 100.;
    TT_SetUserVolume(ttInst, user.nUserID, STREAMTYPE_MEDIAFILE_AUDIO,
                     INT32(RefVolume(DEFAULT_SOUND_OUTPUT_VOLUME) * d));
    TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, user.nUserID);

    // sync user settings from cache
    if ((TT_GetMyUserRights(ttInst) & USERRIGHT_VIEW_ALL_USERS) == USERRIGHT_NONE)
    {
        CString szCacheID = UserCacheID(msg.user);
        if (m_xmlSettings.GetRestoreUserFromWebLogin() && m_UserCache.find(szCacheID) != m_UserCache.end())
            m_UserCache[szCacheID].Sync(ttInst, msg.user);
    }
}

void CTeamTalkDlg::OnUserUpdate(const TTMessage& msg)
{
    //new user info
    const User& user = msg.user;

    //get old user info
    User oldUser;
    m_wndTree.GetUser(user.nUserID, oldUser);
    m_wndTree.UpdateUser(user);

    if(user.nUserID != TT_GetMyUserID(ttInst) &&
       user.nChannelID == TT_GetMyChannelID(ttInst) &&
       (oldUser.nStatusMode & STATUSMODE_QUESTION) == 0 &&
       (user.nStatusMode & STATUSMODE_QUESTION))
    {
        PlaySoundEvent(SOUNDEVENT_USER_QUESTIONMODE);
        if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_QUESTIONMODE)
        {
            CString szMsg;
            szMsg.Format(LoadText(IDS_USERQUESTIONMODE, _T("%s set question mode")), GetDisplayName(user));
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_QUESTIONMODE, UserMsgVars(user), szMsg));
        }
    }

    if(m_pOnlineUsersDlg)
        m_pOnlineUsersDlg->AddUser(user);

    CString szName = GetDisplayName(user);
    CString szText, szFormat;
    CString szSubOn = LoadText(IDS_SUBON, _T("On"));
    CString szSubOff = LoadText(IDS_SUBOFF, _T("Off"));
    msgvars_t vars = UserMsgVars(user);
    auto SubscriptionMsgVars = [&](const CString& szType, bool bOn)
    {
        vars[_T("{type}")] = szType;
        vars[_T("{state}")] = bOn ? szSubOn : szSubOff;
    };
    
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_USER_MSG) !=
        (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_USER_MSG))
    {
        szFormat = LoadText(IDS_SUBINT_TEXTMSG);
        szText.Format(szFormat, szName, int(user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_USER_MSG) != SUBSCRIBE_NONE?szSubOn:szSubOff);
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUBINT_TXTMSG_PRIV), (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_USER_MSG) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_PRIVATE)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_PRIVATE)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
        PlaySoundEvent((user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_USER_MSG) ? SOUNDEVENT_INTERCEPT : SOUNDEVENT_INTERCEPT_END);
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_CHANNEL_MSG) !=
        (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_CHANNEL_MSG))
    {
        szFormat = LoadText(IDS_SUBINT_CHANTEXTMSG);
        szText.Format(szFormat, szName, int(user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_CHANNEL_MSG) != SUBSCRIBE_NONE?szSubOn:szSubOff);
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUBINT_TXTMSG_CHAN), (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_CHANNEL_MSG) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_CHANNEL)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_CHANNEL)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
        PlaySoundEvent((user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_CHANNEL_MSG) ? SOUNDEVENT_INTERCEPT : SOUNDEVENT_INTERCEPT_END);
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VOICE) !=
        (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VOICE))
    {
        szFormat = LoadText(IDS_SUBINT_VOICE);
        szText.Format(szFormat, szName, int(user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VOICE) != SUBSCRIBE_NONE?szSubOn:szSubOff);
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUBINT_VOICE), (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VOICE) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_VOICE)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_INTERCEPT_VOICE)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
        PlaySoundEvent((user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VOICE) ? SOUNDEVENT_INTERCEPT : SOUNDEVENT_INTERCEPT_END);
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VIDEOCAPTURE) !=
        (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VIDEOCAPTURE))
    {
        szFormat = LoadText(IDS_SUBINT_VIDEO);
        szText.Format(szFormat, szName, int(user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VIDEOCAPTURE) != SUBSCRIBE_NONE?szSubOn:szSubOff);
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUBINT_VIDEO), (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VIDEOCAPTURE) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_VIDEO)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_INTERCEPT_VIDEO)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
        PlaySoundEvent((user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_VIDEOCAPTURE) ? SOUNDEVENT_INTERCEPT : SOUNDEVENT_INTERCEPT_END);
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_DESKTOP) !=
        (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_DESKTOP))
    {
        szFormat = LoadText(IDS_SUBINT_DESKTOP);
        szText.Format(szFormat, szName, int(user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_DESKTOP) != SUBSCRIBE_NONE?szSubOn:szSubOff);
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUBINT_DESKTOP), (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_DESKTOP) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_DESKTOP)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_INTERCEPT_DESKTOP)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
        PlaySoundEvent((user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_DESKTOP) ? SOUNDEVENT_INTERCEPT : SOUNDEVENT_INTERCEPT_END);
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_MEDIAFILE) !=
        (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_MEDIAFILE))
    {
        szFormat = LoadText(IDS_SUBINT_MEDIAFILE);
        szText.Format(szFormat, szName, int(user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_MEDIAFILE) != SUBSCRIBE_NONE?szSubOn:szSubOff);
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUBINT_MEDIAFILE), (user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_MEDIAFILE) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_MEDIAFILE)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_INTERCEPT_MEDIAFILE)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
        PlaySoundEvent((user.uPeerSubscriptions & SUBSCRIBE_INTERCEPT_MEDIAFILE) ? SOUNDEVENT_INTERCEPT : SOUNDEVENT_INTERCEPT_END);
    }
    //if not in same channel, then ignore
    if(user.nChannelID != TT_GetMyChannelID(ttInst) || !user.nChannelID)
        return;

    if((oldUser.uPeerSubscriptions & SUBSCRIBE_USER_MSG) !=
        (user.uPeerSubscriptions & SUBSCRIBE_USER_MSG))
    {
        szFormat = LoadText(IDS_SUB_TEXTMSG);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_USER_MSG) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_TXTMSG_PRIV), (user.uPeerSubscriptions & SUBSCRIBE_USER_MSG) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_PRIVATE)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_TEXTMSG_PRIVATE)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_CHANNEL_MSG) !=
        (user.uPeerSubscriptions & SUBSCRIBE_CHANNEL_MSG))
    {
        szFormat = LoadText(IDS_SUB_CHANTEXTMSG);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_CHANNEL_MSG) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_TXTMSG_CHAN), (user.uPeerSubscriptions & SUBSCRIBE_CHANNEL_MSG) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_CHANNEL)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_TEXTMSG_CHANNEL)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_BROADCAST_MSG) !=
        (user.uPeerSubscriptions & SUBSCRIBE_BROADCAST_MSG))
    {
        szFormat = LoadText(IDS_SUB_BCASTTEXTMSG);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_BROADCAST_MSG) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_TXTMSG_BCAST), (user.uPeerSubscriptions & SUBSCRIBE_BROADCAST_MSG) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_BROADCAST)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_TEXTMSG_BROADCAST)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_VOICE) !=
        (user.uPeerSubscriptions & SUBSCRIBE_VOICE))
    {
        szFormat = LoadText(IDS_SUB_VOICE);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_VOICE) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_VOICE), (user.uPeerSubscriptions & SUBSCRIBE_VOICE) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_VOICE)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_VOICE)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_VIDEOCAPTURE) !=
        (user.uPeerSubscriptions & SUBSCRIBE_VIDEOCAPTURE))
    {
        szFormat = LoadText(IDS_SUB_VIDEO);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_VIDEOCAPTURE) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_VIDEO), (user.uPeerSubscriptions & SUBSCRIBE_VIDEOCAPTURE) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_VIDEO)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_VIDEO)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_DESKTOP) !=
        (user.uPeerSubscriptions & SUBSCRIBE_DESKTOP))
    {
        szFormat = LoadText(IDS_SUB_DESKTOP);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_DESKTOP) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_DESKTOP), (user.uPeerSubscriptions & SUBSCRIBE_DESKTOP) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_DESKTOP)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_DESKTOP)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_DESKTOPINPUT) !=
        (user.uPeerSubscriptions & SUBSCRIBE_DESKTOPINPUT))
    {
        szFormat = LoadText(IDS_SUB_DESKTOPINPUT);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_DESKTOPINPUT) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_DESKTOPINPUT), (user.uPeerSubscriptions & SUBSCRIBE_DESKTOPINPUT) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_DESKTOPINPUT)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if(user.uPeerSubscriptions & SUBSCRIBE_DESKTOPINPUT)
        {
            szFormat = LoadText(IDS_DESKTOPINPUT_GRANTED);
            szText.Format(szFormat, szName);
            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_DESKTOPINPUT)
                AddTextToSpeechMessage(szText);
        }
        else
        {
            szFormat = LoadText(IDS_DESKTOPINPUT_RETRACT);
            szText.Format(szFormat, szName);
            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_DESKTOPINPUT)
                AddTextToSpeechMessage(szText);
        }
    }
    if((oldUser.uPeerSubscriptions & SUBSCRIBE_MEDIAFILE) !=
        (user.uPeerSubscriptions & SUBSCRIBE_MEDIAFILE))
    {
        szFormat = LoadText(IDS_SUB_MEDIAFILE);
        szText.Format(szFormat, szName, (int(user.uPeerSubscriptions & SUBSCRIBE_MEDIAFILE) != SUBSCRIBE_NONE?szSubOn:szSubOff));
        SubscriptionMsgVars(LoadText(IDS_PROPPAGE_SUB_MEDIAFILE), (user.uPeerSubscriptions & SUBSCRIBE_MEDIAFILE) != SUBSCRIBE_NONE);
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SUBSCRIPTIONS_MEDIAFILE)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_SUBCHANGE, vars, szText));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_MEDIAFILE)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_SUBCHANGE, vars, szText));
    }
    if((oldUser.uLocalSubscriptions & SUBSCRIBE_DESKTOPINPUT) !=
        (user.uLocalSubscriptions & SUBSCRIBE_DESKTOPINPUT))
    {
        if(user.uLocalSubscriptions & SUBSCRIBE_DESKTOPINPUT)
        {
            szFormat = LoadText(IDS_DESKTOPINPUT_ACTIVE);
            szText.Format(szFormat, szName);
            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_DESKTOPINPUT)
                AddTextToSpeechMessage(szText);
        }
        else
        {
            szFormat = LoadText(IDS_DESKTOPINPUT_STOPPED);
            szText.Format(szFormat, szName);
            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_DESKTOPINPUT)
                AddTextToSpeechMessage(szText);
        }
    }
}

void CTeamTalkDlg::OnUserRemove(const TTMessage& msg)
{
    const User& user = msg.user;
    Channel chan;
    m_wndTree.GetChannel(msg.nSource, chan);

    if(msg.user.nUserID == TT_GetMyUserID(ttInst))
    {
        //myself left channel
        OnChannelLeft(chan);
    }
    m_wndTree.RemoveUser(user);
    if (user.nUserID == m_nRelayVoiceUserID || user.nUserID == m_nRelayMediaFileUserID)
        RelayAudioStream(user.nUserID, STREAMTYPE_NONE, FALSE);
    if(user.nUserID != TT_GetMyUserID(ttInst))
    {
        CString szMsg, szFormat;

        if(TT_GetMyChannelID(ttInst) == msg.nSource)
        {
            szFormat = LoadText(IDS_CHANNEL_LEFT);
            szMsg.Format(szFormat, GetDisplayName(user));

            PlaySoundEvent(SOUNDEVENT_USER_LEFT);

            msgvars_t vars = UserMsgVars(user);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_USER_LEFT_SAME)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_USER_LEFT_SAME, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_LEFT_SAME)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_USER_LEFT_SAME, vars, szMsg));
        }
        else if (m_commands[m_nCurrentCmdID] == CMD_COMPLETE_NONE)
        {
            CString szRoot;
            szRoot.LoadString(IDS_ROOTCHANNEL);
            TRANSLATE_ITEM(IDS_ROOTCHANNEL, szRoot);

            szFormat = LoadText(IDS_USERLEFTCHANNEL);
            if(chan.nParentID == 0)
                szMsg.Format(szFormat, GetDisplayName(user), szRoot);
            else
                szMsg.Format(szFormat, GetDisplayName(user), chan.szName);

            msgvars_t vars = UserMsgVars(user);
            vars[_T("{channel}")] = chan.nParentID == 0 ? szRoot : CString(chan.szName);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_USER_LEFT)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_USER_LEFT, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_LEFT)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_USER_LEFT, vars, szMsg));
        }
    }

    if ((TT_GetMyUserRights(ttInst) & USERRIGHT_VIEW_ALL_USERS) == USERRIGHT_NONE)
    {
        // sync user settings to cache
        CString szCacheID = UserCacheID(msg.user);
        if (!szCacheID.IsEmpty())
            m_UserCache[szCacheID] = UserCached(msg.user);
    }
}

void CTeamTalkDlg::OnChannelAdd(const TTMessage& msg)
{
    ASSERT(msg.ttType == __CHANNEL);
    const Channel& chan = msg.channel;
    m_wndTree.AddChannel(chan);
}

int TransmitToggled(const Channel& chan, StreamTypes uPrev, StreamTypes uCur, StreamTypes uTypes)
{
    int ret;
    if ((uCur & uTypes) && (uPrev & uTypes) != (uCur & uTypes))
        ret = 1;
    else if((uCur & uTypes) == STREAMTYPE_NONE && (uPrev & uTypes) != (uCur & uTypes))
        ret = -1;
    else
        ret = 0;
    return (chan.uChannelType & CHANNEL_CLASSROOM) ? ret : -ret;
}

void CTeamTalkDlg::OnChannelUpdate(const TTMessage& msg)
{
    ASSERT(msg.ttType == __CHANNEL);
    const Channel& chan = msg.channel;

    Channel oldchan = {};
    if(!m_wndTree.GetChannel(chan.nChannelID, oldchan))
        return;

    m_wndTree.UpdateChannel(chan);

    if(chan.nChannelID == TT_GetMyChannelID(ttInst))
    {
        UpdateAudioConfig();
        UpdateWindowTitle();
    }

    // Solo transmission
    if(chan.transmitUsersQueue[0] == TT_GetMyUserID(ttInst) &&
        oldchan.transmitUsersQueue[0] != TT_GetMyUserID(ttInst))
        PlaySoundEvent(SOUNDEVENT_TRANSMITQUEUE_HEAD);

    if(chan.transmitUsersQueue[0] != TT_GetMyUserID(ttInst) &&
        oldchan.transmitUsersQueue[0] == TT_GetMyUserID(ttInst))
        PlaySoundEvent(SOUNDEVENT_TRANSMITQUEUE_STOP);

    // remaining is for class room channel
    if(TT_GetMyChannelID(ttInst) != chan.nChannelID)
        return;

    transmitusers_t oldTransmit, newTransmit;
    transmitusers_t::iterator ii;
    GetTransmitUsers(oldchan, oldTransmit);
    GetTransmitUsers(chan, newTransmit);

    User user;
    CString szMsg, szFormat;

    std::set<int> modified;
    for(auto id : oldTransmit)
        modified.insert(id.first);
    for(auto id : newTransmit)
        modified.insert(id.first);

    for (auto userid : modified)
    {
        CString szName;
        if(userid == TT_CLASSROOM_FREEFORALL)
            szName = LoadText(IDS_EVERYONE);
        else if(!m_wndTree.GetUser(userid, user))
            continue;
        else
            szName = GetDisplayName(user);

        msgvars_t vars;
        if (userid != TT_CLASSROOM_FREEFORALL)
            vars = UserMsgVars(user);
        vars[_T("{user}")] = szName;
        auto ClassroomMsgVars = [&](const CString& szType, bool bEnabled)
        {
            vars[_T("{type}")] = szType;
            vars[_T("{state}")] = bEnabled ? LoadText(IDS_CMSG_ENABLED, _T("Enabled")) : LoadText(IDS_CMSG_DISABLED, _T("Disabled"));
        };

        int ret = TransmitToggled(chan, oldTransmit[userid], newTransmit[userid], STREAMTYPE_CHANNELMSG);
        if(ret != 0)
        {
            if (ret < 0)
                szMsg.Format(LoadText(IDS_NOLONGERTRANSMITCHANMSG, _T("%s can no longer transmit channel messages!")), szName);
            else
                szMsg.Format(LoadText(IDS_CANNOWTRANSMITCHANMSG, _T("%s can now transmit channel messages!")), szName);

            ClassroomMsgVars(LoadText(IDS_CMSG_TYPE_CHANMSG, _T("Channel messages")), ret > 0);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_CLASSROOM_CHANMSG_TX)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_CLASSROOM, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_CLASSROOM_CHANMSG_TX)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_CLASSROOM, vars, szMsg));
        }
        ret = TransmitToggled(chan, oldTransmit[userid], newTransmit[userid], STREAMTYPE_VOICE);
        if(ret != 0)
        {
            if (ret < 0)
                szMsg.Format(LoadText(IDS_NOLONGERTRANSMIT, _T("%s can no longer transmit voice!")), szName);
            else
                szMsg.Format(LoadText(IDS_CANNOWTRANSMIT, _T("%s can now transmit voice!")), szName);

            ClassroomMsgVars(LoadText(IDS_CMSG_TYPE_VOICE, _T("Voice")), ret > 0);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_CLASSROOM_VOICE_TX)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_CLASSROOM, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_CLASSROOM_VIDEO_TX)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_CLASSROOM, vars, szMsg));
        }
        ret = TransmitToggled(chan, oldTransmit[userid], newTransmit[userid], STREAMTYPE_VIDEOCAPTURE);
        if(ret != 0)
        {
            if (ret < 0)
                szMsg.Format(LoadText(IDS_NOLONGERTRANSMITVIDEO, _T("%s can no longer transmit video input!")), szName);
            else
                szMsg.Format(LoadText(IDS_CANNOWTRANSMITVIDEO, _T("%s can now transmit video input!")), szName);

            ClassroomMsgVars(LoadText(IDS_CMSG_TYPE_VIDEO, _T("Video")), ret > 0);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_CLASSROOM_VIDEO_TX)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_CLASSROOM, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_CLASSROOM_VOICE_TX)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_CLASSROOM, vars, szMsg));
        }
        ret = TransmitToggled(chan, oldTransmit[userid], newTransmit[userid], STREAMTYPE_DESKTOP);
        if(ret != 0)
        {
            if (ret < 0)
                szMsg.Format(LoadText(IDS_NOLONGERTRANSMITDESKTOP, _T("%s can no longer transmit shared desktops!")), szName);
            else
                szMsg.Format(LoadText(IDS_CANNOWTRANSMITDESKTOP, _T("%s can now transmit shared desktops!")), szName);

            ClassroomMsgVars(LoadText(IDS_CMSG_TYPE_DESKTOP, _T("Desktop")), ret > 0);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_CLASSROOM_DESKTOP_TX)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_CLASSROOM, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_CLASSROOM_DESKTOP_TX)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_CLASSROOM, vars, szMsg));
        }
        ret = TransmitToggled(chan, oldTransmit[userid], newTransmit[userid], STREAMTYPE_MEDIAFILE);
        if(ret != 0)
        {
            if (ret < 0)
                szMsg.Format(LoadText(IDS_NOLONGERTRANSMITMEDIAFILE, _T("%s can no longer transmit media files!")), szName);
            else
                szMsg.Format(LoadText(IDS_CANNOWTRANSMITMEDIAFILE, _T("%s can now transmit media files!")), szName);
            ClassroomMsgVars(LoadText(IDS_CMSG_TYPE_MEDIAFILE, _T("Media files")), ret > 0);
            if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_CLASSROOM_MEDIAFILE_TX)
                AddStatusText(GetCustomMessage(CMSG_HISTORY_CLASSROOM, vars, szMsg));
            if (m_xmlSettings.GetEventTTSEvents() & TTS_CLASSROOM_MEDIAFILE_TX)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_CLASSROOM, vars, szMsg));
        }
    }
}

void CTeamTalkDlg::OnChannelRemove(const TTMessage& msg)
{
    ASSERT(msg.ttType == __CHANNEL);
    const Channel& chan = msg.channel;
    m_wndTree.RemoveChannel(chan);
}

void CTeamTalkDlg::OnChannelJoined(const Channel& chan)
{
    m_tabFiles.UpdateFiles(chan.nChannelID);

    m_tabChat.SetChannelInfo(chan.nChannelID);
    m_tabChat.m_wndChanMessage.EnableWindow(TRUE);

    CString szMsg, szFormat;
    if(chan.nChannelID>0 && TT_GetRootChannelID(ttInst) != chan.nChannelID) {
        if(chan.uChannelType & CHANNEL_CLASSROOM)
        {
            szFormat = LoadText(IDS_CLASSROOM_SELF_JOINED);
            szMsg.Format(szFormat, LimitText(chan.szName));
        }
        else
        {
            szFormat = LoadText(IDS_CHANNEL_SELF_JOINED);
            szMsg.Format(szFormat, LimitText(chan.szName));
        }
    } else {
        CString szRoot;
        szRoot.LoadString(IDS_ROOTCHANNEL);
        TRANSLATE_ITEM(IDS_ROOTCHANNEL, szRoot);
        if(chan.uChannelType & CHANNEL_CLASSROOM)
        {
            szFormat = LoadText(IDS_CLASSROOM_SELF_JOINED);
            szMsg.Format(szFormat, LimitText(szRoot));
        }
        else
        {
            szFormat = LoadText(IDS_CHANNEL_SELF_JOINED);
            szMsg.Format(szFormat, LimitText(szRoot));
        }
    }

    if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_JOINED)
        AddTextToSpeechMessage(szMsg);

    UpdateChannelLog();

    UpdateAudioStorage(TRUE);
    UpdateAudioConfig();
    UpdateWindowTitle();
}

void CTeamTalkDlg::OnChannelLeft(const Channel& chan)
{
    m_tabFiles.UpdateFiles(-1);
    m_tabChat.m_wndChanMessage.EnableWindow(FALSE);
    UpdateWindowTitle();

    CString szMsg, szFormat;
    if(chan.nChannelID>0 && TT_GetRootChannelID(ttInst) != chan.nChannelID) {
        szFormat = LoadText(IDS_CHANNEL_SELF_LEFT);
        szMsg.Format(szFormat, chan.szName);
    } else {
        CString szRoot;
        szRoot.LoadString(IDS_ROOTCHANNEL);
        TRANSLATE_ITEM(IDS_ROOTCHANNEL, szRoot);
        szFormat = LoadText(IDS_CHANNEL_SELF_LEFT);
        szMsg.Format(szFormat, szRoot);
    }

    AddStatusText(szMsg);
    if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_LEFT)
        AddTextToSpeechMessage(szMsg);
}

void CTeamTalkDlg::OnFileAdd(const TTMessage& msg)
{
    ASSERT(msg.ttType == __REMOTEFILE);
    const RemoteFile& remotefile = msg.remotefile;
    m_tabFiles.AddFile(remotefile.nChannelID, remotefile.nFileID);

    if(remotefile.nChannelID == TT_GetMyChannelID(ttInst) &&
       m_commands[m_nCurrentCmdID] != CMD_COMPLETE_LOGIN &&
       m_commands[m_nCurrentCmdID] != CMD_COMPLETE_JOIN)
    {
        PlaySoundEvent(SOUNDEVENT_FILES_UPDATED);
        CString szMsg;
        szMsg.Format(LoadText(IDS_FILEADDED, _T("File %s added")), remotefile.szFileName);
        msgvars_t vars;
        User user = {};
        BOOL bUser = TT_GetUserByUsername(ttInst, remotefile.szUsername, &user);
        if (bUser)
            vars = UserMsgVars(user);
        else
            vars[_T("{username}")] = remotefile.szUsername;
        if (remotefile.szUsername != STR_UTF8(m_host.szUsername)) {
            if (bUser)
                szMsg.Format(LoadText(IDS_FILEADDBY, _T("File %s added by %s")), remotefile.szFileName, GetDisplayName(user));
        }
        vars[_T("{filename}")] = remotefile.szFileName;
        TCHAR szSize[64] = {};
        StrFormatByteSize64(remotefile.nFileSize, szSize, 64);
        vars[_T("{filesize}")] = szSize;
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_FILE_ADD)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_FILE_ADDED, vars, szMsg));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_FILE_ADD)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_FILE_ADDED, vars, szMsg));
    }
}

void CTeamTalkDlg::OnFileRemove(const TTMessage& msg)
{
    const RemoteFile& remotefile = msg.remotefile;
    m_tabFiles.RemoveFile(remotefile.nChannelID, remotefile.nFileID);

    if(remotefile.nChannelID == TT_GetMyChannelID(ttInst))
    {
        PlaySoundEvent(SOUNDEVENT_FILES_UPDATED);
        CString szMsg;
        szMsg.Format(LoadText(IDS_FILEREMOVED, _T("File %s removed")), remotefile.szFileName);
        msgvars_t vars;
        User user = {};
        BOOL bUser = TT_GetUserByUsername(ttInst, remotefile.szUsername, &user);
        if (bUser)
            vars = UserMsgVars(user);
        else
            vars[_T("{username}")] = remotefile.szUsername;
        if (remotefile.szUsername != STR_UTF8(m_host.szUsername)) {
            if (bUser)
                szMsg.Format(LoadText(IDS_FILEREMOVEDBY, _T("Removed file %s created by %s")), remotefile.szFileName, GetDisplayName(user));
        }
        vars[_T("{file}")] = remotefile.szFileName;
        if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_FILE_REMOVE)
            AddStatusText(GetCustomMessage(CMSG_HISTORY_FILE_REMOVED, vars, szMsg));
        if (m_xmlSettings.GetEventTTSEvents() & TTS_FILE_REMOVE)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_FILE_REMOVED, vars, szMsg));
    }
}

void CTeamTalkDlg::OnUserAccount(const TTMessage& msg)
{
    m_useraccounts.push_back(msg.useraccount);
}

void CTeamTalkDlg::OnBannedUser(const TTMessage& msg)
{
    m_bannedusers.push_back(msg.banneduser);
}

void CTeamTalkDlg::OnUserMessage(const TTMessage& msg)
{
    //wParam = userid, lParam = message index

    MyTextMessage textmsg = MyTextMessage(msg.textmessage);

    // combine text messages which are split into several parts
    auto mergeKey = std::make_pair(int(textmsg.nMsgType), textmsg.nFromUserID);
    CString& szMerge = m_mergeMessages[mergeKey];
    szMerge += textmsg.szMessage;
    if (textmsg.bMore)
    {
        // prevent out-of-memory
        if (szMerge.GetLength() > TT_STRLEN * 1000)
            m_mergeMessages.erase(mergeKey);
        return;
    }
    textmsg.szContent = szMerge;
    m_mergeMessages.erase(mergeKey);

    switch(textmsg.nMsgType)
    {
    case MSGTYPE_USER :
    {
        m_wndTree.AddUserMessage(textmsg.nFromUserID, textmsg);

        PlaySoundEvent(SOUNDEVENT_USER_TEXTMSG);

        //find message session
        BOOL bNew = FALSE;
        CMessageDlg* pMsgDlg = GetUsersMessageSession(textmsg.nFromUserID,
                                                      TRUE, &bNew);

        if(pMsgDlg)
        {
            if(!bNew)
            {
                MyTextMessage msg;
                if(m_wndTree.GetLastUserMessage(textmsg.nFromUserID, msg))
                    pMsgDlg->AppendMessage(msg, TRUE);
            }

            if( m_xmlSettings.GetPopupOnMessage() )
            {
                // don't steal focus from the main window unless enabled
                pMsgDlg->ShowWindow(m_xmlSettings.GetActivateMessageDialog() ? SW_SHOW : SW_SHOWNA);
                //pMsgDlg->SetForegroundWindow();
            }
            m_wndTree.SetUserMessage(textmsg.nFromUserID, TRUE);
        }
        else
        {
            if( m_xmlSettings.GetPopupOnMessage() )
            {
                HTREEITEM hItem = m_wndTree.GetUserItem(textmsg.nFromUserID);
                if(hItem)
                {
                    m_wndTree.SelectItem(hItem);
                    OnUsersMessages();
                }
            }
            else
            {
                m_wndTree.SetUserMessage(textmsg.nFromUserID, TRUE);
            }
        }

        User user;
        if(TT_GetUser(ttInst, textmsg.nFromUserID, &user))
        {
            CString szName = GetDisplayName(user);
            CString szFmt, szMsg;
            szFmt.LoadString(IDS_USERTEXTMSG);
            TRANSLATE_ITEM(IDS_USERTEXTMSG, szFmt);
            szMsg.Format(szFmt, szName, (LPCTSTR)textmsg.szContent);
            msgvars_t vars = UserMsgVars(user);
            vars[_T("{message}")] = textmsg.szContent;
            if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_TEXTMSG_PRIVATE)
                AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_PRIVATEMSG, vars, szMsg));
        }
    }
    break;
    case MSGTYPE_CHANNEL :
    {
        User user;
        //add message to channel console
        if(TT_GetUser(ttInst, textmsg.nFromUserID, &user))
        {
            CString szName = GetDisplayName(user);
            CString szLine = m_tabChat.AddMessage(szName, textmsg);

            if(!m_bTwoPanes)
                m_wndTree.SetChannelMessage(textmsg.nFromUserID, TRUE);

            Channel chan;
            if(m_wndTree.GetChannel(textmsg.nChannelID, chan))
                WriteLogMsg(m_logChan, szLine + _T("\r\n"));
            
            CString szFmt, szMsg;
            msgvars_t vars = UserMsgVars(user);
            vars[_T("{message}")] = textmsg.szContent;
            if(textmsg.nFromUserID == TT_GetMyUserID(ttInst)) {
                szFmt.LoadString(IDS_CHANTEXTMSGSEND);
                TRANSLATE_ITEM(IDS_CHANTEXTMSGSEND, szFmt);
                szMsg.Format(szFmt, (LPCTSTR)textmsg.szContent);
                szMsg = GetCustomMessage(CMSG_TTS_CHANNELMSGSEND, vars, szMsg);
                PlaySoundEvent(SOUNDEVENT_USER_CHANNEL_TEXTMSGSENT);
            } else {
                szFmt.LoadString(IDS_CHANTEXTMSG);
                TRANSLATE_ITEM(IDS_CHANTEXTMSG, szFmt);
                szMsg.Format(szFmt, szName, (LPCTSTR)textmsg.szContent);
                szMsg = GetCustomMessage(CMSG_TTS_CHANNELMSG, vars, szMsg);
                PlaySoundEvent(SOUNDEVENT_USER_CHANNEL_TEXTMSG);
            }
            if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_TEXTMSG_CHANNEL)
                AddTextToSpeechMessage(szMsg);
        }

    }
    break;
    case MSGTYPE_BROADCAST :
    {
        User user;
        if(!TT_GetUser(ttInst, textmsg.nFromUserID, &user))
            break;
        CString szName = GetDisplayName(user);
        m_tabChat.AddMessage(szName, textmsg);

        PlaySoundEvent(SOUNDEVENT_USER_BROADCAST_TEXTMSG);

        CString szFmt, szMsg;
        szFmt.LoadString(IDS_BCASTTEXTMSG);
        TRANSLATE_ITEM(IDS_BCASTTEXTMSG, szFmt);
        szMsg.Format(szFmt, szName, (LPCTSTR)textmsg.szContent);
        msgvars_t vars = UserMsgVars(user);
        vars[_T("{message}")] = textmsg.szContent;
        if (m_xmlSettings.GetEventTTSEvents() & TTS_USER_TEXTMSG_BROADCAST)
            AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_BROADCASTMSG, vars, szMsg));
    }
    break;
    case MSGTYPE_CUSTOM :
    {
        User user;
        if(!TT_GetUser(ttInst, textmsg.nFromUserID, &user))
            break;

        CStringList tokens;
        GetCustomCommand(textmsg.szContent, tokens);
        POSITION pos = tokens.GetHeadPosition();
        CString szCommand = tokens.GetCount() > 1 ? tokens.GetAt(pos) : CString();
        if(szCommand == TT_INTCMD_TYPING_TEXT)
        {
            // remote user is typing in private chat
            tokens.GetNext(pos);
            CMessageDlg* pMsgDlg = GetUsersMessageSession(textmsg.nFromUserID, FALSE);
            if(tokens.GetNext(pos) == _T("1"))
            {
                BOOL bFocused = (pMsgDlg != NULL && CWnd::GetActiveWindow() == pMsgDlg);
                if (bFocused)
                    PlaySoundEvent(SOUNDEVENT_USER_TYPING);
                TTSEvents uMask = bFocused ?
                    (TTS_USER_TEXTMSG_PRIVATE_TYPING | TTS_USER_TEXTMSG_PRIVATE_TYPING_GLOBAL) :
                    TTS_USER_TEXTMSG_PRIVATE_TYPING_GLOBAL;
                if(m_xmlSettings.GetEventTTSEvents() & uMask)
                {
                    CString szText;
                    szText.Format(LoadText(IDS_USERTYPING, _T("%s is typing")), GetDisplayName(user));
                    AddTextToSpeechMessage(GetCustomMessage(CMSG_TTS_TYPING, UserMsgVars(user), szText));
                }
            }
        }
        else if(tokens.GetCount()>1 &&
            tokens.GetNext(pos) == TT_INTCMD_DESKTOP_ACCESS)
        {
            CString szText, szFormat;
            if(tokens.GetNext(pos) != _T("0"))
            {
                szFormat = LoadText(IDS_DESKTOPINPUT_REQUEST);
                szText.Format(szFormat, GetDisplayName(user));
                if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_DESKTOPINPUT)
                {
                    AddTextToSpeechMessage(szText);
                }
                PlaySoundEvent(SOUNDEVENT_USER_DESKTOP_ACCESS);
            }
            else
            {
                szFormat = LoadText(IDS_DESKTOPINPUT_RETRACT);
                SubscribeCommon(textmsg.nFromUserID, SUBSCRIBE_DESKTOPINPUT, FALSE);
                szText.Format(szFormat, GetDisplayName(user));
            }
            AddStatusText(szText);
        }
    }
    break;
    }
}

void CTeamTalkDlg::OnUserStateChange(const TTMessage& msg)
{
    ASSERT(msg.ttType == __USER);
    const User& user = msg.user;

    User olduser = {};
    m_wndTree.GetUser(user.nUserID, olduser);

    m_wndTree.UpdateUser(msg.user);

    if((user.uUserState & USERSTATE_VOICE))
        m_Talking.insert(user.nUserID);
    else
    {
        //add to stopped talking (for event)
        m_Talking.erase(user.nUserID);

        if(m_xmlSettings.GetEventChannelSilent().size() && m_Talking.empty() && TT_GetMyChannelID(ttInst) > 0)
        {
            PlaySoundEvent(SOUNDEVENT_CHANNEL_SILENT);
        }
    }
}

void CTeamTalkDlg::OnUserVideoCaptureFrame(const TTMessage& msg)
{
    ASSERT(msg.ttType == __INT32);
    if(msg.nSource == 0)
    {
        if(!m_bPreferencesOpen)
        {
            //we don't show local frames, so just take out and delete
            VideoFrame* pFrame = TT_AcquireUserVideoCaptureFrame(ttInst, msg.nSource);
            if(pFrame)
                TT_ReleaseUserVideoCaptureFrame(ttInst, pFrame);
        }
        return;
    }

    int nUserID = (msg.nSource | VIDEOTYPE_CAPTURE);

    //ignore self
    if(m_videoignore.find(nUserID) != m_videoignore.end())
        return;

    mapvideodlg_t::iterator ii = m_videodlgs.find(nUserID);
    if(ii != m_videodlgs.end())
        ii->second->NewVideoFrame();
    else
        OpenVideoSession(nUserID);
}

void CTeamTalkDlg::OnUserMediaVideoFrame(const TTMessage& msg)
{
    int nUserID = (msg.nSource | VIDEOTYPE_MEDIAFILE);

    //ignore self
    if(m_videoignore.find(nUserID) != m_videoignore.end())
        return;

    mapvideodlg_t::iterator ii = m_videodlgs.find(nUserID);
    if(ii != m_videodlgs.end())
        ii->second->NewVideoFrame();
    else
        OpenVideoSession(nUserID);
    return;
}

void CTeamTalkDlg::OnUserDesktopWindow(const TTMessage& msg)
{
    //ignore self
    if(msg.nSource == 0 || m_desktopignore.find(msg.nSource) != m_desktopignore.end())
        return;

    mapdesktopdlg_t::iterator ii = m_desktopdlgs.find(msg.nSource);
    if(ii == m_desktopdlgs.end())
    {
        CUserDesktopDlg* dlg = new CUserDesktopDlg(msg.nSource, this);
        BOOL b = dlg->Create(CUserDesktopDlg::IDD, GetDesktopWindow());
        ASSERT(b);
        dlg->ShowWindow(SW_SHOW);
        m_desktopdlgs[msg.nSource] = dlg;
        PlaySoundEvent(SOUNDEVENT_USER_DESKTOPSESSION_NEW);
    }
}

void CTeamTalkDlg::OnUserDesktopInput(const TTMessage& msg)
{
    ASSERT(msg.ttType == __DESKTOPINPUT);

    //extract as many DesktopInputs as possible
    INT32 n_count = 0;
    vector<DesktopInput> inputs;
    inputs.push_back(msg.desktopinput);

    if(inputs.empty())
        return;

    //ignore input if we're not sharing a window
    if((TT_GetFlags(ttInst) & CLIENT_DESKTOP_ACTIVE) == CLIENT_CLOSED)
        return;

    TTKeyTranslate key_trans = TTKEY_NO_TRANSLATE;

    key_trans = TTKEY_TTKEYCODE_TO_WINKEYCODE;

    vector<DesktopInput> executeInputs;

    CRect offset;
    if(!::GetWindowRect(GetSharedDesktopWindowHWND(), offset))
        return;

    for(size_t i=0;i<inputs.size();i++)
    {
        //calculate absolute offset
        if(inputs[i].uMousePosX != TT_DESKTOPINPUT_MOUSEPOS_IGNORE &&
           inputs[i].uMousePosY != TT_DESKTOPINPUT_MOUSEPOS_IGNORE)
        {
            //don't allow mouse input outside shared window
            if(inputs[i].uMousePosX > offset.Width() ||
               inputs[i].uMousePosY > offset.Height())
                continue;

            inputs[i].uMousePosX += UINT16(offset.left);
            inputs[i].uMousePosY += UINT16(offset.top);

        }

        DesktopInput trans_input;
        ZERO_STRUCT(trans_input);

        if(key_trans == TTKEY_NO_TRANSLATE)
            executeInputs.push_back(inputs[i]);
        else if(TT_DesktopInput_KeyTranslate(key_trans, &inputs[i], &trans_input, 1))
            executeInputs.push_back(trans_input);
        else
            TRACE(_T("Failed to translate received desktop input. KeyCode: 0x%X"), inputs[i].uKeyCode);
    }

    if(executeInputs.size())
    {
        TT_DesktopInput_Execute(&executeInputs[0], INT32(executeInputs.size()));

        //send desktop update immediately and restart desktop tx timer.
        if(SendDesktopWindow())
            RestartSendDesktopWindowTimer();
        else
            m_bSendDesktopOnCompletion = TRUE;
    }
}

void CTeamTalkDlg::OnUserAudioFile(const TTMessage& msg)
{
    User user;
    if(!TT_GetUser(ttInst, msg.nSource, &user))
        return;

    if(msg.mediafileinfo.nStatus == MFS_ERROR)
    {
        CString szMsg;
        szMsg.Format(LoadText(IDS_FAILEDTOWRITEAUDIOFILE, _T("Failed to write audio file for %s")),
                     GetDisplayName(user));
        AddStatusText(szMsg);
    }
}

void CTeamTalkDlg::OnVoiceActivated(const TTMessage& msg)
{
    m_wndTree.SetUserTalking(TT_GetMyUserID(ttInst),
                             IsMyselfTalking());
    PlaySoundEvent(msg.bActive? SOUNDEVENT_VOICEACTIVATED :  SOUNDEVENT_VOICEDEACTIVATED);
    if (msg.bActive)
        TransmitOn(STREAMTYPE_VOICE);
}

void CTeamTalkDlg::OnFileTransfer(const TTMessage& msg)
{
    const FileTransfer& filetransfer = msg.filetransfer;
    switch(filetransfer.nStatus)
    {
    case FILETRANSFER_ERROR :
        // play hotkey event if exists
        PlaySoundEvent(SOUNDEVENT_FILETX_COMPLETE);

        if(m_mTransfers.find(filetransfer.nTransferID) != m_mTransfers.end())
            m_mTransfers.find(filetransfer.nTransferID)->second->Failed();
        else
        {
            CString szError;
            szError.Format(LoadText(IDS_FAILEDTOSTARTFILETRANSFER, _T("Failed to start file transfer.\r\nFile name: %s")),
                (filetransfer.bInbound? filetransfer.szRemoteFileName :
                filetransfer.szRemoteFileName));
            AfxMessageBox(szError);
        }
        break;
    case FILETRANSFER_FINISHED :
        {
            if(m_mTransfers.find(filetransfer.nTransferID) != m_mTransfers.end())
                m_mTransfers.find(filetransfer.nTransferID)->second->Completed();

            // play hotkey event if exists
            PlaySoundEvent(SOUNDEVENT_FILETX_COMPLETE);
        }
        break;
    case FILETRANSFER_ACTIVE :
        {
            CFileTransferDlg* dlg = new CFileTransferDlg(filetransfer.nTransferID, FALSE, this);
            dlg->m_bAutoClose = m_xmlSettings.GetCloseTransferDialog();
            VERIFY(dlg->Create(CFileTransferDlg::IDD));
            dlg->ShowWindow(SW_SHOW);
            dlg->SetFocus();
            m_mTransfers[filetransfer.nTransferID] = dlg;
        }
    }
}

void CTeamTalkDlg::OnStreamMediaFile(const TTMessage& msg)
{
    // only track progress of a stream which the user actively started
    if (m_bMediaStreamActive)
        m_mfi = msg.mediafileinfo;

    switch(msg.mediafileinfo.nStatus)
    {
    case MFS_ERROR :
        AddStatusText(LoadText(IDS_ERRORSTREAMINGTOCHANNEL, _T("Error streaming media file to channel")));
        StopMediaStream();
        break;
    case MFS_STARTED :
        AddStatusText(LoadText(IDS_STREAMINGTOCHANNELSTART, _T("Started streaming media file to channel")));
        break;
    case MFS_FINISHED :
        AddStatusText(LoadText(IDS_STREAMINGTOCHANNELFINISH, _T("Finished streaming media file to channel")));
        StopMediaStream();

        if (m_xmlSettings.GetMediaFileRepeat(false))
            StartMediaStream();
        break;
    case MFS_ABORTED :
        AddStatusText(LoadText(IDS_STREAMINGTOCHANNELABORT, _T("Aborted streaming media file to channel")));
        StopMediaStream();
        break;
    }
    UpdateMediaTab();
}

void CTeamTalkDlg::OnInternalError(const TTMessage& msg)
{
    AddStatusText(msg.clienterrormsg.szErrorMsg);
}

void CTeamTalkDlg::OnDesktopWindowTransfer(const TTMessage& msg)
{
    ASSERT(msg.ttType == __INT32);
    if(msg.nSource == 0 && m_bSendDesktopOnCompletion && SendDesktopWindow())
    {
        m_bSendDesktopOnCompletion = FALSE;
        RestartSendDesktopWindowTimer();
    }
}

void CTeamTalkDlg::OnHotKey(const TTMessage& msg)
{
    switch(msg.nSource)
    {
    case HOTKEY_PUSHTOTALK_ID :
        if(msg.bActive)
        {
            TT_EnableVoiceTransmission(ttInst, TRUE);
            m_wndTree.SetUserTalking(TT_GetMyUserID(ttInst),
                                     IsMyselfTalking());

            // play hotkey event if exists
            PlaySoundEvent(SOUNDEVENT_PUSHTOTALK);
            TransmitOn(STREAMTYPE_VOICE);
        }
        else    //key being released
        {
            TT_EnableVoiceTransmission(ttInst, FALSE);

            m_wndTree.SetUserTalking(TT_GetMyUserID(ttInst),
                                     IsMyselfTalking());

            //released event
            PlaySoundEvent(SOUNDEVENT_PUSHTOTALK);
        }
        break;
    case HOTKEY_VOICEACT_ID :
        if(msg.bActive)
        {
            BOOL bEnable = !(TT_GetFlags(ttInst) & CLIENT_SNDINPUT_VOICEACTIVATED);
            EnableVoiceActivation(bEnable);
            if (m_xmlSettings.GetEventTTSEvents() & TTS_TOGGLE_VOICETRANSMISSION)
            {
                AddTextToSpeechMessage(bEnable ? LoadText(IDS_VOICEACTENABLED, _T("Voice activation enabled")) :
                                       LoadText(IDS_VOICEACTDISABLED, _T("Voice activation disabled")));
            }
        }
        break;
    case HOTKEY_VOLUME_PLUS :
        if(msg.bActive)
            UpdateMasterVolume(m_wndVolSlider.GetPos()+1);
        break;
    case HOTKEY_VOLUME_MINUS :
        if(msg.bActive)
            UpdateMasterVolume(m_wndVolSlider.GetPos()-1);
        break;
    case HOTKEY_MUTEALL :
        if(msg.bActive)
            OnUsersMuteVoiceall();
        break;
    case HOTKEY_VOICEGAIN_PLUS :
        if(msg.bActive)
            UpdateGainLevel(m_wndGainSlider.GetPos() + 1);
        break;
    case HOTKEY_VOICEGAIN_MINUS :
        if(msg.bActive)
            UpdateGainLevel(m_wndGainSlider.GetPos() - 1);
        break;
    case HOTKEY_REINIT_SOUNDDEVS :
        if(msg.bActive)
            InitSound();
        break;
    case HOTKEY_MIN_RESTORE :
        if(msg.bActive)
        {
            if(IsIconic())
            {
                SendMessage(WM_SYSCOMMAND, SC_RESTORE);
                SetForegroundWindow();
            }
            else
                SendMessage(WM_SYSCOMMAND, SC_MINIMIZE);
        }
        break;
    }
}

BOOL CTeamTalkDlg::OnToolTipText(UINT, NMHDR* pNMHDR, LRESULT* pResult)
{
    // need to handle both ANSI and UNICODE versions of the message
    TOOLTIPTEXTA* pTTTA = (TOOLTIPTEXTA*)pNMHDR;
    TOOLTIPTEXTW* pTTTW = (TOOLTIPTEXTW*)pNMHDR;
    TCHAR szFullText[256];
    CString strTipText;
    CString strPromptText;

    UINT_PTR nID = pNMHDR->idFrom;
    if (pNMHDR->code == TTN_NEEDTEXTA && (pTTTA->uFlags & TTF_IDISHWND) ||
        pNMHDR->code == TTN_NEEDTEXTW && (pTTTW->uFlags & TTF_IDISHWND))
    {
        // idFrom is actually the HWND of the tool
        nID = ::GetDlgCtrlID((HWND)nID);
    }

    switch(nID)
    {
    case 0 : // will be zero on a separator
        break;
    case IDC_SLIDER_GAINLEVEL :
        strPromptText.LoadString(IDS_MICGAIN);
        TRANSLATE_ITEM(IDS_MICGAIN,strPromptText);
        break;
    case IDC_SLIDER_VOLUME :
        strPromptText.LoadString(IDS_MASTERVOL);
        TRANSLATE_ITEM(IDS_MASTERVOL,strPromptText);
        break;
    case IDC_PROGRESS_VOICEACT :
        strPromptText.LoadString(IDS_VOICELEVEL);
        TRANSLATE_ITEM(IDS_VOICELEVEL,strPromptText);
        break;
    case IDC_SLIDER_VOICEACT :
        strPromptText.LoadString(IDS_VOICEACTLEVEL);
        TRANSLATE_ITEM(IDS_VOICEACTLEVEL,strPromptText);
        break;
    default :
        AfxLoadString(UINT(nID), szFullText);
        AfxExtractSubString(strTipText, szFullText, 1, '\n');
        AfxExtractSubString(strPromptText, szFullText, 0, '\n');
        break;
    }

#if defined(UNICODE) || defined(_UNICODE)
    ASSERT(pNMHDR->code != TTN_NEEDTEXTA);
    _tcsncpy(pTTTW->szText, strPromptText, sizeof(pTTTW->szText)/sizeof(TCHAR));
#else
    if (pNMHDR->code == TTN_NEEDTEXTA)
        lstrcpyn(pTTTA->szText, strPromptText, sizeof(pTTTA->szText));
    else
        _mbstowcsz(pTTTW->szText, strPromptText, sizeof(pTTTW->szText));
#endif

    ////old code
    //if (pNMHDR->code == TTN_NEEDTEXTA)
    //    lstrcpyn(pTTTA->szText, strPromptText, sizeof(pTTTA->szText));
    //else
    //    _mbstowcsz(pTTTW->szText, strPromptText, sizeof(pTTTW->szText));

    *pResult = 0;

    return TRUE;    // message was handled
}

LRESULT CTeamTalkDlg::OnSendChannelMessage(WPARAM wParam, LPARAM lParam)
{
    return TRUE;
}

BOOL CTeamTalkDlg::OnInitDialog()
{
    CDialogExx::OnInitDialog();

    g_pClientXML = &m_xmlSettings;

    //load toolbar & statusbar
    UINT indicators[] = {ID_INDICATOR_STATS/*, ID_SEPARATOR*/};
    InitDialogEx(TRUE, TRUE, indicators, 1, IDR_TOOLBAR1);

    //load accelerators
    m_defaultAccels = LoadAccelMap(IDR_ACCELERATOR2);
    if (m_defaultAccels.empty())
        MessageBox(LoadText(IDS_ACCELERATORNOTLOADDED, _T("The accelerator table was not loaded")));
    m_accels = ApplyMenuShortcuts(m_defaultAccels, m_xmlSettings.GetMenuShortcuts());
    UpdateAccelerators();

    //load bmp for pictures
    //transparent pictures
    m_wndVolPic.SubclassDlgItem(IDC_STATIC_VOLUME, this);
    m_wndVolPic.ReloadBitmap(IDB_BITMAP_VOLUME);
    m_wndVoicePic.SubclassDlgItem(IDC_STATIC_VOICEACT, this);
    m_wndVoicePic.ReloadBitmap(IDB_BITMAP_VOICEACT);
    m_wndMikePic.SubclassDlgItem(IDC_STATIC_MIKE, this);
    m_wndMikePic.ReloadBitmap(IDB_BITMAP_MIKE);

    // Set the icon for this dialog.  The framework does this automatically
    //  when the application's main window is not a dialog
    SetIcon(m_hIcon, TRUE);            // Set big icon
    SetIcon(m_hIcon, FALSE);        // Set small icon

    //init session tree control
    m_wndTree.Initialize();

    m_pPlaySndThread = new CPlaySoundThread();
    m_pPlaySndThread->CreateThread();

    BOOL bRunWizard = FALSE;

    CString szXmlFile = _T( SETTINGS_FILE );
    //check if user wants to use a custom config
    POSITION pos = m_cmdArgs.Find(_T("cfg"));
    if(pos != NULL && m_cmdArgs.GetNext(pos) && pos != NULL)
    {
        szXmlFile = m_cmdArgs.GetAt(pos);
        if(!FileExists(szXmlFile))
        {
            ClientXML f(TT_XML_ROOTNAME);
            f.CreateFile(STR_LOCAL(szXmlFile));
        }
    }
    //load xml settings
    if(!FileExists(szXmlFile))
    {
        TCHAR buff[MAX_PATH];
        _tcsncpy(buff, _tgetenv(_T("APPDATA")), MAX_PATH);
        szXmlFile = buff;
        szXmlFile += _T("\\");
        szXmlFile += TEAMTALK_INSTALLDIR;
        szXmlFile += _T("\\");
        szXmlFile += _T( SETTINGS_FILE );
    }

    string ansiXml = STR_LOCAL(szXmlFile);
    if(FileExists(szXmlFile))
    {
        if(!m_xmlSettings.LoadFile( ansiXml ))
        {
            if(m_xmlSettings.HasErrors())
            {
                CString szMsg = LoadText(IDS_UNABLELOADSETFILE, _T("Unable to load the settings file:\r\n"));
                szMsg += szXmlFile + _T(".\r\n") + LoadText(IDS_CREATENEWSETFILE, _T("Create a new settings file?"));
                if(AfxMessageBox(szMsg, MB_YESNO) == IDYES)
                {
                    m_xmlSettings.CreateFile(ansiXml);
                    bRunWizard = TRUE;
                }
            }
            else
            {
                m_xmlSettings.CreateFile(ansiXml);
            }
        }
        else
        {
            string version = m_xmlSettings.GetFileVersion();
            if(!VersionSameOrLater(STR_UTF8(version), _T( TEAMTALK_XML_VERSION )))
            {
                // Volume defaults changed in 5.1 format
                m_xmlSettings.SetSoundOutputVolume(DEFAULT_SOUND_OUTPUT_VOLUME);
                m_xmlSettings.SetVoiceGainLevel(DEFAULT_SOUND_GAIN_LEVEL);
                m_xmlSettings.SetFileVersion(TEAMTALK_XML_VERSION);
            }
        }
    }
    else
    {
        // Create config folder if it doesn't exist already
        CString szCfgDir = szXmlFile;
        int nDirEnd = szCfgDir.ReverseFind('\\');
        if(nDirEnd>=0)
        {
            szCfgDir = szXmlFile.Left(nDirEnd);
            if(!DirectoryExists(szCfgDir))
                CreateDirectory(szCfgDir, NULL);
        }

        BOOL bIniCreated = FALSE;
        CString szDefPath = GetExecutableFolder() + _T("\\") + _T(SETTINGS_DEFAULT_FILE);
        if (FileExists(szDefPath))
        {
            CopyFile(szDefPath, STR_UTF8(ansiXml), FALSE);
            bIniCreated = m_xmlSettings.LoadFile(ansiXml);
        }
        
        if(!bIniCreated)
        {
            // Create settings file in current directory if it cannot be created in cfg-folder
            if(!m_xmlSettings.CreateFile(ansiXml))
                m_xmlSettings.CreateFile(SETTINGS_FILE);
            bRunWizard = TRUE;
        }
    }

    nTextLimit = m_xmlSettings.GetMaxTextLength(DEFAULT_MAX_STRING_LENGTH);

    //use system language by default on first start
    if(bRunWizard && m_xmlSettings.GetLanguageFile().empty())
    {
        CString szSystemLanguage = GetSystemLanguageFile();
        if(!szSystemLanguage.IsEmpty())
            m_xmlSettings.SetLanguageFile(STR_UTF8(szSystemLanguage.GetBuffer()));
    }

    //setup language
    CString szLanguage = STR_UTF8( m_xmlSettings.GetLanguageFile().c_str() );
    if(!szLanguage.IsEmpty())
    {
        Languages::Instance( szLanguage );
        TRANSLATE(*this, IDD);
        Translate();
    }

    //first start (new settings file): ask for screen reader settings
    if(bRunWizard)
    {
        CString szQuestion = LoadText(IDS_FIRSTSTARTACCESSIBILITY, _T("Would you like to enable accessibility options with recommended settings for screen reader usage?"));
        if(MessageBox(szQuestion, APPTITLE, MB_YESNO | MB_ICONQUESTION) == IDYES)
        {
            // no constantly updating VU meter
            m_xmlSettings.SetVuMeterUpdate(false);
            // text-to-speech (screen reader output) on events
            if(m_xmlSettings.GetEventTTSEvents() == 0)
                m_xmlSettings.SetEventTTSEvents(TTS_ALL);
        }
    }

    // "Announce server name" option is replaced by customizable messages
    if (m_xmlSettings.GetTTSAnnounceServerName())
    {
        CString szTemplate;
        if (!IsCustomMessageCustomized(CMSG_TTS_USER_LOGGEDIN))
        {
            szTemplate.Format(LoadText(IDS_USERLOGINSRV, _T("%s has logged in on %s")), _T("{user}"), _T("{server}"));
            SetCustomMessageTemplate(CMSG_TTS_USER_LOGGEDIN, szTemplate);
        }
        if (!IsCustomMessageCustomized(CMSG_TTS_USER_LOGGEDOUT))
        {
            szTemplate.Format(LoadText(IDS_USERLOGOUTSRV, _T("%s has logged out from %s")), _T("{user}"), _T("{server}"));
            SetCustomMessageTemplate(CMSG_TTS_USER_LOGGEDOUT, szTemplate);
        }
        m_xmlSettings.SetTTSAnnounceServerName(false);
    }

    //see if wizard should be invoked
    if(!bRunWizard)
        bRunWizard = m_cmdArgs.Find(_T("wizard")) > 0;

    ttInst = TT_InitTeamTalk(m_hWnd, WM_TEAMTALK_CLIENTEVENT);

    //Check whether we should run the wizard
    if(bRunWizard)
    {
        RunWizard();
    }

    m_wndVolSlider.SetRange(0, 100, TRUE);
    m_wndVolSlider.SetPos(m_xmlSettings.GetSoundOutputVolume(DEFAULT_SOUND_OUTPUT_VOLUME));
    m_wndVolSlider.SetPageSize(m_wndVolSlider.GetRangeMax() / 20);

    m_wndGainSlider.SetRange(0, 100, TRUE);
    m_wndGainSlider.SetPos(m_xmlSettings.GetVoiceGainLevel(DEFAULT_SOUND_GAIN_LEVEL));
    m_wndGainSlider.SetPageSize(m_wndGainSlider.GetRangeMax() / 20);

    m_wndVoiceSlider.SetRange(SOUND_VU_MIN, DEFAULT_SOUND_VU_MAX, TRUE);
    m_wndVoiceSlider.SetPageSize(m_wndVoiceSlider.GetRangeMax() / 20);
    m_wndVUProgress.SetRange(SOUND_VU_MIN, DEFAULT_SOUND_VU_MAX);

    //set vumeter and voice act-settings
    m_wndVoiceSlider.SetPos(m_xmlSettings.GetVoiceActivationLevel());

    UpdateWindowTitle();

    //load fonts
    MyFont font;
    string szFaceName;
    int nSize;
    bool bBold, bUnderline, bItalic;
    if (m_xmlSettings.GetFont(szFaceName, nSize, bBold, bUnderline, bItalic))
    {
        if (nSize > 0)
        {
            font.szFaceName = STR_UTF8(szFaceName.c_str());
            font.nSize = nSize;
            font.bBold = bBold;
            font.bUnderline = bUnderline;
            font.bItalic = bItalic;
            LOGFONT lfont;

            ConvertFont(font, lfont);
            m_Font.CreateFontIndirect(&lfont);
            SwitchFont();
        }
    }

    m_brush.CreateSolidBrush(RGB(244, 244, 244));

    BOOL b = m_tabChat.Create(IDD_TAB_CHAT, &m_wndTabCtrl);
    CString szChat = LoadText(IDS_CHAT, _T("Chat"));
    TRANSLATE_ITEM(IDS_CHAT, szChat);
    m_wndTabCtrl.AddTab(&m_tabChat, szChat, 0);
    b &= m_tabFiles.Create(IDD_TAB_FILES, &m_wndTabCtrl);
    CString szFiles = LoadText(IDS_FILES, _T("Files"));
    TRANSLATE_ITEM(IDS_FILES, szFiles);
    m_wndTabCtrl.AddTab(&m_tabFiles, szFiles, 0);
    m_tabMedia.m_pMainDlg = this;
    b &= m_tabMedia.Create(IDD_TAB_MEDIA, &m_wndTabCtrl);
    CString szMedia = LoadText(IDS_MEDIATAB, _T("Media"));
    m_wndTabCtrl.AddTab(&m_tabMedia, szMedia, 0);
    UpdateAccelerators();
    m_tabFiles.m_wndFiles.m_szSort = m_xmlSettings.GetListSort("fileslist", "", m_tabFiles.m_wndFiles.m_bSortAscending);
    m_wndTabCtrl.SetOrientation(e_tabTop);

    //set splitter panes
    m_wndSplitter.Create(WS_CHILD | WS_DLGFRAME | WS_VISIBLE, CRect(0, 0, 0, 0), this, IDC_VERT_SPLITTER);
    m_wndSplitter.SetPanes(&m_wndTree, &m_wndTabCtrl);

    m_bResizeReady = TRUE;

    //1 or 2 panes (2 panes is default)
    if (!m_xmlSettings.GetWindowExtended())
        OnChannelsViewchannelmessages();
    else
        OnSplitterMoved(0, 0);

    //sizing
    int left, top, width, height;
    if (m_xmlSettings.GetWindowPlacement(left, top, width, height))
    {
        int nWidth = GetSystemMetrics(SM_CXSCREEN);
        int nHeight = GetSystemMetrics(SM_CYSCREEN);

        if (left > 0 && left < nWidth && top > 0 && top < nHeight)
            MoveWindow(left, top, width, height);
    }

    //always on top?
    if (m_xmlSettings.GetAlwaysOnTop())
        SetWindowPos(&this->wndTopMost, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    //timestamp on messages is now part of chat templates
    MigrateChatTimeStamp(m_xmlSettings);
    m_tabChat.SetListView(m_xmlSettings.GetChatHistoryListView());
    m_tabChat.m_wndChanMessage.m_bShiftEnterNewLine = m_xmlSettings.GetShiftEnterNewLine();

    UpdateMainWindowElements();

    //show user count in treectrl
    m_wndTree.ShowSubChannelUserCount(m_xmlSettings.GetShowSubChannelUserCount());
    m_wndTree.ShowIcons(m_xmlSettings.GetShowTreeIcons());
    m_wndTree.ShowChannelTopic(m_xmlSettings.GetShowChannelTopic());
    m_wndTree.ShowUserCount(m_xmlSettings.GetShowUserCount());

    m_wndTree.SetSortOrder((SortOrder)m_xmlSettings.GetSortOrder());

    //show username instead of nickname
    nUserDisplayMode = m_xmlSettings.GetUserDisplayMode();

    m_wndTree.ShowEmojis(m_xmlSettings.GetShowEmojis());
    m_wndTree.SetAutoExpand(m_xmlSettings.GetAutoExpandChannels());

    // check that the selected sound pack still exists
    CString szSoundPack = STR_UTF8(m_xmlSettings.GetSoundPack());
    if (szSoundPack.GetLength())
    {
        DWORD dwAttr = GetFileAttributes(SOUNDSFOLDER _T("\\") + szSoundPack);
        if (dwAttr == INVALID_FILE_ATTRIBUTES || (dwAttr & FILE_ATTRIBUTE_DIRECTORY) == 0)
        {
            CString szMsg;
            szMsg.Format(LoadText(IDS_SOUNDPACKMISSING, _T("Your sound pack %s does not exist, would you like to use the default sound pack?")), szSoundPack);
            if (AfxMessageBox(szMsg, MB_YESNO | MB_ICONQUESTION) == IDYES)
                ResetDefaultSoundPack();
        }
    }

    // initialize sound devices so sound events can play initially
    InitSound();

    //load hotkey
    ASSERT(IsWindow(GetSafeHwnd()));

    HotKey hotkey;
    m_xmlSettings.GetPushToTalkKey(hotkey);

    if(m_xmlSettings.GetPushToTalk() && hotkey.size())
    {
        TT_HotKey_Register(ttInst, HOTKEY_PUSHTOTALK_ID, &hotkey[0], INT32(hotkey.size()));
        m_bHotKey = m_xmlSettings.GetPushToTalk();
        m_szHotKey = CKeyCompDlg::GetHotkeyString(hotkey);
    }
    else
    {
        m_szHotKey.Empty();
    }

    //voice activation
    EnableVoiceActivation(m_xmlSettings.GetVoiceActivated());

    if(m_xmlSettings.GetFirewallInstall(true))
    {
        FirewallInstall();
        m_xmlSettings.SetFirewallInstall(false);
    }

    //positioning in 3D
    TT_Enable3DSoundPositioning(ttInst, m_xmlSettings.GetAutoPositioning());

    EnableSpeech(m_xmlSettings.GetEventTTSEvents() != 0);

    m_szAwayMessage = STR_UTF8(m_xmlSettings.GetStatusMessage());

    RunAppUpdate();
    SetTimer(TIMER_APPUPDATE_ID, 24 * 60 * 60 * 1000, NULL);

    //register hotkeys
    UpdateHotKeys();

    if(m_xmlSettings.GetVideoCaptureEnabled(false))
        OnMeEnablevideotransmission();

    //parse command line arguments
    ParseArgs();

    //autoconnect to latest
    if(m_xmlSettings.GetAutoConnectToLastest() &&
        m_xmlSettings.GetLatestHostEntryCount()>0 &&
        m_cmdArgs.Find(_T("noconnect")) == NULL && //started as new instance of current profile
        m_szTTLink.GetLength() == 0    )//don't connect if a link has been provided
    {
        m_nLastRecvBytes = 0;
        m_nLastSentBytes = 0;
        HostEntry lasthost;
        m_xmlSettings.GetLatestHostEntry(m_xmlSettings.GetLatestHostEntryCount()-1, lasthost);
        m_host = lasthost;
        Connect( STR_UTF8( m_host.szAddress.c_str() ), m_host.nTcpPort,
                 m_host.nUdpPort, m_host.bEncrypted);
    }
    //show server list on startup
    else if(m_xmlSettings.GetServerListOnStartup() &&
            !m_xmlSettings.GetAutoConnectToLastest() &&
            m_szTTLink.GetLength() == 0)
    {
        PostMessage(WM_COMMAND, ID_FILE_CONNECT);
    }

    CString szCtrlName;
    szCtrlName.LoadString(IDS_MASTERVOL);
    TRANSLATE_ITEM(IDS_MASTERVOL, szCtrlName);
    SetAccessibleName(m_wndVolSlider, szCtrlName);
    szCtrlName.LoadString(IDS_MICGAIN);
    TRANSLATE_ITEM(IDS_MICGAIN, szCtrlName);
    SetAccessibleName(m_wndGainSlider, szCtrlName);
    szCtrlName.LoadString(IDS_VOICELEVEL);
    TRANSLATE_ITEM(IDS_VOICELEVEL, szCtrlName);
    SetAccessibleName(m_wndVUProgress, szCtrlName);
    szCtrlName.LoadString(IDS_VOICEACTLEVEL);
    TRANSLATE_ITEM(IDS_VOICEACTLEVEL, szCtrlName);
    SetAccessibleName(m_wndVoiceSlider, szCtrlName);
    szCtrlName.LoadString(IDS_TREECTRLLAB);
    TRANSLATE_ITEM(IDS_TREECTRLLAB, szCtrlName);
    SetAccessibleName(m_wndTree, szCtrlName);

    return TRUE;  // return TRUE  unless you set the focus to a control
}

void CTeamTalkDlg::SwitchFont()
{
    m_wndTree.SetFont(&m_Font);
    m_tabChat.SetHistoryFont(&m_Font);
    m_tabChat.m_wndChanMessage.SetFont(&m_Font);
}

void CTeamTalkDlg::OnUpdateStats(CCmdUI *pCmdUI)
{
    pCmdUI->SetText(m_szStatusBar);
}

void CTeamTalkDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if(nID == SC_MINIMIZE)
    {
        GetWindowRect(&m_rectLast);
    }

    CDialogExx::OnSysCommand(nID, lParam);

    if(nID == SC_MINIMIZE)
    {
        //tray setup
        if(m_xmlSettings.GetMinimizeToTray())
        {
            m_pTray = new CSystemTray();
            CString wintitle;
            GetWindowText(wintitle);
            if(!m_pTray->Create(0, WM_TRAY_MSG, wintitle, GetIcon(TRUE), IDR_MENU_TRAY))
            {
                AfxMessageBox(LoadText(IDS_FAILEDTOCREATETRAYICON, _T("Failed to create tray icon")));
                delete m_pTray;
                m_pTray = NULL;
            }
            else
                ShowWindow(SW_HIDE);
        }
        m_bMinimized = TRUE;
    }
    else
        if(nID == SC_RESTORE)
        {
            if(m_pTray)
            {
                delete m_pTray;
                m_pTray = NULL;
                ShowWindow(SW_SHOW);
            }
            m_bMinimized = FALSE;
        }
}

void CTeamTalkDlg::OnWindowRestore()
{
    if(m_pTray)
    {
        delete m_pTray;
        m_pTray = NULL;
    }

    ShowWindow(SW_RESTORE);
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CTeamTalkDlg::OnPaint() 
{
    if (IsIconic())
    {
        CPaintDC dc(this); // device context for painting

        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        // Center icon in client rectangle
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        // Draw the icon
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogExx::OnPaint();
    }
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CTeamTalkDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

// Automation servers should not exit when a user closes the UI
//  if a controller still holds on to one of its objects.  These
//  message handlers make sure that if the proxy is still in use,
//  then the UI is hidden but the dialog remains around if it
//  is dismissed.

void CTeamTalkDlg::Exit()
{
	Disconnect();

	//////////////////////
	// Store all settings
	//////////////////////

	//save output volume
	m_xmlSettings.SetSoundOutputVolume(m_wndVolSlider.GetPos());
	m_xmlSettings.SetVoiceActivationLevel(m_wndVoiceSlider.GetPos());
	m_xmlSettings.SetVoiceActivated((TT_GetFlags(ttInst) & CLIENT_SNDINPUT_VOICEACTIVATED) != CLIENT_CLOSED);
	m_xmlSettings.SetVoiceGainLevel(m_wndGainSlider.GetPos());
	m_xmlSettings.SetPushToTalk(m_bHotKey);

	//erase tray of minimized
	if (m_pTray)
	{
		delete m_pTray;
		m_pTray = NULL;
		ShowWindow(SW_SHOW);
	}
	RemoveToastNotificationIcon();

	//store window position
	if (m_bMinimized)
		VERIFY(m_xmlSettings.SetWindowPlacement(m_rectLast.left, m_rectLast.top, m_rectLast.Width(), m_rectLast.Height()));
	else
	{
		CRect rect, rectSplit;
		GetWindowRect(&rect);
		//m_wndSplitter.GetWindowRect(&rectSplit);
		//int nWidth = m_bChanMessages? rectSplit.left - rect.left : rect.Width();
		VERIFY(m_xmlSettings.SetWindowPlacement(rect.left, rect.top, rect.Width()/*nWidth*/, rect.Height()));
	}

	m_xmlSettings.SetWindowExtended(m_bTwoPanes);
	m_xmlSettings.SetListSort("fileslist", m_tabFiles.m_wndFiles.m_szSort, m_tabFiles.m_wndFiles.m_bSortAscending);

	CloseLogFile(m_logChan);

	//Close TeamTalk DLLs
	TT_CloseTeamTalk(ttInst);
#if defined(ENABLE_PRISM)
	if (g_prismBackend)
	{
		prism_backend_free(g_prismBackend);
		g_prismBackend = nullptr;
	}
	if (g_prismContext)
	{
		prism_shutdown(g_prismContext);
		g_prismContext = nullptr;
	}
#endif
	m_xmlSettings.SaveFile();

	if (m_bResetSettings)
	{
		CString szCfgPath = STR_UTF8(m_xmlSettings.GetFileName());
		CString szDefPath = GetExecutableFolder() + _T("\\") + _T(SETTINGS_DEFAULT_FILE);
		if (!CopyFile(szDefPath, szCfgPath, FALSE))
		{
			CString szMsg;
			szMsg.Format(LoadText(IDS_FAILEDTOCOPY, _T("Failed to copy %s to %s")), szDefPath, szCfgPath);
			MessageBox(szMsg, LoadText(IDS_RESETSETTINGS, _T("Reset Settings")));
		}
	}

    m_pPlaySndThread->KillThread();

	CDialog::OnCancel();
}
	
void CTeamTalkDlg::OnClose()
{
	if (m_xmlSettings.GetMinimizeToTray())
	{
		SendMessage(WM_SYSCOMMAND, SC_MINIMIZE);
		m_bMinimized = TRUE;
	}
	else if (ConfirmExit())
	{
		Exit();
	}
}

BOOL CTeamTalkDlg::ConfirmExit()
{
    if (!m_xmlSettings.GetConfirmExit())
        return TRUE;
    CString szMsg, szTitle;
    szMsg.Format(LoadText(IDS_CONFIRMEXIT, _T("Are you sure you want to quit %s?")), APPNAME);
    szTitle.Format(LoadText(IDS_CONFIRMEXITTITLE, _T("Exit %s")), APPNAME);
    return MessageBox(szMsg, szTitle, MB_YESNO | MB_ICONQUESTION) == IDYES;
}

void CTeamTalkDlg::OnOK()
{
    if (GetFocus() == &m_tabChat.m_wndChanMessage && TT_GetMyChannelID(ttInst) > 0)
    {
        CString s;
        m_tabChat.m_wndChanMessage.GetWindowText(s);
        m_tabChat.m_wndChanMessage.SetWindowText(_T(""));
        CString szEdit = s;
        s.Replace(_T("\r\n"), _T("\n"));
        if (!s.IsEmpty())
        {
            TextMessage msg = {};
            msg.nMsgType = MSGTYPE_CHANNEL;
            msg.nFromUserID = TT_GetMyUserID(ttInst);
            msg.nChannelID = TT_GetMyChannelID(ttInst);
            msg.nToUserID = 0;
            if (SendTextMessage(msg, s))
            {
                m_tabChat.m_wndChanMessage.AddLastMessage(szEdit);
                TransmitOn(STREAMTYPE_CHANNELMSG);
            }
            else
                m_tabChat.m_wndChanMessage.SetWindowText(szEdit);
        }
    }
    else if (GetFocus() == &m_wndTree)
    {
        int nUserID = m_wndTree.GetSelectedUser();
        if (nUserID)
        {
            OnUsersMessages();
        }
        int nChannelID = m_wndTree.GetSelectedChannel(false);
        if (nChannelID)
        {
            OnChannelsJoinchannel();
        }
    }
    //    if (CanExit())
    //        CDialogExx::OnOK();
}

void CTeamTalkDlg::OnCancel() 
{
}

void CTeamTalkDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialogExx::OnSize(nType, cx, cy);

    ResizeItems();
}

void CTeamTalkDlg::ResizeItems()
{
    if(m_bResizeReady)
    {
        const int W = 5; //from picture right -> slider
        const int M = 5; //middle to wnd
        const int FR = 10; //from window right to slider right
        const int FL = 10; //from window left to picture left
        int width, height = 0;

        CRect mainRect;
        GetWindowRect(&mainRect);
        ScreenToClient(&mainRect);

        //status bar
        CStatusBar* bar = CDialogExx::GetStatusBar();
        ASSERT(bar);
        CRect client;
        GetClientRect(&client);
        CRect rectStatusBar;
        bar->GetWindowRect(&rectStatusBar);
        bar->MoveWindow(0,client.Height()-rectStatusBar.Height(), client.Width(), rectStatusBar.Height());

        //resize splitter
        CRect rectSplitter;
        m_wndSplitter.GetWindowRect(&rectSplitter);
        ScreenToClient(&rectSplitter); //splitter set last in resizing

        int nRight;
        if(m_bTwoPanes)
            nRight = rectSplitter.right;
        else
            nRight = mainRect.right;

        CRect rmainRect(mainRect); //rmainRect will always be the "real" rect

        const int TFB = 70; //from tree bottom to window bottom
        const int TFT = 25; //from tree top to window top

        //fix MyTree control
        CRect rectTree;
        m_wndTree.GetWindowRect(&rectTree);
        ScreenToClient(&rectTree);
        rectTree.left = mainRect.left+FL;
        rectTree.right = nRight-FR;
        rectTree.top = TFT;
        rectTree.bottom = mainRect.bottom-TFB;
        m_wndTree.MoveWindow(rectTree.left, rectTree.top, rectTree.Width(), rectTree.Height());

        //fix right side tab ctrl
        CRect rectTab;
        m_wndTabCtrl.GetWindowRect(&rectTab);
        ScreenToClient(&rectTab);
        width = rectTab.Width();
        rectTab.left = rectSplitter.right + FL;
        if(m_bTwoPanes)
            rectTab.right = rmainRect.right - FR;
        else
            rectTab.right = rectTab.left + width;
        rectTab.top = rectTree.top;
        rectTab.bottom = mainRect.bottom - rectStatusBar.Height() - 10;
        m_wndTabCtrl.MoveWindow(rectTab.left, rectTab.top, rectTab.Width(), rectTab.Height());

        const int R1FT = 5; //from tree bottom to first row
        //volume picture
        CRect rectVol;
        m_wndVolPic.GetWindowRect(&rectVol);
        ScreenToClient(&rectVol);
        width = rectVol.Width();
        height = rectVol.Height();
        rectVol.left=mainRect.left+FL; rectVol.right=rectVol.left+width;
        rectVol.top = rectTree.bottom+R1FT; rectVol.bottom = rectVol.top + height;
        m_wndVolPic.MoveWindow(rectVol.left,rectVol.top,rectVol.Width(),rectVol.Height());

        //volume slider
        CRect rectVolSlider;
        m_wndVolSlider.GetWindowRect(&rectVolSlider);
        ScreenToClient(&rectVolSlider);
        height = rectVolSlider.Height();
        rectVolSlider.left = rectVol.right+W; rectVolSlider.right = nRight/2-W; 
        rectVolSlider.top = rectTree.bottom+R1FT-1; rectVolSlider.bottom = rectVolSlider.top+height;
        m_wndVolSlider.MoveWindow(rectVolSlider.left,rectVolSlider.top,rectVolSlider.Width(),rectVolSlider.Height());

        //VU static
        CRect rectVU;
        m_wndVU.GetWindowRect(rectVU);
        ScreenToClient(&rectVU);
        width = rectVU.Width();
        height = rectVU.Height();
        rectVU.left = nRight/2+M; rectVU.right = rectVU.left+width; 
        rectVU.top = rectTree.bottom+R1FT; rectVU.bottom = rectVU.top + height;
        m_wndVU.MoveWindow(rectVU.left,rectVU.top,rectVU.Width(),rectVU.Height());

        //VuMeter progress
        CRect rectVuMeter;
        m_wndVUProgress.GetWindowRect(&rectVuMeter);
        ScreenToClient(&rectVuMeter);
        height = rectVuMeter.Height();
        rectVuMeter.left = rectVU.right+W; rectVuMeter.right = rectTree.right; 
        rectVuMeter.top = rectTree.bottom+R1FT; rectVuMeter.bottom = rectVuMeter.top+height;
        m_wndVUProgress.MoveWindow(rectVuMeter.left,rectVuMeter.top,rectVuMeter.Width(),rectVuMeter.Height());

        const int R2FT = R1FT+18;

        //voice gain
        CRect rectGain;
        m_wndMikePic.GetWindowRect(&rectGain);
        ScreenToClient(&rectGain);
        width = rectGain.Width();
        height = rectGain.Height();
        rectGain.left = mainRect.left+FL; rectGain.right = rectGain.left+width;
        rectGain.top = rectTree.bottom+R2FT; rectGain.bottom = rectGain.top + height;
        m_wndMikePic.MoveWindow(rectGain.left,rectGain.top,rectGain.Width(),rectGain.Height());

        //voice gain
        CRect rectGainSlider;
        m_wndGainSlider.GetWindowRect(&rectGainSlider);
        ScreenToClient(&rectGainSlider);
        height = rectGainSlider.Height();
        rectGainSlider.left = rectGain.right+W; rectGainSlider.right = nRight/2-W; 
        rectGainSlider.top = rectTree.bottom+R2FT-1; rectGainSlider.bottom = rectGainSlider.top+height;
        m_wndGainSlider.MoveWindow(rectGainSlider.left,rectGainSlider.top,rectGainSlider.Width(),rectGainSlider.Height());

        //voice act picture
        CRect rectVoi;
        m_wndVoicePic.GetWindowRect(&rectVoi);
        ScreenToClient(&rectVoi);
        width = rectVoi.Width();
        height = rectVoi.Height();
        rectVoi.left = nRight/2+M; rectVoi.right = rectVoi.left+width;
        rectVoi.top = rectTree.bottom+R2FT; rectVoi.bottom = rectVoi.top + height;
        m_wndVoicePic.MoveWindow(rectVoi.left,rectVoi.top,rectVoi.Width(),rectVoi.Height());

        //voice act slider
        CRect rectVoiSlider;
        m_wndVoiceSlider.GetWindowRect(&rectVoiSlider);
        ScreenToClient(&rectVoiSlider);
        height = rectVoiSlider.Height();
        rectVoiSlider.left = rectVoi.right+W; rectVoiSlider.right = rectTree.right; 
        rectVoiSlider.top = rectTree.bottom+R2FT; rectVoiSlider.bottom = rectVoiSlider.top + height;
        m_wndVoiceSlider.MoveWindow(rectVoiSlider.left,rectVoiSlider.top,rectVoiSlider.Width(),rectVoiSlider.Height());

        //splitter resizing
        rectSplitter.top = rectTree.top;
        rectSplitter.bottom = rectTree.bottom;
        if(m_bTwoPanes)
            m_wndSplitter.MoveWindow(rectSplitter.left, rectSplitter.top, rectSplitter.Width(), rectSplitter.Height());
        else
            m_wndSplitter.MoveWindow(nRight - rectSplitter.Width(), rectSplitter.top, rectSplitter.Width(), rectSplitter.Height());            
    }
}

LRESULT CTeamTalkDlg::OnSplitterMoved(WPARAM wParam, LPARAM lParam)
{
    ResizeItems();
    return TRUE;
}

HBRUSH CTeamTalkDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr;
    ASSERT(pWnd->GetDlgCtrlID() != AFX_IDW_TOOLBAR);
    if(nCtlColor == CTLCOLOR_STATIC && pWnd)
    {
        switch(pWnd->GetDlgCtrlID())
        {
        case IDC_STATIC_VU :
            //make static labels transparent
            pDC->SetBkMode(TRANSPARENT);
            hbr = (HBRUSH)GetStockObject( NULL_BRUSH );
            break;
        default :
            hbr = CDialogExx::OnCtlColor(pDC, pWnd, nCtlColor);
            //hbr = m_brush;
        }
    }
    else
    {
        //hbr = m_brush;
        hbr = CDialogExx::OnCtlColor(pDC, pWnd, nCtlColor);
    }

    return hbr;
}

/////////////////////////////////////////////////////
/// Menu item events
/////////////////////////////////////////////////////

void CTeamTalkDlg::OnFileHostmanager()
{
    //clear join channels
    m_host.szChannel.clear();
    m_host.szChPasswd.clear();

    if( (TT_GetFlags(ttInst) & CLIENT_CONNECTION) == CLIENT_CLOSED)
    {
        CHostManagerDlg dlg(&m_xmlSettings, this);
        if(dlg.DoModal() == IDOK)
        {
            if(TT_GetFlags(ttInst) & CLIENT_CONNECTION)
                Disconnect();

            const HostEntry& host = dlg.m_hostentry;
            m_host.szEntryName = host.szEntryName;
            m_host.szAddress = host.szAddress;
            m_host.nTcpPort = host.nTcpPort;
            m_host.nUdpPort = host.nUdpPort;
            m_host.bEncrypted = host.bEncrypted;
            m_host.encryption = host.bEncrypted ? host.encryption : HostEncryption();
            m_host.szUsername = host.szUsername;
            m_host.szPassword = host.szPassword;
            m_host.szNickname = host.szNickname;
            m_host.szStatusMsg = host.szStatusMsg;
            m_host.szChannel = host.szChannel;
            m_host.szChPasswd = host.szChPasswd;
            m_host.bJoinLastChannel = host.bJoinLastChannel;
            m_host.uChannelType = host.uChannelType;

            m_xmlSettings.RemoveLatestHostEntry(m_host);
            m_xmlSettings.AddLatestHostEntry(m_host);

            //remove lastly used
            if(m_xmlSettings.GetLatestHostEntryCount()>10)
            {
                HostEntry tmp = m_host;
                m_xmlSettings.GetLatestHostEntry(0, tmp);
                m_xmlSettings.RemoveLatestHostEntry(tmp);
            }

            m_xmlSettings.SaveFile();

            Connect(STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort, m_host.nUdpPort, m_host.bEncrypted);
        }
    }
    else
    {
        if(m_nReconnectTimerID)
            KillTimer(m_nReconnectTimerID);
        m_nReconnectTimerID = 0;

        CString szDisconnectedTTS;
        if (TT_GetFlags(ttInst) & CLIENT_AUTHORIZED)
        {
            ServerProperties srvprop = {};
            TT_GetServerProperties(ttInst, &srvprop);
            szDisconnectedTTS.Format(LoadText(IDS_TTSDISCONNECTEDFROM, _T("Disconnected from %s")), LimitText(srvprop.szServerName));
        }
        else
            szDisconnectedTTS = LoadText(IDS_TTSDISCONNECTED, _T("Disconnected from server"));

        Disconnect();
        CString s;
        s.Format(LoadText(IDS_DISCONNECTEDFROM, _T("Disconnected from %s TCP port %d UDP port %d")), 
            STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort, 
            m_host.nUdpPort);
        AddStatusText(s);
        if (m_xmlSettings.GetEventTTSEvents() & TTS_SERVER_CONNECTIVITY)
            AddTextToSpeechMessage(szDisconnectedTTS);
    }
}

void CTeamTalkDlg::OnUpdateFileConnect(CCmdUI *pCmdUI)
{
    CString szText;
    if( TT_GetFlags(ttInst) & CLIENT_CONNECTION )
    {
        szText.LoadString(IDS_DISCONNECT);
        TRANSLATE_ITEM(IDS_DISCONNECT, szText);
        if(pCmdUI->m_nIndex == 0)
            pCmdUI->SetCheck(TRUE);
    }
    else
    {
        szText.LoadString(IDS_CONNECT);
        TRANSLATE_ITEM(IDS_CONNECT, szText);
        if(pCmdUI->m_nIndex == 0)//a little hack
            pCmdUI->SetCheck(FALSE);
    }
    pCmdUI->SetText(szText);

}

void CTeamTalkDlg::OnFileConnect()
{
    OnFileHostmanager();
}

void CTeamTalkDlg::OnFilePreferences()
{
    //OnUserVideoCaptureFrame needs to know this due to deletion of frames
    m_bPreferencesOpen = TRUE;

    CString szTitle;
    szTitle.LoadString(IDS_PREFERENCES);
    TRANSLATE_ITEM(IDS_PREFERENCES, szTitle);
    CMyPropertySheet sheet(szTitle, this);
    sheet.m_psh.dwFlags |= PSH_NOAPPLYNOW;

    CGeneralPage generalpage;
    CClientPage clientpage;
    CShortcutsPage shortcutspage;
    CSoundSysPage soundpage;
    CTextToSpeechPage ttspage;
    CWindowPage windowpage;
    CSoundEventsPage eventspage;
    CVideoCapturePage videopage;
    CAdvancedPage advancedpage;

    /// translate
    CString szGeneral, szConnection, szShortcuts, szSound, szWindow, szEvents, szTTS, szVideo, szAdvanced;
    TRANSLATE_ITEM(IDD_PROPPAGE_GENERALPAGE, szGeneral);
    TRANSLATE_ITEM(IDD_PROPPAGE_CLIENTPAGE, szConnection);
    TRANSLATE_ITEM(IDD_PROPPAGE_SHORTCUTS, szShortcuts);
    TRANSLATE_ITEM(IDD_PROPPAGE_SOUNDSYSPAGE, szSound);
    TRANSLATE_ITEM(IDD_PROPPAGE_WINDOWPAGE, szWindow);
    TRANSLATE_ITEM(IDD_PROPPAGE_SOUNDEVENTSPAGE, szEvents);
    TRANSLATE_ITEM(IDD_PROPPAGE_TEXTTOSPEECHPAGE, szTTS);
    TRANSLATE_ITEM(IDD_PROPPAGE_VIDEOCAPTURE, szVideo);
    TRANSLATE_ITEM(IDD_PROPPAGE_ADVANCEDPAGE, szAdvanced);

    generalpage.m_psp.pszTitle = szGeneral;
    windowpage.m_psp.pszTitle = szWindow;
    clientpage.m_psp.pszTitle = szConnection;
    soundpage.m_psp.pszTitle = szSound;
    shortcutspage.m_psp.pszTitle = szShortcuts;
    eventspage.m_psp.pszTitle = szEvents;
    ttspage.m_psp.pszTitle = szTTS;
    videopage.m_psp.pszTitle = szVideo;
    advancedpage.m_psp.pszTitle = szAdvanced;

    if(szGeneral.GetLength())
        generalpage.m_psp.dwFlags |= PSP_USETITLE;
    if(szWindow.GetLength())
        windowpage.m_psp.dwFlags |= PSP_USETITLE;
    if(szConnection.GetLength())
        clientpage.m_psp.dwFlags |= PSP_USETITLE;
    if(szSound.GetLength())
        soundpage.m_psp.dwFlags |= PSP_USETITLE;
    if(szShortcuts.GetLength())
        shortcutspage.m_psp.dwFlags |= PSP_USETITLE;
    if(szEvents.GetLength())
        eventspage.m_psp.dwFlags |= PSP_USETITLE;
    if(szTTS.GetLength())
        ttspage.m_psp.dwFlags |= PSP_USETITLE;
    if(szVideo.GetLength())
        videopage.m_psp.dwFlags |= PSP_USETITLE;
    if(szAdvanced.GetLength())
        advancedpage.m_psp.dwFlags |= PSP_USETITLE;

    /////////////////////
    // general page
    /////////////////////
    HotKey hook;
    m_xmlSettings.GetPushToTalkKey(hook);
    std::string szBearWareID, szToken;
    m_xmlSettings.GetBearWareLogin(szBearWareID, szToken);

    generalpage.m_sNickname = STR_UTF8( m_xmlSettings.GetNickname().c_str() );
    generalpage.m_szStatusMessage = m_szAwayMessage;
    generalpage.m_szBearWareID = STR_UTF8(szBearWareID);
    generalpage.m_szBearWareToken = STR_UTF8(szToken);
    generalpage.m_bRestoreUser = m_xmlSettings.GetRestoreUserFromWebLogin();
    generalpage.m_bConfirmExit = m_xmlSettings.GetConfirmExit();
    generalpage.m_nGender = Gender(m_xmlSettings.GetGender(DEFAULT_GENDER));
    generalpage.m_bVoiceAct = m_xmlSettings.GetVoiceActivated();
    generalpage.m_bPush = m_bHotKey;
    generalpage.m_Hotkey = hook;
    generalpage.m_nInactivity = m_xmlSettings.GetInactivityDelay();
    generalpage.m_bIdleVox = m_xmlSettings.GetDisableVadOnIdle();
    generalpage.m_szIdleMessage = STR_UTF8(m_xmlSettings.GetIdleStatusMessage());

    ///////////////////////
    // window page
    ///////////////////////
    windowpage.m_bTray = m_xmlSettings.GetMinimizeToTray();
    windowpage.m_bStartMinimized = m_xmlSettings.GetStartMinimized();
    windowpage.m_bPopMsg = m_xmlSettings.GetPopupOnMessage();
    memset(&windowpage.m_lf, 0, sizeof(LOGFONT));
    string szFontName; int nSize; bool bBold = false, bUnderline = false, bItalic = false;
    if( m_xmlSettings.GetFont(szFontName, nSize, bBold, bUnderline, bItalic) ) 
    {
        windowpage.m_Font.szFaceName = STR_UTF8( szFontName.c_str() );
        windowpage.m_Font.bBold = bBold;
        windowpage.m_Font.nSize = nSize;
        windowpage.m_Font.bUnderline = bUnderline;
        windowpage.m_Font.bItalic = bItalic;
    }
    windowpage.m_bAlwaysOnTop = m_xmlSettings.GetAlwaysOnTop();    
    windowpage.m_bShowUserCount = m_xmlSettings.GetShowUserCount();
    windowpage.m_nChanDbClick = m_xmlSettings.GetChannelDoubleClickAction();
    windowpage.m_bServnameDisp = m_xmlSettings.GetDisplayServerName();
    windowpage.m_bQuitClearChannels = m_xmlSettings.GetQuitClearChannels();
    windowpage.m_szLanguage = STR_UTF8( m_xmlSettings.GetLanguageFile().c_str() );
    windowpage.m_szTimestampFormat = STR_UTF8(m_xmlSettings.GetTimestampFormat());
    windowpage.m_bChatHistoryList = m_xmlSettings.GetChatHistoryListView();
    windowpage.m_bVuMeter = m_xmlSettings.GetVuMeterUpdate();
    windowpage.m_bCheckUpdates = m_xmlSettings.GetCheckApplicationUpdates();
    windowpage.m_bCheckBetaUpdates = m_xmlSettings.GetCheckBetaUpdates();
    windowpage.m_nTextLen = m_xmlSettings.GetMaxTextLength(DEFAULT_MAX_STRING_LENGTH);
    windowpage.m_nUserDisplayMode = m_xmlSettings.GetUserDisplayMode();
    windowpage.m_nSorting = m_xmlSettings.GetSortOrder();
    windowpage.m_bEmoji = m_xmlSettings.GetShowEmojis();
    windowpage.m_bShiftEnterNewLine = m_xmlSettings.GetShiftEnterNewLine();
    windowpage.m_bRestoreDlgPlacement = m_xmlSettings.GetRestoreDialogPlacement();
    windowpage.m_uChatHistoryEvents = m_xmlSettings.GetChatHistoryEvents();
    windowpage.m_bAutoExpand = m_xmlSettings.GetAutoExpandChannels();
    windowpage.m_bActivateMsgDlg = m_xmlSettings.GetActivateMessageDialog();
    windowpage.m_bSubChanUserCount = m_xmlSettings.GetShowSubChannelUserCount();
    windowpage.m_bShowTreeIcons = m_xmlSettings.GetShowTreeIcons();
    windowpage.m_bLocalFormat = m_xmlSettings.GetLocalFormat();
    windowpage.m_bShowChanTopic = m_xmlSettings.GetShowChannelTopic();

    ///////////////////////
    // client settings
    ///////////////////////
    clientpage.m_bAutoConnect = m_xmlSettings.GetAutoConnectToLastest();
    clientpage.m_bServerListOnStartup = m_xmlSettings.GetServerListOnStartup();
    clientpage.m_bMotdDialog = m_xmlSettings.GetMotdDialog();
    clientpage.m_bReconnect = m_xmlSettings.GetReconnectOnDropped();
    clientpage.m_bAutoJoinRoot = m_xmlSettings.GetAutoJoinRootChannel();
    clientpage.m_bSendOSInfo = m_xmlSettings.GetSendOSInfo();

    int nSub = m_xmlSettings.GetDefaultSubscriptions();
    clientpage.m_bSubUserMsg = (nSub & SUBSCRIBE_USER_MSG) != SUBSCRIBE_NONE;
    clientpage.m_bSubChanMsg = (nSub & SUBSCRIBE_CHANNEL_MSG) != SUBSCRIBE_NONE;
    clientpage.m_bSubBcastMsg = (nSub & SUBSCRIBE_BROADCAST_MSG) != SUBSCRIBE_NONE;
    clientpage.m_bSubVoice = (nSub & SUBSCRIBE_VOICE) != SUBSCRIBE_NONE;
    clientpage.m_bSubVideo = (nSub & SUBSCRIBE_VIDEOCAPTURE) != SUBSCRIBE_NONE;
    clientpage.m_bSubDesktop = (nSub & SUBSCRIBE_DESKTOP) != SUBSCRIBE_NONE;
    clientpage.m_bSubMediaFile = (nSub & SUBSCRIBE_MEDIAFILE) != SUBSCRIBE_NONE;

    clientpage.m_nClientTcpPort = m_xmlSettings.GetClientTcpPort(0);
    clientpage.m_nClientUdpPort = m_xmlSettings.GetClientUdpPort(0);

    ////////////////////
    // sound output page
    ///////////////////
    soundpage.m_nOutputDevice = m_xmlSettings.GetSoundOutputDevice(m_SoundDeviceOut.nDeviceID);
    soundpage.m_szOutputDeviceID = STR_UTF8(m_xmlSettings.GetSoundOutputDevice());
    soundpage.m_nInputDevice = m_xmlSettings.GetSoundInputDevice(m_SoundDeviceIn.nDeviceID);
    soundpage.m_szInputDeviceID = STR_UTF8(m_xmlSettings.GetSoundInputDevice());
    soundpage.m_bPositioning = m_xmlSettings.GetAutoPositioning();
    soundpage.m_bEchoCancel = m_xmlSettings.GetEchoCancel(DEFAULT_ECHO_ENABLE);
    soundpage.m_nEchoCancelAlgo = m_xmlSettings.GetEchoCancelAlgorithm();
    soundpage.m_bCommunicationDevice = m_xmlSettings.GetDefaultCommunicationDevice();
    soundpage.m_bRestartOnDeviceRemoved = m_xmlSettings.GetRestartSoundOnDeviceRemoved();
    soundpage.m_bAGC = m_xmlSettings.GetAGC(DEFAULT_AGC_ENABLE);
    soundpage.m_bDenoise = m_xmlSettings.GetDenoise(DEFAULT_DENOISE_ENABLE);
    soundpage.m_nMediaVsVoice = m_xmlSettings.GetMediaStreamVsVoice(DEFAULT_MEDIA_VS_VOICE);

    ///////////////////////
    // sound events
    ///////////////////////
    eventspage.m_uSoundEvents = m_xmlSettings.GetEventSoundsEnabled(SOUNDEVENT_DEFAULT);
    eventspage.m_szSoundPack = STR_UTF8(m_xmlSettings.GetSoundPack());
    eventspage.m_SoundFiles[SOUNDEVENT_USER_JOIN] = STR_UTF8( m_xmlSettings.GetEventNewUser().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_USER_LEFT] = STR_UTF8( m_xmlSettings.GetEventRemovedUser().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_USER_LOGGED_IN] = STR_UTF8( m_xmlSettings.GetEventUserLoggedIn().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_USER_LOGGED_OUT] = STR_UTF8( m_xmlSettings.GetEventUserLoggedOut().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_USER_TEXTMSG] = STR_UTF8( m_xmlSettings.GetEventNewMessage().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_USER_TEXTMSGSENT] = STR_UTF8( m_xmlSettings.GetEventNewMessageSent().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_USER_CHANNEL_TEXTMSG] = STR_UTF8(m_xmlSettings.GetEventChannelMsg().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_USER_CHANNEL_TEXTMSGSENT] = STR_UTF8(m_xmlSettings.GetEventChannelMsgSent().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_USER_BROADCAST_TEXTMSG] = STR_UTF8( m_xmlSettings.GetEventBroadcastMsg().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_USER_QUESTIONMODE] = STR_UTF8( m_xmlSettings.GetEventQuestionMode().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_USER_DESKTOP_ACCESS] = STR_UTF8( m_xmlSettings.GetEventDesktopAccessReq().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_USER_VIDEOSESSION_NEW] = STR_UTF8( m_xmlSettings.GetEventVideoSession().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_USER_DESKTOPSESSION_NEW] = STR_UTF8( m_xmlSettings.GetEventDesktopSession().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_CONNECTION_LOST] = STR_UTF8( m_xmlSettings.GetEventServerLost().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_PUSHTOTALK] = STR_UTF8( m_xmlSettings.GetEventHotKey().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_FILES_UPDATED] = STR_UTF8( m_xmlSettings.GetEventFilesUpd().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_FILETX_COMPLETE] = STR_UTF8( m_xmlSettings.GetEventTransferEnd().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_CHANNEL_SILENT] = STR_UTF8(m_xmlSettings.GetEventChannelSilent().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_VOICEACTIVATED] = STR_UTF8(m_xmlSettings.GetEventVoiceActivated().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_VOICEDEACTIVATED] = STR_UTF8( m_xmlSettings.GetEventVoiceDeactivated().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_ENABLE_VOICEACTIVATION] = STR_UTF8(m_xmlSettings.GetEventEnableVoiceActivation().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_DISABLE_VOICEACTIVATION] = STR_UTF8(m_xmlSettings.GetEventDisableVoiceActivation().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_ME_ENABLE_VOICEACTIVATION] = STR_UTF8(m_xmlSettings.GetEventMeEnableVoiceActivation().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_ME_DISABLE_VOICEACTIVATION] = STR_UTF8(m_xmlSettings.GetEventMeDisableVoiceActivation().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_ENABLE_MUTE_ALL] = STR_UTF8(m_xmlSettings.GetEventEnableMuteAll().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_DISABLE_MUTE_ALL] = STR_UTF8(m_xmlSettings.GetEventDisableMuteAll().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_INTERCEPT] = STR_UTF8(m_xmlSettings.GetEventIntercept().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_INTERCEPT_END] = STR_UTF8(m_xmlSettings.GetEventInterceptEnd().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_USER_TYPING] = STR_UTF8(m_xmlSettings.GetEventUserTyping().c_str());
    eventspage.m_SoundFiles[SOUNDEVENT_TRANSMITQUEUE_HEAD] = STR_UTF8( m_xmlSettings.GetEventTransmitQueueHead().c_str() );
    eventspage.m_SoundFiles[SOUNDEVENT_TRANSMITQUEUE_STOP] = STR_UTF8( m_xmlSettings.GetEventTransmitQueueStop().c_str() );
    eventspage.m_nClientSoundsVsVoice = m_xmlSettings.GetClientSoundsVsVoice(DEFAULT_CLIENT_SOUNDS_VS_VOICE);
    eventspage.m_nPlaybackMode = PlaybackMode(m_xmlSettings.GetSoundPlaybackMode(DEFAULT_SOUNDEVENT_PLAYBACKMODE));
    eventspage.m_bPlayOnEnable = m_xmlSettings.GetSoundEventPlayOnEnable();
    eventspage.m_bTTDevice = m_xmlSettings.GetSoundEventsTTDevice();

    ////////////////////////
    // Text to Speech
    ////////////////////////
    ttspage.m_uTTSEvents = m_xmlSettings.GetEventTTSEvents();
    ttspage.m_nOutputMode = m_xmlSettings.GetTTSOutputMode();
    ttspage.m_uPrismBackend = m_xmlSettings.GetTTSPrismBackend();
    ttspage.m_bToast = m_xmlSettings.GetTTSToast();
    ttspage.m_bInterrupt = m_xmlSettings.GetTTSInterrupt();

    ////////////////////////
    // ShortCuts
    ////////////////////////
    m_xmlSettings.GetHotKeyVoiceAct(shortcutspage.m_hkVoiceAct);
    m_xmlSettings.GetHotKeyVolumePlus(shortcutspage.m_hkVolumePlus);
    m_xmlSettings.GetHotKeyVolumeMinus(shortcutspage.m_hkVolumeMinus);
    m_xmlSettings.GetHotKeyMuteAll(shortcutspage.m_hkMuteAll);
    m_xmlSettings.GetHotKeyVoiceGainPlus(shortcutspage.m_hkGainPlus);
    m_xmlSettings.GetHotKeyVoiceGainMinus(shortcutspage.m_hkGainMinus);
    m_xmlSettings.GetHotKeyMinRestore(shortcutspage.m_hkMinRestore);
    m_xmlSettings.GetHotKeyReinitSoundDevs(shortcutspage.m_hkReinitSound);
    shortcutspage.m_hMenu = GetMenu()->GetSafeHmenu();
    shortcutspage.m_defaultAccels = m_defaultAccels;
    shortcutspage.m_accels = m_accels;

    ///////////////////////
    // Video Capture
    ////////////////////
    videopage.m_szVidDevID = STR_UTF8(m_xmlSettings.GetVideoCaptureDevice().c_str());

    m_xmlSettings.GetVideoCaptureFormat(videopage.m_capformat);
    videopage.m_nCapFormatIndex = m_xmlSettings.GetVideoCaptureFormat(-1);
    videopage.m_nVidCodecBitrate = m_xmlSettings.GetVideoCodecBitrate(DEFAULT_WEBM_VP8_BITRATE);

    ////////////////////
    // advanced
    ////////////////////

    sheet.AddPage(&generalpage);
    sheet.AddPage(&windowpage);
    sheet.AddPage(&clientpage);
    sheet.AddPage(&soundpage);
    sheet.AddPage(&eventspage);
    sheet.AddPage(&ttspage);
    sheet.AddPage(&shortcutspage);
    sheet.AddPage(&videopage);
    //sheet.AddPage(&advancedpage);

    if(sheet.DoModal() == IDOK)
    {
        //change the username if connected
        if( STR_UTF8( m_xmlSettings.GetNickname().c_str() ) != generalpage.m_sNickname.GetBuffer())
        {
            // nickname specified for the server takes precedence
            if( (TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) && m_host.szNickname.empty() )
            {
                TT_DoChangeNickname(ttInst, generalpage.m_sNickname);
            }
        }

        m_xmlSettings.SetBearWareLogin(STR_UTF8(generalpage.m_szBearWareID),
                                       STR_UTF8(generalpage.m_szBearWareToken));
        m_xmlSettings.SetRestoreUserFromWebLogin(generalpage.m_bRestoreUser);
        m_xmlSettings.SetConfirmExit(generalpage.m_bConfirmExit);

        m_szAwayMessage = generalpage.m_szStatusMessage;
        m_xmlSettings.SetStatusMessage(STR_UTF8(m_szAwayMessage));

        m_nStatusMode &= ~STATUSMODE_GENDER_MASK;
        switch (generalpage.m_nGender)
        {
        case GENDER_MALE:
            m_nStatusMode |= STATUSMODE_MALE;
            break;
        case GENDER_FEMALE:
            m_nStatusMode |= STATUSMODE_FEMALE;
            break;
        case GENDER_NEUTRAL:
        default :
            m_nStatusMode |= STATUSMODE_NEUTRAL;
            break;
        }

        if( TT_GetFlags(ttInst) & CLIENT_AUTHORIZED )
            TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());

        //////////////////////////////////////////////////
        //    write settings for General Page to ini file
        //////////////////////////////////////////////////
        m_xmlSettings.SetNickname( STR_UTF8( generalpage.m_sNickname.GetBuffer()));
        m_xmlSettings.SetGender(generalpage.m_nGender);
        m_xmlSettings.SetPushToTalk(generalpage.m_bPush);
        m_bHotKey = generalpage.m_bPush;
        HotKey hotkey = generalpage.m_Hotkey;
        m_xmlSettings.SetPushToTalkKey(hotkey);

        m_xmlSettings.SetVoiceActivated(generalpage.m_bVoiceAct);
        EnableVoiceActivation(generalpage.m_bVoiceAct);
        m_xmlSettings.SetInactivityDelay(generalpage.m_nInactivity);
        m_xmlSettings.SetDisableVadOnIdle(generalpage.m_bIdleVox);
        m_xmlSettings.SetIdleStatusMessage(STR_UTF8(generalpage.m_szIdleMessage));

        // hook is installed in CGeneralPage so make sure that it's not installed twice
        if(generalpage.m_bPush && hotkey.size())
        {
            TT_HotKey_Register(ttInst, HOTKEY_PUSHTOTALK_ID, &hotkey[0], INT32(hotkey.size()));
            m_szHotKey = CKeyCompDlg::GetHotkeyString(hotkey);
        }
        else
        {
            TT_HotKey_Unregister(ttInst, HOTKEY_PUSHTOTALK_ID);
            m_szHotKey.Empty();
        }

        ////////////////////////////////////////
        // write settings for window page
        ////////////////////////////////////////
        m_xmlSettings.SetMinimizeToTray(windowpage.m_bTray);
        m_xmlSettings.SetStartMinimized(windowpage.m_bStartMinimized);
        m_xmlSettings.SetPopupOnMessage(windowpage.m_bPopMsg);
        if( windowpage.m_Font.nSize>0)
        {
            string facename = STR_UTF8( windowpage.m_Font.szFaceName.GetBuffer() );
            m_xmlSettings.SetFont(facename.c_str(), windowpage.m_Font.nSize, 
                windowpage.m_Font.bBold, windowpage.m_Font.bUnderline,
                windowpage.m_Font.bItalic);
            m_Font.DeleteObject();
            LOGFONT lfont;
            MyFont font;
            font.szFaceName = windowpage.m_Font.szFaceName;
            font.nSize = windowpage.m_Font.nSize;
            font.bBold = windowpage.m_Font.bBold;
            font.bItalic = windowpage.m_Font.bItalic;
            font.bUnderline = windowpage.m_Font.bUnderline;
            ConvertFont( font, lfont);
            m_Font.CreateFontIndirect(&lfont);

            SwitchFont();
        }
        m_xmlSettings.SetAlwaysOnTop(windowpage.m_bAlwaysOnTop);
        if( windowpage.m_bAlwaysOnTop )
            SetWindowPos(&this->wndTopMost,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
        else
        {
            CRect rect;
            GetWindowRect(&rect);
            SetWindowPos(&this->wndNoTopMost,rect.left,rect.top,rect.Width(),rect.Height(),SWP_NOMOVE|SWP_NOSIZE);
        }
        m_xmlSettings.SetShowUserCount(windowpage.m_bShowUserCount);
        m_xmlSettings.SetShowSubChannelUserCount(windowpage.m_bSubChanUserCount);
        m_wndTree.ShowSubChannelUserCount(windowpage.m_bSubChanUserCount);
        m_xmlSettings.SetShowTreeIcons(windowpage.m_bShowTreeIcons);
        if (m_xmlSettings.GetLocalFormat() != bool(windowpage.m_bLocalFormat))
        {
            m_xmlSettings.SetLocalFormat(windowpage.m_bLocalFormat);
            m_tabFiles.UpdateFiles(m_tabFiles.m_wndFiles.m_nChannelID);
        }
        m_wndTree.ShowIcons(windowpage.m_bShowTreeIcons);
        m_xmlSettings.SetShowChannelTopic(windowpage.m_bShowChanTopic);
        m_wndTree.ShowChannelTopic(windowpage.m_bShowChanTopic);
        m_wndTree.ShowUserCount(windowpage.m_bShowUserCount);

        m_xmlSettings.SetUserDisplayMode(windowpage.m_nUserDisplayMode);

        m_xmlSettings.SetShowEmojis(windowpage.m_bEmoji);
        m_wndTree.ShowEmojis(windowpage.m_bEmoji);

        m_xmlSettings.SetShiftEnterNewLine(windowpage.m_bShiftEnterNewLine);
        m_xmlSettings.SetRestoreDialogPlacement(windowpage.m_bRestoreDlgPlacement);
        m_tabChat.m_wndChanMessage.m_bShiftEnterNewLine = windowpage.m_bShiftEnterNewLine;
        m_xmlSettings.SetChatHistoryEvents(windowpage.m_uChatHistoryEvents);
        m_xmlSettings.SetAutoExpandChannels(windowpage.m_bAutoExpand);
        m_wndTree.SetAutoExpand(windowpage.m_bAutoExpand);
        m_xmlSettings.SetActivateMessageDialog(windowpage.m_bActivateMsgDlg);
        m_xmlSettings.SetChannelDoubleClickAction(DoubleClickChannelAction(windowpage.m_nChanDbClick));
        m_xmlSettings.SetDisplayServerName(windowpage.m_bServnameDisp);
        m_xmlSettings.SetQuitClearChannels(windowpage.m_bQuitClearChannels);
        m_xmlSettings.SetTimestampFormat(STR_UTF8(windowpage.m_szTimestampFormat));
        m_xmlSettings.SetChatHistoryListView(windowpage.m_bChatHistoryList);
        m_tabChat.SetListView(windowpage.m_bChatHistoryList);
        for (auto& kv : m_mUserDlgs)
            if (kv.second)
                kv.second->SetListView(windowpage.m_bChatHistoryList);
        CString szOldLanguage = STR_UTF8( m_xmlSettings.GetLanguageFile().c_str() );
        m_xmlSettings.SetLanguageFile( STR_UTF8( windowpage.m_szLanguage.GetBuffer() ) );
        if(!windowpage.m_szLanguage.IsEmpty())
            Languages::Instance( windowpage.m_szLanguage );
        else
            Languages::Instance()->ClearLanguage();

        TRANSLATE(*this, IDD);
        ASSERT(GetMenu());
        Translate();

        // custom messages are not translated so ask whether to restore defaults
        if (szOldLanguage != windowpage.m_szLanguage && HasCustomMessages() &&
            MessageBox(LoadText(IDS_CMSG_RETRANSLATE, _T("The language has been changed. Should the custom Text-To-Speech and chat history messages be restored to their default values? This ensures all messages are translated, but your custom messages will be lost.")),
                       LoadText(IDS_CMSG_LANGUAGECHANGED, _T("Language configuration changed")), MB_YESNO | MB_ICONQUESTION) == IDYES)
        {
            ResetCustomMessages();
        }

        m_xmlSettings.SetVuMeterUpdate(windowpage.m_bVuMeter);
        if(windowpage.m_bVuMeter)
            SetTimer(TIMER_VOICELEVEL_ID, VUMETER_UPDATE_TIMEOUT, NULL);
        else
            KillTimer(TIMER_VOICELEVEL_ID);
        UpdateMainWindowElements();

        m_wndTree.SetSortOrder((SortOrder)windowpage.m_nSorting);
        m_xmlSettings.SetCheckApplicationUpdates(windowpage.m_bCheckUpdates);
        m_xmlSettings.SetCheckBetaUpdates(windowpage.m_bCheckBetaUpdates);
        m_xmlSettings.SetMaxTextLength(windowpage.m_nTextLen);
        if(nTextLimit != windowpage.m_nTextLen || nUserDisplayMode != windowpage.m_nUserDisplayMode ||
            m_xmlSettings.GetSortOrder() != windowpage.m_nSorting)
        {
            nTextLimit = windowpage.m_nTextLen;
            nUserDisplayMode = windowpage.m_nUserDisplayMode;

            users_t users = m_wndTree.GetUsers();
            channels_t chans = m_wndTree.GetChannels();
            for(users_t::const_iterator i=users.begin();i!=users.end();i++)
                m_wndTree.UpdateUser(i->second);
            for(channels_t::const_iterator i=chans.begin();i!=chans.end();i++)
                m_wndTree.UpdateChannel(i->second);
        }
        m_xmlSettings.SetSortOrder(windowpage.m_nSorting);

        //////////////////////////////////////////////////
        //    write settings for Client Page to ini file
        //////////////////////////////////////////////////
        m_xmlSettings.SetAutoConnectToLastest(clientpage.m_bAutoConnect);
        m_xmlSettings.SetServerListOnStartup(clientpage.m_bServerListOnStartup);
        m_xmlSettings.SetMotdDialog(clientpage.m_bMotdDialog);
        m_xmlSettings.SetReconnectOnDropped(clientpage.m_bReconnect);
        m_xmlSettings.SetSendOSInfo(clientpage.m_bSendOSInfo);
        m_xmlSettings.SetClientTcpPort(clientpage.m_nClientTcpPort);
        m_xmlSettings.SetClientUdpPort(clientpage.m_nClientUdpPort);
        m_xmlSettings.SetAutoJoinRootChannel(clientpage.m_bAutoJoinRoot);

        nSub = SUBSCRIBE_NONE;
        if(clientpage.m_bSubUserMsg)
            nSub |= SUBSCRIBE_USER_MSG;
        if(clientpage.m_bSubChanMsg)
            nSub |= SUBSCRIBE_CHANNEL_MSG;
        if(clientpage.m_bSubBcastMsg)
            nSub |= SUBSCRIBE_BROADCAST_MSG;
        if(clientpage.m_bSubVoice)
            nSub |= SUBSCRIBE_VOICE;
        if(clientpage.m_bSubVideo)
            nSub |= SUBSCRIBE_VIDEOCAPTURE;
        if(clientpage.m_bSubDesktop)
            nSub |= SUBSCRIBE_DESKTOP;
        if(clientpage.m_bSubMediaFile)
            nSub |= SUBSCRIBE_MEDIAFILE;
        m_xmlSettings.SetDefaultSubscriptions(nSub);

        ///////////////////////////////////////////////////
        //    write settings for Sound System
        //////////////////////////////////////////////////
        BOOL bRestartSound = FALSE;
        bRestartSound |= m_xmlSettings.GetSoundOutputDevice(UNDEFINED) != soundpage.m_nOutputDevice;
        bRestartSound |= m_xmlSettings.GetSoundInputDevice(UNDEFINED) != soundpage.m_nInputDevice;
        bRestartSound |= m_xmlSettings.GetAGC(DEFAULT_AGC_ENABLE) != bool(soundpage.m_bAGC);
        bRestartSound |= m_xmlSettings.GetEchoCancel(DEFAULT_ECHO_ENABLE) != bool(soundpage.m_bEchoCancel);
        bRestartSound |= m_xmlSettings.GetEchoCancelAlgorithm() != soundpage.m_nEchoCancelAlgo;
        bRestartSound |= m_xmlSettings.GetDenoise(DEFAULT_DENOISE_ENABLE) != bool(soundpage.m_bDenoise);

        m_xmlSettings.SetSoundOutputDevice(soundpage.m_nOutputDevice);
        m_xmlSettings.SetSoundOutputDevice(STR_UTF8(soundpage.m_szOutputDeviceID));
        m_xmlSettings.SetSoundInputDevice(soundpage.m_nInputDevice);
        m_xmlSettings.SetSoundInputDevice(STR_UTF8(soundpage.m_szInputDeviceID));
        m_xmlSettings.SetAutoPositioning(soundpage.m_bPositioning);
        m_xmlSettings.SetEchoCancel(soundpage.m_bEchoCancel);
        m_xmlSettings.SetEchoCancelAlgorithm(soundpage.m_nEchoCancelAlgo);
        m_xmlSettings.SetDefaultCommunicationDevice(soundpage.m_bCommunicationDevice);
        m_xmlSettings.SetRestartSoundOnDeviceRemoved(soundpage.m_bRestartOnDeviceRemoved);
        m_xmlSettings.SetAGC(soundpage.m_bAGC);
        m_xmlSettings.SetDenoise(soundpage.m_bDenoise);
        if(m_xmlSettings.GetMediaStreamVsVoice(DEFAULT_MEDIA_VS_VOICE) != soundpage.m_nMediaVsVoice)
        {
            m_xmlSettings.SetMediaStreamVsVoice(soundpage.m_nMediaVsVoice);
            users_t users = m_wndTree.GetUsers();
            users_t::const_iterator i;
            double mediaVol = soundpage.m_nMediaVsVoice;
            mediaVol /= 100.0;
            for(i=users.begin();i!=users.end();i++)
            {
                TT_SetUserVolume(ttInst, i->first, STREAMTYPE_MEDIAFILE_AUDIO,
                                    INT32(RefVolume(DEFAULT_SOUND_OUTPUT_VOLUME) * mediaVol));
                TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, i->first);
            }
        }

        if (bRestartSound)
        {
            if (!InitSound())
            {
                MessageBox(LoadText(IDS_FAILEDTOINITIALIZENEWSD, _T("Failed to initialize new sound devices.")),
                    LoadText(IDS_RESTARTSS, _T("Restart Sound System")), MB_OK);
            }
        }

        UpdateAudioConfig();

        ////////////////////////////////////////
        //    write settings for events
        ////////////////////////////////////////
        m_xmlSettings.SetEventSoundsEnabled(eventspage.m_uSoundEvents);
        m_xmlSettings.SetSoundPack(STR_UTF8(eventspage.m_szSoundPack));
        m_xmlSettings.SetEventNewUser(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_JOIN]));
        m_xmlSettings.SetEventRemovedUser(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_LEFT]));
        m_xmlSettings.SetEventUserLoggedIn(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_LOGGED_IN]));
        m_xmlSettings.SetEventUserLoggedOut(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_LOGGED_OUT]));
        m_xmlSettings.SetEventNewMessage(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_TEXTMSG]));
        m_xmlSettings.SetEventNewMessageSent(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_TEXTMSGSENT]));
        m_xmlSettings.SetEventServerLost(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_CONNECTION_LOST]));
        m_xmlSettings.SetEventHotKey(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_PUSHTOTALK]));
        m_xmlSettings.SetEventChannelMsg(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_CHANNEL_TEXTMSG]));
        m_xmlSettings.SetEventChannelMsgSent(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_CHANNEL_TEXTMSGSENT]));
        m_xmlSettings.SetEventBroadcastMsg(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_BROADCAST_TEXTMSG]));
        m_xmlSettings.SetEventChannelSilent(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_CHANNEL_SILENT]));
        m_xmlSettings.SetEventFilesUpd(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_FILES_UPDATED]));
        m_xmlSettings.SetEventTransferEnd(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_FILETX_COMPLETE]));
        m_xmlSettings.SetEventVideoSession(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_VIDEOSESSION_NEW]));
        m_xmlSettings.SetEventDesktopSession(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_DESKTOPSESSION_NEW]));
        m_xmlSettings.SetEventQuestionMode(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_QUESTIONMODE]));
        m_xmlSettings.SetEventDesktopAccessReq(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_DESKTOP_ACCESS]));
        m_xmlSettings.SetEventVoiceActivated(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_VOICEACTIVATED]));
        m_xmlSettings.SetEventVoiceDeactivated(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_VOICEDEACTIVATED]));
        m_xmlSettings.SetEventEnableVoiceActivation(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_ENABLE_VOICEACTIVATION]));
        m_xmlSettings.SetEventDisableVoiceActivation(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_DISABLE_VOICEACTIVATION]));
        m_xmlSettings.SetEventMeEnableVoiceActivation(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_ME_ENABLE_VOICEACTIVATION]));
        m_xmlSettings.SetEventMeDisableVoiceActivation(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_ME_DISABLE_VOICEACTIVATION]));
        m_xmlSettings.SetEventEnableMuteAll(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_ENABLE_MUTE_ALL]));
        m_xmlSettings.SetEventDisableMuteAll(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_DISABLE_MUTE_ALL]));
        m_xmlSettings.SetEventIntercept(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_INTERCEPT]));
        m_xmlSettings.SetEventInterceptEnd(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_INTERCEPT_END]));
        m_xmlSettings.SetEventUserTyping(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_USER_TYPING]));
        m_xmlSettings.SetEventTransmitQueueHead(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_TRANSMITQUEUE_HEAD]));
        m_xmlSettings.SetEventTransmitQueueStop(STR_UTF8(eventspage.m_SoundFiles[SOUNDEVENT_TRANSMITQUEUE_STOP]));
        m_xmlSettings.SetClientSoundsVsVoice(eventspage.m_nClientSoundsVsVoice);
        m_xmlSettings.SetSoundPlaybackMode(eventspage.m_nPlaybackMode);
        m_xmlSettings.SetSoundEventPlayOnEnable(eventspage.m_bPlayOnEnable);
        m_xmlSettings.SetSoundEventsTTDevice(eventspage.m_bTTDevice);

        ///////////////////////////////////////
        // write settings for Text to speech
        ///////////////////////////////////////
        m_xmlSettings.SetEventTTSEvents(ttspage.m_uTTSEvents);
        m_xmlSettings.SetTTSOutputMode(ttspage.m_nOutputMode);
        m_xmlSettings.SetTTSPrismBackend(ttspage.m_uPrismBackend);
        m_xmlSettings.SetTTSToast(ttspage.m_bToast);
        m_xmlSettings.SetTTSInterrupt(ttspage.m_bInterrupt != FALSE);
        if (!ttspage.m_bToast)
            RemoveToastNotificationIcon();
        EnableSpeech(ttspage.m_uTTSEvents != 0);

        ///////////////////////////////////////
        // write settings for shortcuts
        ///////////////////////////////////////
        m_xmlSettings.SetHotKeyVoiceAct(shortcutspage.m_hkVoiceAct);
        m_xmlSettings.SetHotKeyVolumePlus(shortcutspage.m_hkVolumePlus);
        m_xmlSettings.SetHotKeyVolumeMinus(shortcutspage.m_hkVolumeMinus);
        m_xmlSettings.SetHotKeyMuteAll(shortcutspage.m_hkMuteAll);
        m_xmlSettings.SetHotKeyVoiceGainPlus(shortcutspage.m_hkGainPlus);
        m_xmlSettings.SetHotKeyVoiceGainMinus(shortcutspage.m_hkGainMinus);
        m_xmlSettings.SetHotKeyMinRestore(shortcutspage.m_hkMinRestore);
        m_xmlSettings.SetHotKeyReinitSoundDevs(shortcutspage.m_hkReinitSound);
        m_xmlSettings.SetMenuShortcuts(GetMenuShortcutOverrides(m_defaultAccels, shortcutspage.m_accels));
        m_accels = shortcutspage.m_accels;
        UpdateAccelerators();

        UpdateHotKeys();

        ////////////////////////////////////
        // write settings video capture 
        ////////////////////////////////////
        m_xmlSettings.SetVideoCaptureDevice(STR_UTF8(videopage.m_szVidDevID));
        m_xmlSettings.SetVideoCaptureFormat(videopage.m_nCapFormatIndex);
        m_xmlSettings.SetVideoCodecBitrate(videopage.m_nVidCodecBitrate);
        m_xmlSettings.SetVideoCaptureFormat(videopage.m_capformat);

        /////////////////////////////////////////
        //   write settings for Advanced
        //////////////////////////////////////////

        m_xmlSettings.SaveFile();
    }
    m_bPreferencesOpen = FALSE;
    UpdateWindowTitle();
}

void CTeamTalkDlg::OnFileExit()
{
    if (ConfirmExit())
        Exit();
}

void CTeamTalkDlg::OnUpdateMeChangenick(CCmdUI *pCmdUI)
{
    pCmdUI->Enable( (TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnMeChangenick()
{
    CString szChNick = LoadText(IDS_CHANGENN, _T("Change nickname")), szNewNick = LoadText(IDS_NEWNN, _T("New nickname"));
    TRANSLATE_ITEM(IDS_CHANGENICKNAME, szChNick);
    TRANSLATE_ITEM(IDS_NEWNICKNAME, szNewNick);

    // change nickname specified for the current server
    if (m_host.szNickname.size())
    {
        szNewNick = LoadText(IDS_NEWNNSERVER, _T("New nickname for current server (leave empty to use default nickname)"));
        CInputDlg dlg(szChNick, szNewNick, STR_UTF8(m_host.szNickname.c_str()), this);
        if (dlg.DoModal() == IDOK)
        {
            CString szNick = dlg.GetInputString();
            HostEntry oldhost = m_host;
            m_host.szNickname = STR_UTF8(szNick.GetBuffer());
            if (szNick.IsEmpty())
                szNick = STR_UTF8(m_xmlSettings.GetNickname().c_str());
            TT_DoChangeNickname(ttInst, szNick);

            // update the stored entries of the current server
            for (int i = 0; i < m_xmlSettings.GetHostManagerEntryCount(); i++)
            {
                HostEntry entry;
                if (m_xmlSettings.GetHostManagerEntry(i, entry) &&
                    entry.szAddress == oldhost.szAddress && entry.nTcpPort == oldhost.nTcpPort &&
                    entry.nUdpPort == oldhost.nUdpPort && entry.szUsername == oldhost.szUsername &&
                    entry.szNickname == oldhost.szNickname)
                {
                    entry.szNickname = m_host.szNickname;
                    m_xmlSettings.RemoveHostManagerEntry(entry.szEntryName);
                    m_xmlSettings.AddHostManagerEntry(entry);
                    break;
                }
            }
            for (int i = 0; i < m_xmlSettings.GetLatestHostEntryCount(); i++)
            {
                HostEntry entry;
                if (m_xmlSettings.GetLatestHostEntry(i, entry) &&
                    entry.szAddress == oldhost.szAddress && entry.nTcpPort == oldhost.nTcpPort &&
                    entry.nUdpPort == oldhost.nUdpPort && entry.szUsername == oldhost.szUsername &&
                    entry.szNickname == oldhost.szNickname)
                {
                    m_xmlSettings.RemoveLatestHostEntry(entry);
                    m_xmlSettings.AddLatestHostEntry(m_host);
                    break;
                }
            }
        }
        return;
    }

    CInputDlg dlg(szChNick, szNewNick, STR_UTF8( m_xmlSettings.GetNickname().c_str() ), this);
    if(dlg.DoModal() == IDOK)
    {
        TT_DoChangeNickname(ttInst, dlg.GetInputString());
        VERIFY(m_xmlSettings.SetNickname(STR_UTF8( dlg.GetInputString().GetBuffer() )));
    }
}

void CTeamTalkDlg::OnUpdateMeChangestatus(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnMeChangestatus()
{
    // like Qt: while logged in the status message is stored for the
    // current server. Empty (or same as general) message means use
    // the general status message.
    bool bServerStatusMsg = (TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != 0;
    CChangeStatusDlg dlg;
    dlg.m_nStatusMode = m_nStatusMode;
    if (bServerStatusMsg)
        dlg.m_szAwayMessage = m_host.szStatusMsg.size() ? CString(STR_UTF8(m_host.szStatusMsg.c_str())) : m_szAwayMessage;
    else
        dlg.m_szAwayMessage = m_szAwayMessage;
    dlg.m_bStreamingStatus = m_xmlSettings.GetStreamingStatusMessage();
    if(dlg.DoModal() == IDOK)
    {
        m_nStatusMode = dlg.m_nStatusMode;
        m_xmlSettings.SetStreamingStatusMessage(dlg.m_bStreamingStatus);
        if (bServerStatusMsg)
        {
            HostEntry oldhost = m_host;
            if (dlg.m_szAwayMessage == m_szAwayMessage)
                m_host.szStatusMsg.clear();
            else
                m_host.szStatusMsg = STR_UTF8(dlg.m_szAwayMessage);
            // update the stored entries of the current server
            for (int i = 0; i < m_xmlSettings.GetHostManagerEntryCount(); i++)
            {
                HostEntry entry;
                if (m_xmlSettings.GetHostManagerEntry(i, entry) &&
                    entry.szAddress == oldhost.szAddress && entry.nTcpPort == oldhost.nTcpPort &&
                    entry.nUdpPort == oldhost.nUdpPort && entry.szUsername == oldhost.szUsername &&
                    entry.szStatusMsg == oldhost.szStatusMsg)
                {
                    entry.szStatusMsg = m_host.szStatusMsg;
                    m_xmlSettings.UpdateHostManagerEntry(entry.szEntryName, entry);
                    break;
                }
            }
            for (int i = 0; i < m_xmlSettings.GetLatestHostEntryCount(); i++)
            {
                HostEntry entry;
                if (m_xmlSettings.GetLatestHostEntry(i, entry) &&
                    entry.szAddress == oldhost.szAddress && entry.nTcpPort == oldhost.nTcpPort &&
                    entry.nUdpPort == oldhost.nUdpPort && entry.szUsername == oldhost.szUsername &&
                    entry.szStatusMsg == oldhost.szStatusMsg)
                {
                    m_xmlSettings.RemoveLatestHostEntry(entry);
                    m_xmlSettings.AddLatestHostEntry(m_host);
                    break;
                }
            }
        }
        else
        {
            m_szAwayMessage = dlg.m_szAwayMessage;
            m_xmlSettings.SetStatusMessage(STR_UTF8(m_szAwayMessage));
        }
        TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
    }
}

void CTeamTalkDlg::OnUpdateMeTogglequestionmode(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != CLIENT_CLOSED);
    pCmdUI->SetCheck((m_nStatusMode & STATUSMODE_MASK) == STATUSMODE_QUESTION ? BST_CHECKED : BST_UNCHECKED);
}

void CTeamTalkDlg::OnMeTogglequestionmode()
{
    if ((TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) == CLIENT_CLOSED)
        return;

    BOOL bQuestion = (m_nStatusMode & STATUSMODE_MASK) != STATUSMODE_QUESTION;
    m_nStatusMode &= ~STATUSMODE_MASK;
    m_nStatusMode |= bQuestion ? STATUSMODE_QUESTION : STATUSMODE_AVAILABLE;
    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());

    if (m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS)
    {
        AddTextToSpeechMessage(bQuestion ? LoadText(IDS_QUESTIONMODEENABLED, _T("Question mode enabled")) :
                               LoadText(IDS_QUESTIONMODEDISABLED, _T("Question mode disabled")));
    }
}

void CTeamTalkDlg::OnMeEnablehotkey()
{
    m_szHotKey.Empty();
    if(m_bHotKey)
    {
        TT_HotKey_Unregister(ttInst, HOTKEY_PUSHTOTALK_ID);
        VERIFY(m_xmlSettings.SetPushToTalk(false));
    }
    else
    {
        HotKey hotkey;
        m_xmlSettings.GetPushToTalkKey(hotkey);
        if( hotkey.size())
        {
            TT_HotKey_Register(ttInst, HOTKEY_PUSHTOTALK_ID, &hotkey[0], INT32(hotkey.size()));
        }
        else
        {
            if( AfxMessageBox(    LoadText(IDS_NOCOMBINAISONKEYPTT, _T("No push-to-talk key combination is currently configured.\r\nWould you like to configure it now?")), MB_YESNO) == IDYES)
            {
                CKeyCompDlg dlg;
                dlg.DoModal();
                hotkey = dlg.m_Hotkey;

                if(dlg.m_Hotkey.size() )
                {
                    VERIFY(m_xmlSettings.SetPushToTalkKey(dlg.m_Hotkey));
                    TT_HotKey_Register(ttInst, HOTKEY_PUSHTOTALK_ID, &dlg.m_Hotkey[0], INT32(dlg.m_Hotkey.size()));
                    m_xmlSettings.SetPushToTalkKey(dlg.m_Hotkey);
                }
            }
        }

        VERIFY(m_xmlSettings.SetPushToTalk(true));
        m_szHotKey = CKeyCompDlg::GetHotkeyString(hotkey);
    }
    m_bHotKey = m_xmlSettings.GetPushToTalk();

    if (m_xmlSettings.GetEventTTSEvents() & TTS_TOGGLE_VOICETRANSMISSION)
    {
        AddTextToSpeechMessage(m_bHotKey ? LoadText(IDS_PTTENABLED, _T("Push-To-Talk enabled")) :
                               LoadText(IDS_PTTDISABLED, _T("Push-To-Talk disabled")));
    }
}

void CTeamTalkDlg::OnUpdateMeEnablehotkey(CCmdUI *pCmdUI)
{
    pCmdUI->SetCheck(m_bHotKey);
}

void CTeamTalkDlg::OnUpdateMeEnablevoiceactivation(CCmdUI *pCmdUI)
{
    pCmdUI->SetCheck((TT_GetFlags(ttInst) & CLIENT_SNDINPUT_VOICEACTIVATED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnMeEnablevoiceactivation()
{
    BOOL bCurState = (TT_GetFlags(ttInst) & CLIENT_SNDINPUT_VOICEACTIVATED);
    EnableVoiceActivation(!bCurState, SOUNDEVENT_ME_ENABLE_VOICEACTIVATION,
                          SOUNDEVENT_ME_DISABLE_VOICEACTIVATION);
    if (m_xmlSettings.GetEventTTSEvents() & TTS_TOGGLE_VOICETRANSMISSION)
    {
        AddTextToSpeechMessage(!bCurState ? LoadText(IDS_VOICEACTENABLED, _T("Voice activation enabled")) :
                               LoadText(IDS_VOICEACTDISABLED, _T("Voice activation disabled")));
    }
    m_xmlSettings.SetVoiceActivated((TT_GetFlags(ttInst) & CLIENT_SNDINPUT_VOICEACTIVATED) != CLIENT_CLOSED);
    m_wndTree.SetUserTalking(TT_GetMyUserID(ttInst), IsMyselfTalking());
}

void CTeamTalkDlg::OnUpdateUsersViewinfo(CCmdUI *pCmdUI)
{
    if(m_wndTree.GetSelectedUser()>0)
        pCmdUI->Enable(TRUE);
    else
        pCmdUI->Enable(FALSE);
}

void CTeamTalkDlg::OnUsersViewinfo()
{
    int nUserID = m_wndTree.GetSelectedUser();
    User user = {};
    if( m_wndTree.GetUser(nUserID, user) )
    {
        CUserInfoDlg dlg;
        dlg.m_nUserID = user.nUserID;
        dlg.m_szNick = GetDisplayName(user);

        TT_GetUser(ttInst, nUserID, &user);

        dlg.m_szUsername = user.szUsername;
        dlg.m_szUserType = (user.uUserType & USERTYPE_ADMIN)? LoadText(IDS_ADMIN, _T("Admin")): LoadText(IDS_DEFAULT, _T("Default"));
        if(TT_GetMyUserRights(ttInst) & USERRIGHT_BAN_USERS)
            dlg.m_szIPAddr = user.szIPAddress;
        dlg.m_szClientName = user.szClientName;
        dlg.m_szVersion = GetVersion(user);

        dlg.DoModal();
    }
}

void CTeamTalkDlg::OnUpdateUsersMessages(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0? TRUE : FALSE);
}

void CTeamTalkDlg::OnUsersMessages()
{
    int nUserID = m_wndTree.GetSelectedUser();
    OnUsersMessages(nUserID);
}

void CTeamTalkDlg::OnUsersMessages(int nUserID)
{
    User user = { 0 };
    if(m_wndTree.GetUser(nUserID, user))
    {
        CMessageDlg* pMsgDlg = GetUsersMessageSession(user.nUserID, TRUE);
        User myself;
        if(pMsgDlg && m_wndTree.GetUser(TT_GetMyUserID(ttInst), myself))
        {
            pMsgDlg->ShowWindow(SW_SHOW);
            ::PostMessage(pMsgDlg->m_hWnd, WM_SETFOCUS, 0, 0);
        }
    }
}

void CTeamTalkDlg::OnUpdateUsersMuteVoice(CCmdUI *pCmdUI)
{
    int nUserID = m_wndTree.GetSelectedUser();
    User user;
    if( TT_GetUser(ttInst, nUserID, &user) )
    {
        pCmdUI->Enable(TRUE);
        pCmdUI->SetCheck(user.uUserState & USERSTATE_MUTE_VOICE);
    }
    else
    {
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnUsersMuteVoice()
{
    int nUserID = m_wndTree.GetSelectedUser();
    User user;
    if( TT_GetUser(ttInst, nUserID, &user) )
    {
        TT_SetUserMute(ttInst, nUserID, STREAMTYPE_VOICE,
                       !(user.uUserState & USERSTATE_MUTE_VOICE));
        TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, nUserID);
    }
    if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_VOICE) {
        CString szMsg;
        if(!(user.uUserState & USERSTATE_MUTE_VOICE)) {
            szMsg.Format(LoadText(IDS_MVUD, _T("Voice for %s disabled")), GetDisplayName(user));
        } else {
            szMsg.Format(LoadText(IDS_MVUE, _T("Voice for %s enabled")), GetDisplayName(user));
        }
        AddTextToSpeechMessage(szMsg);
    }
}

void CTeamTalkDlg::OnUpdateUsersMuteMediafile(CCmdUI *pCmdUI)
{
    int nUserID = m_wndTree.GetSelectedUser();
    User user;
    if( TT_GetUser(ttInst, nUserID, &user) )
    {
        pCmdUI->Enable(TRUE);
        pCmdUI->SetCheck(user.uUserState & USERSTATE_MUTE_MEDIAFILE);
    }
    else
    {
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnUsersMuteMediafile()
{
    int nUserID = m_wndTree.GetSelectedUser();
    User user;
    if(TT_GetUser(ttInst, nUserID, &user))
    {
        TT_SetUserMute(ttInst, nUserID, STREAMTYPE_MEDIAFILE_AUDIO,
                       !(user.uUserState & USERSTATE_MUTE_MEDIAFILE));
        TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, nUserID);
    }
    if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_MEDIAFILE) {
        CString szMsg;
        if(!(user.uUserState & USERSTATE_MUTE_MEDIAFILE)) {
            szMsg.Format(LoadText(IDS_MMFUD, _T("Media files for %s disabled")), GetDisplayName(user));
        } else {
            szMsg.Format(LoadText(IDS_MMFUE, _T("Media files for %s enabled")), GetDisplayName(user));
        }
        AddTextToSpeechMessage(szMsg);
    }
}

void CTeamTalkDlg::OnUpdateUsersVolume(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0);
}

void CTeamTalkDlg::OnUsersVolume()
{
    int nUserID = m_wndTree.GetSelectedUser();
    User user;
    if(TT_GetUser(ttInst, nUserID, &user) )
    {
        CUserVolumeDlg dlg(user,this);
        dlg.DoModal();
    }
}

void CTeamTalkDlg::OnUpdateUsersKickchannel(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0? TRUE : FALSE);
}

BOOL CTeamTalkDlg::ConfirmKickSelf(int nUserID, BOOL bBan)
{
    if (nUserID <= 0 || nUserID != TT_GetMyUserID(ttInst))
        return TRUE;

    CString szMsg = bBan ? LoadText(IDS_KICKBANSELFCONFIRM, _T("Are you sure you want to kick and ban yourself?")) :
                           LoadText(IDS_KICKSELFCONFIRM, _T("Are you sure you want to kick yourself?"));
    return MessageBox(szMsg, APPNAME, MB_YESNO | MB_ICONQUESTION) == IDYES;
}

void CTeamTalkDlg::KickUser(int nUserID, int nChannelID)
{
    if (ConfirmKickSelf(nUserID, FALSE))
        TT_DoKickUser(ttInst, nUserID, nChannelID);
}

void CTeamTalkDlg::KickBanUser(const User& user, int nChannelID)
{
    if (!ConfirmKickSelf(user.nUserID, TRUE))
        return;

    CBanTypeDlg dlg;
    if (dlg.DoModal() != IDOK)
        return;

    UINT uBanTypes = dlg.m_uBanTypes;
    if (nChannelID > 0)
        uBanTypes |= BANTYPE_CHANNEL;

    User tmp = {};
    if (user.nUserID > 0 && TT_GetUser(ttInst, user.nUserID, &tmp))
    {
        // ban first since the user will otherwise have disappeared
        TT_DoBanUserEx(ttInst, user.nUserID, uBanTypes);
        TT_DoKickUser(ttInst, user.nUserID, nChannelID);
    }
    else // ban offline user
    {
        BannedUser ban = {};
        TT_GetChannelPath(ttInst, nChannelID, ban.szChannelPath);
        COPYTTSTR(ban.szUsername, user.szUsername);
        COPYTTSTR(ban.szIPAddress, user.szIPAddress);
        COPYTTSTR(ban.szNickname, user.szNickname);
        ban.uBanTypes = uBanTypes;

        // IPv4/IPv6 subnet ban, e.g. 192.168.0.0/24
        ServerProperties prop = {};
        if ((uBanTypes & BANTYPE_IPADDR) && TT_GetServerProperties(ttInst, &prop) &&
            VersionSameOrLater(prop.szServerProtocolVersion, _T("5.13")))
        {
            CInputDlg dlg(LoadText(IDS_BANTYPEDLGIPADDR, _T("Ban IP-address")),
                          LoadText(IDS_BANIPADDRSUBNET, _T("IP-address or subnet, e.g. 192.168.0.0/16")),
                          user.szIPAddress, this);
            if (dlg.DoModal() != IDOK)
                return;
            dlg.m_szInput.Trim();
            if (dlg.m_szInput.GetLength())
                COPYTTSTR(ban.szIPAddress, dlg.m_szInput);
        }
        TT_DoBan(ttInst, &ban);
    }
}

void CTeamTalkDlg::OnUsersKickFromChannel()
{
    std::vector<User> users = m_wndTree.GetSelectedUsers();
    for(auto i=users.begin();i!=users.end();++i)
    {
        KickUser(i->nUserID, i->nChannelID);
    }
}

void CTeamTalkDlg::OnUpdateKickKickandbanfromchannel(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0 ? TRUE : FALSE);
}

void CTeamTalkDlg::OnKickKickandbanfromchannel()
{
    User user = {};
    if (TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
        KickBanUser(user, m_wndTree.GetSelectedChannel(true));
}

void CTeamTalkDlg::OnUpdateUsersKickfromserver(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0? TRUE : FALSE);
}

void CTeamTalkDlg::OnUsersKickfromserver()
{
    std::vector<User> users = m_wndTree.GetSelectedUsers();
    for(auto i=users.begin();i!=users.end();++i)
    {
        KickUser(i->nUserID, 0);
    }
}

void CTeamTalkDlg::OnUpdateUsersKickandban(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0);
}

void CTeamTalkDlg::OnUsersKickandban()
{
    User user = {};
    if (TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
        KickBanUser(user, 0);
}

void CTeamTalkDlg::OnUpdateUsersOp(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0? TRUE : FALSE);
}

void CTeamTalkDlg::OnUsersOp()
{
    std::vector<User> users = m_wndTree.GetSelectedUsers();

    for(auto i=users.begin();i!=users.end();++i)
    {
        BOOL bNewState = !TT_IsChannelOperator(ttInst, i->nUserID, i->nChannelID);
        if(TT_GetMyUserRights(ttInst) & USERRIGHT_OPERATOR_ENABLE)
        {
            TT_DoChannelOp(ttInst, i->nUserID, i->nChannelID, bNewState);
        }
        else
        {
            CString szTitle = LoadText(IDS_OPPSW, _T("Operator password"));
            TRANSLATE_ITEM(IDC_STATIC_OPPASSWD, szTitle);
            CLoginInfoDlg dlg(szTitle, LoadText(IDS_ENTERPSW, _T("Enter password")), _T(""), _T(""), true, this);
            if(dlg.DoModal() == IDOK)
                TT_DoChannelOpEx(ttInst, i->nUserID, i->nChannelID, dlg.m_szPassword, bNewState);
        }
    }
}


void CTeamTalkDlg::OnUpdateUsersMuteVoiceall(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_SNDOUTPUT_READY) != CLIENT_CLOSED);
    pCmdUI->SetCheck((TT_GetFlags(ttInst) & CLIENT_SNDOUTPUT_MUTE) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnUsersMuteVoiceall()
{
    TT_SetSoundOutputMute(ttInst, !(TT_GetFlags(ttInst) & CLIENT_SNDOUTPUT_MUTE));
    if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_VOICE) {
        if((TT_GetFlags(ttInst) & CLIENT_SNDOUTPUT_MUTE) != CLIENT_CLOSED == 1) {
            AddTextToSpeechMessage(LoadText(IDS_MVD, _T("Master volume disabled")));
            PlaySoundEvent(SOUNDEVENT_ENABLE_MUTE_ALL);
        } else {
            AddTextToSpeechMessage(LoadText(IDS_MVE, _T("Master volume enabled")));
            PlaySoundEvent(SOUNDEVENT_DISABLE_MUTE_ALL);
        }
    }
}

void CTeamTalkDlg::UpdateAccelerators()
{
    if (m_hAccel)
        ::DestroyAcceleratorTable(m_hAccel);
    m_hAccel = CreateAccelTable(m_accels);
    m_tabChat.m_hAccel = m_hAccel;
    m_tabFiles.m_hAccel = m_hAccel;
    m_tabMedia.m_hAccel = m_hAccel;
    if (GetMenu())
        UpdateMenuShortcutText(*GetMenu(), m_accels);
}

void CTeamTalkDlg::OnInitMenuPopup(CMenu* pPopupMenu, UINT nIndex, BOOL bSysMenu)
{
    // menu text may have been changed (e.g. translated), so show current shortcuts
    if (!bSysMenu)
        UpdateMenuShortcutText(*pPopupMenu, m_accels);
    if (!bSysMenu && pPopupMenu->GetMenuItemCount() > 0)
    {
        UINT nFirstID = pPopupMenu->GetMenuItemID(0);
        if (nFirstID == ID_SOUNDCONFIG_INPUTDEVS ||
            (nFirstID >= ID_SOUNDCONFIG_INPUTDEV_FIRST && nFirstID <= ID_SOUNDCONFIG_INPUTDEV_LAST))
            FillSoundDevicesMenu(pPopupMenu, TRUE);
        else if (nFirstID == ID_SOUNDCONFIG_OUTPUTDEVS ||
            (nFirstID >= ID_SOUNDCONFIG_OUTPUTDEV_FIRST && nFirstID <= ID_SOUNDCONFIG_OUTPUTDEV_LAST))
            FillSoundDevicesMenu(pPopupMenu, FALSE);
    }

    CDialogExx::OnInitMenuPopup(pPopupMenu, nIndex, bSysMenu);
}

static void SetMenuItemText(CMenu& menu, UINT nPos, const CString& szText)
{
    MENUITEMINFO mii = {};
    mii.cbSize = sizeof(mii);
    mii.fMask = MIIM_STRING;
    mii.dwTypeData = const_cast<LPTSTR>(LPCTSTR(szText));
    menu.SetMenuItemInfo(nPos, &mii, TRUE);
}

void CTeamTalkDlg::FillSoundDevicesMenu(CMenu* pMenu, BOOL bInput)
{
    while (pMenu->GetMenuItemCount() > 0)
        pMenu->DeleteMenu(0, MF_BYPOSITION);

    // devices are only listed for the sound system currently in use
    SoundSystem nSoundSystem = m_SoundDeviceOut.nSoundSystem;
    if (nSoundSystem == SOUNDSYSTEM_NONE)
        nSoundSystem = m_SoundDeviceIn.nSoundSystem;

    INT32 nCount = 0;
    TT_GetSoundDevices(NULL, &nCount);
    m_menuSoundDevices.resize(nCount);
    if (nCount)
        TT_GetSoundDevices(&m_menuSoundDevices[0], &nCount);
    m_menuSoundDevices.resize(nCount);

    UINT nFirstID = bInput ? ID_SOUNDCONFIG_INPUTDEV_FIRST : ID_SOUNDCONFIG_OUTPUTDEV_FIRST;
    UINT nLastID = bInput ? ID_SOUNDCONFIG_INPUTDEV_LAST : ID_SOUNDCONFIG_OUTPUTDEV_LAST;
    int nCurrentID = bInput ? m_SoundDeviceIn.nDeviceID : m_SoundDeviceOut.nDeviceID;
    for (size_t i = 0; i < m_menuSoundDevices.size() && nFirstID + i <= nLastID; ++i)
    {
        const SoundDevice& dev = m_menuSoundDevices[i];
        if (dev.nSoundSystem != SOUNDSYSTEM_NONE && dev.nSoundSystem != nSoundSystem)
            continue;
        if ((bInput ? dev.nMaxInputChannels : dev.nMaxOutputChannels) <= 0)
            continue;

        CString szName = dev.szDeviceName;
        if (dev.nSoundSystem == SOUNDSYSTEM_NONE)
            szName = LoadText(IDS_NOSOUNDDEVICE, _T("No Sound Device"));
        UINT uFlags = MF_STRING | (dev.nDeviceID == nCurrentID ? MF_CHECKED : MF_UNCHECKED);
        pMenu->AppendMenu(uFlags, nFirstID + UINT(i), szName);
    }
}

void CTeamTalkDlg::OnSoundConfigInputDevice(UINT nID)
{
    size_t i = nID - ID_SOUNDCONFIG_INPUTDEV_FIRST;
    if (i >= m_menuSoundDevices.size())
        return;

    m_xmlSettings.SetSoundInputDevice(m_menuSoundDevices[i].nDeviceID);
    m_xmlSettings.SetSoundInputDevice(STR_UTF8(m_menuSoundDevices[i].szDeviceID));
    InitSound();
    UpdateAudioConfig();
}

void CTeamTalkDlg::OnSoundConfigOutputDevice(UINT nID)
{
    size_t i = nID - ID_SOUNDCONFIG_OUTPUTDEV_FIRST;
    if (i >= m_menuSoundDevices.size())
        return;

    m_xmlSettings.SetSoundOutputDevice(m_menuSoundDevices[i].nDeviceID);
    m_xmlSettings.SetSoundOutputDevice(STR_UTF8(m_menuSoundDevices[i].szDeviceID));
    InitSound();
    UpdateAudioConfig();
}

void CTeamTalkDlg::OnSoundConfigRefresh()
{
    InitSound();
    UpdateAudioConfig();
}

void CTeamTalkDlg::OnSoundConfigAudioEffect(UINT nID)
{
    switch (nID)
    {
    case ID_SOUNDCONFIG_ECHOCANCEL :
        m_xmlSettings.SetEchoCancel(!m_xmlSettings.GetEchoCancel(DEFAULT_ECHO_ENABLE));
        break;
    case ID_SOUNDCONFIG_AGC :
        m_xmlSettings.SetAGC(!m_xmlSettings.GetAGC(DEFAULT_AGC_ENABLE));
        break;
    case ID_SOUNDCONFIG_DENOISE :
        m_xmlSettings.SetDenoise(!m_xmlSettings.GetDenoise(DEFAULT_DENOISE_ENABLE));
        break;
    }
    // same as when changed in Preferences
    InitSound();
    UpdateAudioConfig();
}

void CTeamTalkDlg::OnUpdateSoundConfigAudioEffect(CCmdUI *pCmdUI)
{
    switch (pCmdUI->m_nID)
    {
    case ID_SOUNDCONFIG_ECHOCANCEL :
        pCmdUI->SetCheck(m_xmlSettings.GetEchoCancel(DEFAULT_ECHO_ENABLE));
        break;
    case ID_SOUNDCONFIG_AGC :
        pCmdUI->SetCheck(m_xmlSettings.GetAGC(DEFAULT_AGC_ENABLE));
        break;
    case ID_SOUNDCONFIG_DENOISE :
        pCmdUI->SetCheck(m_xmlSettings.GetDenoise(DEFAULT_DENOISE_ENABLE));
        break;
    }
}

void CTeamTalkDlg::OnUpdateUsersPositionusers(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_CONNECTED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnUsersPositionusers()
{
    if((TT_GetFlags(ttInst) & CLIENT_SNDINOUTPUT_DUPLEX))
    {
        MessageBox(LoadText(IDS_DUPLEXNOTSUPPORTPOS, _T("Positioning users is not supported in sound duplex mode")),
        LoadText(IDS_POSUSERS, _T("Position Users")), MB_OK);
        return;
    }

    SoundDevice dev;
    if(GetSoundOutputDevice(m_xmlSettings, &dev) == UNDEFINED || dev.nSoundSystem != SOUNDSYSTEM_DSOUND)
    {
        MessageBox(LoadText(IDS_POSONLYDS, _T("Positioning users is only support with DirectSound")),
        LoadText(IDS_POSUSERS, _T("Position Users")), MB_OK);
        return;
    }

    CPositionUsersDlg dlg(m_wndTree.GetUsers(TT_GetMyChannelID(ttInst)), this);
    dlg.m_bPositionUsers = m_xmlSettings.GetAutoPositioning();
    if(dlg.DoModal())
    {
        m_xmlSettings.SetAutoPositioning(dlg.m_bPositionUsers);
        TT_Enable3DSoundPositioning(ttInst, dlg.m_bPositionUsers);
    }
}

void CTeamTalkDlg::OnUpdateAdvancedIncvolumevoice(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
        pCmdUI->Enable(user.nVolumeVoice<SOUND_VOLUME_MAX);
    else
        pCmdUI->Enable(FALSE);
}

void CTeamTalkDlg::OnAdvancedIncvolumevoice()
{
    auto users = m_wndTree.GetSelectedUsers();
    for(auto i=users.begin();i!=users.end();++i)
    {
        User user;
        if(TT_GetUser(ttInst, i->nUserID, &user))
        {
            int v = RefVolumeToPercent(user.nVolumeVoice);
            TT_SetUserVolume(ttInst, i->nUserID, STREAMTYPE_VOICE, RefVolume(v + 1));
            TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, i->nUserID);
            
            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_VOICE)
            {
                CString szText;
                szText.Format(LoadText(IDS_INCVOLUMEVOICEUSER, _T("Voice volume for %s increased to %d")), GetDisplayName(user), int(v + 1));
                AddTextToSpeechMessage(szText);
            }
        }
    }
}

void CTeamTalkDlg::OnUpdateAdvancedLowervolumevoice(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
        pCmdUI->Enable(user.nVolumeVoice>SOUND_VOLUME_MIN);
    else
        pCmdUI->Enable(FALSE);
}

void CTeamTalkDlg::OnAdvancedLowervolumevoice()
{
    auto users = m_wndTree.GetSelectedUsers();
    for(auto i=users.begin();i!=users.end();++i)
    {
        User user;
        if(TT_GetUser(ttInst, i->nUserID, &user))
        {
            int v = RefVolumeToPercent(user.nVolumeVoice);
            TT_SetUserVolume(ttInst, i->nUserID, STREAMTYPE_VOICE, RefVolume(v - 1));
            TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, i->nUserID);

            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_VOICE)
            {
                CString szText;
                szText.Format(LoadText(IDS_DECVOLUMEVOICEUSER, _T("Voice volume for %s decreased to %d")), GetDisplayName(user), int(v - 1));
                AddTextToSpeechMessage(szText);
            }
        }
    }
}

void CTeamTalkDlg::OnUpdateAdvancedIncvolumemediafile(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
        pCmdUI->Enable(user.nVolumeMediaFile<SOUND_VOLUME_MAX);
    else
        pCmdUI->Enable(FALSE);
}

void CTeamTalkDlg::OnAdvancedIncvolumemediafile()
{
    auto users = m_wndTree.GetSelectedUsers();
    for(auto i=users.begin();i!=users.end();++i)
    {
        User user;
        if(TT_GetUser(ttInst, i->nUserID, &user))
        {
            int v = RefVolumeToPercent(user.nVolumeMediaFile);
            TT_SetUserVolume(ttInst, i->nUserID, STREAMTYPE_MEDIAFILE_AUDIO, RefVolume(v + 1));
            TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, i->nUserID);

            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_MEDIAFILE)
            {
                CString szText;
                szText.Format(LoadText(IDS_INCVOLUMEMFUSER, _T("Media files volume for %s increased to %d")), GetDisplayName(user), int(v + 1));
                AddTextToSpeechMessage(szText);
            }
        }
    }
}

void CTeamTalkDlg::OnUpdateAdvancedLowervolumemediafile(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
        pCmdUI->Enable(user.nVolumeMediaFile>SOUND_VOLUME_MIN);
    else
        pCmdUI->Enable(FALSE);
}

void CTeamTalkDlg::OnAdvancedLowervolumemediafile()
{
    auto users = m_wndTree.GetSelectedUsers();
    for(auto i=users.begin();i!=users.end();++i)
    {
        User user;
        if(TT_GetUser(ttInst, i->nUserID, &user))
        {
            int v = RefVolumeToPercent(user.nVolumeMediaFile);
            TT_SetUserVolume(ttInst, i->nUserID, STREAMTYPE_MEDIAFILE_AUDIO, RefVolume(v - 1));
            TT_PumpMessage(ttInst, CLIENTEVENT_USER_STATECHANGE, i->nUserID);

            if (m_xmlSettings.GetEventTTSEvents() & TTS_SUBSCRIPTIONS_MEDIAFILE)
            {
                CString szText;
                szText.Format(LoadText(IDS_DECVOLUMEMFUSER, _T("Media files volume for %s decreased to %d")), GetDisplayName(user), int(v - 1));
                AddTextToSpeechMessage(szText);
            }
        }
    }
}

void CTeamTalkDlg::OnUpdateChannelsCreatechannel(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnChannelsCreatechannel()
{
    CChannelDlg dlg(CChannelDlg::CREATE_CHANNEL);
    ServerProperties prop = {};
    TT_GetServerProperties(ttInst, &prop);
    dlg.m_nMaxUsers = prop.nMaxUsers;
    dlg.m_bEnableAGC = DEFAULT_CHANNEL_AUDIOCONFIG_ENABLE;
    dlg.m_nGainLevel = DEFAULT_CHANNEL_AUDIOCONFIG_LEVEL / 1000;
    if(dlg.DoModal() == IDOK)
    {
        int nParentID = TT_GetMyChannelID(ttInst);
        BOOL bEnableChan = (TT_GetMyUserRights(ttInst) & USERRIGHT_MODIFY_CHANNELS) != USERRIGHT_NONE;
        if(bEnableChan && m_wndTree.GetSelectedChannel())
            nParentID = m_wndTree.GetSelectedChannel();
        else if(nParentID<=0)
            nParentID = TT_GetRootChannelID(ttInst);

        Channel chan = {};
        chan.nParentID = nParentID;
        COPYTTSTR(chan.szName, dlg.m_szChannelname);
        COPYTTSTR(chan.szPassword, dlg.m_szChannelPassword);
        COPYTTSTR(chan.szTopic, dlg.m_szChannelTopic);
        COPYTTSTR(chan.szOpPassword, dlg.m_szOpPasswd);
        chan.nMaxUsers = dlg.m_nMaxUsers;
        chan.nDiskQuota = dlg.m_nDiskQuota * 1024;
        if(dlg.m_bSingleTxChannel)
            chan.uChannelType |= CHANNEL_SOLO_TRANSMIT;
        if(dlg.m_bStaticChannel)
            chan.uChannelType |= CHANNEL_PERMANENT;
        if(dlg.m_bClassRoom)
            chan.uChannelType |= CHANNEL_CLASSROOM;
        if(dlg.m_bOpRecvOnly)
            chan.uChannelType |= CHANNEL_OPERATOR_RECVONLY;
        if(dlg.m_bNoVoiceAct)
            chan.uChannelType |= CHANNEL_NO_VOICEACTIVATION;
        if(dlg.m_bNoRecord)
            chan.uChannelType |= CHANNEL_NO_RECORDING;
        if (dlg.m_bHiddenChannel)
            chan.uChannelType |= CHANNEL_HIDDEN;
        chan.nTransmitUsersQueueDelayMSec = dlg.m_nTransmitQueueDelay;
        chan.nTimeOutTimerVoiceMSec = INT32(dlg.m_dVoiceTimeOut * 1000 + .5);
        chan.nTimeOutTimerMediaFileMSec = INT32(dlg.m_dMediaFileTimeOut * 1000 + .5);

        chan.audiocodec = dlg.m_codec;
        chan.audiocfg.bEnableAGC = dlg.m_bEnableAGC;
        if(dlg.m_bEnableAGC)
            chan.audiocfg.nGainLevel = dlg.m_nGainLevel*1000;
        //store the channel in case the user's connection is dropped
        TTCHAR szParentPath[TT_STRLEN] = _T("");
        TT_GetChannelPath(ttInst, nParentID, szParentPath);
        CString szPath = szParentPath + dlg.m_szChannelname;
        m_host.szChannel = STR_UTF8(szPath);
        m_host.szChPasswd = STR_UTF8(dlg.m_szChannelPassword);

        chan.transmitUsers[0][TT_CLASSROOM_USERID_INDEX] = TT_CLASSROOM_FREEFORALL;
        chan.transmitUsers[0][TT_CLASSROOM_STREAMTYPE_INDEX] = STREAMTYPE_CLASSROOM_ALL;

        if (!dlg.m_bJoinChannel)
            TT_DoMakeChannel(ttInst, &chan);
        else
        {
            m_nLastJoinChannelID = 0;
            int nCmdID = TT_DoJoinChannel(ttInst, &chan);
            m_commands[nCmdID] = CMD_COMPLETE_JOIN;
        }
    }
}

void CTeamTalkDlg::OnUpdateChannelsUpdatechannel(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedChannel()>0);
}

void CTeamTalkDlg::OnChannelsUpdatechannel()
{
    Channel chan = {};
    if(!TT_GetChannel(ttInst, m_wndTree.GetSelectedChannel(), &chan))
        return;

    CChannelDlg dlg(CChannelDlg::UPDATE_CHANNEL);
    dlg.m_szChannelname = chan.szName;
    dlg.m_szChannelPassword = chan.szPassword;
    dlg.m_szChannelTopic = chan.szTopic;
    dlg.m_szOpPasswd = chan.szOpPassword;
    dlg.m_nDiskQuota = chan.nDiskQuota / 1024;
    dlg.m_nMaxUsers = chan.nMaxUsers;
    dlg.m_bSingleTxChannel = (chan.uChannelType & CHANNEL_SOLO_TRANSMIT) != CHANNEL_DEFAULT;
    dlg.m_bStaticChannel = (chan.uChannelType & CHANNEL_PERMANENT) != CHANNEL_DEFAULT;
    dlg.m_bClassRoom = (chan.uChannelType & CHANNEL_CLASSROOM) != CHANNEL_DEFAULT;
    dlg.m_bOpRecvOnly = (chan.uChannelType & CHANNEL_OPERATOR_RECVONLY) != CHANNEL_DEFAULT;
    dlg.m_bNoVoiceAct = (chan.uChannelType & CHANNEL_NO_VOICEACTIVATION) != CHANNEL_DEFAULT;
    dlg.m_bNoRecord = (chan.uChannelType & CHANNEL_NO_RECORDING) != CHANNEL_DEFAULT;
    dlg.m_bHiddenChannel = (chan.uChannelType & CHANNEL_HIDDEN) != CHANNEL_DEFAULT;
    dlg.m_nTransmitQueueDelay = chan.nTransmitUsersQueueDelayMSec;
    dlg.m_dVoiceTimeOut = chan.nTimeOutTimerVoiceMSec / 1000.;
    dlg.m_dMediaFileTimeOut = chan.nTimeOutTimerMediaFileMSec / 1000.;

    dlg.m_codec = chan.audiocodec;
    dlg.m_bEnableAGC = chan.audiocfg.bEnableAGC;
    dlg.m_nGainLevel = chan.audiocfg.nGainLevel / 1000;
    if(dlg.DoModal() == IDOK)
    {
        COPYTTSTR(chan.szName, dlg.m_szChannelname);
        COPYTTSTR(chan.szPassword, dlg.m_szChannelPassword);
        COPYTTSTR(chan.szTopic, dlg.m_szChannelTopic);
        COPYTTSTR(chan.szOpPassword, dlg.m_szOpPasswd);
        chan.nDiskQuota = dlg.m_nDiskQuota * 1024;
        chan.nMaxUsers = dlg.m_nMaxUsers;
        if(dlg.m_bSingleTxChannel)
            chan.uChannelType |= CHANNEL_SOLO_TRANSMIT;
        else
            chan.uChannelType &= ~CHANNEL_SOLO_TRANSMIT;
        if(dlg.m_bStaticChannel)
            chan.uChannelType |= CHANNEL_PERMANENT;
        else
            chan.uChannelType &= ~CHANNEL_PERMANENT;
        if(dlg.m_bClassRoom)
            chan.uChannelType |= CHANNEL_CLASSROOM;
        else
            chan.uChannelType &= ~CHANNEL_CLASSROOM;
        if(dlg.m_bOpRecvOnly)
            chan.uChannelType |= CHANNEL_OPERATOR_RECVONLY;
        else
            chan.uChannelType &= ~CHANNEL_OPERATOR_RECVONLY;
        if(dlg.m_bNoVoiceAct)
            chan.uChannelType |= CHANNEL_NO_VOICEACTIVATION;
        else
            chan.uChannelType &= ~CHANNEL_NO_VOICEACTIVATION;
        if(dlg.m_bNoRecord)
            chan.uChannelType |= CHANNEL_NO_RECORDING;
        else
            chan.uChannelType &= ~CHANNEL_NO_RECORDING;
        if (dlg.m_bHiddenChannel)
            chan.uChannelType |= CHANNEL_HIDDEN;
        else
            chan.uChannelType &= ~CHANNEL_HIDDEN;
        chan.nTransmitUsersQueueDelayMSec = dlg.m_nTransmitQueueDelay;
        chan.nTimeOutTimerVoiceMSec = INT32(dlg.m_dVoiceTimeOut * 1000 + .5);
        chan.nTimeOutTimerMediaFileMSec = INT32(dlg.m_dMediaFileTimeOut * 1000 + .5);

        chan.audiocodec = dlg.m_codec;
        
        chan.audiocfg.bEnableAGC = dlg.m_bEnableAGC;
        chan.audiocfg.nGainLevel = dlg.m_nGainLevel * 1000;

        TT_DoUpdateChannel(ttInst, &chan);
    }
}

void CTeamTalkDlg::OnUpdateChannelsDeletechannel(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedChannel()>0);
}

void CTeamTalkDlg::OnChannelsDeletechannel()
{
    int channelid = m_wndTree.GetSelectedChannel();
    TTCHAR path[TT_STRLEN] = {};
    TT_GetChannelPath(ttInst, channelid, path);
    CString s;
    s.Format(LoadText(IDS_SUREDELETECHAN, _T("Are you sure you want to delete channel %s")), path);
    if(MessageBox(s, LoadText(IDS_CHANDELETETITLE, _T("Delete Channel")), MB_YESNO) == IDYES)
        TT_DoRemoveChannel(ttInst, channelid);
}


void CTeamTalkDlg::OnUpdateChannelsJoinchannel(CCmdUI *pCmdUI)
{
    if(m_wndTree.GetSelectedChannel()>0 && m_wndTree.GetSelectedChannel() != TT_GetMyChannelID(ttInst))
        pCmdUI->Enable(TRUE);
    else
        pCmdUI->Enable(FALSE);
}

void CTeamTalkDlg::OnChannelsJoinchannel()
{
    int nChannelID = m_wndTree.GetSelectedChannel();
    Channel chan;
    if(m_wndTree.GetChannel(nChannelID, chan) && nChannelID != TT_GetMyChannelID(ttInst))
    {
        TTCHAR szChannelPath[TT_STRLEN] = _T("");
        TT_GetChannelPath(ttInst, nChannelID, szChannelPath);
        m_nLastJoinChannelID = nChannelID;
        if(chan.bPassword)
        {
            CLoginInfoDlg dlg(LoadText(IDS_CHANPSW, _T("Channel password")), LoadText(IDS_ENTERPSW, _T("Enter password")),
                              _T(""), m_channelPasswords[nChannelID], true, this);
            if(dlg.DoModal() == IDOK)
            {
                CString password = dlg.m_szPassword;
                m_channelPasswords[nChannelID] = password;

                //store the channel in case the user's connection is dropped
                m_host.szChannel = STR_UTF8(szChannelPath);
                m_host.szChPasswd = STR_UTF8(password);

                
                int nCmdID = TT_DoJoinChannelByID(ttInst, nChannelID, password);
                m_commands[nCmdID] = CMD_COMPLETE_JOIN;
            }
        }
        else
        {
            //store the channel in case the user's connection is dropped
            m_host.szChannel = STR_UTF8(szChannelPath);
            m_host.szChPasswd.clear();

            int nCmdID = TT_DoJoinChannelByID(ttInst, nChannelID, _T(""));
            m_commands[nCmdID] = CMD_COMPLETE_JOIN;
            TRACE(_T("Joining %s\r\n"), szChannelPath);
        }
    }
}

void CTeamTalkDlg::OnUpdateChannelsViewchannelinfo(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedChannel()>0? TRUE : FALSE);
}

void CTeamTalkDlg::OnChannelsViewchannelinfo()
{
    int nChannelID = m_wndTree.GetSelectedChannel();
    Channel chan;
    if(m_wndTree.GetChannel(nChannelID, chan))
    {
        CChannelDlg dlg(CChannelDlg::READONLY_CHANNEL, this);
        dlg.m_szChannelname = chan.szName;
        dlg.m_szChannelTopic = chan.szTopic;
        dlg.m_szChannelPassword = chan.szPassword;
        dlg.m_nDiskQuota = chan.nDiskQuota/1024;
        dlg.m_nMaxUsers = chan.nMaxUsers;
        dlg.m_bStaticChannel = (chan.uChannelType & CHANNEL_PERMANENT)?TRUE:FALSE;
        dlg.m_bSingleTxChannel = (chan.uChannelType & CHANNEL_SOLO_TRANSMIT)?TRUE:FALSE;
        dlg.m_bClassRoom = (chan.uChannelType & CHANNEL_CLASSROOM)?TRUE:FALSE;
        dlg.m_bOpRecvOnly = (chan.uChannelType & CHANNEL_OPERATOR_RECVONLY)?TRUE:FALSE;
        dlg.m_bNoVoiceAct = (chan.uChannelType & CHANNEL_NO_VOICEACTIVATION)?TRUE:FALSE;
        dlg.m_bNoRecord = (chan.uChannelType & CHANNEL_NO_RECORDING)?TRUE:FALSE;
        dlg.m_bHiddenChannel = (chan.uChannelType & CHANNEL_HIDDEN) ? TRUE : FALSE;
        dlg.m_nTransmitQueueDelay = chan.nTransmitUsersQueueDelayMSec;
        dlg.m_dVoiceTimeOut = chan.nTimeOutTimerVoiceMSec / 1000.;
        dlg.m_dMediaFileTimeOut = chan.nTimeOutTimerMediaFileMSec / 1000.;

        dlg.m_codec = chan.audiocodec;
        dlg.m_bEnableAGC = chan.audiocfg.bEnableAGC;
        dlg.m_nGainLevel = chan.audiocfg.nGainLevel / 1000;
        dlg.DoModal();
    }
}

void CTeamTalkDlg::OnUpdateChannelsViewchannelmessages(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(TRUE);
    pCmdUI->SetCheck(m_bTwoPanes);
}

// percent-encode a query value (UTF-8, everything but unreserved characters)
static CString EncodeUrlQueryValue(const CString& szValue)
{
    std::string utf8 = STR_UTF8(szValue);
    CString szResult;
    for (unsigned char c : utf8)
    {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
            szResult += TCHAR(c);
        else
            szResult.AppendFormat(_T("%%%02X"), c);
    }
    return szResult;
}

void CTeamTalkDlg::OnUpdateSortItem(CCmdUI *pCmdUI)
{
    // "Sort By" items in files list's context menu
    pCmdUI->Enable(TRUE);
}

void CTeamTalkDlg::OnUpdateChannelsGeneratettUrl(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_CONNECTED) != 0);
}

void CTeamTalkDlg::OnChannelsGeneratettUrl()
{
    if ((TT_GetFlags(ttInst) & CLIENT_CONNECTED) == 0)
        return;

    CString szTitle = LoadText(IDS_SHARECHANNEL, _T("Share channel"));
    CString szLink;
    szLink.Format(_T("%s%s?tcpport=%d&udpport=%d&encrypted=%d"), TTURL,
                  STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort,
                  m_host.nUdpPort, int(m_host.bEncrypted));

    CLoginInfoDlg userDlg(szTitle, LoadText(IDS_SHARECHANNELUSERNAME, _T("Specify user account (leave empty for none)")),
                          STR_UTF8(m_host.szUsername.c_str()), STR_UTF8(m_host.szPassword.c_str()), false, this);
    if (userDlg.DoModal() != IDOK)
        return;
    CString szUsername = userDlg.m_szUsername;
    if (szUsername.GetLength())
    {
        szLink += _T("&username=") + EncodeUrlQueryValue(szUsername);
        if (userDlg.m_szPassword.GetLength())
            szLink += _T("&password=") + EncodeUrlQueryValue(userDlg.m_szPassword);
    }

    int nChannelID = m_wndTree.GetSelectedChannel(true);
    Channel chan = {};
    TTCHAR szChanPath[TT_STRLEN] = _T("");
    if (nChannelID > 0 && TT_GetChannel(ttInst, nChannelID, &chan) &&
        TT_GetChannelPath(ttInst, nChannelID, szChanPath))
    {
        szLink += _T("&channel=") + EncodeUrlQueryValue(szChanPath);
        CString szChPasswd;
        auto ite = m_channelPasswords.find(nChannelID);
        if (ite != m_channelPasswords.end())
            szChPasswd = ite->second;
        if (chan.bPassword)
        {
            CLoginInfoDlg chpasswdDlg(szTitle, LoadText(IDS_SHARECHANNELCHANPASSWD, _T("Type password of channel")),
                                      _T(""), szChPasswd, true, this);
            if (chpasswdDlg.DoModal() != IDOK)
                return;
            szChPasswd = chpasswdDlg.m_szPassword;
        }
        if (szChPasswd.GetLength())
            szLink += _T("&chanpasswd=") + EncodeUrlQueryValue(szChPasswd);
    }

    if (OpenClipboard())
    {
        EmptyClipboard();
        HGLOBAL hglbCopy = GlobalAlloc(GMEM_MOVEABLE, (szLink.GetLength() + 1) * sizeof(TCHAR));
        if (hglbCopy)
        {
            LPVOID szStr = GlobalLock(hglbCopy);
            memcpy(szStr, szLink.GetBuffer(), (szLink.GetLength() + 1) * sizeof(TCHAR));
            GlobalUnlock(hglbCopy);
#if defined(UNICODE) || defined(_UNICODE)
            SetClipboardData(CF_UNICODETEXT, hglbCopy);
#else
            SetClipboardData(CF_TEXT, hglbCopy);
#endif
        }
        CloseClipboard();

        CString szMsg = LoadText(IDS_LINKCOPIEDTOCLIPBOARD, _T("Link copied to clipboard"));
        AddStatusText(szMsg);
        AddTextToSpeechMessage(szMsg);
    }
}

void CTeamTalkDlg::OnChannelsViewchannelmessages()
{
    if(m_bTwoPanes)//now cut in half
    {
        //hide right side windows
        m_wndTabCtrl.ShowWindow(SW_HIDE);

        CRect rectTree, rectMain;
        m_wndTree.GetWindowRect(rectTree);
        GetWindowRect(rectMain);

        int nLeft = rectTree.left - rectMain.left;
        int nNewWidth = rectTree.Width()+( 2 * nLeft);    //tree ctrl determines the new width

        m_bTwoPanes = !m_bTwoPanes;

        m_bIgnoreResize = TRUE;
        MoveWindow(rectMain.left, rectMain.top, nNewWidth, rectMain.Height());

        m_bIgnoreResize = FALSE;
    }
    else
    {
        //now show the right side with tab-ctrl
        CRect rectTree, rectMemo, rectMain;
        m_wndTree.GetWindowRect(rectTree);
        m_wndTabCtrl.GetWindowRect(rectMemo);
        GetWindowRect(rectMain);

        int nLeft = rectTree.left - rectMain.left;
        int nNewWidth = (rectMemo.right + nLeft) - rectMain.left;    //tabctrl determines the new width

        m_bTwoPanes = !m_bTwoPanes;

        m_bIgnoreResize = TRUE;
        MoveWindow(rectMain.left, rectMain.top, nNewWidth, rectMain.Height());

        m_bIgnoreResize = FALSE;
        m_wndTabCtrl.ShowWindow(SW_SHOW);

        //remove MsgIcon (if set)
        if(TT_GetMyChannelID(ttInst)>0)
            m_wndTree.SetChannelMessage(TT_GetMyChannelID(ttInst), FALSE);
    }

    PostMessage(WM_SIZE);
}

void CTeamTalkDlg::OnHelpAbout()
{
    CAboutBox dlg;
    dlg.m_szCompiled = LoadText(IDS_COMPILEDON, _T("Compiled on ")) + FormatCompileDateTime(_T(__DATE__), _T(__TIME__)) + _T(".\r\n");
#if defined(UNICODE)
    dlg.m_szCompiled += LoadText(IDS_UNICODEENABLED, _T("Unicode -> UTF-8 conversion enabled.\r\n"));
#else
    dlg.m_szCompiled += LoadText(IDS_LOCALECHARS, _T("Uses local character set.\r\n"));
#endif
    if(sizeof(void*) == 8)
        dlg.m_szCompiled += LoadText(IDS_TTDLLVER, _T("TeamTalk 64-bit DLL version: ")) + CString(TT_GetVersion());
    else
        dlg.m_szCompiled += LoadText(IDS_TTDLLVERS, _T("TeamTalk 32-bit DLL version: ")) + CString(TT_GetVersion());
    dlg.DoModal();
}

void CTeamTalkDlg::OnHelpWebsite()
{
    HINSTANCE i = ShellExecute(this->m_hWnd,_T("open"),WEBSITE,_T(""),_T(""),SW_SHOW);
}

void CTeamTalkDlg::OnHelpManual()
{
    HINSTANCE i = ShellExecute(this->m_hWnd,_T("open"),MANUALFILE,_T(""),NULL,SW_SHOW);
}

void CTeamTalkDlg::OnTimer(UINT_PTR nIDEvent)
{
    CDialogExx::OnTimer(nIDEvent);
    switch(nIDEvent)
    {
    case TIMER_ONESECOND_ID :
        {
            ClientStatistics stats = {};
            if( (TT_GetFlags(ttInst) & CLIENT_CONNECTED) &&
                 TT_GetClientStatistics(ttInst, &stats))
            {
                float rx, tx;
                rx = (stats.nUdpBytesRecv-m_nLastRecvBytes)/1024.0f;
                tx = (stats.nUdpBytesSent-m_nLastSentBytes)/1024.0f;
                m_nLastRecvBytes = stats.nUdpBytesRecv;
                m_nLastSentBytes = stats.nUdpBytesSent;

                //display RX/TX as default in the statusbar
                if(!m_nStatusTimerID)
                {
                    CString szHotKey;
                    if(m_bHotKey && !m_szHotKey.IsEmpty())
                    {
                        CString szFmt;
                        szFmt.LoadString(IDS_PUSHTOTALK);
                        TRANSLATE_ITEM(IDS_PUSHTOTALK, szFmt);
                        szHotKey.Format(szFmt, m_szHotKey);
                    }

                    m_szStatusBar = FormatRxTx(rx, tx, stats.nUdpPingTimeMs, szHotKey);
                }
            }

            //check inactivity
            int nUserID = TT_GetMyUserID(ttInst);
            User user;
            DWORD dwDelay = m_xmlSettings.GetInactivityDelay() * 1000;
            if(m_wndTree.GetUser(nUserID, user) && dwDelay > 0)
            {
                if((::GetTickCount() - GetLastInput()) >= dwDelay)
                {
                    if ((user.nStatusMode & STATUSMODE_MASK) == STATUSMODE_AVAILABLE)
                    {
                        m_nStatusMode |= STATUSMODE_AWAY;
                        m_bIdledOut = TRUE;
                        TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
                        if(m_xmlSettings.GetDisableVadOnIdle() && m_xmlSettings.GetVoiceActivated())
                            EnableVoiceActivation(FALSE);
                    }
                }
                else if (m_bIdledOut)
                {
                    m_nStatusMode &= ~STATUSMODE_AWAY;
                    m_bIdledOut = FALSE;
                    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
                    if(m_xmlSettings.GetDisableVadOnIdle() && m_xmlSettings.GetVoiceActivated())
                        EnableVoiceActivation(TRUE);
                }
            }
            break;
        }
    case TIMER_VOICELEVEL_ID :
        //VU-Meter update
        m_wndVUProgress.SetPos(TT_GetSoundInputLevel(ttInst));
        break;
    case TIMER_CONNECT_TIMEOUT_ID :
        if(TT_GetFlags(ttInst) & CLIENT_CONNECTED)
        {
            CString szHost;
            KillTimer(TIMER_CONNECT_TIMEOUT_ID);
            Disconnect();

            CString szErr;
            szErr.Format(LoadText(IDS_FAILEDTOCONNECTLP, _T("Failed to connect to %s port %d sound port %d.\r\nCheck that your host settings are correct.")), 
                STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort, 
                m_host.nUdpPort);
            AfxMessageBox(szErr, MB_OK | MB_ICONSTOP);
        }
        break;
    case TIMER_STATUSMSG_ID :
        {
            static int interval = 0;

            if(m_qStatusMsgs.empty())
                interval++;

            if(m_qStatusMsgs.empty() && (interval % 6) == 0)//last message will remain for 6 * timer delay
            {
                KillTimer(TIMER_STATUSMSG_ID);
                m_nStatusTimerID = 0;
                interval = 0;
            }
            else if(m_qStatusMsgs.size())
            {
                m_szStatusBar = m_qStatusMsgs.front();
                m_qStatusMsgs.pop();
            }
            break;
        }
    case TIMER_RECONNECT_ID :
        if(TT_GetFlags(ttInst) & CLIENT_CONNECTED)
        {
            KillTimer(TIMER_RECONNECT_ID);
            m_nReconnectTimerID = 0;
            break;
        }
        if((TT_GetFlags(ttInst) & CLIENT_CONNECTION) == CLIENT_CLOSED)
        {
            if (m_xmlSettings.GetEventTTSEvents() & TTS_SERVER_CONNECTIVITY)
            {
                CString szReconnect;
                szReconnect.Format(LoadText(IDS_TTSRECONNECTING, _T("Trying to reconnect to %s port %d")),
                                   STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort);
                AddTextToSpeechMessage(szReconnect);
            }
            Connect( STR_UTF8( m_host.szAddress.c_str() ), m_host.nTcpPort, 
                    m_host.nUdpPort, m_host.bEncrypted);
        }
        break;
    case TIMER_DESKTOPSHARE_ID:
        if((TT_GetFlags(ttInst) & CLIENT_TX_DESKTOP) == CLIENT_CLOSED)
        {
            //only update desktop if there's users in the channel
            //(save bandwidth)
            Channel my_channel = {};
            TT_GetChannel(ttInst, TT_GetMyChannelID(ttInst), &my_channel);
            int user_cnt = 0;
            if(TT_GetChannelUsers(ttInst, TT_GetMyChannelID(ttInst),
                NULL, &user_cnt) && (user_cnt > 1))
            {
                if(SendDesktopWindow())
                    m_bSendDesktopOnCompletion = FALSE;
            }
        }
        else
            m_bSendDesktopOnCompletion = TRUE;
        break;
    case TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID :
        ASSERT(m_httpUpdate.get());
        if(!m_httpUpdate.get())
        {
            KillTimer(TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID);
            break;
        }
        if(m_httpUpdate->SendReady())
            m_httpUpdate->Send(_T("<") _T( TT_XML_ROOTNAME ) _T("/>"));
        else if(m_httpUpdate->ResponseReady())
        {
            CString szResponse = m_httpUpdate->GetResponse();
            // stop before showing message boxes so response isn't processed twice
            KillTimer(TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID);
            KillTimer(TIMER_HTTPREQUEST_APPUPDATE_TIMEOUT_ID);
            m_httpUpdate.reset();
            string xml = STR_UTF8(szResponse, szResponse.GetLength()*4);
            teamtalk::XMLDocument xmlDoc(TT_XML_ROOTNAME, TEAMTALK_XML_VERSION);
            BOOL bManualCheck = m_bManualUpdateCheck;
            m_bManualUpdateCheck = FALSE;
            bool bUpdateFound = false;
            if(xmlDoc.Parse(xml))
            {
                CString updname = STR_UTF8(xmlDoc.GetValue(false, "teamtalk/update/name", "").c_str());
                if(!updname.IsEmpty() && (m_xmlSettings.GetCheckApplicationUpdates() || bManualCheck))
                {
                    bUpdateFound = true;
                    CString str;
                    str.Format(LoadText(IDS_NEWUPDATEAVAILABLE, _T("New update available: %s")), updname);
                    AddStatusText(str);
                    CString szUrl = STR_UTF8(xmlDoc.GetValue(false, "teamtalk/update/download-url", "").c_str());
                    if (bManualCheck && szUrl.GetLength())
                    {
                        str.Format(LoadText(IDS_NEWVERSIONOPEN, _T("A new version of %s is available: %s. Do you wish to open the download page now?")), APPNAME, updname);
                        if (MessageBox(str, LoadText(IDS_CHECKFORUPDATE, _T("Check for Update")), MB_YESNO | MB_ICONQUESTION) == IDYES)
                            ShellExecute(m_hWnd, _T("open"), szUrl, NULL, NULL, SW_SHOW);
                    }
                }
                CString betaname = STR_UTF8(xmlDoc.GetValue(false, "teamtalk/beta/name", "").c_str());
                if(!betaname.IsEmpty() && m_xmlSettings.GetCheckBetaUpdates())
                {
                    bUpdateFound = true;
                    CString str;
                    str.Format(LoadText(IDS_NEWBETAUPDATEAVAILABLE, _T("New beta version available: %s")), betaname);
                    AddStatusText(str);
                    CString szUrl = STR_UTF8(xmlDoc.GetValue(false, "teamtalk/beta/download-url", "").c_str());
                    if (bManualCheck && szUrl.GetLength())
                    {
                        str.Format(LoadText(IDS_NEWBETAVERSIONOPEN, _T("A new beta version of %s is available: %s. Do you wish to open the download page now?")), APPNAME, betaname);
                        if (MessageBox(str, LoadText(IDS_CHECKFORUPDATE, _T("Check for Update")), MB_YESNO | MB_ICONQUESTION) == IDYES)
                            ShellExecute(m_hWnd, _T("open"), szUrl, NULL, NULL, SW_SHOW);
                    }
                }
                CString szRegisterUrl = STR_UTF8(xmlDoc.GetValue(false, "teamtalk/bearware/register-url", "").c_str());
                if (!szRegisterUrl.IsEmpty())
                    CBearWareLoginDlg::szBearWareRegisterUrl = szRegisterUrl;
            }

            if (bManualCheck && !bUpdateFound)
            {
                CString str;
                str.Format(LoadText(IDS_APPUPTODATE, _T("%s is up to date.")), APPNAME);
                MessageBox(str, LoadText(IDS_CHECKFORUPDATE, _T("Check for Update")), MB_ICONINFORMATION);
            }
        }
        break;
    case TIMER_HTTPREQUEST_APPUPDATE_TIMEOUT_ID :
        KillTimer(TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID);
        KillTimer(TIMER_HTTPREQUEST_APPUPDATE_TIMEOUT_ID);
        m_httpUpdate.reset();
        m_bManualUpdateCheck = FALSE;
        break;
    case TIMER_APPUPDATE_ID :
        RunAppUpdate();
        break;
    case TIMER_HTTPREQUEST_WEBLOGIN_ID :
        if(m_httpWebLogin->SendReady())
            m_httpWebLogin->Send(_T("<") _T(TT_XML_ROOTNAME) _T("/>"));
        else if (m_httpWebLogin->ResponseReady())
        {
            CString szResponse = m_httpWebLogin->GetResponse();
            string xml = STR_UTF8(szResponse, szResponse.GetLength() * 4);
            teamtalk::XMLDocument xmlDoc(TT_XML_ROOTNAME, TEAMTALK_XML_VERSION);
            if(xmlDoc.Parse(xml))
            {
                m_host.szUsername = xmlDoc.GetValue(false, "teamtalk/bearware/username", "");
                m_host.szPassword = "token=" + xmlDoc.GetValue(false, "teamtalk/bearware/servertoken", "");

                KillTimer(TIMER_HTTPREQUEST_WEBLOGIN_ID);
                KillTimer(TIMER_HTTPREQUEST_WEBLOGIN_TIMEOUT_ID);
                m_httpWebLogin.reset();

                Login();
            }
        }
        break;
    case TIMER_HTTPREQUEST_WEBLOGIN_TIMEOUT_ID :
        KillTimer(TIMER_HTTPREQUEST_WEBLOGIN_ID);
        KillTimer(TIMER_HTTPREQUEST_WEBLOGIN_TIMEOUT_ID);
        m_httpWebLogin.reset();
        break;
    }
}

void CTeamTalkDlg::OnNMCustomdrawSliderVolume(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMCUSTOMDRAW pNMCD = reinterpret_cast<LPNMCUSTOMDRAW>(pNMHDR);
    UpdateMasterVolume(m_wndVolSlider.GetPos());
    *pResult = 0;
}

LRESULT CTeamTalkDlg::OnTrayMessage(WPARAM wParam, LPARAM lParam)
{
    if(m_pTray)
        return m_pTray->OnTrayNotification(wParam, lParam);
    return TRUE;
}

void CTeamTalkDlg::OnShowWindow(BOOL bShow, UINT nStatus)
{
    CDialogExx::OnShowWindow(bShow, nStatus);
    if(!m_pTray)
        if(m_xmlSettings.GetStartMinimized())
            PostMessage(WM_SYSCOMMAND, SC_MINIMIZE);
}

void CTeamTalkDlg::OnEndSession(BOOL bEnding)
{
    OnClose();
    CDialogExx::OnEndSession(bEnding);    
}

void CTeamTalkDlg::OnNMCustomdrawSliderVoiceact(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMCUSTOMDRAW pNMCD = reinterpret_cast<LPNMCUSTOMDRAW>(pNMHDR);
    TT_SetVoiceActivationLevel(ttInst, m_wndVoiceSlider.GetPos());
    *pResult = 0;
}

BOOL CTeamTalkDlg::OnCopyData(CWnd* pWnd, COPYDATASTRUCT* pData) 
{
    // if size doesn't match we don't know what this is

    if( pData->cbData == sizeof( MsgCmdLine ) )
    {
        MsgCmdLine msg;
        memcpy( &msg, pData->lpData, sizeof( MsgCmdLine ) );

        // process message
        m_cmdArgs.RemoveAll();
        CString args = msg.szPath;
        int i = 0;
        CString token = args.Tokenize(_T("¤"), i);
        while(!token.IsEmpty())
        {
            m_cmdArgs.AddTail(token);
            token = args.Tokenize(_T("¤"), i);
        }

        ParseArgs();

        return TRUE;
    }

    return CDialogExx::OnCopyData(pWnd, pData);
}

/// load XML file containing host settings (.tt file)
LRESULT CTeamTalkDlg::OnTeamTalkFile(WPARAM wParam, LPARAM lParam)
{
    HostEntry tthost;

    TTFile tt(TT_XML_ROOTNAME);
    if(tt.LoadFile(STR_LOCAL( m_szTTLink )) && 
       VersionSameOrLater(STR_UTF8(tt.GetFileVersion()), _T("5.0")) &&
       !tt.HasErrors() && tt.GetHostEntry(tthost, 0))
    {
        m_host = tthost;

        CString szText, szCaption;
        szText.Format(LoadText(IDS_CLIENTSETTINGS), m_szTTLink, APPTITLE_SHORT);
        szCaption.Format(LoadText(IDS_LOADFILECLIENTSET, _T("Load %s File")), _T(TTFILE_EXT));
        if(tt.HasClientSetup() && MessageBox(szText, szCaption, MB_YESNO) == IDYES)
        {
            //override nickname if set in .tt file and not set in settings
            if(m_host.szNickname.size())
            {
                m_xmlSettings.SetNickname(m_host.szNickname);
            }

            // override only gender if specified
            if(m_host.nGender != GENDER_NONE)
            {
                m_xmlSettings.SetGender(m_host.nGender);
            }

            //override PTT-key if set in .tt file and not set in settings
            teamtalk::HotKey tt_hotkey;
            m_xmlSettings.GetPushToTalkKey(tt_hotkey);
            if(m_host.hotkey.size())
            {
                m_bHotKey = FALSE;
                m_xmlSettings.SetPushToTalkKey(m_host.hotkey);
                OnMeEnablehotkey(); //now enable hotkey
            }

            //voice act
            if(m_host.nVoiceAct>=0)
            {
                EnableVoiceActivation(m_host.nVoiceAct>0);
                m_xmlSettings.SetVoiceActivated(m_host.nVoiceAct>0);
            }

            //video capture
            if(IsValid(m_host.capformat))
            {
                m_xmlSettings.SetVideoCaptureFormat(m_host.capformat);
                TT_CloseVideoCaptureDevice(ttInst);
            }

            //video codec
            if(m_host.vidcodec.nCodec == WEBM_VP8_CODEC)
            {
                m_xmlSettings.SetVideoCodecBitrate(m_host.vidcodec.webm_vp8.nRcTargetBitrate);
                TT_CloseVideoCaptureDevice(ttInst);
            }
        }
        else if (tt.HasClientSetup())
        {
            // client settings incl. nickname were declined
            m_host.szNickname.clear();
        }

        if(TT_GetFlags(ttInst) & CLIENT_CONNECTION)
        {
            if(AfxMessageBox(LoadText(IDS_DISCONNECTCURRENT, _T("Disconnect from current host?")), MB_YESNO) == IDNO)
            {
                m_szTTLink.Empty();
                return TRUE;
            }
            else
                Disconnect();
        }

        if(!Connect(STR_UTF8( m_host.szAddress.c_str() ), m_host.nTcpPort,
                    m_host.nUdpPort, m_host.bEncrypted))
        {
            CString s;
            s.Format(LoadText(IDS_FAILEDTOCONNECTCHECKHOSTVALID, _T("Failed to connect to %s, port %d, sound port %d\r\nPlease check that that host is valid")), STR_UTF8(m_host.szAddress.c_str()), m_host.nTcpPort, m_host.nUdpPort);
            AfxMessageBox(s);
        }

        m_xmlSettings.RemoveLatestHostEntry(m_host);
        m_xmlSettings.AddLatestHostEntry(m_host);
    }
    else if(!VersionSameOrLater(STR_UTF8(tt.GetFileVersion()), _T("5.0")))
    {
        CString szError;
        szError.Format(LoadText(IDS_TTFILEINCOMPATIBLE, _T("The file \"%s\" is incompatible with %s")), m_szTTLink, APPTITLE);
        MessageBox(szError, LoadText(IDS_MSGBOXTTFILELOADERROR, _T("Load File")), MB_ICONERROR);
    }
    else
    {
        CString s;
        s.Format(LoadText(IDS_TTFILENOTVALIDHOST, _T("The file %s\r\ndoes not contain a valid %s host entry.\r\nError message: %s")), m_szTTLink, APPNAME, STR_UTF8(tt.GetError().c_str()));
        AfxMessageBox(s);
    }

    m_szTTLink.Empty();

    return TRUE;
}

LRESULT CTeamTalkDlg::OnTeamTalkLink(WPARAM wParam, LPARAM lParam)
{
    ASSERT(m_szTTLink.GetLength());
    //this is a tt://ipaddress.com
    if(StartsWith(m_szTTLink, TTURL, FALSE))
    {
        if(TT_GetFlags(ttInst) & CLIENT_CONNECTION)
            if(AfxMessageBox(LoadText(IDS_DISCONNECTCURRENT, _T("Disconnect from current host?")), MB_YESNO) == IDNO)
            {
                m_szTTLink.Empty();
                return TRUE;
            }
            else
                Disconnect();

        CString szHostStr = m_szTTLink.Right(m_szTTLink.GetLength() - int(_tcslen(TTURL)));
        HostEntry entry;
        entry.szAddress = STR_UTF8(szHostStr);
        entry.nTcpPort = DEFAULT_TEAMTALK_TCPPORT;
        entry.nUdpPort = DEFAULT_TEAMTALK_UDPPORT;

        int i = szHostStr.FindOneOf(_T("/?"));
        if(i != -1)
        {
            szHostStr = szHostStr.Left(i);
            entry.szAddress = STR_UTF8(szHostStr);
            while(i < m_szTTLink.GetLength() && m_szTTLink[i] != '?')
                i++;
            if(i+1 < m_szTTLink.GetLength() && m_szTTLink[i] == '?')
            {
                CString szParams = m_szTTLink.Mid(i+1, m_szTTLink.GetLength() - i);
                CString szToken;

                i=0;
                while(i<szParams.GetLength())
                {
                    szToken = szParams.Tokenize(_T("&"), i);
                    int j=0;
                    CString szSubToken = szToken.Tokenize(_T("="), j);

                    if(szSubToken.CompareNoCase(_T("tcpport")) == 0)
                        entry.nTcpPort = _ttoi(szToken.Tokenize(_T("="), j));
                    else if(szSubToken.CompareNoCase(_T("udpport")) == 0)
                        entry.nUdpPort = _ttoi(szToken.Tokenize(_T("="), j));
                    else if (szSubToken.CompareNoCase(_T("channel")) == 0)
                    {
                        CString szValue = szToken.Tokenize(_T("="), j);
                        szValue = URLDecode(szValue);
                        entry.szChannel = STR_UTF8(szValue);
                    }
                    else if (szSubToken.CompareNoCase(_T("chanpasswd")) == 0)
                    {
                        CString szValue = szToken.Tokenize(_T("="), j);
                        szValue = URLDecode(szValue);
                        entry.szChPasswd = STR_UTF8(szValue);
                    }
                    else if (szSubToken.CompareNoCase(_T("username")) == 0)
                    {
                        CString szValue = szToken.Tokenize(_T("="), j);
                        szValue = URLDecode(szValue);
                        entry.szUsername = STR_UTF8(szValue);
                    }
                    else if (szSubToken.CompareNoCase(_T("password")) == 0)
                    {
                        CString szValue = szToken.Tokenize(_T("="), j);
                        szValue = URLDecode(szValue);
                        entry.szPassword = STR_UTF8(szValue);
                    }
                    else if(szSubToken.CompareNoCase(_T("encrypted")) == 0)
                    {
                        CString szValue = szToken.Tokenize(_T("="), j);
                        entry.bEncrypted = (szValue.CompareNoCase(_T("true")) == 0 || szValue == _T("1"));
                    }
                }
            }
        }

        m_host = entry;
        m_xmlSettings.RemoveLatestHostEntry(m_host);
        m_xmlSettings.AddLatestHostEntry(m_host);

        Connect(szHostStr, m_host.nTcpPort, m_host.nUdpPort, m_host.bEncrypted);    
    }
    else
    {
        CString szErr; szErr = LoadText(IDS_UNABLETOPARSELINKADDR, _T("Unable to parse link address:\r\n")) + m_szTTLink;
        AfxMessageBox(szErr);
    }

    m_szTTLink.Empty();

    return TRUE;
}

void CTeamTalkDlg::OnDropFiles(HDROP hDropInfo)
{
    //accepting a TT link
    DragQueryFile(hDropInfo, 0, m_szTTLink.GetBufferSetLength(MAX_PATH), MAX_PATH);
    PostMessage(WM_TEAMTALKDLG_TTFILE);

    CDialogExx::OnDropFiles(hDropInfo);
}

void CTeamTalkDlg::OnNMDblclkTreeSession(NMHDR *pNMHDR, LRESULT *pResult)
{
    if( m_wndTree.GetSelectedUser()>0 )
        OnUsersMessages();
    int nChannelID = m_wndTree.GetSelectedChannel();
    if(nChannelID > 0)
    {
        DoubleClickChannelAction action = m_xmlSettings.GetChannelDoubleClickAction();
        if(nChannelID == TT_GetMyChannelID(ttInst))
        {
            if(action & DBCLICK_CHANNEL_LEAVE)
                OnChannelsLeavechannel();
        }
        else if(action & DBCLICK_CHANNEL_JOIN)
            OnChannelsJoinchannel();
    }
    *pResult = 0;
}

void CTeamTalkDlg::OnUpdateMeUsespeechonevents(CCmdUI *pCmdUI)
{
    pCmdUI->SetCheck(g_bSpeech);
}

void CTeamTalkDlg::OnMeUsespeechonevents()
{
    if (g_bSpeech)
    {
        AddTextToSpeechMessage(LoadText(IDS_TTSDISABLED, _T("Text-to-speech disabled")));
        EnableSpeech(FALSE);
    }
    else
    {
        EnableSpeech(TRUE);
        AddTextToSpeechMessage(LoadText(IDS_TTSENABLED, _T("Text-to-speech enabled")));
    }
}

void CTeamTalkDlg::OnUpdateClientSpeakClientStats(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(g_bSpeech);
}

void CTeamTalkDlg::OnClientSpeakClientStats()
{
    // refresh network latency before speaking the statistics
    if (TT_GetFlags(ttInst) & CLIENT_CONNECTED)
    {
        int nCmdID = TT_DoPing(ttInst);
        if (nCmdID > 0)
        {
            m_commands[nCmdID] = CMD_COMPLETE_PING;
            return;
        }
    }
    SpeakClientStats();
}

void CTeamTalkDlg::SpeakClientStats()
{
    // same RX/TX per second as shown in the status bar
    ClientStatistics stats = {};
    TT_GetClientStatistics(ttInst, &stats);
    float rx = (stats.nUdpBytesRecv - m_nLastRecvBytes) / 1024.0f;
    float tx = (stats.nUdpBytesSent - m_nLastSentBytes) / 1024.0f;
    if (!(TT_GetFlags(ttInst) & CLIENT_CONNECTED))
        rx = tx = 0.0f;

    CString szStats = FormatRxTx(rx, tx, stats.nUdpPingTimeMs, _T(""));
    AddTextToSpeechMessage(szStats.Trim());
}

void CTeamTalkDlg::OnUpdateMeHearMyself(CCmdUI *pCmdUI)
{
    User myself = {};
    BOOL bFound = m_wndTree.GetUser(TT_GetMyUserID(ttInst), myself);
    pCmdUI->Enable(TT_GetMyChannelID(ttInst) > 0);
    pCmdUI->SetCheck(bFound && (myself.uLocalSubscriptions & SUBSCRIBE_VOICE));
}

void CTeamTalkDlg::OnMeHearMyself()
{
    User myself;
    if (m_wndTree.GetUser(TT_GetMyUserID(ttInst), myself))
    {
        BOOL bEnable = !(myself.uLocalSubscriptions & SUBSCRIBE_VOICE);
        SubscribeCommon(myself.nUserID, SUBSCRIBE_VOICE, bEnable);
        if (m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS)
        {
            AddTextToSpeechMessage(bEnable ? LoadText(IDS_HEARMYSELFENABLED, _T("Hear myself enabled")) :
                                   LoadText(IDS_HEARMYSELFDISABLED, _T("Hear myself disabled")));
        }
    }
}

void CTeamTalkDlg::OnUpdateMeEnableSoundEvents(CCmdUI *pCmdUI)
{
    pCmdUI->SetCheck(m_xmlSettings.GetSoundEventsEnabled());
}

void CTeamTalkDlg::OnMeEnableSoundEvents()
{
    bool bEnable = !m_xmlSettings.GetSoundEventsEnabled();
    m_xmlSettings.SetSoundEventsEnabled(bEnable);
    if (m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS)
    {
        if (bEnable)
            AddTextToSpeechMessage(LoadText(IDS_SOUNDEVENTSENABLED, _T("Sound events enabled")));
        else
            AddTextToSpeechMessage(LoadText(IDS_SOUNDEVENTSDISABLED, _T("Sound events disabled")));
    }
}

void CTeamTalkDlg::OnHelpRunwizard()
{
    if(TT_GetFlags(ttInst) & CLIENT_CONNECTION)
        AfxMessageBox(LoadText(IDS_DISCOBEFORERUN, _T("Please disconnect before running this wizard")));
    else
        RunWizard();
}

void CTeamTalkDlg::Translate()
{
    //an ugly hack to translate pop-up menu but popup menus doesn't have IDs :(
    ASSERT(GetMenu());
    CMenu& menu = *GetMenu();
    ASSERT(menu.GetMenuItemCount() == 6);

    CString szFile, szMe, szUsers, szChannels, szServer, szHelp,
        szAdvanced, szMute, szKick, szSubscriptions, szUserInfo,
        szChanInfo;

    szFile.LoadString(ID_FILE);
    szMe.LoadString(ID_ME);
    szUsers.LoadString(ID_USERS);
    szChannels.LoadString(ID_CHANNELS);
    szServer.LoadString(ID_SERVER);
    szHelp.LoadString(ID_HELP);

    szUserInfo.LoadString(ID_USERS_USERINFO);
    szAdvanced.LoadString(ID_ADVANCED);
    szMute.LoadString(ID_MUTE);
    szKick.LoadString(ID_KICK);
    szSubscriptions.LoadString(ID_SUBSCRIPTIONS);
    szChanInfo.LoadString(ID_CHANNELS_CHANNELINFO);

    TRANSLATE_ITEM(ID_FILE, szFile);
    TRANSLATE_ITEM(ID_ME, szMe);
    TRANSLATE_ITEM(ID_USERS, szUsers);
    TRANSLATE_ITEM(ID_CHANNELS, szChannels);
    TRANSLATE_ITEM(ID_SERVER, szServer);
    TRANSLATE_ITEM(IDS_IDHELP, szHelp);

    TRANSLATE_ITEM(ID_ADVANCED, szAdvanced);
    TRANSLATE_ITEM(ID_SUBSCRIPTIONS, szSubscriptions);
    TRANSLATE_ITEM(ID_KICK, szKick);
    TRANSLATE_ITEM(ID_MUTE, szMute);
    TRANSLATE_ITEM(ID_USERS_USERINFO, szUserInfo);

    TRANSLATE_ITEM(ID_CHANNELS_CHANNELINFO, szChanInfo);

    menu.ModifyMenu(0, MF_BYPOSITION | MF_STRING, 0, szFile);
    menu.ModifyMenu(1, MF_BYPOSITION | MF_STRING, 0, szMe);
    menu.ModifyMenu(2, MF_BYPOSITION | MF_STRING, 0, szUsers);
    menu.ModifyMenu(3, MF_BYPOSITION | MF_STRING, 0, szChannels);
    menu.ModifyMenu(4, MF_BYPOSITION | MF_STRING, 0, szServer);
    menu.ModifyMenu(5, MF_BYPOSITION | MF_STRING, 0, szHelp);

    ASSERT(menu.GetSubMenu(TEAMTALK_MENU_USERS));
    CMenu* sub = menu.GetSubMenu(TEAMTALK_MENU_USERS);

    sub->ModifyMenu(0, MF_BYPOSITION | MF_STRING, 0, szUserInfo);
    sub->ModifyMenu(5, MF_BYPOSITION | MF_STRING, 0, szMute);
    sub->ModifyMenu(6, MF_BYPOSITION | MF_STRING, 0, szKick);
    sub->ModifyMenu(7, MF_BYPOSITION | MF_STRING, 0, szSubscriptions);
    sub->ModifyMenu(8, MF_BYPOSITION | MF_STRING, 0, szAdvanced);

    sub = menu.GetSubMenu(TEAMTALK_MENU_CHANNELS);
    sub->ModifyMenu(0, MF_BYPOSITION | MF_STRING, 0, szChanInfo);

    // Me -> Notifications
    sub = menu.GetSubMenu(TEAMTALK_MENU_ME);
    for (int i = 0; sub && i < sub->GetMenuItemCount(); ++i)
    {
        CMenu* pNotify = sub->GetSubMenu(i);
        if (pNotify && pNotify->GetMenuState(ID_ME_USESPEECHONEVENTS, MF_BYCOMMAND) != UINT(-1))
        {
            SetMenuItemText(*sub, i, LoadText(IDS_NOTIFICATIONS, _T("&Notifications")));
            break;
        }
    }

    // Client -> Sound Configuration
    sub = menu.GetSubMenu(TEAMTALK_MENU_CLIENT);
    for (int i = 0; sub && i < sub->GetMenuItemCount(); ++i)
    {
        CMenu* pSoundCfg = sub->GetSubMenu(i);
        if (pSoundCfg && pSoundCfg->GetMenuState(ID_SOUNDCONFIG_REFRESH, MF_BYCOMMAND) != UINT(-1))
        {
            SetMenuItemText(*sub, i, LoadText(IDS_SOUNDCONFIGURATION, _T("S&ound Configuration")));
            SetMenuItemText(*pSoundCfg, 0, LoadText(IDS_INPUTDEVICES, _T("&Input Devices")));
            SetMenuItemText(*pSoundCfg, 1, LoadText(IDS_OUTPUTDEVICES, _T("&Output Devices")));
            break;
        }
    }
    // Client -> View
    for (int i = 0; sub && i < sub->GetMenuItemCount(); ++i)
    {
        CMenu* pView = sub->GetSubMenu(i);
        if (pView && pView->GetMenuState(ID_VIEW_VOICELEVELMETER, MF_BYCOMMAND) != UINT(-1))
        {
            SetMenuItemText(*sub, i, LoadText(IDS_VIEWMENU, _T("&View")));
            break;
        }
    }

    //redraw
    DrawMenuBar();

    //Translate tab ctrl
    TCITEM item = { 0 };
    item.mask = TCIF_TEXT;
    m_wndTabCtrl.GetItem(0, &item);
    CString szChat = _T("Chat");
    TRANSLATE_ITEM(IDS_CHAT, szChat);
    item.pszText = szChat.GetBuffer();
    m_wndTabCtrl.SetItem(0, &item);
    m_wndTabCtrl.GetItem(1, &item);
    CString szFiles = _T("Files");
    TRANSLATE_ITEM(IDS_FILES, szFiles);
    item.pszText = szFiles.GetBuffer();
    m_wndTabCtrl.SetItem(1, &item);
    m_wndTabCtrl.GetItem(2, &item);
    CString szMedia = LoadText(IDS_MEDIATAB, _T("Media"));
    item.pszText = szMedia.GetBuffer();
    m_wndTabCtrl.SetItem(2, &item);
    Invalidate();
}

void CTeamTalkDlg::ParseArgs()
{
    m_szTTLink.Empty();
    for(POSITION pos=m_cmdArgs.GetHeadPosition();pos != NULL;)
    {
        CString orgArg = m_cmdArgs.GetNext(pos);
        CString arg = orgArg;
        arg.MakeLower();

        if(arg == _T("voiceact"))
            EnableVoiceActivation(TRUE);
        else if(arg == _T("novoiceact"))
            EnableVoiceActivation(FALSE);
        else if(arg == _T("wizard"))
            continue;
        else if(arg == _T("noconnect"))
            continue;
        else if(m_cmdArgs.Find(_T("fwadd"))>0)
        {
            FirewallInstall();
        }
        else if(m_cmdArgs.Find(_T("fwremove"))>0)
        {
            CString szPath;
            GetModuleFileName(NULL, szPath.GetBufferSetLength(MAX_PATH), MAX_PATH);
            if(TT_Firewall_AppExceptionExists(szPath))
            {
                TT_Firewall_RemoveAppException(szPath);
            }
        }
        else if(m_cmdArgs.Find(_T("tone"))>0)
            TT_DBG_SetSoundInputTone(ttInst, STREAMTYPE_VOICE, 440);
        else if(StartsWith(arg, TTURL, FALSE))
            m_szTTLink = orgArg;
        else if(arg == _T("cfg"))
        {
            if(pos != NULL)
                m_cmdArgs.GetNext(pos); //skip next
        }
        else
            m_szTTLink = orgArg;
    }

    //check whether a TTLink has been passed upon startup
    if(m_szTTLink.GetLength()>0)
    {
        if(StartsWith(m_szTTLink, TTURL, FALSE))
            PostMessage(WM_TEAMTALKDLG_TTLINK);
        else
            PostMessage(WM_TEAMTALKDLG_TTFILE);
    }
}

void CTeamTalkDlg::DefaultUnsubscribe(int nUserID)
{
    ServerProperties srvprop;
    ZERO_STRUCT(srvprop);
    TT_GetServerProperties(ttInst, &srvprop);

    int nSub = m_xmlSettings.GetDefaultSubscriptions();
    Subscriptions nUnsub = 0;
    if((SUBSCRIBE_USER_MSG & nSub) == SUBSCRIBE_NONE)
        nUnsub |= SUBSCRIBE_USER_MSG;
    if((SUBSCRIBE_CHANNEL_MSG & nSub) == SUBSCRIBE_NONE)
        nUnsub |= SUBSCRIBE_CHANNEL_MSG;
    if((SUBSCRIBE_BROADCAST_MSG & nSub) == SUBSCRIBE_NONE)
        nUnsub |= SUBSCRIBE_BROADCAST_MSG;
    if((SUBSCRIBE_VOICE & nSub) == SUBSCRIBE_NONE)
        nUnsub |= SUBSCRIBE_VOICE;
    if((SUBSCRIBE_VIDEOCAPTURE & nSub) == SUBSCRIBE_NONE)
        nUnsub |= SUBSCRIBE_VIDEOCAPTURE;
    if((SUBSCRIBE_DESKTOP & nSub) == SUBSCRIBE_NONE)
        nUnsub |= SUBSCRIBE_DESKTOP;
    if((SUBSCRIBE_MEDIAFILE & nSub) == SUBSCRIBE_NONE)
        nUnsub |= SUBSCRIBE_MEDIAFILE;

    if(nUnsub)
    {
        int nCmdID = TT_DoUnsubscribe(ttInst, nUserID, nUnsub);
        if(nCmdID>0)
            m_commands[nCmdID] = CMD_COMPLETE_UNSUBSCRIBE;
    }
}

void CTeamTalkDlg::RelayAudioStream(int nUserID, StreamType nStreamType, BOOL bEnable)
{
    if (m_nRelayVoiceUserID)
    {
        TT_EnableAudioBlockEvent(ttInst, m_nRelayVoiceUserID, STREAMTYPE_VOICE, FALSE);
        TT_InsertAudioBlock(ttInst, nullptr);
        m_nRelayVoiceUserID = 0;
    }

    if (m_nRelayMediaFileUserID)
    {
        TT_EnableAudioBlockEvent(ttInst, m_nRelayMediaFileUserID, STREAMTYPE_MEDIAFILE_AUDIO, FALSE);
        TT_InsertAudioBlock(ttInst, nullptr);
        m_nRelayMediaFileUserID = 0;
    }

    if (bEnable && nUserID > 0)
    {
        switch (nStreamType)
        {
        case STREAMTYPE_VOICE :
            TT_EnableAudioBlockEvent(ttInst, nUserID, nStreamType, TRUE);
            m_nRelayVoiceUserID = nUserID;
            break;
        case STREAMTYPE_MEDIAFILE_AUDIO :
            TT_EnableAudioBlockEvent(ttInst, nUserID, nStreamType, TRUE);
            m_nRelayMediaFileUserID = nUserID;
            break;
        default :
            break;
        }
    }
}

void CTeamTalkDlg::ToggleRelayAudioStream(StreamType nStreamType)
{
    User user;
    if (!m_wndTree.GetUser(m_wndTree.GetSelectedUser(), user))
        return;

    int nRelayUserID = (nStreamType == STREAMTYPE_VOICE) ? m_nRelayVoiceUserID : m_nRelayMediaFileUserID;
    BOOL bEnable = nRelayUserID != user.nUserID;
    Subscription uIntercept = (nStreamType == STREAMTYPE_VOICE) ? SUBSCRIBE_INTERCEPT_VOICE : SUBSCRIBE_INTERCEPT_MEDIAFILE;
    if (bEnable && user.nChannelID != TT_GetMyChannelID(ttInst) &&
        (user.uLocalSubscriptions & uIntercept) == SUBSCRIBE_NONE)
    {
        CString szCaption, szText;
        if (nStreamType == STREAMTYPE_VOICE)
        {
            szCaption = StripAmpersand(LoadText(ID_ADVANCED_RELAYVOICESTREAM, _T("&Relay Voice Stream")));
            szText = LoadText(IDS_RELAYINTERCEPTVOICE, _T("To relay voice stream from other channel you must enable subscription \"Intercept Voice\".\r\nDo you wish to do this now?"));
        }
        else
        {
            szCaption = StripAmpersand(LoadText(ID_ADVANCED_RELAYMEDIAFILESTREAM, _T("Rela&y Media File Stream")));
            szText = LoadText(IDS_RELAYINTERCEPTMEDIAFILE, _T("To relay media file stream from other channel you must enable subscription \"Intercept Media File\".\r\nDo you wish to do this now?"));
        }
        if (MessageBox(szText, szCaption, MB_YESNO) == IDYES)
            TT_DoSubscribe(ttInst, user.nUserID, uIntercept);
    }

    RelayAudioStream(user.nUserID, nStreamType, bEnable);
}

void CTeamTalkDlg::OnUpdateAdvancedRelayvoicestream(CCmdUI *pCmdUI)
{
    ClientFlags uFlags = TT_GetFlags(ttInst);
    int nUserID = m_wndTree.GetSelectedUser();
    pCmdUI->Enable(nUserID > 0 && (uFlags & (CLIENT_SNDINPUT_VOICEACTIVATED | CLIENT_TX_VOICE)) == CLIENT_CLOSED);
    pCmdUI->SetCheck(nUserID > 0 && nUserID == m_nRelayVoiceUserID ? BST_CHECKED : BST_UNCHECKED);
}

void CTeamTalkDlg::OnAdvancedRelayvoicestream()
{
    ToggleRelayAudioStream(STREAMTYPE_VOICE);
}

void CTeamTalkDlg::OnUpdateAdvancedRelaymediafilestream(CCmdUI *pCmdUI)
{
    ClientFlags uFlags = TT_GetFlags(ttInst);
    int nUserID = m_wndTree.GetSelectedUser();
    pCmdUI->Enable(nUserID > 0 && (uFlags & (CLIENT_SNDINPUT_VOICEACTIVATED | CLIENT_TX_VOICE)) == CLIENT_CLOSED);
    pCmdUI->SetCheck(nUserID > 0 && nUserID == m_nRelayMediaFileUserID ? BST_CHECKED : BST_UNCHECKED);
}

void CTeamTalkDlg::OnAdvancedRelaymediafilestream()
{
    ToggleRelayAudioStream(STREAMTYPE_MEDIAFILE_AUDIO);
}

void CTeamTalkDlg::SubscribeToggle(int nUserID, Subscription sub)
{
    User user;
    if(TT_GetUser(ttInst, nUserID, &user))
    {
        BOOL bEnable = (user.uLocalSubscriptions & sub) == SUBSCRIBE_NONE;
        int nCmdID;
        if(!bEnable)
        {
            nCmdID = TT_DoUnsubscribe(ttInst, nUserID, sub);
            if(nCmdID>0)
                m_commands[nCmdID] = CMD_COMPLETE_UNSUBSCRIBE;
        }
        else
            nCmdID = TT_DoSubscribe(ttInst, nUserID, sub);

        if(nCmdID>0)
            AnnounceSubscriptionChange(user, sub, bEnable);
    }
}

void CTeamTalkDlg::AnnounceSubscriptionChange(const User& user, Subscription sub, BOOL bEnable)
{
    CString szType;
    TTSEvents uTTS = 0;
    ChatHistoryEvents uHistory = 0;
    switch(sub)
    {
    case SUBSCRIBE_USER_MSG :
        szType = LoadText(IDS_SUBNAME_USERMSG, _T("Private messages"));
        uTTS = TTS_SUBSCRIPTIONS_TEXTMSG_PRIVATE;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_PRIVATE;
        break;
    case SUBSCRIBE_CHANNEL_MSG :
        szType = LoadText(IDS_SUBNAME_CHANNELMSG, _T("Channel messages"));
        uTTS = TTS_SUBSCRIPTIONS_TEXTMSG_CHANNEL;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_CHANNEL;
        break;
    case SUBSCRIBE_BROADCAST_MSG :
        szType = LoadText(IDS_SUBNAME_BCASTMSG, _T("Broadcast messages"));
        uTTS = TTS_SUBSCRIPTIONS_TEXTMSG_BROADCAST;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_BROADCAST;
        break;
    case SUBSCRIBE_VOICE :
        szType = LoadText(IDS_SUBNAME_VOICE, _T("Voice"));
        uTTS = TTS_SUBSCRIPTIONS_VOICE;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_VOICE;
        break;
    case SUBSCRIBE_VIDEOCAPTURE :
        szType = LoadText(IDS_SUBNAME_VIDEO, _T("Video"));
        uTTS = TTS_SUBSCRIPTIONS_VIDEO;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_VIDEO;
        break;
    case SUBSCRIBE_DESKTOP :
        szType = LoadText(IDS_SUBNAME_DESKTOP, _T("Desktop"));
        uTTS = TTS_SUBSCRIPTIONS_DESKTOP;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_DESKTOP;
        break;
    case SUBSCRIBE_DESKTOPINPUT :
        szType = LoadText(IDS_SUBNAME_DESKTOPINPUT, _T("Desktop input"));
        uTTS = TTS_SUBSCRIPTIONS_DESKTOPINPUT;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_DESKTOPINPUT;
        break;
    case SUBSCRIBE_MEDIAFILE :
        szType = LoadText(IDS_SUBNAME_MEDIAFILE, _T("Media files"));
        uTTS = TTS_SUBSCRIPTIONS_MEDIAFILE;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_MEDIAFILE;
        break;
    case SUBSCRIBE_INTERCEPT_USER_MSG :
        szType = LoadText(IDS_SUBNAME_INT_USERMSG, _T("Intercept private messages"));
        uTTS = TTS_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_PRIVATE;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_PRIVATE;
        break;
    case SUBSCRIBE_INTERCEPT_CHANNEL_MSG :
        szType = LoadText(IDS_SUBNAME_INT_CHANNELMSG, _T("Intercept channel messages"));
        uTTS = TTS_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_CHANNEL;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_CHANNEL;
        break;
    case SUBSCRIBE_INTERCEPT_VOICE :
        szType = LoadText(IDS_SUBNAME_INT_VOICE, _T("Intercept voice"));
        uTTS = TTS_SUBSCRIPTIONS_INTERCEPT_VOICE;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_VOICE;
        break;
    case SUBSCRIBE_INTERCEPT_VIDEOCAPTURE :
        szType = LoadText(IDS_SUBNAME_INT_VIDEO, _T("Intercept video capture"));
        uTTS = TTS_SUBSCRIPTIONS_INTERCEPT_VIDEO;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_VIDEO;
        break;
    case SUBSCRIBE_INTERCEPT_DESKTOP :
        szType = LoadText(IDS_SUBNAME_INT_DESKTOP, _T("Intercept desktop"));
        uTTS = TTS_SUBSCRIPTIONS_INTERCEPT_DESKTOP;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_DESKTOP;
        break;
    case SUBSCRIBE_INTERCEPT_MEDIAFILE :
        szType = LoadText(IDS_SUBNAME_INT_MEDIAFILE, _T("Intercept media files"));
        uTTS = TTS_SUBSCRIPTIONS_INTERCEPT_MEDIAFILE;
        uHistory = CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_MEDIAFILE;
        break;
    default :
        return;
    }

    CString szMsg;
    if(bEnable)
        szMsg.Format(LoadText(IDS_SUBSCRIPTIONENABLED, _T("Subscription \"%s\" enabled for %s")), szType, GetDisplayName(user));
    else
        szMsg.Format(LoadText(IDS_SUBSCRIPTIONDISABLED, _T("Subscription \"%s\" disabled for %s")), szType, GetDisplayName(user));

    if(m_xmlSettings.GetChatHistoryEvents() & uHistory)
        AddStatusText(szMsg);
    if(m_xmlSettings.GetEventTTSEvents() & uTTS)
        AddTextToSpeechMessage(szMsg);
}

void CTeamTalkDlg::SubscribeCommon(int nUserID, Subscription sub, BOOL bEnable)
{
    int nCmdID;
    if(bEnable)
    {
        nCmdID = TT_DoSubscribe(ttInst, nUserID, sub);
        if(nCmdID>0)
            m_commands[nCmdID] = CMD_COMPLETE_SUBSCRIBE;
    }
    else
    {
        nCmdID = TT_DoUnsubscribe(ttInst, nUserID, sub);
        if(nCmdID>0)
            m_commands[nCmdID] = CMD_COMPLETE_UNSUBSCRIBE;
    }
}

void CTeamTalkDlg::FirewallInstall()
{
    CString szPath;
    GetModuleFileName(NULL, szPath.GetBufferSetLength(MAX_PATH), MAX_PATH);
    if(!TT_Firewall_AppExceptionExists(szPath))
    {
        CString szText;
        szText.Format(LoadText(IDS_ADDTOFWEXCEP, _T("Add %s to Windows Firewall exceptions?")), APPNAME);
        int nAnswer = MessageBox(szText, APPNAME, MB_YESNO);
        if(nAnswer == IDYES && !TT_Firewall_AddAppException(APPNAME, szPath))
            MessageBox(LoadText(IDS_FWFAILEDTOADD, _T("Failed to add application to Windows Firewall exceptions.")));
    }
}

void CTeamTalkDlg::UpdateAudioStorage(BOOL bEnable)
{
    UINT uStorageMode = m_xmlSettings.GetAudioLogStorageMode();
    CString szAudioFolder = STR_UTF8(m_xmlSettings.GetAudioLogStorage());
    AudioFileFormat aff = (AudioFileFormat)m_xmlSettings.GetAudioLogStorageFormat();

    userids_t::const_iterator ite = m_users.begin();
    while(ite != m_users.end())
    {
        if(bEnable && (uStorageMode & AUDIOSTORAGE_SEPARATEFILES))
            TT_SetUserMediaStorageDir(ttInst, *ite, szAudioFolder, NULL, aff);
        else
            TT_SetUserMediaStorageDir(ttInst, *ite, _T(""), NULL, aff);
        ite++;
    }

    //Also include 'self'
    if(bEnable && (uStorageMode & AUDIOSTORAGE_SEPARATEFILES))
        TT_SetUserMediaStorageDir(ttInst, AUDIOSTORAGE_LOCAL_USERID, szAudioFolder, NULL, aff);
    else
        TT_SetUserMediaStorageDir(ttInst, AUDIOSTORAGE_LOCAL_USERID, _T(""), NULL, aff);

    TT_StopRecordingMuxedAudioFile(ttInst);
    if(bEnable && (uStorageMode & AUDIOSTORAGE_SINGLEFILE))
    {
        CString szAudioFile;
        CTime tm = CTime::GetCurrentTime();
        szAudioFile.Format(_T("%s\\%4d%02d%02d-%02d%02d%02d Conference"),
            szAudioFolder, tm.GetYear(), tm.GetMonth(), tm.GetDay(), 
            tm.GetHour(), tm.GetMinute(), tm.GetSecond());
        switch(aff)
        {
        case AFF_WAVE_FORMAT :
            szAudioFile += _T(".wav");
            break;
        case AFF_CHANNELCODEC_FORMAT :
            szAudioFile += _T(".ogg");
            break;
        case AFF_MP3_16KBIT_FORMAT :
        case AFF_MP3_32KBIT_FORMAT :
        case AFF_MP3_64KBIT_FORMAT :
        case AFF_MP3_128KBIT_FORMAT :
        case AFF_MP3_256KBIT_FORMAT :
        case AFF_MP3_320KBIT_FORMAT :
            szAudioFile += _T(".mp3");
            break;
        }

        Channel chan;
        if(TT_GetChannel(ttInst, TT_GetMyChannelID(ttInst), &chan))
        {
            StreamTypes uStreamTypes = m_xmlSettings.GetAudioLogStreamTypes(DEFAULT_MEDIASTORAGE_STREAMTYPES);
            if(!TT_StartRecordingMuxedStreams(ttInst, uStreamTypes, &chan.audiocodec, szAudioFile, aff))
            {
                MessageBox(LoadText(IDS_RECSTARTFAILED, _T("Failed to start recording")), LoadText(IDS_ERR, _T("Error")));
                return;
            }
            else if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_START_RECORD)
                AddStatusText(LoadText(IDS_RECORDINGFILE, _T("Recording to file: ")) + szAudioFile);
        }
    }
}

void CTeamTalkDlg::UpdateMasterVolume(int nVol)
{
    if(m_wndVolSlider.GetPos() != nVol)
        m_wndVolSlider.SetPos(nVol);
    TT_SetSoundOutputVolume(ttInst, RefVolume(nVol));
}

void CTeamTalkDlg::UpdateGainLevel(int nGain)
{
    // m_wndGainSlider windows is disabled in AudioConfig-mode

    if (m_wndGainSlider.GetPos() != nGain)
        m_wndGainSlider.SetPos(nGain);

    AudioPreprocessor preprocessor = InitDefaultAudioPreprocessor(NO_AUDIOPREPROCESSOR);

    TT_GetSoundInputPreprocessEx(ttInst, &preprocessor);

    switch (preprocessor.nPreprocessor)
    {
    case NO_AUDIOPREPROCESSOR:
        preprocessor = InitDefaultAudioPreprocessor(NO_AUDIOPREPROCESSOR);
        TT_SetSoundInputPreprocessEx(ttInst, &preprocessor);
        TT_SetSoundInputGainLevel(ttInst, RefGain(nGain));
        break;
    case TEAMTALK_AUDIOPREPROCESSOR:
        preprocessor.ttpreprocessor.nGainLevel = RefGain(nGain);
        TT_SetSoundInputPreprocessEx(ttInst, &preprocessor);
        break;
    case SPEEXDSP_AUDIOPREPROCESSOR:
        TT_SetSoundInputGainLevel(ttInst, RefGain(nGain));
        break;
    case WEBRTC_AUDIOPREPROCESSOR:
    {
        bool agc = m_xmlSettings.GetAGC(DEFAULT_AGC_ENABLE);
        float percent = m_wndGainSlider.GetPos() / float(m_wndGainSlider.GetRangeMax());
        preprocessor.webrtc.gaincontroller2.bEnable = agc;
        preprocessor.webrtc.gaincontroller2.fixeddigital.fGainDB = float(WEBRTC_GAINCONTROLLER2_FIXEDGAIN_MAX * percent);
        TT_SetSoundInputPreprocessEx(ttInst, &preprocessor);
        TT_SetSoundInputGainLevel(ttInst, agc ? SOUND_GAIN_DEFAULT : RefGain(nGain));
        break;
    }
    }
}

void CTeamTalkDlg::UpdateAudioConfig()
{
    BOOL bDenoise = m_xmlSettings.GetDenoise(DEFAULT_DENOISE_ENABLE);
    BOOL bAGC = m_xmlSettings.GetAGC(DEFAULT_AGC_ENABLE);
    BOOL bEchoCancel = m_xmlSettings.GetEchoCancel(DEFAULT_ECHO_ENABLE);
    int nEchoAlgo = m_xmlSettings.GetEchoCancelAlgorithm();

    BOOL bDuplex = GetSoundDuplexSampleRate(m_SoundDeviceIn, m_SoundDeviceOut) > 0;

    //if in a channel then let AGC settings override local settings
    Channel chan;
    if(m_wndTree.GetChannel(m_wndTree.GetMyChannelID(), chan) && chan.audiocfg.bEnableAGC)
    {
        AudioPreprocessor preprocessor = InitDefaultAudioPreprocessor(WEBRTC_AUDIOPREPROCESSOR);

        preprocessor.webrtc.noisesuppression.bEnable = bDenoise;
        preprocessor.webrtc.echocanceller.bEnable = bEchoCancel && bDuplex && (nEchoAlgo == ECHOCANCEL_WEBRTC_AEC3);

        preprocessor.webrtc.gaincontroller2.bEnable = TRUE;
        float gainlevel = float(chan.audiocfg.nGainLevel) / CHANNEL_AUDIOCONFIG_MAX;
        preprocessor.webrtc.gaincontroller2.fixeddigital.fGainDB = WEBRTC_GAINCONTROLLER2_FIXEDGAIN_MAX * gainlevel;

        //override preset sound gain
        TT_SetSoundInputGainLevel(ttInst, SOUND_GAIN_DEFAULT);
        TT_SetSoundInputPreprocessEx(ttInst, &preprocessor);
    }
    else
    {
        // use local settings
        AudioPreprocessor preprocessor = {};
        if (bEchoCancel && nEchoAlgo == ECHOCANCEL_SPEEXDSP)
        {
            preprocessor = InitDefaultAudioPreprocessor(SPEEXDSP_AUDIOPREPROCESSOR);
            preprocessor.speexdsp.bEnableDenoise = bDenoise;
            preprocessor.speexdsp.bEnableEchoCancellation = bDuplex;
            preprocessor.speexdsp.bEnableAGC = bAGC;
        }
        else if (bDenoise || bAGC || (bEchoCancel && nEchoAlgo == ECHOCANCEL_WEBRTC_AEC3))
        {
            preprocessor = InitDefaultAudioPreprocessor(WEBRTC_AUDIOPREPROCESSOR);
            preprocessor.webrtc.noisesuppression.bEnable = bDenoise;
            preprocessor.webrtc.echocanceller.bEnable = bEchoCancel && bDuplex && (nEchoAlgo == ECHOCANCEL_WEBRTC_AEC3);
            preprocessor.webrtc.gaincontroller2.bEnable = bAGC;
        }
        else
        {
            preprocessor = InitDefaultAudioPreprocessor(TEAMTALK_AUDIOPREPROCESSOR);
        }
        TT_SetSoundInputPreprocessEx(ttInst, &preprocessor);

        UpdateGainLevel(m_wndGainSlider.GetPos());
    }

    m_wndGainSlider.EnableWindow(!chan.audiocfg.bEnableAGC);

    TT_Enable3DSoundPositioning(ttInst, m_xmlSettings.GetAutoPositioning());
}

void CTeamTalkDlg::UpdateChannelLog()
{
    Channel chan;
    ZERO_STRUCT(chan);

    CloseLogFile(m_logChan);

    if(!m_wndTree.GetChannel(TT_GetMyChannelID(ttInst), chan))
        return;

    CString szPath = STR_UTF8(m_xmlSettings.GetChanTextLogStorage());
    if(szPath.GetLength())
    {
        // root channel has no name so use server name instead
        CString szChanName = chan.szName;
        if(chan.nChannelID == TT_GetRootChannelID(ttInst))
        {
            ServerProperties srvprop = {};
            TT_GetServerProperties(ttInst, &srvprop);
            szChanName = srvprop.szServerName;
        }
        if(!OpenLogFile(m_logChan, szPath, szChanName + _T(".clog"), szPath))
        {
            CString szFormat;
            szFormat.Format(LoadText(IDS_FILEOPENFAILED, _T("Failed to open file: %s")), szPath);
            m_tabChat.AddLogMessage(szFormat);
        }
    }
}

HWND CTeamTalkDlg::GetSharedDesktopWindowHWND()
{
    HWND hWnd = NULL;

    switch(m_xmlSettings.GetDesktopShareMode())
    {
    default :
    case DESKTOPSHARE_DESKTOP :
        hWnd = TT_Windows_GetDesktopHWND();
        break;
    case DESKTOPSHARE_ACTIVE_WINDOW :
        hWnd = TT_Windows_GetDesktopActiveHWND();
        break;
    case DESKTOPSHARE_SPECIFIC_WINDOW :
        hWnd = m_hShareWnd;
        break;
    }
    return hWnd;
}

BOOL CTeamTalkDlg::SendDesktopWindow()
{
    HWND hWnd = GetSharedDesktopWindowHWND();

    BitmapFormat bmp_mode;
    if(m_xmlSettings.GetDesktopShareRgbMode() != UNDEFINED)
        bmp_mode = (BitmapFormat)m_xmlSettings.GetDesktopShareRgbMode();
    else
        bmp_mode = BMP_RGB16_555;

    int ret = TT_SendDesktopWindowFromHWND(ttInst, hWnd, bmp_mode, DESKTOPPROTOCOL_ZLIB_1);
    return ret >= 0;
}

void CTeamTalkDlg::RestartSendDesktopWindowTimer()
{
    KillTimer(TIMER_DESKTOPSHARE_ID);
    int nTimeout = m_xmlSettings.GetDesktopShareUpdateInterval();
    if(nTimeout == UNDEFINED)
        nTimeout = DEFAULT_SENDDESKTOPWINDOW_TIMEOUT;

    SetTimer(TIMER_DESKTOPSHARE_ID, nTimeout, NULL);
}

LRESULT CTeamTalkDlg::OnFileTransferDlgClosed(WPARAM wParam, LPARAM lParam)
{
    mtransferdlg_t::iterator ite = m_mTransfers.find(INT32(wParam));
    ASSERT(ite != m_mTransfers.end());
    if(ite != m_mTransfers.end())
        m_xmlSettings.SetCloseTransferDialog(ite->second->m_bAutoClose);
    m_mTransfers.erase(INT32(wParam));

    return TRUE;
}

void CTeamTalkDlg::OnUpdateChannelsUploadfile(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(TT_GetMyChannelID(ttInst)>0);
}

void CTeamTalkDlg::OnChannelsUploadfile()
{
    int nChannelID = TT_GetMyChannelID(ttInst);
    if(nChannelID>0)
    {
        CString szWorkDir;
        GetCurrentDirectory(MAX_PATH, szWorkDir.GetBufferSetLength(MAX_PATH));

        CString filetypes = LoadText(IDS_ALLFILESTYPE, _T("All files (*.*)|*.*|"));
        CFileDialog dlg(TRUE, 0,0,OFN_FILEMUSTEXIST| OFN_HIDEREADONLY,filetypes, this);
        if(dlg.DoModal() == IDOK)
        {
            UploadFile(nChannelID, dlg.GetPathName());
        }
        SetCurrentDirectory(szWorkDir);
    }
}

void CTeamTalkDlg::UploadFile(int nChannelID, const CString& szFilePath)
{
    // ask to replace a file with same name which already exists in channel
    CString szFileName = ::PathFindFileName(szFilePath);
    int nCount = 0;
    TT_GetChannelFiles(ttInst, nChannelID, NULL, &nCount);
    std::vector<RemoteFile> remotefiles(nCount);
    if (nCount > 0)
        TT_GetChannelFiles(ttInst, nChannelID, &remotefiles[0], &nCount);
    remotefiles.resize(nCount);
    for (const auto& remotefile : remotefiles)
    {
        if (szFileName != remotefile.szFileName)
            continue;

        UserAccount account = {};
        TT_GetMyUserAccount(ttInst, &account);
        BOOL bAdmin = (TT_GetMyUserType(ttInst) & USERTYPE_ADMIN) != USERTYPE_NONE;
        BOOL bOwner = _tcscmp(account.szUsername, remotefile.szUsername) == 0;
        BOOL bOp = TT_IsChannelOperator(ttInst, TT_GetMyUserID(ttInst), nChannelID);
        CString szMsg;
        if (!bAdmin && !bOwner && !bOp)
        {
            szMsg.Format(LoadText(IDS_FILEREPLACENOPERMISSION, _T("You do not have permission to replace the file %s")), szFileName.GetString());
            AfxMessageBox(szMsg, MB_ICONERROR);
            return;
        }

        szMsg.Format(LoadText(IDS_FILEEXISTSREPLACE, _T("File %s already exists on the server. Do you want to replace it?")), szFileName.GetString());
        if (MessageBox(szMsg, LoadText(IDS_FILEEXISTS, _T("File exists")), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;

        if (TT_DoDeleteFile(ttInst, nChannelID, remotefile.nFileID) < 0)
        {
            szMsg.Format(LoadText(IDS_FILEDELETEFAILED, _T("Failed to delete existing file %s")), szFileName.GetString());
            AfxMessageBox(szMsg, MB_ICONERROR);
            return;
        }
        break;
    }

    if(!TT_DoSendFile(ttInst, nChannelID, szFilePath))
        AfxMessageBox(LoadText(IDS_SENDFILEFAILED, _T("Failed to send file.")));
}

void CTeamTalkDlg::OnUpdateChannelsDownloadfile(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_tabFiles.GetSelectedFiles().size()>0);
}

void CTeamTalkDlg::OnChannelsDownloadfile()
{
    int nChannelID = TT_GetMyChannelID(ttInst);
    std::vector<int> fileids = m_tabFiles.GetSelectedFiles();
    int nCount = 0;
    TT_GetChannelFiles(ttInst, nChannelID, NULL, &nCount);
    if(nChannelID>0 && fileids.size() && nCount>0)
    {
        std::vector<RemoteFile> remotefiles;
        remotefiles.resize(nCount);
        TT_GetChannelFiles(ttInst, nChannelID, &remotefiles[0], &nCount);
        for(size_t i=0;i<fileids.size();i++)
        {
            size_t j;
            for(j=0;j<remotefiles.size();j++)
            {
                if(remotefiles[j].nFileID == fileids[i])
                    break;
            }
            if(j==remotefiles.size())continue;

            CString szWorkDir;
            GetCurrentDirectory(MAX_PATH, szWorkDir.GetBufferSetLength(MAX_PATH));

            CString szFilters = LoadText(IDS_ALLFILESTYPE, _T("All Files (*.*)|*.*||"));
            CFileDialog fileDlg(FALSE, NULL, remotefiles[j].szFileName, OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, szFilters, this);
            if(fileDlg.DoModal() == IDOK)
            {
                if(!TT_DoRecvFile(ttInst, TT_GetMyChannelID(ttInst), fileids[i], fileDlg.GetPathName()))
                    AfxMessageBox(LoadText(IDS_DLFILEFAILED, _T("Failed to download file.")));
            }
            SetCurrentDirectory(szWorkDir);
        }
    }
}

void CTeamTalkDlg::OnUpdateChannelsDeletefile(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_tabFiles.GetSelectedFiles().size()>0);
}

void CTeamTalkDlg::OnChannelsDeletefile()
{
    int nChannelID = m_wndTree.GetMyChannelID();
    std::vector<int> fileids = m_tabFiles.GetSelectedFiles();
    for(size_t i=0;i<fileids.size();i++)
        TT_DoDeleteFile(ttInst, TT_GetMyChannelID(ttInst), fileids[i]);
}

LRESULT CTeamTalkDlg::OnFilesDropped(WPARAM wParam, LPARAM lParam)
{
    if(m_tabFiles.m_wndFiles.m_Files.GetCount())
    {
        CString szFileName = m_tabFiles.m_wndFiles.m_Files.GetHead();
        int nChannelID = TT_GetMyChannelID(ttInst);
        if(nChannelID>0)
            UploadFile(nChannelID, szFileName);
    }
    return TRUE;
}

LRESULT CTeamTalkDlg::OnMoveUser(WPARAM wParam, LPARAM lParam)
{
    TT_DoMoveUser(ttInst, INT32(wParam), INT32(lParam));
    return TRUE;
}

LRESULT CTeamTalkDlg::OnVideoDlgClosed(WPARAM wParam, LPARAM lParam)
{
    ASSERT(wParam & VIDEOTYPE_MASK);
    int nUserID = INT32(wParam);
    //userid = 0 is local video (used in Testing video device)
    if(nUserID>0)
    {
        CloseVideoSession(nUserID);
        Subscriptions subs = SUBSCRIBE_NONE;
        if(nUserID & VIDEOTYPE_CAPTURE)
            subs |= SUBSCRIBE_VIDEOCAPTURE;
        if(nUserID & VIDEOTYPE_MEDIAFILE)
            subs |= SUBSCRIBE_MEDIAFILE;

        int nCmdID = TT_DoUnsubscribe(ttInst, nUserID & VIDEOTYPE_USERMASK, subs);
        if(nCmdID>0)
            m_commands[nCmdID] = CMD_COMPLETE_UNSUBSCRIBE;
        m_videoignore.insert(nUserID);
    }

    return TRUE;
}

LRESULT CTeamTalkDlg::OnVideoDlgEnded(WPARAM wParam, LPARAM lParam)
{
    if(wParam>0)
    {
        CloseVideoSession(INT32(wParam));
    }

    return TRUE;
}

LRESULT CTeamTalkDlg::OnDesktopDlgClosed(WPARAM wParam, LPARAM lParam)
{
    CloseDesktopSession(INT32(wParam));
    ServerProperties prop = {};

    TT_GetServerProperties(ttInst, &prop);

    int nCmdID = TT_DoUnsubscribe(ttInst, INT32(wParam), SUBSCRIBE_DESKTOP);
    if(nCmdID>0)
        m_commands[nCmdID] = CMD_COMPLETE_UNSUBSCRIBE;

    m_desktopignore.insert(INT32(wParam));

    return TRUE;
}

LRESULT CTeamTalkDlg::OnDesktopDlgEnded(WPARAM wParam, LPARAM lParam)
{
    CloseDesktopSession(INT32(wParam));
    return TRUE;
}

LRESULT CTeamTalkDlg::OnOnlineUsersDlgClosed(WPARAM wParam, LPARAM lParam)
{
    m_pOnlineUsersDlg = nullptr;
    return TRUE;
}

void CTeamTalkDlg::OnUpdateChannelsLeavechannel(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(TT_GetMyChannelID(ttInst)>0);
}

void CTeamTalkDlg::OnChannelsLeavechannel()
{
    int nChannelID = m_wndTree.GetSelectedChannel();
    TT_DoLeaveChannel(ttInst);
    m_host.szChannel.clear();
    m_host.szChPasswd.clear();
}

void CTeamTalkDlg::OnUpdateChannelsStreamMediaFileToChannel(CCmdUI *pCmdUI)
{
    ClientFlags flags = TT_GetFlags(ttInst);
    BOOL bChecked = flags & (CLIENT_STREAM_AUDIO | CLIENT_STREAM_VIDEO);
    pCmdUI->SetCheck(bChecked?BST_CHECKED:BST_UNCHECKED);
}

void CTeamTalkDlg::OnChannelsStreamMediaFileToChannel()
{
    ClientFlags flags = TT_GetFlags(ttInst);
    if(flags & (CLIENT_STREAM_AUDIO | CLIENT_STREAM_VIDEO))
        StopMediaStream();
    else if (OpenStreamMediaDlg())
        StartMediaStream();
}

BOOL CTeamTalkDlg::OpenStreamMediaDlg()
{
    BOOL bOK = FALSE;
    m_pStreamMediaDlg.reset(new CStreamMediaDlg(m_xmlSettings, this));
    auto files = m_xmlSettings.GetLastMediaFiles();
    for (auto a : files)
        m_pStreamMediaDlg->m_fileList.AddTail(STR_UTF8(a));

    if (m_pStreamMediaDlg->DoModal() == IDOK)
    {
        files.clear();
        for(POSITION pos=m_pStreamMediaDlg->m_fileList.GetHeadPosition();pos != nullptr;)
            files.push_back(STR_UTF8(m_pStreamMediaDlg->m_fileList.GetNext(pos)));
        m_xmlSettings.SetLastMediaFiles(files);
        bOK = TRUE;
    }
    m_pStreamMediaDlg.reset();
    return bOK;
}

void CTeamTalkDlg::MediaPlayPause()
{
    if (m_bMediaStreamActive)
    {
        if (m_mfi.nStatus == MFS_PLAYING || m_mfi.nStatus == MFS_PAUSED)
            PauseResumeMediaStream();
        return;
    }

    if (m_xmlSettings.GetLastMediaFiles().empty())
        MediaOpen();
    else
        StartMediaStream();
}

void CTeamTalkDlg::MediaStop()
{
    if (m_bMediaStreamActive)
        StopMediaStream();
}

void CTeamTalkDlg::MediaOpen()
{
    if (!OpenStreamMediaDlg())
        return;

    if (m_bMediaStreamActive)
        StopMediaStream();
    StartMediaStream();
}

void CTeamTalkDlg::SetMediaFilePosition(UINT32 uOffsetMSec)
{
    if (!m_bMediaStreamActive)
        return;

    m_mfp.uOffsetMSec = uOffsetMSec;
    BOOL bSuccess = TT_UpdateStreamingMediaFileToChannel(ttInst, &m_mfp, &m_mfpVidCodec);
    if (!m_mfp.bPaused)
        m_mfp.uOffsetMSec = TT_MEDIAPLAYBACK_OFFSET_IGNORE;
    if (!bSuccess)
    {
        MessageBox(LoadText(IDS_STREAMSEEKFAILED, _T("Failed to change playback position")),
                   LoadText(IDD_DIALOG_STREAMMEDIA, _T("Stream Media File")), MB_OK);
    }
}

void CTeamTalkDlg::SetMediaFileVolume(int nGainLevel)
{
    if (!m_bMediaStreamActive)
        return;

    switch (m_mfp.audioPreprocessor.nPreprocessor)
    {
    case TEAMTALK_AUDIOPREPROCESSOR :
        if (m_mfp.audioPreprocessor.ttpreprocessor.nGainLevel == nGainLevel)
            return;
        m_mfp.audioPreprocessor.ttpreprocessor.nGainLevel = nGainLevel;
        m_xmlSettings.SetTTAudioPreprocessor(m_mfp.audioPreprocessor.ttpreprocessor);
        break;
    case SPEEXDSP_AUDIOPREPROCESSOR :
        if (m_mfp.audioPreprocessor.speexdsp.nGainLevel == nGainLevel)
            return;
        m_mfp.audioPreprocessor.speexdsp.nGainLevel = nGainLevel;
        m_xmlSettings.SetSpeexDSPAudioPreprocessor(m_mfp.audioPreprocessor.speexdsp);
        break;
    default :
        return;
    }

    m_mfp.uOffsetMSec = TT_MEDIAPLAYBACK_OFFSET_IGNORE;
    if (!TT_UpdateStreamingMediaFileToChannel(ttInst, &m_mfp, &m_mfpVidCodec))
    {
        MessageBox(LoadText(IDS_STREAMVOLUMEFAILED, _T("Failed to change volume of the stream")),
                   LoadText(IDD_DIALOG_STREAMMEDIA, _T("Stream Media File")), MB_OK);
        StopMediaStream();
        return;
    }
    UpdateMediaTab();
}

void CTeamTalkDlg::UpdateMediaTab()
{
    m_tabMedia.UpdateMediaFile(m_bMediaStreamActive, m_mfi, m_mfp,
                               (TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) ? TRUE : FALSE);
}

void CTeamTalkDlg::UpdateMainWindowElements()
{
    int nVuMeter = m_xmlSettings.GetVuMeterUpdate() ? SW_SHOW : SW_HIDE;
    m_wndVU.ShowWindow(nVuMeter);
    m_wndVUProgress.ShowWindow(nVuMeter);

    BOOL bVoiceAct = m_xmlSettings.GetShowVoiceActSlider();
    m_wndVoicePic.ShowWindow(bVoiceAct ? SW_SHOW : SW_HIDE);
    // slider is only shown when voice activation is enabled
    m_wndVoiceSlider.ShowWindow(bVoiceAct && m_wndVoiceSlider.IsWindowEnabled() ? SW_SHOW : SW_HIDE);
}

void CTeamTalkDlg::OnUpdateViewVoiceLevelMeter(CCmdUI *pCmdUI)
{
    pCmdUI->SetCheck(m_xmlSettings.GetVuMeterUpdate() ? BST_CHECKED : BST_UNCHECKED);
}

void CTeamTalkDlg::OnViewVoiceLevelMeter()
{
    BOOL bEnable = !m_xmlSettings.GetVuMeterUpdate();
    m_xmlSettings.SetVuMeterUpdate(bEnable);
    if (bEnable && (TT_GetFlags(ttInst) & CLIENT_CONNECTION))
        SetTimer(TIMER_VOICELEVEL_ID, VUMETER_UPDATE_TIMEOUT, NULL);
    else
        KillTimer(TIMER_VOICELEVEL_ID);
    UpdateMainWindowElements();
}

void CTeamTalkDlg::OnUpdateViewVoiceActSlider(CCmdUI *pCmdUI)
{
    pCmdUI->SetCheck(m_xmlSettings.GetShowVoiceActSlider() ? BST_CHECKED : BST_UNCHECKED);
}

void CTeamTalkDlg::OnViewVoiceActSlider()
{
    m_xmlSettings.SetShowVoiceActSlider(!m_xmlSettings.GetShowVoiceActSlider());
    UpdateMainWindowElements();
}

void CTeamTalkDlg::OnUpdateChannelsPauseResumeStream(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_bMediaStreamActive &&
                   (m_mfi.nStatus == MFS_PLAYING || m_mfi.nStatus == MFS_PAUSED));
    pCmdUI->SetCheck(m_bMediaStreamActive && m_mfp.bPaused ? BST_CHECKED : BST_UNCHECKED);
}

void CTeamTalkDlg::OnChannelsPauseResumeStream()
{
    if (m_bMediaStreamActive &&
        (m_mfi.nStatus == MFS_PLAYING || m_mfi.nStatus == MFS_PAUSED))
        PauseResumeMediaStream();
}

void CTeamTalkDlg::OnUpdateServerServerproperties(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnServerServerproperties()
{
    ServerProperties prop = {};
    if(!TT_GetServerProperties(ttInst, &prop))
        return;

    BOOL bReadOnly = (TT_GetMyUserRights(ttInst) & USERRIGHT_UPDATE_SERVERPROPERTIES) == 0;
    CServerPropertiesDlg dlg(bReadOnly, this);
    dlg.m_szSrvName = prop.szServerName;
    dlg.m_szMOTD = prop.szMOTD;
    dlg.m_szMOTDRaw = prop.szMOTDRaw;
    dlg.m_bAutoSave = prop.bAutoSave;
    dlg.m_nMaxUsers = prop.nMaxUsers;
    dlg.m_nTcpPort = prop.nTcpPort;
    dlg.m_nUdpPort = prop.nUdpPort;
    dlg.m_nUserTimeout = prop.nUserTimeout;
    dlg.m_nAudioTx = prop.nMaxVoiceTxPerSecond / 1024;
    dlg.m_nVideoTx = prop.nMaxVideoCaptureTxPerSecond / 1024;
    dlg.m_nTotalTx = prop.nMaxTotalTxPerSecond / 1024;
    dlg.m_nMediaFileTx = prop.nMaxMediaFileTxPerSecond / 1024;
    dlg.m_nDesktopTxMax = prop.nMaxDesktopTxPerSecond / 1024;
    dlg.m_nLoginsBan = prop.nMaxLoginAttempts;
    dlg.m_nMaxIPLogins = prop.nMaxLoginsPerIPAddress;
    dlg.m_szVersion = prop.szServerVersion;
    dlg.m_uServerLogEvents = prop.uServerLogEvents;
    dlg.m_bServerLogEvents = VersionSameOrLater(prop.szServerProtocolVersion, _T("5.10"));
    if(dlg.DoModal() == IDOK && !bReadOnly)
    {
        COPYTTSTR(prop.szServerName, dlg.m_szSrvName);
        //if(dlg.m_szMOTD != prop.szMOTDRaw &&
        //   MessageBox(_T("Update message of the day?"),
        //              _T("Message of the day"), MB_YESNO) == IDYES)
        COPYTTSTR(prop.szMOTDRaw, dlg.m_szMOTD);
        prop.nMaxUsers = dlg.m_nMaxUsers;
        prop.nTcpPort = dlg.m_nTcpPort;
        prop.nUdpPort = dlg.m_nUdpPort;
        prop.nUserTimeout = dlg.m_nUserTimeout;
        prop.bAutoSave = dlg.m_bAutoSave;
        prop.nMaxVoiceTxPerSecond = dlg.m_nAudioTx*1024;
        prop.nMaxVideoCaptureTxPerSecond = dlg.m_nVideoTx*1024;
        prop.nMaxMediaFileTxPerSecond = dlg.m_nMediaFileTx*1024;
        prop.nMaxDesktopTxPerSecond = dlg.m_nDesktopTxMax*1024;
        prop.nMaxTotalTxPerSecond = dlg.m_nTotalTx*1024;
        prop.nMaxLoginAttempts = dlg.m_nLoginsBan;
        prop.nMaxLoginsPerIPAddress = dlg.m_nMaxIPLogins;
        prop.uServerLogEvents = dlg.m_uServerLogEvents;

        TT_DoUpdateServer(ttInst, &prop);
    }
}

void CTeamTalkDlg::OnUpdateServerListuseraccounts(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnServerListuseraccounts()
{
    if(TT_GetMyUserType(ttInst) & USERTYPE_ADMIN)
    {
        int id = TT_DoListUserAccounts(ttInst, 0, 100000);
        if(id>0)
            m_commands[id] = CMD_COMPLETE_LISTACCOUNTS;
    }
    else
    {
        UserAccount ua;
        ZERO_STRUCT(ua);
        TT_GetMyUserAccount(ttInst, &ua);
        CUserAccountDlg dlg(CUserAccountDlg::USER_READONLY, ua, this);
        dlg.DoModal();
    }
}

void CTeamTalkDlg::OnUpdateServerOnlineusers(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetFlags(ttInst) & CLIENT_AUTHORIZED) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnServerOnlineusers()
{
    if (!m_pOnlineUsersDlg)
    {
        m_pOnlineUsersDlg = new COnlineUsersDlg(this, m_xmlSettings);
        m_pOnlineUsersDlg->Create(COnlineUsersDlg::IDD, GetDesktopWindow());

        auto users = m_wndTree.GetUsers();
        for(auto u : users)
        {
            if (m_users.find(u.first) != m_users.end())
                m_pOnlineUsersDlg->AddUser(u.second);
        }
    }
    else
        m_pOnlineUsersDlg->SetForegroundWindow();

    m_pOnlineUsersDlg->ShowWindow(SW_SHOW);
}

void CTeamTalkDlg::OnUpdateServerSaveconfiguration(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetMyUserType(ttInst) & USERTYPE_ADMIN) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnServerSaveconfiguration()
{
    TT_DoSaveConfig(ttInst);
    CString szMsg = LoadText(IDS_SERVCONFSAVED, _T("Server configuration saved"));
    if (m_xmlSettings.GetChatHistoryEvents() & CHATHISTORY_SAVE_SERVER_CONFIG)
        AddStatusText(szMsg);
    if(m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS) {
        AddTextToSpeechMessage(szMsg);
    }
}

void CTeamTalkDlg::OnUpdateAdvancedStoreformove(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0);
    int nUserID = m_wndTree.GetSelectedUser();
    if(m_moveusers.find(nUserID) != m_moveusers.end()) {
        pCmdUI->SetCheck(true);
    } else {
        pCmdUI->SetCheck(false);
    }
}

void CTeamTalkDlg::OnAdvancedStoreformove()
{
    int nMoveUserID = m_wndTree.GetSelectedUser();
    if(nMoveUserID) {
        if(m_moveusers.find(nMoveUserID) != m_moveusers.end()) {
            m_moveusers.erase(nMoveUserID);
            if(m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS) {
                User user;
                TT_GetUser(ttInst, nMoveUserID, &user);
                CString szMsg;
                szMsg.Format(LoadText(IDS_UNSELECTFORMOVE, _T("%s deselected for move")), GetDisplayName(user));
                AddTextToSpeechMessage(szMsg);
            }
        } else {
            m_moveusers.insert(nMoveUserID);
            if(m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS) {
                User user;
                TT_GetUser(ttInst, nMoveUserID, &user);
                CString szMsg;
                szMsg.Format(LoadText(IDS_SELECTFORMOVE, _T("%s selected for move")), GetDisplayName(user));
                AddTextToSpeechMessage(szMsg);
            }
        }
    }
}

void CTeamTalkDlg::OnUpdateAdvancedMoveuser(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_moveusers.size() && m_wndTree.GetSelectedChannel(true));
}

void CTeamTalkDlg::OnAdvancedMoveuser()
{
    int nChanID = m_wndTree.GetSelectedChannel(true);
    std::for_each(m_moveusers.begin(), m_moveusers.end(),
        [nChanID](int nUserID)
    {
        TT_DoMoveUser(ttInst, nUserID, nChanID);
    });
    if (m_xmlSettings.GetEventTTSEvents() & TTS_MENU_ACTIONS) {
        Channel chan;
        TT_GetChannel(ttInst, nChanID, &chan);
        CString szMsg;
        if(chan.nParentID == 0) {
            CString szRoot;
            szRoot.LoadString(IDS_ROOTCHANNEL);
            TRANSLATE_ITEM(IDS_ROOTCHANNEL, szRoot);
            szMsg.Format(LoadText(IDS_USERSMOVED, _T("Selected users has been moved to channel %s")), szRoot);
        } else {
            szMsg.Format(LoadText(IDS_USERSMOVED, _T("Selected users has been moved to channel %s")), chan.szName);
        }
        AddTextToSpeechMessage(szMsg);
    }
    m_moveusers.clear();
}

void CTeamTalkDlg::OnUpdateAdvancedMoveuserdialog(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetSelectedUser()>0 || m_moveusers.size());
}

void CTeamTalkDlg::OnAdvancedMoveuserdialog()
{    
    TTCHAR szChan[TT_STRLEN];
    CMoveToChannelDlg dlg;
    const channels_t& channels = m_wndTree.GetChannels();
    for(channels_t::const_iterator ite=channels.begin();
        ite!=channels.end();ite++)
    {
        if(TT_GetChannelPath(ttInst, ite->second.nChannelID, szChan))
            dlg.m_Channels.AddTail(szChan);
    }

    TT_GetChannelPath(ttInst, m_nLastMoveChannel, szChan);
    dlg.m_szChannel = szChan;
    if(dlg.DoModal() == IDOK &&
       (m_nLastMoveChannel = TT_GetChannelIDFromPath(ttInst, dlg.m_szChannel)) )
    {
        int userid = m_wndTree.GetSelectedUser();
        if(userid)
            m_moveusers.insert(userid);

        int nChannelID = m_nLastMoveChannel;
        std::for_each(m_moveusers.begin(), m_moveusers.end(),
            [nChannelID](int nUserID)
        {
            TT_DoMoveUser(ttInst, nUserID, nChannelID);
        });
        m_moveusers.clear();
    }
}

void CTeamTalkDlg::OnUpdateServerListbannedusers(CCmdUI *pCmdUI)
{
    BOOL bEnable = (TT_GetMyUserRights(ttInst) & USERRIGHT_BAN_USERS) != USERRIGHT_NONE;
    pCmdUI->Enable(bEnable);
}

void CTeamTalkDlg::OnServerListbannedusers()
{
    int cmdid = TT_DoListBans(ttInst, 0, 0, 1000000);
    if(cmdid>0)
        m_commands[cmdid] = CMD_COMPLETE_LIST_SERVERBANS;
}

void CTeamTalkDlg::OnUpdateChannelsBannedusersinchannel(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(TRUE);
}

void CTeamTalkDlg::OnChannelsBannedusersinchannel()
{
    int nChannelID = m_wndTree.GetSelectedChannel(TRUE);
    int cmdid = TT_DoListBans(ttInst, nChannelID, 0, 1000000);
    if(cmdid>0)
    {
        m_commands[cmdid] = CMD_COMPLETE_LIST_CHANNELBANS;
        m_nBanListChannelID = nChannelID;
    }
}

void CTeamTalkDlg::OnUpdateUsersStoreconversationstodisk(CCmdUI *pCmdUI)
{
    pCmdUI->SetCheck(m_xmlSettings.GetAudioLogStorageMode() != AUDIOSTORAGE_NONE);
}

void CTeamTalkDlg::OnUsersStoreconversationstodisk()
{
    UINT uStorageMode = m_xmlSettings.GetAudioLogStorageMode();
    StreamTypes uStreamTypes = m_xmlSettings.GetAudioLogStreamTypes(STREAMTYPE_VOICE);

    CMediaStorageDlg dlg;
    dlg.m_szAudioDir = STR_UTF8(m_xmlSettings.GetAudioLogStorage());
    dlg.m_uAFF = m_xmlSettings.GetAudioLogStorageFormat();
    dlg.m_bVoice = (uStreamTypes & STREAMTYPE_VOICE) ? TRUE : FALSE;
    dlg.m_bMediaFile= (uStreamTypes & STREAMTYPE_MEDIAFILE_AUDIO) ? TRUE : FALSE;
    dlg.m_bSingleFile = (uStorageMode & AUDIOSTORAGE_SINGLEFILE)?TRUE:FALSE;
    dlg.m_bSeparateFiles = (uStorageMode & AUDIOSTORAGE_SEPARATEFILES)?TRUE:FALSE;

    dlg.m_szChanLogDir = STR_UTF8(m_xmlSettings.GetChanTextLogStorage());
    dlg.m_szUserTxtDir = STR_UTF8(m_xmlSettings.GetUserTextLogStorage());

    switch (dlg.DoModal())
    {
    case IDOK:
        m_xmlSettings.SetAudioLogStorage(STR_UTF8(dlg.m_szAudioDir));
        m_xmlSettings.SetAudioLogStorageFormat(dlg.m_uAFF);
        uStorageMode = AUDIOSTORAGE_NONE;
        if(dlg.m_bSingleFile)
            uStorageMode |= AUDIOSTORAGE_SINGLEFILE;
        if(dlg.m_bSeparateFiles)
            uStorageMode |= AUDIOSTORAGE_SEPARATEFILES;
        uStreamTypes = STREAMTYPE_NONE;
        m_xmlSettings.SetAudioLogStorageMode(uStorageMode);
        if (dlg.m_bVoice)
            uStreamTypes |= STREAMTYPE_VOICE;
        if (dlg.m_bMediaFile)
            uStreamTypes |= STREAMTYPE_MEDIAFILE_AUDIO;
        m_xmlSettings.SetAudioLogStreamTypes(uStreamTypes);
        m_xmlSettings.SetChanTextLogStorage(STR_UTF8(dlg.m_szChanLogDir));
        m_xmlSettings.SetUserTextLogStorage(STR_UTF8(dlg.m_szUserTxtDir));

        UpdateChannelLog();

        UpdateAudioStorage(TRUE);
        break;
    case IDCLOSE :
        if(uStorageMode != AUDIOSTORAGE_NONE)
        {
            UpdateAudioStorage(FALSE);
            m_xmlSettings.SetAudioLogStorageMode(AUDIOSTORAGE_NONE);
            return;
        }
        break;
    }
}

void CTeamTalkDlg::OnUpdateSubscriptionsUsermessages(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_USER_MSG);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsUsermessages()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_USER_MSG);
}

void CTeamTalkDlg::OnUpdateSubscriptionsChannelmessages(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_CHANNEL_MSG);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsChannelmessages()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_CHANNEL_MSG);
}

void CTeamTalkDlg::OnUpdateSubscriptionsBroadcastmessages(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_BROADCAST_MSG);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsBroadcastmessages()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_BROADCAST_MSG);
}

void CTeamTalkDlg::OnUpdateSubscriptionsAudio(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_VOICE);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsAudio()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_VOICE);
}

void CTeamTalkDlg::OnUpdateSubscriptionsVideo(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_VIDEOCAPTURE);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsVideo()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_VIDEOCAPTURE);
    m_videoignore.erase(m_wndTree.GetSelectedUser() | VIDEOTYPE_CAPTURE);
}

void CTeamTalkDlg::OnUpdateSubscriptionsDesktop(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_DESKTOP);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsDesktop()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_DESKTOP);
    m_desktopignore.erase(m_wndTree.GetSelectedUser());
}

void CTeamTalkDlg::OnUpdateSubscriptionsInterceptusermessages(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_INTERCEPT_USER_MSG);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsInterceptusermessages()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_INTERCEPT_USER_MSG);
}

void CTeamTalkDlg::OnUpdateSubscriptionsInterceptchannelmessages(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_INTERCEPT_CHANNEL_MSG);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsInterceptchannelmessages()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_INTERCEPT_CHANNEL_MSG);
}

void CTeamTalkDlg::OnUpdateSubscriptionsInterceptaudio(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_INTERCEPT_VOICE);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsInterceptaudio()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_INTERCEPT_VOICE);
}


void CTeamTalkDlg::OnUpdateSubscriptionsInterceptvideo(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_INTERCEPT_VIDEOCAPTURE);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsInterceptvideo()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_INTERCEPT_VIDEOCAPTURE);
}

void CTeamTalkDlg::OnUpdateSubscriptionsInterceptdesktop(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_INTERCEPT_DESKTOP);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}

void CTeamTalkDlg::OnSubscriptionsInterceptdesktop()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_INTERCEPT_DESKTOP);
}



void CTeamTalkDlg::OnUpdateSubscriptionsMediafilestream(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_MEDIAFILE);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}


void CTeamTalkDlg::OnSubscriptionsMediafilestream()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_MEDIAFILE);
}


void CTeamTalkDlg::OnUpdateSubscriptionsInterceptmediafilestream(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_INTERCEPT_MEDIAFILE);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}


void CTeamTalkDlg::OnSubscriptionsInterceptmediafilestream()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_INTERCEPT_MEDIAFILE);
}

void CTeamTalkDlg::ToggleTransmitUsers(int nUserID, StreamTypes uStreamTypes)
{
    Channel chan;
    if(!TT_GetChannel(ttInst, m_wndTree.GetSelectedChannel(true), &chan))
        return;

    if(!ToggleTransmitUser(chan, nUserID, uStreamTypes))
    {
        CString szCaption = LoadText(IDS_CLASSROOMCHANNEL),
            szFmt = LoadText(IDS_MAX_TX_USERS), szText;
        szText.Format(szFmt, TT_TRANSMITUSERS_MAX);
        MessageBox(szText, szCaption, MB_OK);
        return;
    }

    TT_DoUpdateChannel(ttInst, &chan);
}

void CTeamTalkDlg::ResetDefaultSoundPack()
{
    m_xmlSettings.SetEventNewUser(DEFAULT_SOUNDEVENT_USERJOINED);
    m_xmlSettings.SetEventRemovedUser(DEFAULT_SOUNDEVENT_USERLEFT);
    m_xmlSettings.SetEventUserLoggedIn(DEFAULT_SOUNDEVENT_USERLOGGEDIN);
    m_xmlSettings.SetEventUserLoggedOut(DEFAULT_SOUNDEVENT_USERLOGGEDOUT);
    m_xmlSettings.SetEventNewMessage(DEFAULT_SOUNDEVENT_PRIVTEXTMSG);
    m_xmlSettings.SetEventNewMessageSent(DEFAULT_SOUNDEVENT_PRIVTEXTMSGSENT);
    m_xmlSettings.SetEventServerLost(DEFAULT_SOUNDEVENT_SERVERLOST);
    m_xmlSettings.SetEventHotKey(DEFAULT_SOUNDEVENT_PTTHOTKEY);
    m_xmlSettings.SetEventChannelMsg(DEFAULT_SOUNDEVENT_CHANTEXTMSG);
    m_xmlSettings.SetEventChannelMsgSent(DEFAULT_SOUNDEVENT_CHANTEXTMSGSENT);
    m_xmlSettings.SetEventBroadcastMsg(DEFAULT_SOUNDEVENT_BCASTTEXTMSG);
    m_xmlSettings.SetEventFilesUpd(DEFAULT_SOUNDEVENT_FILESUPDATE);
    m_xmlSettings.SetEventTransferEnd(DEFAULT_SOUNDEVENT_FILETXCOMPLETE);
    m_xmlSettings.SetEventVideoSession(DEFAULT_SOUNDEVENT_VIDEOSESSION);
    m_xmlSettings.SetEventDesktopSession(DEFAULT_SOUNDEVENT_DESKTOPSESSION);
    m_xmlSettings.SetEventQuestionMode(DEFAULT_SOUNDEVENT_QUESTIONMODE);
    m_xmlSettings.SetEventDesktopAccessReq(DEFAULT_SOUNDEVENT_DESKTOPACCESS);
    m_xmlSettings.SetEventVoiceActivated(DEFAULT_SOUNDEVENT_VOICEACTIVATED);
    m_xmlSettings.SetEventVoiceDeactivated(DEFAULT_SOUNDEVENT_VOICEDEACTIVATED);
    m_xmlSettings.SetEventEnableVoiceActivation(DEFAULT_SOUNDEVENT_ENABLEVOICEACT);
    m_xmlSettings.SetEventDisableVoiceActivation(DEFAULT_SOUNDEVENT_DISABLEVOICEACT);
    m_xmlSettings.SetEventMeEnableVoiceActivation(DEFAULT_SOUNDEVENT_ME_ENABLEVOICEACT);
    m_xmlSettings.SetEventMeDisableVoiceActivation(DEFAULT_SOUNDEVENT_ME_DISABLEVOICEACT);
    m_xmlSettings.SetEventEnableMuteAll(DEFAULT_SOUNDEVENT_ENABLEMUTEALL);
    m_xmlSettings.SetEventDisableMuteAll(DEFAULT_SOUNDEVENT_DISABLEMUTEALL);
    m_xmlSettings.SetEventIntercept(DEFAULT_SOUNDEVENT_INTERCEPT);
    m_xmlSettings.SetEventInterceptEnd(DEFAULT_SOUNDEVENT_INTERCEPTEND);
    m_xmlSettings.SetEventUserTyping(DEFAULT_SOUNDEVENT_USERTYPING);
    m_xmlSettings.SetEventTransmitQueueHead(DEFAULT_SOUNDEVENT_TRANSMITQUEUE_READY);
    m_xmlSettings.SetEventTransmitQueueStop(DEFAULT_SOUNDEVENT_TRANSMITQUEUE_STOP);
    m_xmlSettings.SetSoundPack("");
}

void CTeamTalkDlg::PlaySoundEvent(SoundEvent event)
{
    if (!m_xmlSettings.GetSoundEventsEnabled())
        return;

    SoundEvents events = m_xmlSettings.GetEventSoundsEnabled(SOUNDEVENT_ALL);
    CString szFilename;
    switch(events & event)
    {
    case SOUNDEVENT_USER_JOIN :
        szFilename = STR_UTF8(m_xmlSettings.GetEventNewUser());
        break;
    case SOUNDEVENT_USER_LEFT :
        szFilename = STR_UTF8(m_xmlSettings.GetEventRemovedUser());
        break;
    case SOUNDEVENT_USER_LOGGED_IN :
        szFilename = STR_UTF8(m_xmlSettings.GetEventUserLoggedIn());
        break;
    case SOUNDEVENT_USER_LOGGED_OUT :
        szFilename = STR_UTF8(m_xmlSettings.GetEventUserLoggedOut());
        break;
    case SOUNDEVENT_USER_TEXTMSG :
        szFilename = STR_UTF8(m_xmlSettings.GetEventNewMessage());
        break;
    case SOUNDEVENT_USER_TEXTMSGSENT :
        szFilename = STR_UTF8(m_xmlSettings.GetEventNewMessageSent());
        break;
    case SOUNDEVENT_USER_CHANNEL_TEXTMSG :
        szFilename = STR_UTF8(m_xmlSettings.GetEventChannelMsg());
        break;
    case SOUNDEVENT_USER_CHANNEL_TEXTMSGSENT :
        szFilename = STR_UTF8(m_xmlSettings.GetEventChannelMsgSent());
        break;
    case SOUNDEVENT_USER_BROADCAST_TEXTMSG:
        szFilename = STR_UTF8(m_xmlSettings.GetEventBroadcastMsg());
        break;
    case SOUNDEVENT_USER_QUESTIONMODE :
        szFilename = STR_UTF8(m_xmlSettings.GetEventQuestionMode());
        break;
    case SOUNDEVENT_USER_DESKTOP_ACCESS :
        szFilename = STR_UTF8(m_xmlSettings.GetEventDesktopAccessReq());
        break;
    case SOUNDEVENT_USER_VIDEOSESSION_NEW :
        szFilename = STR_UTF8(m_xmlSettings.GetEventVideoSession());
        break;
    case SOUNDEVENT_USER_DESKTOPSESSION_NEW :
        szFilename = STR_UTF8(m_xmlSettings.GetEventDesktopSession());
        break;
    case SOUNDEVENT_CONNECTION_LOST :
        szFilename = STR_UTF8(m_xmlSettings.GetEventServerLost());
        break;
    case SOUNDEVENT_PUSHTOTALK :
        szFilename = STR_UTF8(m_xmlSettings.GetEventHotKey());
        break;
    case SOUNDEVENT_FILES_UPDATED :
        szFilename = STR_UTF8(m_xmlSettings.GetEventFilesUpd());
        break;
    case SOUNDEVENT_FILETX_COMPLETE :
        szFilename = STR_UTF8(m_xmlSettings.GetEventTransferEnd());
        break;
    case SOUNDEVENT_CHANNEL_SILENT :
        szFilename = STR_UTF8(m_xmlSettings.GetEventChannelSilent());
        break;
    case SOUNDEVENT_VOICEACTIVATED :
        szFilename = STR_UTF8(m_xmlSettings.GetEventVoiceActivated());
        break;
    case SOUNDEVENT_VOICEDEACTIVATED :
        szFilename = STR_UTF8(m_xmlSettings.GetEventVoiceDeactivated());
        break;
    case SOUNDEVENT_ENABLE_VOICEACTIVATION:
        szFilename = STR_UTF8(m_xmlSettings.GetEventEnableVoiceActivation());
        break;
    case SOUNDEVENT_DISABLE_VOICEACTIVATION:
        szFilename = STR_UTF8(m_xmlSettings.GetEventDisableVoiceActivation());
        break;
    case SOUNDEVENT_ME_ENABLE_VOICEACTIVATION:
        szFilename = STR_UTF8(m_xmlSettings.GetEventMeEnableVoiceActivation());
        break;
    case SOUNDEVENT_ME_DISABLE_VOICEACTIVATION:
        szFilename = STR_UTF8(m_xmlSettings.GetEventMeDisableVoiceActivation());
        break;
    case SOUNDEVENT_ENABLE_MUTE_ALL:
        szFilename = STR_UTF8(m_xmlSettings.GetEventEnableMuteAll());
        break;
    case SOUNDEVENT_DISABLE_MUTE_ALL:
        szFilename = STR_UTF8(m_xmlSettings.GetEventDisableMuteAll());
        break;
    case SOUNDEVENT_INTERCEPT:
        szFilename = STR_UTF8(m_xmlSettings.GetEventIntercept());
        break;
    case SOUNDEVENT_INTERCEPT_END:
        szFilename = STR_UTF8(m_xmlSettings.GetEventInterceptEnd());
        break;
    case SOUNDEVENT_USER_TYPING:
        szFilename = STR_UTF8(m_xmlSettings.GetEventUserTyping());
        break;
    case SOUNDEVENT_TRANSMITQUEUE_HEAD :
        szFilename = STR_UTF8(m_xmlSettings.GetEventTransmitQueueHead());
        break;
    case SOUNDEVENT_TRANSMITQUEUE_STOP :
        szFilename = STR_UTF8(m_xmlSettings.GetEventTransmitQueueStop());
        break;
    }

    if (szFilename.GetLength())
    {
        PlaybackMode pbMode = PlaybackMode(m_xmlSettings.GetSoundPlaybackMode(DEFAULT_SOUNDEVENT_PLAYBACKMODE));
        int sndVol = m_xmlSettings.GetClientSoundsVsVoice(DEFAULT_CLIENT_SOUNDS_VS_VOICE);
        // play on TeamTalk's sound output device instead of Windows' default device
        LPCTSTR szDevice = m_xmlSettings.GetSoundEventsTTDevice() ? m_SoundDeviceOut.szDeviceName : NULL;
        m_pPlaySndThread->AddSoundEvent(szFilename, pbMode, sndVol, szDevice);
    }
}

BOOL CTeamTalkDlg::InitSound()
{
    BOOL bSuccess = InitSoundSystem(m_xmlSettings, m_SoundDeviceIn, m_SoundDeviceOut);
    if (!bSuccess)
    {
        AddStatusText(LoadText(IDS_SNDINITFAILED));
    }

    CString szSndMsg;
    szSndMsg.Format(LoadText(IDS_SNDINPUTDEV, _T("Sound input device: %s")) + _T("\r\n") + LoadText(IDS_SNDOUTPUTDEV, _T("Sound output device: %s")), m_SoundDeviceIn.szDeviceName, m_SoundDeviceOut.szDeviceName);
    AddStatusText(szSndMsg);

    return bSuccess;
}

void CTeamTalkDlg::OnSoundDeviceRemoved(const TTMessage& msg)
{
    ASSERT(msg.ttType == __SOUNDDEVICE);
    CString szMsg;
    szMsg.Format(LoadText(IDS_SNDDEVICEREMOVED, _T("Sound device removed: %s.")), msg.sounddevice.szDeviceName);
    AddStatusText(szMsg);

    if (!m_xmlSettings.GetRestartSoundOnDeviceRemoved())
        return;

    CString szDeviceID = msg.sounddevice.szDeviceID;
    if (szDeviceID.GetLength() && (szDeviceID == m_SoundDeviceIn.szDeviceID || szDeviceID == m_SoundDeviceOut.szDeviceID))
        InitSound();
}

void CTeamTalkDlg::JoinInitialChannel()
{
    int nChannelID = TT_GetChannelIDFromPath(ttInst, STR_UTF8(m_host.szChannel.c_str()));
    m_nLastJoinChannelID = nChannelID > 0 ? nChannelID : 0;
    if (nChannelID > 0) //join existing channel
    {
        m_channelPasswords[nChannelID] = STR_UTF8(m_host.szChPasswd.c_str());
        int nCmdID = TT_DoJoinChannelByID(ttInst, nChannelID,
            STR_UTF8(m_host.szChPasswd.c_str()));
        m_commands[nCmdID] = CMD_COMPLETE_JOIN;
    }
    else //auto create channel
    {
        nChannelID = TT_GetRootChannelID(ttInst);
        CString szChanPath = STR_UTF8(m_host.szChannel.c_str());
        CString szChanName = szChanPath;

        // try find parent channel and create channel from there
        int iIndex = szChanPath.ReverseFind('/');
        if (iIndex >= 0)
        {
            szChanName = szChanPath.Mid(iIndex + 1);
            szChanPath = szChanPath.Left(iIndex);
            nChannelID = TT_GetChannelIDFromPath(ttInst, szChanPath.IsEmpty() ? _T("/") : szChanPath);
        }

        ServerProperties srvprop = {};
        TT_GetServerProperties(ttInst, &srvprop);

        Channel newchan = {};
        newchan.nParentID = nChannelID;
        COPYTTSTR(newchan.szName, szChanName);
        COPYTTSTR(newchan.szPassword, STR_UTF8(m_host.szChPasswd.c_str()));

        InitDefaultAudioCodec(newchan.audiocodec);

        newchan.audiocfg.bEnableAGC = DEFAULT_CHANNEL_AUDIOCONFIG_ENABLE;
        newchan.audiocfg.nGainLevel = DEFAULT_CHANNEL_AUDIOCONFIG_LEVEL;

        newchan.nMaxUsers = srvprop.nMaxUsers;
        newchan.uChannelType = m_host.uChannelType;
        int nCmdID = TT_DoJoinChannel(ttInst, &newchan);
        m_commands[nCmdID] = CMD_COMPLETE_JOIN;
    }
}

void CTeamTalkDlg::OnHelpCheckForUpdate()
{
    // check even if automatic update checks are disabled
    CString szUrl = URL_APPUPDATE;
    szUrl.AppendFormat(_T("&beta=%d"), int(m_xmlSettings.GetCheckBetaUpdates()));
    m_bManualUpdateCheck = TRUE;
    KillTimer(TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID);
    KillTimer(TIMER_HTTPREQUEST_APPUPDATE_TIMEOUT_ID);
    m_httpUpdate.reset(new CHttpRequest(szUrl));
    SetTimer(TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID, 500, NULL);
    SetTimer(TIMER_HTTPREQUEST_APPUPDATE_TIMEOUT_ID, 5000, NULL);
}

void CTeamTalkDlg::RunAppUpdate()
{
    if(m_xmlSettings.GetCheckApplicationUpdates() || m_xmlSettings.GetCheckBetaUpdates())
    {
        CString szUrl = URL_APPUPDATE;
        szUrl.AppendFormat(_T("&beta=%d"), int(m_xmlSettings.GetCheckBetaUpdates()));
        m_httpUpdate.reset(new CHttpRequest(szUrl));
        SetTimer(TIMER_HTTPREQUEST_APPUPDATE_UPDATE_ID, 500, NULL);
        SetTimer(TIMER_HTTPREQUEST_APPUPDATE_TIMEOUT_ID, 5000, NULL);
    }
}

void CTeamTalkDlg::OnUpdateAdvancedAllowvoicetransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(m_wndTree.GetSelectedUser(), 
                                m_wndTree.GetSelChannel(),
                                STREAMTYPE_VOICE, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowvoicetransmission()
{
    ToggleTransmitUsers(m_wndTree.GetSelectedUser(), STREAMTYPE_VOICE);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowvideotransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(m_wndTree.GetSelectedUser(),
                                m_wndTree.GetSelChannel(),
                                STREAMTYPE_VIDEOCAPTURE, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowvideotransmission()
{
    ToggleTransmitUsers(m_wndTree.GetSelectedUser(), STREAMTYPE_VIDEOCAPTURE);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowdesktoptransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(m_wndTree.GetSelectedUser(),
                                m_wndTree.GetSelChannel(),
                                STREAMTYPE_DESKTOP, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowdesktoptransmission()
{
    ToggleTransmitUsers(m_wndTree.GetSelectedUser(), STREAMTYPE_DESKTOP);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowmediafiletransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(m_wndTree.GetSelectedUser(),
                                m_wndTree.GetSelChannel(),
        STREAMTYPE_MEDIAFILE_AUDIO | STREAMTYPE_MEDIAFILE_VIDEO, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowmediafiletransmission()
{
    ToggleTransmitUsers(m_wndTree.GetSelectedUser(), STREAMTYPE_MEDIAFILE_AUDIO | STREAMTYPE_MEDIAFILE_VIDEO);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowchanneltextmessage(CCmdUI* pCmdUI)
{
    UpdateAllowTransmitMenuItem(m_wndTree.GetSelectedUser(),
        m_wndTree.GetSelChannel(),
        STREAMTYPE_CHANNELMSG, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowchanneltextmessage()
{
    ToggleTransmitUsers(m_wndTree.GetSelectedUser(), STREAMTYPE_CHANNELMSG);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowallvoicetransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(TT_CLASSROOM_FREEFORALL, 
                                m_wndTree.GetSelChannel(),
                                STREAMTYPE_VOICE, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowallvoicetransmission()
{
    ToggleTransmitUsers(TT_CLASSROOM_FREEFORALL, STREAMTYPE_VOICE);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowallvideotransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(TT_CLASSROOM_FREEFORALL, 
                                m_wndTree.GetSelChannel(),
                                STREAMTYPE_VIDEOCAPTURE, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowallvideotransmission()
{
    ToggleTransmitUsers(TT_CLASSROOM_FREEFORALL, STREAMTYPE_VIDEOCAPTURE);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowallmediafiletransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(TT_CLASSROOM_FREEFORALL, 
                                m_wndTree.GetSelChannel(),
                                STREAMTYPE_MEDIAFILE, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowallmediafiletransmission()
{
    ToggleTransmitUsers(TT_CLASSROOM_FREEFORALL, STREAMTYPE_MEDIAFILE);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowalldesktoptransmission(CCmdUI *pCmdUI)
{
    UpdateAllowTransmitMenuItem(TT_CLASSROOM_FREEFORALL, 
                                m_wndTree.GetSelChannel(),
                                STREAMTYPE_DESKTOP, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowalldesktoptransmission()
{
    ToggleTransmitUsers(TT_CLASSROOM_FREEFORALL, STREAMTYPE_DESKTOP);
}

void CTeamTalkDlg::OnUpdateAdvancedAllowallchannel(CCmdUI* pCmdUI)
{
    UpdateAllowTransmitMenuItem(TT_CLASSROOM_FREEFORALL,
        m_wndTree.GetSelChannel(),
        STREAMTYPE_CHANNELMSG, pCmdUI);
}

void CTeamTalkDlg::OnAdvancedAllowallchannel()
{
    ToggleTransmitUsers(TT_CLASSROOM_FREEFORALL, STREAMTYPE_CHANNELMSG);
}

void CTeamTalkDlg::OnUpdateServerServerstatistics(CCmdUI *pCmdUI)
{
    pCmdUI->Enable((TT_GetMyUserType(ttInst) & USERTYPE_ADMIN) != USERTYPE_NONE);
}

void CTeamTalkDlg::OnServerServerstatistics()
{
    int nCmdID = TT_DoQueryServerStats(ttInst);
    if(nCmdID>0)
        m_commands[nCmdID] = CMD_COMPLETE_SERVERSTATS;
    else
        MessageBox(LoadText(IDS_QUERYSERVSTATFAILED, _T("Failed to query server statistics")), LoadText(IDS_SERVSTAT, _T("Server Statistics")), MB_OK);
}

void CTeamTalkDlg::OnNMCustomdrawSliderGainlevel(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMCUSTOMDRAW pNMCD = reinterpret_cast<LPNMCUSTOMDRAW>(pNMHDR);
    UpdateGainLevel(m_wndGainSlider.GetPos());
    *pResult = 0;
}

void CTeamTalkDlg::OnUpdateServerBroadcastmessage(CCmdUI *pCmdUI)
{
    BOOL bEnable = (TT_GetMyUserRights(ttInst) & USERRIGHT_TEXTMESSAGE_BROADCAST) != USERRIGHT_NONE;
    pCmdUI->Enable(bEnable);
}

void CTeamTalkDlg::OnServerBroadcastmessage()
{
    CInputDlg dlg(LoadText(IDS_BROADMSG, _T("Broadcast Message")), LoadText(IDS_MSGTOBROAD, _T("Message to broadcast")), 0, this);
    if(dlg.DoModal() == IDOK && !dlg.m_szInput.IsEmpty())
    {
        TextMessage msg = {};
        msg.nMsgType = MSGTYPE_BROADCAST;
        SendTextMessage(msg, dlg.m_szInput);
    }
}

void CTeamTalkDlg::OnUpdateMeEnablevideotransmission(CCmdUI *pCmdUI)
{
    ClientFlags uFlags = TT_GetFlags(ttInst);
    pCmdUI->SetCheck((uFlags & CLIENT_TX_VIDEOCAPTURE)?BST_CHECKED:BST_UNCHECKED);
}

void CTeamTalkDlg::OnMeEnablevideotransmission()
{
    if(TT_GetFlags(ttInst) & CLIENT_VIDEOCAPTURE_READY)
    {
        TT_StopVideoCaptureTransmission(ttInst);
        TT_CloseVideoCaptureDevice(ttInst);

        m_nStatusMode &= ~STATUSMODE_VIDEOTX;
        TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
        m_xmlSettings.SetVideoCaptureEnabled(false);
        if (m_xmlSettings.GetEventTTSEvents() & TTS_TOGGLE_VIDEOTRANSMISSION)
            AddTextToSpeechMessage(LoadText(IDS_VIDEOTXDISABLED, _T("Video transmission disabled")));
        return;
    }

    CString szCaption = LoadText(IDS_ENABLEVT, _T("Enable Video Transmission"));
    CString szDeviceID = STR_UTF8(m_xmlSettings.GetVideoCaptureDevice());
    vector<VideoCaptureDevice> viddevs;
    int count = 0;
    TT_GetVideoCaptureDevices(NULL, &count);
    if(count)
    {
        viddevs.resize(count);
        BOOL bOk = TT_GetVideoCaptureDevices(&viddevs[0], &count);
    }

    size_t i;
    for(i=0;i<viddevs.size();i++)
    {
        if(viddevs[i].szDeviceID == szDeviceID)
            break;
    }

    VideoFormat capformat;
    ZERO_STRUCT(capformat);

    if(i == viddevs.size())
    {
        //just select video dev 0 as primary
        if(viddevs.size())
        {
            szDeviceID = viddevs[0].szDeviceID;
        }
        else
        {
            MessageBox(LoadText(IDS_NOVIDEODEVICE, _T("No video devices detected.\r\nPress Client -> Preferences -> Video Capture to reconfigure.")), 
                       szCaption, MB_OK);
            return;
        }
    }

    m_xmlSettings.GetVideoCaptureFormat(capformat);
    
    if(!IsValid(capformat))
    {
        capformat.nWidth = DEFAULT_VIDEO_WIDTH;
        capformat.nHeight = DEFAULT_VIDEO_HEIGHT;
        capformat.nFPS_Numerator = DEFAULT_VIDEO_FPS;
        capformat.nFPS_Denominator = 1;
        capformat.picFourCC = DEFAULT_VIDEO_FOURCC;
    }

    VideoCodec codec;
    ZERO_STRUCT(codec);
    codec.nCodec = DEFAULT_VIDEOCODEC;
    switch(codec.nCodec)
    {
    case WEBM_VP8_CODEC :
        codec.webm_vp8.nRcTargetBitrate = m_xmlSettings.GetVideoCodecBitrate(DEFAULT_WEBM_VP8_BITRATE);
        codec.webm_vp8.nEncodeDeadline = DEFAULT_WEBMVP8_DEADLINE;
        break;
    }

    if(!TT_InitVideoCaptureDevice(ttInst, szDeviceID, &capformat))
    {
        MessageBox(LoadText(IDS_STARTVIDEODEVICEFAILED, _T("Failed to start video capture device.")),
                   szCaption, MB_OK);
        return;
    }

    if(!TT_StartVideoCaptureTransmission(ttInst, &codec))
    {
        MessageBox(LoadText(IDS_INITIALIZEVIDEOCODECFAILED, _T("Failed to initiate video codec.")),
                   szCaption, MB_OK);
        TT_CloseVideoCaptureDevice(ttInst);
        return;
    }

    m_nStatusMode |= STATUSMODE_VIDEOTX;
    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());

    m_xmlSettings.SetVideoCaptureEnabled(true);
    TransmitOn(STREAMTYPE_VIDEOCAPTURE);
    if (m_xmlSettings.GetEventTTSEvents() & TTS_TOGGLE_VIDEOTRANSMISSION)
        AddTextToSpeechMessage(LoadText(IDS_VIDEOTXENABLED, _T("Video transmission enabled")));
}

void CTeamTalkDlg::OnUpdateMeEnabledesktopsharing(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(TT_GetMyChannelID(ttInst)>0);
    pCmdUI->SetCheck((TT_GetFlags(ttInst) & CLIENT_DESKTOP_ACTIVE) != CLIENT_CLOSED);
}

void CTeamTalkDlg::OnMeEnabledesktopsharing()
{
    if(TT_GetFlags(ttInst) & CLIENT_DESKTOP_ACTIVE)
    {
        TT_CloseDesktopWindow(ttInst);
        KillTimer(TIMER_DESKTOPSHARE_ID);

        m_nStatusMode &= ~STATUSMODE_DESKTOP;
        TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
        if (m_xmlSettings.GetEventTTSEvents() & TTS_TOGGLE_DESKTOPTRANSMISSION)
            AddTextToSpeechMessage(LoadText(IDS_DESKTOPTXDISABLED, _T("Desktop sharing disabled")));
        return;
    }

    CDesktopShareDlg dlg(this);
    switch(m_xmlSettings.GetDesktopShareMode())
    {
    default:
    case DESKTOPSHARE_DESKTOP :
        dlg.m_bShareDesktop = TRUE;
        break;
    case DESKTOPSHARE_ACTIVE_WINDOW :
        dlg.m_bShareActive = TRUE;
        break;
    case DESKTOPSHARE_SPECIFIC_WINDOW :
        dlg.m_bShareTitle = TRUE;
        break;
    }

    if(m_xmlSettings.GetDesktopShareUpdateInterval() != UNDEFINED)
        dlg.m_nUpdateInterval = m_xmlSettings.GetDesktopShareUpdateInterval();

    if(m_xmlSettings.GetDesktopShareRgbMode() != UNDEFINED)
        dlg.m_nRGBMode = (BitmapFormat)m_xmlSettings.GetDesktopShareRgbMode();

    dlg.m_hShareWnd = m_hShareWnd;

    if(dlg.DoModal() != IDOK)
        return;

    if(dlg.m_bShareDesktop)
        m_xmlSettings.SetDesktopShareMode(DESKTOPSHARE_DESKTOP);
    if(dlg.m_bShareActive)
        m_xmlSettings.SetDesktopShareMode(DESKTOPSHARE_ACTIVE_WINDOW);
    if(dlg.m_bShareTitle)
    {
        m_xmlSettings.SetDesktopShareMode(DESKTOPSHARE_SPECIFIC_WINDOW);
        m_hShareWnd = dlg.m_hShareWnd;
    }
    m_xmlSettings.SetDesktopShareUpdateInterval(dlg.m_nUpdateInterval);
    m_xmlSettings.SetDesktopShareRgbMode(dlg.m_nRGBMode);

    SendDesktopWindow();

    if(dlg.m_bUpdateInterval)
        RestartSendDesktopWindowTimer();

    m_nStatusMode |= STATUSMODE_DESKTOP;
    TT_DoChangeStatus(ttInst, m_nStatusMode, GetMyStatusMessage());
    TransmitOn(STREAMTYPE_DESKTOP);
    if (m_xmlSettings.GetEventTTSEvents() & TTS_TOGGLE_DESKTOPTRANSMISSION)
        AddTextToSpeechMessage(LoadText(IDS_DESKTOPTXENABLED, _T("Desktop sharing enabled")));
}


void CTeamTalkDlg::OnUpdateSubscriptionsDesktopacces(CCmdUI *pCmdUI)
{
    User user;
    if(TT_GetUser(ttInst, m_wndTree.GetSelectedUser(), &user))
    {
        pCmdUI->SetCheck(user.uLocalSubscriptions & SUBSCRIBE_DESKTOPINPUT);
        pCmdUI->Enable(TRUE);
    }
    else
    {
        pCmdUI->SetCheck(FALSE);
        pCmdUI->Enable(FALSE);
    }
}


void CTeamTalkDlg::OnSubscriptionsDesktopacces()
{
    SubscribeToggle(m_wndTree.GetSelectedUser(), SUBSCRIBE_DESKTOPINPUT);
}


void CTeamTalkDlg::OnUpdateUsersAllowdesktopaccess(CCmdUI *pCmdUI)
{
    OnUpdateSubscriptionsDesktopacces(pCmdUI);
}


void CTeamTalkDlg::OnUsersAllowdesktopaccess()
{
    OnSubscriptionsDesktopacces();
}


void CTeamTalkDlg::OnUpdateUserinfoSpeakuserinfo(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(g_bSpeech &&
        (m_wndTree.GetSelectedUser()>0 || m_wndTree.GetSelectedChannel()>0));
}


void CTeamTalkDlg::OnUserinfoSpeakuserinfo()
{
    CStringList szSpeakList;

    int nID = m_wndTree.GetSelectedUser();
    if(nID>0)
    {
        User user;
        if(!m_wndTree.GetUser(nID, user))
            return;

        CString szUser, szVoice, szMute, szMediaFile, szMuteMediaFile,
            szVideoCapture, szDesktop, szChanOp = LoadText(IDS_CHANOP, _T("Channel Operator")), szMoveSelected = LoadText(IDS_MOVESELECTED, _T("Selected for move"));
        if (user.uUserType & USERTYPE_ADMIN) {
            szUser.LoadString(IDS_USERADMIN);
            TRANSLATE_ITEM(IDS_USERADMIN, szUser);
        } else {
            szUser.LoadString(IDS_USER);
            TRANSLATE_ITEM(IDS_USER, szUser);
        }

        TRANSLATE_ITEM(IDD_TAB_CHANNELOP, szChanOp);
        szVoice.LoadString(IDS_TALKING);
        szMute.LoadString(IDS_MUTE);
        szMediaFile.LoadString(IDS_STREAMING_MEDIAFILE);
        szMuteMediaFile.LoadString(IDS_MUTE_MEDIAFILE);
        szVideoCapture.LoadString(IDS_VIDEOCAPTURE);
        szDesktop.LoadString(IDS_DESKTOP);

        TRANSLATE_ITEM(IDS_TALKING, szVoice);
        TRANSLATE_ITEM(IDS_MUTE, szMute);
        TRANSLATE_ITEM(IDS_STREAMING_MEDIAFILE, szMediaFile);
        TRANSLATE_ITEM(IDS_MUTE_MEDIAFILE, szMuteMediaFile);
        TRANSLATE_ITEM(IDS_VIDEOCAPTURE, szVideoCapture);
        TRANSLATE_ITEM(IDS_DESKTOP, szDesktop);

        szSpeakList.AddTail(szUser);

        CString szStatus;

        if(m_moveusers.find(user.nUserID) != m_moveusers.end())
            szSpeakList.AddTail(szMoveSelected);

        if(TT_IsChannelOperator(ttInst, user.nUserID, user.nChannelID))
            szSpeakList.AddTail(szChanOp);

        if((user.uUserState & USERSTATE_VOICE) || (user.nUserID == TT_GetMyUserID(ttInst) && IsMyselfTalking() == TRUE))
            szSpeakList.AddTail(szVoice);
        switch(user.nStatusMode & STATUSMODE_MASK)
        {
        case STATUSMODE_AVAILABLE :
            szStatus.LoadString(IDC_RADIO_ONLINE);
            TRANSLATE_ITEM(IDC_RADIO_ONLINE, szStatus);
            break;
        case STATUSMODE_AWAY :
            szStatus.LoadString(IDC_RADIO_AWAY);
            TRANSLATE_ITEM(IDC_RADIO_AWAY, szStatus);
            break;
        case STATUSMODE_QUESTION :
            szStatus.LoadString(IDC_RADIO_QUESTION);
            TRANSLATE_ITEM(IDC_RADIO_QUESTION, szStatus);
            break;
        }
        szStatus = StripAmpersand(szStatus);
        if(szStatus.GetLength())
            szSpeakList.AddTail(szStatus);
        if(user.uUserState & USERSTATE_MUTE_VOICE)
            szSpeakList.AddTail(szMute);
        if((user.uUserState & USERSTATE_MEDIAFILE) ||
           (user.nStatusMode & STATUSMODE_STREAM_MEDIAFILE))
            szSpeakList.AddTail(szMediaFile);
        if(user.uUserState & USERSTATE_MUTE_MEDIAFILE)
            szSpeakList.AddTail(szMuteMediaFile);
        if((user.uUserState & USERSTATE_VIDEOCAPTURE) ||
           (user.nStatusMode & STATUSMODE_VIDEOTX))
            szSpeakList.AddTail(szVideoCapture);
        if((user.uUserState & USERSTATE_DESKTOP) ||
           (user.nStatusMode & STATUSMODE_DESKTOP))
            szSpeakList.AddTail(szDesktop);
    }
    else if((nID = m_wndTree.GetSelectedChannel())>0)
    {
        SpeakChannelInfo(nID);
        return;
    }

    CString szSpeak;
    for(POSITION pos=szSpeakList.GetHeadPosition();pos!=NULL;)
    {
        szSpeak += szSpeakList.GetNext(pos);
        if(pos != NULL)
            szSpeak += _T(", ");
    }
    if(szSpeak.GetLength())
        AddTextToSpeechMessage(szSpeak);
}

void CTeamTalkDlg::SpeakChannelInfo(int nChannelID)
{
    CStringList szSpeakList;
    {
        Channel chan;
        if(!m_wndTree.GetChannel(nChannelID, chan))
            return;

        CString szChannel, szPasswd, szClassroom, szTopic, szRootChan, szHidden = LoadText(IDS_HIDDEN, _T("Hidden"));
        szChannel.LoadString(IDS_CHANNEL);
        szPasswd.LoadString(IDS_PASSWORD_PROTECTED);
        szClassroom.LoadString(IDS_CLASSROOMCHANNEL);
        szRootChan.LoadString(IDS_ROOTCHANNEL);

        TRANSLATE_ITEM(IDS_CHANNEL, szChannel);
        TRANSLATE_ITEM(IDS_PASSWORD_PROTECTED, szPasswd);
        TRANSLATE_ITEM(IDS_CLASSROOMCHANNEL, szClassroom);
        TRANSLATE_ITEM(IDS_ROOTCHANNEL, szRootChan);
        TRANSLATE_ITEM(IDC_STATIC_CHTOPIC, szTopic);
        if(chan.nChannelID>0 && TT_GetRootChannelID(ttInst) == chan.nChannelID)
            szChannel += _T(" ") + szRootChan;
        else
        {
            szChannel += _T(": ");
            szChannel += chan.szName;
        }
        szTopic += _T(": ");
        szTopic += chan.szTopic;

        szSpeakList.AddTail(szChannel);
        if(chan.uChannelType & CHANNEL_CLASSROOM)
            szSpeakList.AddTail(szClassroom);
        if(chan.uChannelType & CHANNEL_HIDDEN)
            szSpeakList.AddTail(szHidden);
        if(chan.bPassword)
            szSpeakList.AddTail(szPasswd);
        if (_tcslen(chan.szTopic))
            szSpeakList.AddTail(szTopic);

        size_t nUsers = m_wndTree.GetUsers(chan.nChannelID).size();
        if (nUsers > 0)
        {
            CString szUsers;
            szUsers.Format(LoadText(IDS_CHANNELUSERSCOUNT, _T("%d users")), int(nUsers));
            szSpeakList.AddTail(szUsers);
        }

        // only admins know the files of channels they are not in
        INT32 nFiles = 0;
        if (chan.nChannelID == TT_GetMyChannelID(ttInst) || (TT_GetMyUserType(ttInst) & USERTYPE_ADMIN))
            TT_GetChannelFiles(ttInst, chan.nChannelID, NULL, &nFiles);
        if (nFiles > 0)
        {
            CString szFiles;
            szFiles.Format(LoadText(IDS_CHANNELFILESCOUNT, _T("%d files")), nFiles);
            szSpeakList.AddTail(szFiles);
        }
    }

    CString szSpeak;
    for(POSITION pos=szSpeakList.GetHeadPosition();pos!=NULL;)
    {
        szSpeak += szSpeakList.GetNext(pos);
        if(pos != NULL)
            szSpeak += _T(", ");
    }
    if(szSpeak.GetLength())
        AddTextToSpeechMessage(szSpeak);
}

void CTeamTalkDlg::OnUpdateChannelinfoSpeakchannelinfo(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(g_bSpeech && m_wndTree.GetMyChannelID()>0);
}

void CTeamTalkDlg::OnChannelinfoSpeakchannelinfo()
{
    SpeakChannelInfo(m_wndTree.GetMyChannelID());
}

void CTeamTalkDlg::OnUpdateChannelinfoSpeakchannelstate(CCmdUI *pCmdUI)
{
    pCmdUI->Enable(m_wndTree.GetMyChannelID()>0);
}

void CTeamTalkDlg::OnChannelinfoSpeakchannelstate()
{
    std::set<int> voice, mediafile, vidcap, desktop;
    int nMyChannel = m_wndTree.GetMyChannelID();
    users_t users = m_wndTree.GetUsers(nMyChannel);
    for(auto i=users.begin();i!=users.end();++i)
    {
        if (i->second.uUserState & USERSTATE_VOICE)
            voice.insert(i->first);
        if (i->second.uUserState & USERSTATE_MEDIAFILE)
            mediafile.insert(i->first);
        if (i->second.uUserState & USERSTATE_VIDEOCAPTURE)
            vidcap.insert(i->first);
        if (i->second.uUserState & USERSTATE_DESKTOP)
            desktop.insert(i->first);
    }

    CString szVoice, szMediaFile, szVideoCapture, szDesktop;

    if (voice.size())
    {
        szVoice.LoadString(IDS_TALKING);
        TRANSLATE_ITEM(IDS_TALKING, szVoice);
        szVoice += _T(": ");
        for(auto i=voice.begin();i!=voice.end();++i)    
            szVoice += GetDisplayName(users.find(*i)->second) + _T(", ");
        AddTextToSpeechMessage(szVoice);
    }
    if (mediafile.size())
    {
        szMediaFile.LoadString(IDS_STREAMING_MEDIAFILE);
        TRANSLATE_ITEM(IDS_STREAMING_MEDIAFILE, szMediaFile);
        szMediaFile += _T(": ");
        for(auto i=mediafile.begin();i!=mediafile.end();++i)    
            szMediaFile += GetDisplayName(users.find(*i)->second) + _T(", ");
        AddTextToSpeechMessage(szMediaFile);
    }
    if (vidcap.size())
    {
        szVideoCapture.LoadString(IDS_VIDEOCAPTURE);
        TRANSLATE_ITEM(IDS_VIDEOCAPTURE, szVideoCapture);
        szVideoCapture += _T(": ");
        for(auto i=vidcap.begin();i!=vidcap.end();++i)    
            szVideoCapture += GetDisplayName(users.find(*i)->second) + _T(", ");
        AddTextToSpeechMessage(szVideoCapture);
    }
    if (desktop.size())
    {
        szDesktop.LoadString(IDS_DESKTOP);
        TRANSLATE_ITEM(IDS_DESKTOP, szDesktop);
        szDesktop += _T(": ");
        for(auto i=desktop.begin();i!=desktop.end();++i)    
            szDesktop += GetDisplayName(users.find(*i)->second) + _T(", ");
        AddTextToSpeechMessage(szDesktop);
    }
}

void CTeamTalkDlg::OnHelpResetpreferencestodefault()
{
    CString szTitle, szMsg;
    szMsg.LoadString(IDS_RESETPREFERENCES);
    TRANSLATE_ITEM(IDS_RESETPREFERENCES, szMsg);

    szTitle = ExtractMenuText(ID_HELP_RESETPREFERENCESTODEFAULT,
                              LoadText(IDS_RESETPREF, _T("Reset Preferences")));
    if(MessageBox(szMsg, szTitle, MB_YESNO) == IDYES)
    {
        m_bResetSettings = TRUE;
        OnClose();

        szMsg.LoadString(IDS_RESTARTAPPLICATION);
        TRANSLATE_ITEM(IDS_RESTARTAPPLICATION, szMsg);
        MessageBox(szMsg, szTitle, MB_OK);
    }
}

void CTeamTalkDlg::OnClientNewclientinstance()
{
    std::string filename = m_xmlSettings.GetFileName();
    CString szIniPath = STR_UTF8(filename);

    // check if we are creating a new profile from a profile
    if(m_xmlSettings.GetProfileName().size())
    {
        std::smatch sm;
        if(std::regex_search(filename, sm, std::regex("(.\\d{1,2})$")) && sm.size())
        {
            szIniPath = szIniPath.Left(szIniPath.GetLength() - int(sm[1].str().size()));;
        }
    }

    // load existing profiles
    std::map<CString, CString> profiles;
    CStringList profilenames;
    const int MAX_PROFILES = 16;
    int freeno = -1;
    for(int i = 1; i <= MAX_PROFILES; i++)
    {
        CString szIniFile;
        szIniFile.Format(_T("%s.%d"), szIniPath, i);
        ClientXML settings(TT_XML_ROOTNAME);
        if(settings.LoadFile(STR_LOCAL(szIniFile)))
        {
            CString szName = STR_UTF8(settings.GetProfileName());
            profilenames.AddTail(szName);
            profiles[szName] = szIniFile;
        }
        else if(freeno < 0)
            freeno = i;
    }

    const CString szNewProfile = LoadText(IDS_NEWPROFILE, _T("New Profile")),
        szDelProfile = LoadText(IDS_DELETEPROFILE, _T("Delete Profile")),
        szCurProfile = LoadText(IDS_CURRENTPROFILE, _T("Current profile")),
        szTitle = ExtractMenuText(ID_CLIENT_NEWCLIENTINSTANCE,
                                  LoadText(IDS_NEWCLIENTINSTAN, _T("New Client Instance"))),
        szSelect = LoadText(IDS_SELECTPROFILE, _T("Select profile")),
        szProfileName = LoadText(IDS_PROFILENAME, _T("Profile name"));

    if(profiles.size() < MAX_PROFILES)
        profilenames.AddTail(szNewProfile);
    if(profiles.size() > 0)
        profilenames.AddTail(szDelProfile);
    profilenames.AddTail(szCurProfile);

    // instance using the current profile must not connect to the same latest host
    BOOL bNoConnect = FALSE;
    BOOL bOk = FALSE;
    CInputDlg profileDlg(szTitle, szSelect);
    profileDlg.m_inputList.AddHead(&profilenames);
    
    if (profileDlg.DoModal() != IDOK)
        return;

    if(profileDlg.m_szInput == szDelProfile)
    {
        RemoveString(profilenames, szNewProfile);
        RemoveString(profilenames, szDelProfile);
        RemoveString(profilenames, szCurProfile);

        CInputDlg delDlg(szTitle, szDelProfile);
        delDlg.m_inputList.AddHead(&profilenames);
        if (delDlg.DoModal() != IDOK)
            return;

        if (STR_UTF8(m_xmlSettings.GetFileName()) != profiles[delDlg.m_szInput])
        {
            DeleteFile(profiles[delDlg.m_szInput]);
        }
        return;
    }
    else if(profileDlg.m_szInput == szNewProfile)
    {
        CString szNewProfileName;
        szNewProfileName.Format(_T("%s %d"), szNewProfile, freeno);

        CInputDlg newDlg(szNewProfile, szProfileName, szNewProfileName);
        if(newDlg.DoModal() != IDOK)
            return;

        if(newDlg.m_szInput.GetLength())
        {
            CString szOldCfg = szIniPath;
            szIniPath.Format(_T("%s.%d"), szOldCfg, freeno);
            // new profile starts with blank settings unless user wants a copy of the current settings
            BOOL bLoaded = FALSE;
            ClientXML settings(TT_XML_ROOTNAME);
            if(MessageBox(LoadText(IDS_NEWPROFILECOPYSETTINGS, _T("Copy the settings of the current profile to the new profile?\r\nChoose No to start the new profile with blank settings.")),
                          szNewProfile, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
            {
                bLoaded = CopyFile(szOldCfg, szIniPath, FALSE) && settings.LoadFile(STR_LOCAL(szIniPath));
            }
            else
            {
                CString szDefPath = GetExecutableFolder() + _T("\\") + _T(SETTINGS_DEFAULT_FILE);
                if(FileExists(szDefPath) && CopyFile(szDefPath, szIniPath, FALSE))
                    bLoaded = settings.LoadFile(STR_LOCAL(szIniPath));
                if(!bLoaded)
                    bLoaded = settings.CreateFile(STR_LOCAL(szIniPath));
            }
            if(bLoaded)
            {
                settings.SetProfileName(STR_UTF8(newDlg.m_szInput));
                settings.SaveFile();
            }
        }
        else return;
    }
    else if(profileDlg.m_szInput == szCurProfile)
    {
        szIniPath = STR_UTF8(m_xmlSettings.GetFileName());
        bNoConnect = TRUE;
    }
    else
    {
        szIniPath = profiles[profileDlg.m_szInput];
    }

    TCHAR szBuff[MAX_PATH] = _T("");
    GetModuleFileName(NULL, szBuff, MAX_PATH);
    CString szCmdLine;
    szCmdLine.Format(_T(" -cfg \"%s\""), szIniPath);
    if(bNoConnect)
        szCmdLine += _T(" -noconnect");
    STARTUPINFO info;
    ZERO_STRUCT(info);
    PROCESS_INFORMATION processInfo;
    ZERO_STRUCT(processInfo);

    if (!CreateProcess(szBuff, szCmdLine.GetBuffer(), NULL, NULL, FALSE, CREATE_DEFAULT_ERROR_MODE, NULL, NULL, &info, &processInfo))
        MessageBox(szTitle, LoadText(IDS_EXECUTEFAILED, _T("Failed to execute: ")) + szCmdLine);
}
