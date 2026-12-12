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
#include "ChatListBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// CChatListBox

IMPLEMENT_DYNAMIC(CChatListBox, CListBox)

CChatListBox::CChatListBox()
{
}

CChatListBox::~CChatListBox()
{
}

BEGIN_MESSAGE_MAP(CChatListBox, CListBox)
    ON_WM_CONTEXTMENU()
    ON_COMMAND(ID_POPUP_REPLY, OnPopupReply)
    ON_COMMAND(ID_POPUP_COPY, OnPopupCopy)
    ON_COMMAND(ID_POPUP_COPYCONTENT, OnPopupCopyContent)
    ON_COMMAND(ID_POPUP_COPYALL, OnPopupCopyAll)
    ON_COMMAND(ID_POPUP_CLEARALL, OnPopupClearall)
END_MESSAGE_MAP()

void CChatListBox::AddEntry(const ChatEntry& entry)
{
    if (!GetSafeHwnd())
        return;

    // a list item is a single line
    CString szItem = entry.szLine;
    szItem.Replace(_T("\r\n"), _T("\n"));
    szItem.Replace(_T("\n"), _T(" "));

    int nCount = GetCount();
    int nSel = GetCurSel();
    int nIndex = AddString(szItem);
    if (nIndex < 0)
        return;
    m_entries.push_back(entry);

    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(GetFont());
    int cx = dc.GetTextExtent(szItem).cx + 8;
    dc.SelectObject(pOldFont);
    if (cx > m_nMaxExtent)
    {
        m_nMaxExtent = cx;
        SetHorizontalExtent(m_nMaxExtent);
    }

    // follow new messages unless the user has moved up in the history
    if (nSel == LB_ERR || nSel == nCount - 1)
    {
        SetCurSel(nIndex);
        SetTopIndex(nIndex);
    }
}

void CChatListBox::ClearHistory()
{
    ResetContent();
    m_entries.clear();
    m_nMaxExtent = 0;
    SetHorizontalExtent(0);
}

const ChatEntry* CChatListBox::GetCurrentEntry()
{
    int nSel = GetCurSel();
    if (nSel < 0 || nSel >= int(m_entries.size()))
        return NULL;
    return &m_entries[nSel];
}

BOOL CChatListBox::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN && pMsg->hwnd == m_hWnd)
    {
        BOOL bCtrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        BOOL bShift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        BOOL bAlt = (GetKeyState(VK_MENU) & 0x8000) != 0;
        if (pMsg->wParam == 'R' && bCtrl && !bShift && !bAlt)
        {
            OnPopupReply();
            return TRUE;
        }
        if (pMsg->wParam == 'C' && bCtrl && bShift && !bAlt)
        {
            OnPopupCopyContent();
            return TRUE;
        }
        if (pMsg->wParam == 'C' && bCtrl && bShift && bAlt)
        {
            OnPopupCopyAll();
            return TRUE;
        }
        if (pMsg->wParam == 'C' && bCtrl && !bShift && !bAlt)
        {
            OnPopupCopy();
            return TRUE;
        }
    }
    return CListBox::PreTranslateMessage(pMsg);
}

void CChatListBox::OnContextMenu(CWnd* /*pWnd*/, CPoint point)
{
    if (point.x == -1 && point.y == -1)
    {
        CRect rect;
        int nSel = GetCurSel();
        if (nSel >= 0 && GetItemRect(nSel, &rect) != LB_ERR)
            point = rect.TopLeft();
        ClientToScreen(&point);
    }
    else
    {
        // select item under mouse
        CPoint pt = point;
        ScreenToClient(&pt);
        BOOL bOutside = TRUE;
        UINT nItem = ItemFromPoint(pt, bOutside);
        if (!bOutside)
            SetCurSel(nItem);
    }

    // use the translated texts of the chat history's popup menu
    CMenu menuText;
    VERIFY(menuText.LoadMenu(IDR_MENU_MSGPOPUP));
    TRANSLATE(menuText);
    auto menuString = [&menuText](UINT nID)
    {
        CString sz;
        menuText.GetMenuString(nID, sz, MF_BYCOMMAND);
        return sz;
    };

    const ChatEntry* pEntry = GetCurrentEntry();
    BOOL bItem = pEntry != NULL;
    CMenu menu;
    menu.CreatePopupMenu();
    if (m_pReplyEdit)
        menu.AppendMenu(MF_STRING | ((pEntry && pEntry->bMessage) ? 0 : MF_GRAYED), ID_POPUP_REPLY, menuString(ID_POPUP_REPLY));
    menu.AppendMenu(MF_STRING | (bItem ? 0 : MF_GRAYED), ID_POPUP_COPY, menuString(ID_POPUP_COPY));
    menu.AppendMenu(MF_STRING | (bItem ? 0 : MF_GRAYED), ID_POPUP_COPYCONTENT, menuString(ID_POPUP_COPYCONTENT));
    menu.AppendMenu(MF_SEPARATOR);
    menu.AppendMenu(MF_STRING | (m_entries.size() ? 0 : MF_GRAYED), ID_POPUP_COPYALL, menuString(ID_POPUP_COPYALL));
    menu.AppendMenu(MF_STRING, ID_POPUP_CLEARALL, menuString(ID_POPUP_CLEARALL));
    menu.TrackPopupMenu(TPM_LEFTALIGN, point.x, point.y, this);
}

void CChatListBox::OnPopupReply()
{
    const ChatEntry* pEntry = GetCurrentEntry();
    if (pEntry)
        ReplyToChatEntry(*pEntry, m_pReplyEdit);
}

void CChatListBox::OnPopupCopy()
{
    const ChatEntry* pEntry = GetCurrentEntry();
    if (!pEntry)
        return;
    CString szText = pEntry->szLine;
    szText.Replace(_T("\n"), _T("\r\n"));
    CopyTextToClipboard(this, szText);
}

void CChatListBox::OnPopupCopyContent()
{
    const ChatEntry* pEntry = GetCurrentEntry();
    if (pEntry)
        CopyTextToClipboard(this, pEntry->szContent);
}

void CChatListBox::OnPopupCopyAll()
{
    CopyTextToClipboard(this, JoinChatEntries(m_entries));
}

void CChatListBox::OnPopupClearall()
{
    ClearHistory();
}
