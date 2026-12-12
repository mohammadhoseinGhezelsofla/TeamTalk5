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
#include "ChatTemplatesDlg.h"

#include <map>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern TTInstance* ttInst;
extern teamtalk::ClientXML* g_pClientXML;

namespace {

struct ChatTemplateInfo
{
    const char* szKey;
    UINT nNameID;
    LPCTSTR szName;
    UINT nDefaultID;
    LPCTSTR szDefault;
};

const ChatTemplateInfo g_templates[CHATTEMPLATE_COUNT] =
{
    { "channel-message", IDS_CHATTPL_CHANNELMSG, _T("Channel message"), IDS_CHATTPLDEF_CHANNELMSG, _T("<{user}>\n{content}") },
    { "broadcast-message", IDS_CHATTPL_BROADCASTMSG, _T("Broadcast message"), IDS_CHATTPLDEF_BROADCASTMSG, _T("<{user}->BROADCAST>\n{content}") },
    { "private-message", IDS_CHATTPL_PRIVATEMSG, _T("Private message"), IDS_CHATTPLDEF_PRIVATEMSG, _T("<{user}>\n{content}") },
    { "log-message", IDS_CHATTPL_LOGMSG, _T("Log message"), IDS_CHATTPLDEF_LOGMSG, _T("* {content}") },
    { "server-name", IDS_CHATTPL_SERVERNAME, _T("Server name"), IDS_CHATTPLDEF_SERVERNAME, _T("Server name: {server}") },
    { "server-motd", IDS_CHATTPL_MOTD, _T("Message of the day"), IDS_CHATTPLDEF_MOTD, _T("MOTD: {MOTD}") },
    { "joined-channel", IDS_CHATTPL_JOINEDCHAN, _T("Joined channel"), IDS_CHATTPLDEF_JOINEDCHAN, _T("Joined new channel.\nChannel: {channelpath}") },
    { "channel-topic", IDS_CHATTPL_CHANTOPIC, _T("Channel topic"), IDS_CHATTPLDEF_CHANTOPIC, _T("Topic: {channeltopic}") },
    { "disk-quota", IDS_CHATTPL_DISKQUOTA, _T("Disk quota"), IDS_CHATTPLDEF_DISKQUOTA, _T("Disk quota: {quota}") },
};

// line breaks are stored as "\n" (backslash n) in settings and language files
CString UnescapeTemplate(CString sz)
{
    sz.Replace(_T("\\n"), _T("\n"));
    sz.Replace(_T("\r\n"), _T("\n"));
    return sz;
}

CString EscapeTemplate(CString sz)
{
    sz.Replace(_T("\r\n"), _T("\n"));
    sz.Replace(_T("\n"), _T("\\n"));
    return sz;
}

// text shown in edit control
CString ToEditText(CString sz)
{
    sz.Replace(_T("\n"), _T("\r\n"));
    return sz;
}

}

CString GetChatTemplateName(ChatTemplate tpl)
{
    return LoadText(g_templates[tpl].nNameID, g_templates[tpl].szName);
}

CString GetDefaultChatTemplate(ChatTemplate tpl)
{
    return UnescapeTemplate(LoadText(g_templates[tpl].nDefaultID, g_templates[tpl].szDefault));
}

CString GetChatTemplate(ChatTemplate tpl)
{
    CString szTemplate;
    if (g_pClientXML)
        szTemplate = UnescapeTemplate(STR_UTF8(g_pClientXML->GetChatTemplate(g_templates[tpl].szKey)));
    return szTemplate.IsEmpty() ? GetDefaultChatTemplate(tpl) : szTemplate;
}

void SetChatTemplate(ChatTemplate tpl, const CString& szTemplate)
{
    if (!g_pClientXML)
        return;
    CString sz = UnescapeTemplate(szTemplate);
    if (sz == GetDefaultChatTemplate(tpl))
        sz.Empty();
    g_pClientXML->SetChatTemplate(g_templates[tpl].szKey, STR_UTF8(EscapeTemplate(sz)));
}

chattemplatevars_t GetChatTemplateVariables(ChatTemplate tpl)
{
    chattemplatevars_t vars;
    vars.push_back({ _T("{date}"), LoadText(IDS_CHATTPLVAR_DATE, _T("Date")) });
    switch (tpl)
    {
    case CHATTEMPLATE_CHANNEL_MESSAGE :
    case CHATTEMPLATE_BROADCAST_MESSAGE :
    case CHATTEMPLATE_PRIVATE_MESSAGE :
        vars.push_back({ _T("{user}"), LoadText(IDS_CHATTPLVAR_USER, _T("Sender's nickname")) });
        vars.push_back({ _T("{content}"), LoadText(IDS_CHATTPLVAR_CONTENT, _T("Message content")) });
        break;
    case CHATTEMPLATE_LOG_MESSAGE :
        vars.push_back({ _T("{content}"), LoadText(IDS_CHATTPLVAR_CONTENT, _T("Message content")) });
        break;
    case CHATTEMPLATE_SERVER_NAME :
        vars.push_back({ _T("{server}"), LoadText(IDS_CHATTPLVAR_SERVER, _T("Server name")) });
        break;
    case CHATTEMPLATE_SERVER_MOTD :
        vars.push_back({ _T("{MOTD}"), LoadText(IDS_CHATTPLVAR_MOTD, _T("Server's message of the day")) });
        break;
    case CHATTEMPLATE_JOINED_CHANNEL :
    case CHATTEMPLATE_CHANNEL_TOPIC :
    case CHATTEMPLATE_DISK_QUOTA :
        vars.push_back({ _T("{channelpath}"), LoadText(IDS_CHATTPLVAR_CHANPATH, _T("Channel path")) });
        vars.push_back({ _T("{channelname}"), LoadText(IDS_CHATTPLVAR_CHANNAME, _T("Channel name")) });
        vars.push_back({ _T("{channeltopic}"), LoadText(IDS_CHATTPLVAR_CHANTOPIC, _T("Channel topic")) });
        vars.push_back({ _T("{quota}"), LoadText(IDS_CHATTPLVAR_QUOTA, _T("Disk quota")) });
        break;
    case CHATTEMPLATE_COUNT :
        break;
    }
    return vars;
}

CString FormatChatTemplate(ChatTemplate tpl, const chattemplatevars_t& vars)
{
    CString szLine = GetChatTemplate(tpl);
    for (const auto& v : vars)
        szLine.Replace(v.first, v.second);
    szLine.Replace(_T("\r\n"), _T("\n"));
    return szLine;
}

CString FormatDateTime(const CTime& tm, const CString& szFormat)
{
    SYSTEMTIME st = {};
    tm.GetAsSystemTime(st);

    auto localePicture = [&st](LPCTSTR szPicture)
    {
        TCHAR buf[128] = {};
        ::GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &st, szPicture, buf, _countof(buf), NULL);
        return CString(buf);
    };

    CString szResult, szNum;
    int i = 0;
    while (i < szFormat.GetLength())
    {
        TCHAR c = szFormat[i];
        if (c == '\'')
        {
            // quoted text, '' is a single quote
            int j = i + 1;
            if (j < szFormat.GetLength() && szFormat[j] == '\'')
            {
                szResult += '\'';
                i = j + 1;
                continue;
            }
            while (j < szFormat.GetLength() && szFormat[j] != '\'')
                szResult += szFormat[j++];
            i = j + 1;
            continue;
        }
        if (_tcschr(_T("dMyhHms"), c) == NULL)
        {
            szResult += c;
            ++i;
            continue;
        }
        int n = 0;
        while (i + n < szFormat.GetLength() && szFormat[i + n] == c)
            ++n;
        i += n;

        switch (c)
        {
        case 'd' :
            if (n >= 4)
                szResult += localePicture(_T("dddd"));
            else if (n == 3)
                szResult += localePicture(_T("ddd"));
            else
                szNum.Format(n == 2 ? _T("%02d") : _T("%d"), st.wDay), szResult += szNum;
            break;
        case 'M' :
            if (n >= 4)
                szResult += localePicture(_T("MMMM"));
            else if (n == 3)
                szResult += localePicture(_T("MMM"));
            else
                szNum.Format(n == 2 ? _T("%02d") : _T("%d"), st.wMonth), szResult += szNum;
            break;
        case 'y' :
            if (n >= 3)
                szNum.Format(_T("%04d"), st.wYear);
            else
                szNum.Format(_T("%02d"), st.wYear % 100);
            szResult += szNum;
            break;
        case 'h' :
        case 'H' :
            szNum.Format(n >= 2 ? _T("%02d") : _T("%d"), st.wHour), szResult += szNum;
            break;
        case 'm' :
            szNum.Format(n >= 2 ? _T("%02d") : _T("%d"), st.wMinute), szResult += szNum;
            break;
        case 's' :
            szNum.Format(n >= 2 ? _T("%02d") : _T("%d"), st.wSecond), szResult += szNum;
            break;
        }
    }
    return szResult;
}

CString GetChatTimeStamp(const CTime& tm)
{
    CString szFormat;
    if (g_pClientXML)
        szFormat = STR_UTF8(g_pClientXML->GetTimestampFormat());
    if (szFormat.IsEmpty())
        return tm.Format(LoadText(IDS_TIMELOCALE, _T("%Y-%m-%d %H:%M:%S")));
    return FormatDateTime(tm, szFormat);
}

CString FormatCompileDateTime(LPCTSTR szDate, LPCTSTR szTime)
{
    CString szRaw = CString(szDate) + _T(" ") + szTime;
    if (!IsLocalFormatEnabled())
        return szRaw;

    // __DATE__ is "Mmm dd yyyy", __TIME__ is "hh:mm:ss"
    const LPCTSTR szMonths = _T("JanFebMarAprMayJunJulAugSepOctNovDec");
    TCHAR szMonth[4] = {};
    int nDay = 0, nYear = 0, nHour = 0, nMinute = 0, nSecond = 0;
    if (_stscanf_s(szRaw, _T("%3s %d %d %d:%d:%d"), szMonth, unsigned(_countof(szMonth)), &nDay, &nYear, &nHour, &nMinute, &nSecond) != 6)
        return szRaw;
    LPCTSTR szFound = _tcsstr(szMonths, szMonth);
    if (!szFound || (szFound - szMonths) % 3)
        return szRaw;
    int nMonth = int(szFound - szMonths) / 3 + 1;
    CTime tm(nYear, nMonth, nDay, nHour, nMinute, nSecond);

    CString szFormat;
    if (g_pClientXML)
        szFormat = STR_UTF8(g_pClientXML->GetTimestampFormat());
    if (szFormat.GetLength())
        return FormatDateTime(tm, szFormat);

    SYSTEMTIME st = {};
    tm.GetAsSystemTime(st);
    TCHAR szLocalDate[128] = {}, szLocalTime[128] = {};
    if (!::GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, &st, NULL, szLocalDate, _countof(szLocalDate), NULL) ||
        !::GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &st, NULL, szLocalTime, _countof(szLocalTime)))
        return szRaw;
    return CString(szLocalDate) + _T(" ") + szLocalTime;
}

timestampvars_t GetTimestampFormatVariables()
{
    return {
        { _T("d"), LoadText(IDS_TSFVAR_D, _T("The day as a number without a leading zero (1 to 31)")) },
        { _T("dd"), LoadText(IDS_TSFVAR_DD, _T("The day as a number with a leading zero (01 to 31)")) },
        { _T("ddd"), LoadText(IDS_TSFVAR_DDD, _T("The abbreviated day name ('Mon' to 'Sun')")) },
        { _T("dddd"), LoadText(IDS_TSFVAR_DDDD, _T("The long day name ('Monday' to 'Sunday')")) },
        { _T("M"), LoadText(IDS_TSFVAR_M, _T("The month as a number without a leading zero (1 to 12)")) },
        { _T("MM"), LoadText(IDS_TSFVAR_MM, _T("The month as a number with a leading zero (01 to 12)")) },
        { _T("MMM"), LoadText(IDS_TSFVAR_MMM, _T("The abbreviated month name ('Jan' to 'Dec')")) },
        { _T("MMMM"), LoadText(IDS_TSFVAR_MMMM, _T("The long month name ('January' to 'December')")) },
        { _T("yy"), LoadText(IDS_TSFVAR_YY, _T("The year as a two digit number (00 to 99)")) },
        { _T("yyyy"), LoadText(IDS_TSFVAR_YYYY, _T("The year as a four digit number")) },
        { _T("H"), LoadText(IDS_TSFVAR_H, _T("The hour without a leading zero (0 to 23)")) },
        { _T("HH"), LoadText(IDS_TSFVAR_HH, _T("The hour with a leading zero (00 to 23)")) },
        { _T("m"), LoadText(IDS_TSFVAR_MIN, _T("The minute without a leading zero (0 to 59)")) },
        { _T("mm"), LoadText(IDS_TSFVAR_MINMIN, _T("The minute with a leading zero (00 to 59)")) },
        { _T("s"), LoadText(IDS_TSFVAR_S, _T("The second without a leading zero (0 to 59)")) },
        { _T("ss"), LoadText(IDS_TSFVAR_SS, _T("The second with a leading zero (00 to 59)")) },
    };
}

void MigrateChatTimeStamp(teamtalk::ClientXML& xmlSettings)
{
    // "Timestamp on messages" was replaced by {date} in chat templates
    if (!xmlSettings.GetMessageTimeStamp())
        return;

    const ChatTemplate tpls[] = { CHATTEMPLATE_CHANNEL_MESSAGE, CHATTEMPLATE_BROADCAST_MESSAGE,
                                  CHATTEMPLATE_PRIVATE_MESSAGE, CHATTEMPLATE_LOG_MESSAGE };
    for (auto tpl : tpls)
    {
        if (xmlSettings.GetChatTemplate(g_templates[tpl].szKey).empty())
        {
            CString szTemplate = _T("{date} ") + GetDefaultChatTemplate(tpl);
            xmlSettings.SetChatTemplate(g_templates[tpl].szKey, STR_UTF8(EscapeTemplate(szTemplate)));
        }
    }
    xmlSettings.SetMessageTimeStamp(false);
}

ChatEntry MakeMessageEntry(const CString& szNick, const MyTextMessage& msg)
{
    ChatTemplate tpl = CHATTEMPLATE_CHANNEL_MESSAGE;
    ChatEntry entry;
    switch (msg.nMsgType)
    {
    case MSGTYPE_BROADCAST :
        tpl = CHATTEMPLATE_BROADCAST_MESSAGE;
        entry.crText = RGB(255, 117, 5);
        entry.bBold = TRUE;
        break;
    case MSGTYPE_USER :
        tpl = CHATTEMPLATE_PRIVATE_MESSAGE;
        break;
    default :
        break;
    }
    entry.szLine = FormatChatTemplate(tpl, { { _T("{date}"), GetChatTimeStamp(msg.receiveTime) },
                                             { _T("{user}"), szNick },
                                             { _T("{content}"), msg.szContent } });
    entry.szSender = szNick;
    entry.szContent = msg.szContent;
    entry.bMessage = TRUE;
    return entry;
}

ChatEntry MakeLogEntry(const CString& szMsg)
{
    ChatEntry entry;
    entry.szLine = FormatChatTemplate(CHATTEMPLATE_LOG_MESSAGE, { { _T("{date}"), GetChatTimeStamp(CTime::GetCurrentTime()) },
                                                                  { _T("{content}"), szMsg } });
    entry.szContent = szMsg;
    entry.crText = RGB(127, 127, 127);
    return entry;
}

chatentries_t MakeServerInfoEntries(const CString& szServerName, const CString& szMOTD)
{
    CString szDate = GetChatTimeStamp(CTime::GetCurrentTime());
    chatentries_t entries;
    ChatEntry entry;
    entry.bBold = TRUE;
    entry.szContent = szServerName;
    entry.szLine = FormatChatTemplate(CHATTEMPLATE_SERVER_NAME, { { _T("{date}"), szDate }, { _T("{server}"), szServerName } });
    entries.push_back(entry);
    entry.szContent = szMOTD;
    entry.szLine = FormatChatTemplate(CHATTEMPLATE_SERVER_MOTD, { { _T("{date}"), szDate }, { _T("{MOTD}"), szMOTD } });
    entries.push_back(entry);
    return entries;
}

chatentries_t MakeChannelInfoEntries(int nChannelID)
{
    Channel chan = {};
    TCHAR szChanPath[TT_STRLEN] = {};
    TT_GetChannel(ttInst, nChannelID, &chan);
    TT_GetChannelPath(ttInst, nChannelID, szChanPath);

    CString szDiskQuota;
    szDiskQuota.Format(_T("%I64d"), chan.nDiskQuota / 1024);
    szDiskQuota += LoadText(IDS_CHATRICHKBYTES, _T(" KBytes"));
    if (IsLocalFormatEnabled())
        szDiskQuota = FormatByteSize(chan.nDiskQuota);

    chattemplatevars_t vars = { { _T("{date}"), GetChatTimeStamp(CTime::GetCurrentTime()) },
                                { _T("{channelpath}"), szChanPath },
                                { _T("{channelname}"), chan.szName },
                                { _T("{channeltopic}"), chan.szTopic },
                                { _T("{quota}"), szDiskQuota } };

    chatentries_t entries;
    ChatEntry entry;
    entry.bBold = TRUE;
    entry.crText = RGB(0, 123, 36);
    entry.szContent = szChanPath;
    entry.szLine = FormatChatTemplate(CHATTEMPLATE_JOINED_CHANNEL, vars);
    entries.push_back(entry);

    entry.bBold = FALSE;
    entry.crText = RGB(0, 105, 221);
    entry.szContent = chan.szTopic;
    entry.szLine = FormatChatTemplate(CHATTEMPLATE_CHANNEL_TOPIC, vars);
    entries.push_back(entry);

    entry.crText = RGB(175, 51, 59);
    entry.szContent = szDiskQuota;
    entry.szLine = FormatChatTemplate(CHATTEMPLATE_DISK_QUOTA, vars);
    entries.push_back(entry);
    return entries;
}

BOOL ReplyToChatEntry(const ChatEntry& entry, CWnd* pEdit)
{
    if (!entry.bMessage || !pEdit || !pEdit->GetSafeHwnd() || !pEdit->IsWindowEnabled())
        return FALSE;

    // collapse whitespace like QString::simplified()
    CString szContent;
    BOOL bSpace = FALSE;
    for (int i = 0; i < entry.szContent.GetLength(); ++i)
    {
        TCHAR c = entry.szContent[i];
        if (_istspace(c))
            bSpace = TRUE;
        else
        {
            if (bSpace && !szContent.IsEmpty())
                szContent += ' ';
            bSpace = FALSE;
            szContent += c;
        }
    }

    CString szPrefix;
    szPrefix.Format(_T("> %s: %s | "), entry.szSender.GetString(), szContent.GetString());

    // previous quote inserted in this edit
    static std::map<HWND, CString> prefixes;
    CString& szPrevious = prefixes[pEdit->GetSafeHwnd()];

    CString szDraft;
    pEdit->GetWindowText(szDraft);
    if (!szPrevious.IsEmpty() && szDraft.Left(szPrevious.GetLength()) == szPrevious)
        szDraft = szDraft.Mid(szPrevious.GetLength());
    szPrevious = szPrefix;

    CString szText = szPrefix + szDraft;
    pEdit->SetWindowText(szText);
    pEdit->SetFocus();
    pEdit->SendMessage(EM_SETSEL, szText.GetLength(), szText.GetLength());
    return TRUE;
}

CString JoinChatEntries(const chatentries_t& entries)
{
    CString szText;
    for (const auto& entry : entries)
    {
        CString szLine = entry.szLine;
        szLine.Replace(_T("\n"), _T("\r\n"));
        szText += szLine + _T("\r\n");
    }
    return szText;
}

// CChatTemplatesDlg dialog

IMPLEMENT_DYNAMIC(CChatTemplatesDlg, CDialog)

CChatTemplatesDlg::CChatTemplatesDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CChatTemplatesDlg::IDD, pParent)
{
    for (int i = 0; i < CHATTEMPLATE_COUNT; ++i)
        m_szTemplates[i] = GetChatTemplate(ChatTemplate(i));
}

CChatTemplatesDlg::~CChatTemplatesDlg()
{
}

void CChatTemplatesDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_CHATTEMPLATES, m_wndTypes);
    DDX_Control(pDX, IDC_EDIT_CHATTEMPLATE, m_wndTemplate);
    DDX_Control(pDX, IDC_STATIC_CHATTEMPLATE, m_wndTemplateLabel);
}

BEGIN_MESSAGE_MAP(CChatTemplatesDlg, CDialog)
    ON_LBN_SELCHANGE(IDC_LIST_CHATTEMPLATES, OnLbnSelchangeListTypes)
    ON_BN_CLICKED(IDC_BUTTON_CHATTEMPLATEVARS, OnBnClickedButtonVariables)
    ON_BN_CLICKED(IDC_BUTTON_CHATTEMPLATEDEFAULT, OnBnClickedButtonDefault)
    ON_BN_CLICKED(IDC_BUTTON_CHATTEMPLATEDEFAULTALL, OnBnClickedButtonDefaultAll)
END_MESSAGE_MAP()

BOOL CChatTemplatesDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    InstallFocusSafeList(m_wndTypes.GetSafeHwnd(), TRUE);

    for (int i = 0; i < CHATTEMPLATE_COUNT; ++i)
        m_wndTypes.SetItemData(m_wndTypes.AddString(GetChatTemplateName(ChatTemplate(i))), i);
    m_wndTypes.SetCurSel(0);
    ShowCurrent();

    RestoreDialogPlacement(this, "chattemplates");

    return TRUE;
}

void CChatTemplatesDlg::SaveCurrent()
{
    if (m_nCurrent < 0)
        return;
    CString szText;
    m_wndTemplate.GetWindowText(szText);
    m_szTemplates[m_nCurrent] = UnescapeTemplate(szText);
}

void CChatTemplatesDlg::ShowCurrent()
{
    int nSel = m_wndTypes.GetCurSel();
    m_nCurrent = nSel >= 0 ? int(m_wndTypes.GetItemData(nSel)) : -1;
    if (m_nCurrent < 0)
        return;

    CString szLabel;
    szLabel.Format(LoadText(IDS_CHATTPLTEMPLATEFOR, _T("Template for \"%s\"")), GetChatTemplateName(ChatTemplate(m_nCurrent)).GetString());
    m_wndTemplateLabel.SetWindowText(szLabel);
    SetAccessibleName(m_wndTemplate, szLabel);
    m_wndTemplate.SetWindowText(ToEditText(m_szTemplates[m_nCurrent]));
}

void CChatTemplatesDlg::OnLbnSelchangeListTypes()
{
    SaveCurrent();
    ShowCurrent();
}

void CChatTemplatesDlg::OnBnClickedButtonVariables()
{
    if (m_nCurrent < 0)
        return;

    chattemplatevars_t vars = GetChatTemplateVariables(ChatTemplate(m_nCurrent));
    CMenu menu;
    menu.CreatePopupMenu();
    for (size_t i = 0; i < vars.size(); ++i)
        menu.AppendMenu(MF_STRING, i + 1, vars[i].second + _T("\t") + vars[i].first);

    CRect rect;
    GetDlgItem(IDC_BUTTON_CHATTEMPLATEVARS)->GetWindowRect(&rect);
    UINT uCmd = menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RETURNCMD | TPM_NONOTIFY, rect.left, rect.bottom, this);
    if (uCmd > 0 && uCmd <= vars.size())
    {
        m_wndTemplate.SetFocus();
        m_wndTemplate.ReplaceSel(vars[uCmd - 1].first, TRUE);
    }
}

void CChatTemplatesDlg::OnBnClickedButtonDefault()
{
    if (m_nCurrent < 0)
        return;
    m_szTemplates[m_nCurrent] = GetDefaultChatTemplate(ChatTemplate(m_nCurrent));
    m_wndTemplate.SetWindowText(ToEditText(m_szTemplates[m_nCurrent]));
    m_wndTemplate.SetFocus();
}

void CChatTemplatesDlg::OnBnClickedButtonDefaultAll()
{
    CString szTitle;
    GetWindowText(szTitle);
    if (MessageBox(LoadText(IDS_CHATTPLRESTOREALL, _T("Are you sure you want to restore all chat templates to default values?")),
                   szTitle, MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    for (int i = 0; i < CHATTEMPLATE_COUNT; ++i)
        m_szTemplates[i] = GetDefaultChatTemplate(ChatTemplate(i));
    if (m_nCurrent >= 0)
        m_wndTemplate.SetWindowText(ToEditText(m_szTemplates[m_nCurrent]));
}

void CChatTemplatesDlg::OnOK()
{
    SaveCurrent();
    for (int i = 0; i < CHATTEMPLATE_COUNT; ++i)
        SetChatTemplate(ChatTemplate(i), m_szTemplates[i]);
    SaveDialogPlacement(this, "chattemplates");
    CDialog::OnOK();
}
