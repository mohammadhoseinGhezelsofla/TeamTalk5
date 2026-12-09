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

#include "ChatTemplatesDlg.h"

// CChatListBox - chat history where each message is one list item

class CChatListBox : public CListBox
{
    DECLARE_DYNAMIC(CChatListBox)

public:
    CChatListBox();
    virtual ~CChatListBox();

    void AddEntry(const ChatEntry& entry);
    void ClearHistory();
    // entry of selected item or NULL
    const ChatEntry* GetCurrentEntry();

    // message edit which receives quoted replies
    CWnd* m_pReplyEdit = nullptr;

protected:
    DECLARE_MESSAGE_MAP()

    chatentries_t m_entries;
    int m_nMaxExtent = 0;

public:
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
    afx_msg void OnPopupReply();
    afx_msg void OnPopupCopy();
    afx_msg void OnPopupCopyContent();
    afx_msg void OnPopupCopyAll();
    afx_msg void OnPopupClearall();
};
