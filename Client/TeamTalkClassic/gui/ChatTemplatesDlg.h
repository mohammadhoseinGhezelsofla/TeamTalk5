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

#include <vector>
#include <utility>

enum ChatTemplate
{
    CHATTEMPLATE_CHANNEL_MESSAGE,
    CHATTEMPLATE_BROADCAST_MESSAGE,
    CHATTEMPLATE_PRIVATE_MESSAGE,
    CHATTEMPLATE_LOG_MESSAGE,
    CHATTEMPLATE_SERVER_NAME,
    CHATTEMPLATE_SERVER_MOTD,
    CHATTEMPLATE_JOINED_CHANNEL,
    CHATTEMPLATE_CHANNEL_TOPIC,
    CHATTEMPLATE_DISK_QUOTA,
    CHATTEMPLATE_COUNT
};

// variable -> value (or description)
typedef std::vector< std::pair<CString, CString> > chattemplatevars_t;

CString GetChatTemplateName(ChatTemplate tpl);
CString GetDefaultChatTemplate(ChatTemplate tpl);
// custom template or default if not customized
CString GetChatTemplate(ChatTemplate tpl);
// empty or default template resets to default
void SetChatTemplate(ChatTemplate tpl, const CString& szTemplate);
// variable -> description
chattemplatevars_t GetChatTemplateVariables(ChatTemplate tpl);
// template with variables replaced. Line breaks are "\n"
CString FormatChatTemplate(ChatTemplate tpl, const chattemplatevars_t& vars);
// format date/time using Qt-style format, e.g. "yyyy-MM-dd HH:mm:ss"
CString FormatDateTime(const CTime& tm, const CString& szFormat);
// value of {date} (uses timestamp format setting)
CString GetChatTimeStamp(const CTime& tm);
// __DATE__ and __TIME__ in user's format
CString FormatCompileDateTime(LPCTSTR szDate, LPCTSTR szTime);
// format token -> description
typedef std::vector< std::pair<CString, CString> > timestampvars_t;
timestampvars_t GetTimestampFormatVariables();
// replace the old "message-timestamp" setting by chat templates
void MigrateChatTimeStamp(teamtalk::ClientXML& xmlSettings);

// one entry (line or message) in the chat history
struct ChatEntry
{
    CString szLine;       // formatted text, line breaks are "\n"
    CString szSender;     // sender of text message
    CString szContent;    // message content only
    BOOL bMessage = FALSE; // text message (can be replied to)
    COLORREF crText = RGB(0, 0, 0);
    BOOL bBold = FALSE;
};
typedef std::vector<ChatEntry> chatentries_t;

ChatEntry MakeMessageEntry(const CString& szNick, const MyTextMessage& msg);
ChatEntry MakeLogEntry(const CString& szMsg);
chatentries_t MakeServerInfoEntries(const CString& szServerName, const CString& szMOTD);
chatentries_t MakeChannelInfoEntries(int nChannelID);

// quote message as "> sender: content | " at the start of the message
// edit (replacing a previous quote)
BOOL ReplyToChatEntry(const ChatEntry& entry, CWnd* pEdit);
// all entries as text, one line per entry
CString JoinChatEntries(const chatentries_t& entries);

// CChatTemplatesDlg dialog

class CChatTemplatesDlg : public CDialog
{
    DECLARE_DYNAMIC(CChatTemplatesDlg)

public:
    CChatTemplatesDlg(CWnd* pParent = NULL);   // standard constructor
    virtual ~CChatTemplatesDlg();

// Dialog Data
    enum { IDD = IDD_DIALOG_CHATTEMPLATES };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL OnInitDialog();
    virtual void OnOK();

    void SaveCurrent();
    void ShowCurrent();

    DECLARE_MESSAGE_MAP()

    CString m_szTemplates[CHATTEMPLATE_COUNT];
    int m_nCurrent = -1;

    CListBox m_wndTypes;
    CEdit m_wndTemplate;
    CStatic m_wndTemplateLabel;
    afx_msg void OnLbnSelchangeListTypes();
    afx_msg void OnBnClickedButtonVariables();
    afx_msg void OnBnClickedButtonDefault();
    afx_msg void OnBnClickedButtonDefaultAll();
};
