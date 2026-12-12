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
#include "CustomMessagesDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern teamtalk::ClientXML* g_pClientXML;

enum
{
    MSGVAR_USER         = 0x0001,
    MSGVAR_USERNAME     = 0x0002,
    MSGVAR_SERVER       = 0x0004,
    MSGVAR_CHANNEL      = 0x0008,
    MSGVAR_MESSAGE      = 0x0010,
    MSGVAR_TYPE         = 0x0020,
    MSGVAR_STATE        = 0x0040,
    MSGVAR_FILENAME     = 0x0080,
    MSGVAR_FILE         = 0x0100,
    MSGVAR_FILESIZE     = 0x0200,
};

struct CustomMessageInfo
{
    const char* szKey;
    BOOL bTTS;
    int nNameID;
    LPCTSTR szName;
    // default template is Format(LoadText(nDefaultID), szArg1, szArg2)
    int nDefaultID;
    LPCTSTR szDefault;
    LPCTSTR szArg1;
    LPCTSTR szArg2;
    UINT uVars;
};

static const CustomMessageInfo g_CustomMessages[CMSG_COUNT] =
{
    { "tts-user-loggedin", TRUE, IDS_PROPPAGE_USERLOGIN, _T("User logged in"),
      IDS_USERLOGIN, _T("%s has logged in"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_SERVER },
    { "tts-user-loggedout", TRUE, IDS_PROPPAGE_USERLOGOUT, _T("User logged out"),
      IDS_USERLOGOUT, _T("%s has logged out"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_SERVER },
    { "tts-user-joined", TRUE, IDS_PROPPAGE_USERJOINED, _T("User joined channel"),
      IDS_USERJOINEDCHANNEL, _T("%s joined channel %s"), _T("{user}"), _T("{channel}"), MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_CHANNEL },
    { "tts-user-left", TRUE, IDS_PROPPAGE_USERLEFT, _T("User left channel"),
      IDS_USERLEFTCHANNEL, _T("%s left channel %s"), _T("{user}"), _T("{channel}"), MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_CHANNEL },
    { "tts-user-joined-same", TRUE, IDS_PROPPAGE_USERJOINED_SAME, _T("User joined current channel"),
      IDS_CHANNEL_JOINED, _T("%s joined channel"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME },
    { "tts-user-left-same", TRUE, IDS_PROPPAGE_USERLEFT_SAME, _T("User left current channel"),
      IDS_CHANNEL_LEFT, _T("%s left channel"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME },
    { "tts-private-message", TRUE, IDS_PROPPAGE_TXTMSG_PRIV, _T("Private text messages"),
      IDS_USERTEXTMSG, _T("Text message from %s. %s"), _T("{user}"), _T("{message}"), MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_MESSAGE | MSGVAR_SERVER },
    { "tts-channel-message", TRUE, IDS_PROPPAGE_TXTMSG_CHAN, _T("Channel text messages"),
      IDS_CHANTEXTMSG, _T("Channel message from %s. %s"), _T("{user}"), _T("{message}"), MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_MESSAGE | MSGVAR_SERVER },
    { "tts-channel-message-sent", TRUE, IDS_CMSG_CHANMSGSENT, _T("Channel text message sent"),
      IDS_CHANTEXTMSGSEND, _T("Channel message sent: %s"), _T("{message}"), NULL, MSGVAR_MESSAGE },
    { "tts-broadcast-message", TRUE, IDS_PROPPAGE_TXTMSG_BCAST, _T("Broadcast text messages"),
      IDS_BCASTTEXTMSG, _T("Broadcast message from %s. %s"), _T("{user}"), _T("{message}"), MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_MESSAGE | MSGVAR_SERVER },
    { "tts-typing", TRUE, IDS_PROPPAGE_TXTMSG_TYPING_GLOBAL, _T("User is typing a private text message"),
      IDS_USERTYPING, _T("%s is typing"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME },
    { "tts-question-mode", TRUE, IDS_PROPPAGE_QUESTIONMODE, _T("User enabled question mode"),
      IDS_USERQUESTIONMODE, _T("%s set question mode"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_SERVER },
    { "tts-subscription", TRUE, IDS_PROPPAGE_SUB_CHANGE, _T("Subscription changes"),
      IDS_CMSG_DEF_SUBCHANGE, _T("{user} changed subscription \"{type}\" to: {state}"), NULL, NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_TYPE | MSGVAR_STATE },
    { "tts-classroom", TRUE, IDS_PROPPAGE_CLASSROOM_CHANGE, _T("Classroom changes"),
      IDS_CMSG_DEF_CLASSROOM, _T("Transmission \"{type}\" {state} for {user}"), NULL, NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_TYPE | MSGVAR_STATE },
    { "tts-file-added", TRUE, IDS_FILEADD, _T("File added"),
      IDS_FILEADDBY, _T("File %s added by %s"), _T("{filename}"), _T("{user}"), MSGVAR_FILENAME | MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_FILESIZE },
    { "tts-file-removed", TRUE, IDS_FILERM, _T("File removed"),
      IDS_FILEREMOVEDBY, _T("Removed file %s created by %s"), _T("{file}"), _T("{user}"), MSGVAR_FILE | MSGVAR_USER | MSGVAR_USERNAME },

    { "history-user-loggedin", FALSE, IDS_PROPPAGE_USERLOGIN, _T("User logged in"),
      IDS_USERLOGIN, _T("%s has logged in"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_SERVER },
    { "history-user-loggedout", FALSE, IDS_PROPPAGE_USERLOGOUT, _T("User logged out"),
      IDS_USERLOGOUT, _T("%s has logged out"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_SERVER },
    { "history-user-joined", FALSE, IDS_PROPPAGE_USERJOINED, _T("User joined channel"),
      IDS_USERJOINEDCHANNEL, _T("%s joined channel %s"), _T("{user}"), _T("{channel}"), MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_CHANNEL },
    { "history-user-left", FALSE, IDS_PROPPAGE_USERLEFT, _T("User left channel"),
      IDS_USERLEFTCHANNEL, _T("%s left channel %s"), _T("{user}"), _T("{channel}"), MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_CHANNEL },
    { "history-user-joined-same", FALSE, IDS_PROPPAGE_USERJOINED_SAME, _T("User joined current channel"),
      IDS_CHANNEL_JOINED, _T("%s joined channel"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME },
    { "history-user-left-same", FALSE, IDS_PROPPAGE_USERLEFT_SAME, _T("User left current channel"),
      IDS_CHANNEL_LEFT, _T("%s left channel"), _T("{user}"), NULL, MSGVAR_USER | MSGVAR_USERNAME },
    { "history-subscription", FALSE, IDS_PROPPAGE_SUB_CHANGE, _T("Subscription changes"),
      IDS_CMSG_DEF_SUBCHANGE, _T("{user} changed subscription \"{type}\" to: {state}"), NULL, NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_TYPE | MSGVAR_STATE },
    { "history-classroom", FALSE, IDS_PROPPAGE_CLASSROOM_CHANGE, _T("Classroom changes"),
      IDS_CMSG_DEF_CLASSROOM, _T("Transmission \"{type}\" {state} for {user}"), NULL, NULL, MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_TYPE | MSGVAR_STATE },
    { "history-file-added", FALSE, IDS_FILEADD, _T("File added"),
      IDS_FILEADDBY, _T("File %s added by %s"), _T("{filename}"), _T("{user}"), MSGVAR_FILENAME | MSGVAR_USER | MSGVAR_USERNAME | MSGVAR_FILESIZE },
    { "history-file-removed", FALSE, IDS_FILERM, _T("File removed"),
      IDS_FILEREMOVEDBY, _T("Removed file %s created by %s"), _T("{file}"), _T("{user}"), MSGVAR_FILE | MSGVAR_USER | MSGVAR_USERNAME },
};

CString GetCustomMessageDefault(CustomMessage id)
{
    ASSERT(id >= 0 && id < CMSG_COUNT);
    const CustomMessageInfo& info = g_CustomMessages[id];
    CString szFormat = LoadText(info.nDefaultID, info.szDefault);
    if (!info.szArg1)
        return szFormat;
    CString szResult;
    szResult.Format(szFormat, info.szArg1, info.szArg2 ? info.szArg2 : _T(""));
    return szResult;
}

CString GetCustomMessageTemplate(CustomMessage id)
{
    ASSERT(id >= 0 && id < CMSG_COUNT);
    if (g_pClientXML)
    {
        CString szTemplate = STR_UTF8(g_pClientXML->GetCustomMessage(g_CustomMessages[id].szKey));
        if (szTemplate.GetLength())
            return szTemplate;
    }
    return GetCustomMessageDefault(id);
}

void SetCustomMessageTemplate(CustomMessage id, const CString& szTemplate)
{
    ASSERT(id >= 0 && id < CMSG_COUNT);
    if (!g_pClientXML)
        return;
    if (szTemplate.IsEmpty() || szTemplate == GetCustomMessageDefault(id))
        g_pClientXML->SetCustomMessage(g_CustomMessages[id].szKey, std::string());
    else
        g_pClientXML->SetCustomMessage(g_CustomMessages[id].szKey, STR_UTF8(szTemplate));
}

BOOL IsCustomMessageCustomized(CustomMessage id)
{
    ASSERT(id >= 0 && id < CMSG_COUNT);
    return g_pClientXML && g_pClientXML->GetCustomMessage(g_CustomMessages[id].szKey).size();
}

BOOL HasCustomMessages()
{
    for (int i = 0; i < CMSG_COUNT; ++i)
    {
        if (IsCustomMessageCustomized(CustomMessage(i)))
            return TRUE;
    }
    return FALSE;
}

void ResetCustomMessages()
{
    for (int i = 0; i < CMSG_COUNT; ++i)
        SetCustomMessageTemplate(CustomMessage(i), CString());
}

CString GetCustomMessage(CustomMessage id, const msgvars_t& vars, const CString& szBuiltIn)
{
    // not customized messages use Classic's built-in message so it remains translated
    if (!IsCustomMessageCustomized(id))
        return szBuiltIn;

    CString szMessage = GetCustomMessageTemplate(id);
    for (const auto& v : vars)
        szMessage.Replace(v.first, v.second);
    return szMessage;
}

// CCustomMessagesDlg dialog

IMPLEMENT_DYNAMIC(CCustomMessagesDlg, CDialog)

CCustomMessagesDlg::CCustomMessagesDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CCustomMessagesDlg::IDD, pParent)
    , m_nCurrent(-1)
{
}

CCustomMessagesDlg::~CCustomMessagesDlg()
{
}

void CCustomMessagesDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_CUSTOMMSG, m_wndEvents);
    DDX_Control(pDX, IDC_EDIT_CUSTOMMSG, m_wndMessage);
    DDX_Control(pDX, IDC_EDIT_CUSTOMMSGVARS, m_wndVariables);
}

BEGIN_MESSAGE_MAP(CCustomMessagesDlg, CDialog)
    ON_LBN_SELCHANGE(IDC_LIST_CUSTOMMSG, &CCustomMessagesDlg::OnLbnSelchangeListCustommsg)
    ON_BN_CLICKED(IDC_BUTTON_CUSTOMMSGDEFAULT, &CCustomMessagesDlg::OnBnClickedButtonCustommsgdefault)
    ON_BN_CLICKED(IDC_BUTTON_CUSTOMMSGALLDEFAULTS, &CCustomMessagesDlg::OnBnClickedButtonCustommsgalldefaults)
END_MESSAGE_MAP()

// CCustomMessagesDlg message handlers

BOOL CCustomMessagesDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    InstallFocusSafeList(m_wndEvents.GetSafeHwnd(), TRUE);

    CString szTTS = LoadText(IDS_CMSG_TTSPREFIX, _T("Text-to-speech: %s"));
    CString szHistory = LoadText(IDS_CMSG_HISTORYPREFIX, _T("Chat history: %s"));
    for (int i = 0; i < CMSG_COUNT; ++i)
    {
        const CustomMessageInfo& info = g_CustomMessages[i];
        CString szName;
        szName.Format(info.bTTS ? szTTS : szHistory, LoadText(info.nNameID, info.szName).GetString());
        int nIndex = m_wndEvents.AddString(szName);
        m_wndEvents.SetItemData(nIndex, i);
        m_templates.push_back(GetCustomMessageTemplate(CustomMessage(i)));
    }

    m_wndMessage.LimitText(TT_STRLEN - 1);
    m_wndEvents.SetCurSel(0);
    ShowCurrent();

    return TRUE;  // return TRUE unless you set the focus to a control
}

void CCustomMessagesDlg::StoreCurrent()
{
    if (m_nCurrent >= 0 && m_nCurrent < int(m_templates.size()))
        m_wndMessage.GetWindowText(m_templates[m_nCurrent]);
}

void CCustomMessagesDlg::ShowCurrent()
{
    int nSel = m_wndEvents.GetCurSel();
    m_nCurrent = nSel >= 0 ? int(m_wndEvents.GetItemData(nSel)) : -1;
    if (m_nCurrent < 0)
    {
        m_wndMessage.SetWindowText(_T(""));
        m_wndVariables.SetWindowText(_T(""));
        return;
    }

    m_wndMessage.SetWindowText(m_templates[m_nCurrent]);

    static const struct { UINT uVar; LPCTSTR szVar; int nID; LPCTSTR szDesc; } vars[] =
    {
        { MSGVAR_USER, _T("{user}"), IDS_CMSG_VAR_USER, _T("User's nickname") },
        { MSGVAR_USERNAME, _T("{username}"), IDS_CMSG_VAR_USERNAME, _T("User's username") },
        { MSGVAR_SERVER, _T("{server}"), IDS_CMSG_VAR_SERVER, _T("Server name") },
        { MSGVAR_CHANNEL, _T("{channel}"), IDS_CMSG_VAR_CHANNEL, _T("Channel name") },
        { MSGVAR_MESSAGE, _T("{message}"), IDS_CMSG_VAR_MESSAGE, _T("Message content") },
        { MSGVAR_TYPE, _T("{type}"), IDS_CMSG_VAR_TYPE, _T("Subscription or transmission type") },
        { MSGVAR_STATE, _T("{state}"), IDS_CMSG_VAR_STATE, _T("New state") },
        { MSGVAR_FILENAME, _T("{filename}"), IDS_CMSG_VAR_FILENAME, _T("File name") },
        { MSGVAR_FILE, _T("{file}"), IDS_CMSG_VAR_FILENAME, _T("File name") },
        { MSGVAR_FILESIZE, _T("{filesize}"), IDS_CMSG_VAR_FILESIZE, _T("File size") },
    };
    CString szVars;
    for (const auto& v : vars)
    {
        if (g_CustomMessages[m_nCurrent].uVars & v.uVar)
            szVars += CString(v.szVar) + _T(": ") + LoadText(v.nID, v.szDesc) + _T("\r\n");
    }
    szVars.TrimRight();
    m_wndVariables.SetWindowText(szVars);
}

void CCustomMessagesDlg::OnLbnSelchangeListCustommsg()
{
    StoreCurrent();
    ShowCurrent();
}

void CCustomMessagesDlg::OnBnClickedButtonCustommsgdefault()
{
    if (m_nCurrent < 0)
        return;
    m_templates[m_nCurrent] = GetCustomMessageDefault(CustomMessage(m_nCurrent));
    m_wndMessage.SetWindowText(m_templates[m_nCurrent]);
}

void CCustomMessagesDlg::OnBnClickedButtonCustommsgalldefaults()
{
    for (int i = 0; i < int(m_templates.size()); ++i)
        m_templates[i] = GetCustomMessageDefault(CustomMessage(i));
    if (m_nCurrent >= 0)
        m_wndMessage.SetWindowText(m_templates[m_nCurrent]);
}

void CCustomMessagesDlg::OnOK()
{
    StoreCurrent();
    for (int i = 0; i < int(m_templates.size()); ++i)
        SetCustomMessageTemplate(CustomMessage(i), m_templates[i]);
    CDialog::OnOK();
}
