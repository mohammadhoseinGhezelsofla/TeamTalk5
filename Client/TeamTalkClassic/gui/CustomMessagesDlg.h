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

#include <map>
#include <vector>

// Customizable Text-To-Speech and chat history messages
enum CustomMessage
{
    CMSG_TTS_USER_LOGGEDIN,
    CMSG_TTS_USER_LOGGEDOUT,
    CMSG_TTS_USER_JOINED,
    CMSG_TTS_USER_LEFT,
    CMSG_TTS_USER_JOINED_SAME,
    CMSG_TTS_USER_LEFT_SAME,
    CMSG_TTS_PRIVATEMSG,
    CMSG_TTS_CHANNELMSG,
    CMSG_TTS_CHANNELMSGSEND,
    CMSG_TTS_BROADCASTMSG,
    CMSG_TTS_TYPING,
    CMSG_TTS_QUESTIONMODE,
    CMSG_TTS_SUBCHANGE,
    CMSG_TTS_CLASSROOM,
    CMSG_TTS_FILE_ADDED,
    CMSG_TTS_FILE_REMOVED,

    CMSG_HISTORY_USER_LOGGEDIN,
    CMSG_HISTORY_USER_LOGGEDOUT,
    CMSG_HISTORY_USER_JOINED,
    CMSG_HISTORY_USER_LEFT,
    CMSG_HISTORY_USER_JOINED_SAME,
    CMSG_HISTORY_USER_LEFT_SAME,
    CMSG_HISTORY_SUBCHANGE,
    CMSG_HISTORY_CLASSROOM,
    CMSG_HISTORY_FILE_ADDED,
    CMSG_HISTORY_FILE_REMOVED,

    CMSG_COUNT
};

// variable name, e.g. "{user}", to value
typedef std::map<CString, CString> msgvars_t;

// Default template of message, i.e. Classic's built-in (translated) message with variables
CString GetCustomMessageDefault(CustomMessage id);
// Stored template or default template if not customized
CString GetCustomMessageTemplate(CustomMessage id);
// Store template. Template equal to default (or empty) is stored as not customized
void SetCustomMessageTemplate(CustomMessage id, const CString& szTemplate);
BOOL IsCustomMessageCustomized(CustomMessage id);
BOOL HasCustomMessages();
void ResetCustomMessages();
// Returns 'szBuiltIn' if message is not customized, otherwise customized template with 'vars' replaced
CString GetCustomMessage(CustomMessage id, const msgvars_t& vars, const CString& szBuiltIn);

// CCustomMessagesDlg dialog

class CCustomMessagesDlg : public CDialog
{
    DECLARE_DYNAMIC(CCustomMessagesDlg)

public:
    CCustomMessagesDlg(CWnd* pParent = NULL);   // standard constructor
    virtual ~CCustomMessagesDlg();

// Dialog Data
    enum { IDD = IDD_DIALOG_CUSTOMMESSAGES };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL OnInitDialog();
    virtual void OnOK();

    void StoreCurrent();
    void ShowCurrent();

    DECLARE_MESSAGE_MAP()

    CListBox m_wndEvents;
    CEdit m_wndMessage;
    CEdit m_wndVariables;
    std::vector<CString> m_templates;
    int m_nCurrent;

    afx_msg void OnLbnSelchangeListCustommsg();
    afx_msg void OnBnClickedButtonCustommsgdefault();
    afx_msg void OnBnClickedButtonCustommsgalldefaults();
};
