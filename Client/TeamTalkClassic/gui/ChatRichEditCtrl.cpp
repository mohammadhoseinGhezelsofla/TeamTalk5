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

// ChatRichEditCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "Resource.h"
#include "ChatRichEditCtrl.h"
#include ".\chatricheditctrl.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

extern TTInstance* ttInst;

// CChatRichEditCtrl

IMPLEMENT_DYNAMIC(CChatRichEditCtrl, CRichEditCtrl)
CChatRichEditCtrl::CChatRichEditCtrl()
: m_bMinimized(FALSE)
{
}

CChatRichEditCtrl::~CChatRichEditCtrl()
{
}


BEGIN_MESSAGE_MAP(CChatRichEditCtrl, CRichEditCtrl)
    ON_NOTIFY_REFLECT(EN_LINK, OnEnLink)
    ON_WM_CONTEXTMENU()
    ON_COMMAND(ID_POPUP_UNDO, OnPopupUndo)
    ON_COMMAND(ID_POPUP_SELECTALL, OnPopupSelectall)
    ON_COMMAND(ID_POPUP_COPY, OnPopupCopy)
    ON_COMMAND(ID_POPUP_CLEARALL, OnPopupClearall)
    ON_COMMAND(ID_POPUP_DELETE, OnPopupDelete)
    ON_COMMAND(ID_POPUP_PASTE, OnPopupPaste)
    ON_COMMAND(ID_POPUP_CUT, OnPopupCut)
    ON_COMMAND(ID_POPUP_REPLY, OnPopupReply)
    ON_COMMAND(ID_POPUP_COPYCONTENT, OnPopupCopyContent)
    ON_COMMAND(ID_POPUP_COPYALL, OnPopupCopyAll)
    ON_WM_KEYDOWN()
    ON_WM_SIZE()
END_MESSAGE_MAP()



// CChatRichEditCtrl message handlers

void CChatRichEditCtrl::OnEnLink(NMHDR *pNMHDR, LRESULT *pResult)
{
    ENLINK      *pENLink;
    CString      URL ;
    *pResult = 0;

    switch (pNMHDR->code)
    {
    case EN_LINK:
        pENLink = reinterpret_cast<ENLINK*> (pNMHDR);

        switch (pENLink->msg)
        {
        case WM_LBUTTONDOWN:
            GetTextRange(pENLink->chrg.cpMin, pENLink->chrg.cpMax, URL);
            {
                CWaitCursor WaitCursor;
                HWND hWnd = m_hWnd;
                hWnd = AfxGetMainWnd()->m_hWnd;
                HINSTANCE hInstance = ShellExecute(hWnd, _T("open"), URL, NULL, NULL, SW_SHOWNORMAL);
                *pResult = 1;
            }
            break;

        case WM_LBUTTONUP:
            *pResult = 1;
            break ;
        }

        break;
    }
}

void CChatRichEditCtrl::OnContextMenu(CWnd* pWnd, CPoint point)
{
    CMenu menu;
    VERIFY(menu.LoadMenu(IDR_MENU_MSGPOPUP));
    TRANSLATE(menu);
    long n1 = 0, n2 = 0;
    GetSel(n1, n2);
    UINT nEn = n1 != n2? MF_ENABLED : MF_DISABLED | MF_GRAYED;

    menu.EnableMenuItem(ID_POPUP_UNDO, CanUndo()? MF_ENABLED : MF_DISABLED | MF_GRAYED);
    menu.EnableMenuItem(ID_POPUP_COPY, nEn);
    menu.EnableMenuItem(ID_POPUP_CUT, nEn);
    menu.EnableMenuItem(ID_POPUP_DELETE, nEn);
    menu.EnableMenuItem(ID_POPUP_PASTE, CanPaste()? MF_ENABLED : MF_DISABLED | MF_GRAYED);
    menu.EnableMenuItem(ID_POPUP_CLEARALL, MF_ENABLED);
    menu.EnableMenuItem(ID_POPUP_SELECTALL, MF_ENABLED);

    if (point.x == -1 && point.y == -1)
    {
        // opened by keyboard
        m_nMenuPos = -1;
        point = GetCaretPos();
        ClientToScreen(&point);
    }
    else
    {
        CPoint pt = point;
        ScreenToClient(&pt);
        m_nMenuPos = CharFromPos(pt);
    }

    if (m_pReplyEdit)
    {
        const ChatEntry* pEntry = GetEntryAt(m_nMenuPos >= 0 ? m_nMenuPos : n1);
        menu.EnableMenuItem(ID_POPUP_REPLY, (pEntry && pEntry->bMessage) ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
        menu.EnableMenuItem(ID_POPUP_COPYCONTENT, pEntry ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
        menu.EnableMenuItem(ID_POPUP_COPYALL, m_lines.size() ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
    }
    else
    {
        // not a chat history
        menu.GetSubMenu(0)->DeleteMenu(0, MF_BYPOSITION); // reply
        menu.GetSubMenu(0)->DeleteMenu(0, MF_BYPOSITION); // separator
        menu.GetSubMenu(0)->DeleteMenu(ID_POPUP_COPYCONTENT, MF_BYCOMMAND);
        menu.GetSubMenu(0)->DeleteMenu(ID_POPUP_COPYALL, MF_BYCOMMAND);
    }

    menu.GetSubMenu(0)->TrackPopupMenu(TPM_LEFTALIGN,point.x,point.y, this);
    m_nMenuPos = -1;
}

const ChatEntry* CChatRichEditCtrl::GetEntryAt(long nPos)
{
    for (auto i = m_lines.rbegin(); i != m_lines.rend(); ++i)
    {
        if (i->nStart <= nPos && nPos <= i->nEnd)
            return &i->entry;
        if (i->nEnd < nPos)
            break;
    }
    return NULL;
}

const ChatEntry* CChatRichEditCtrl::GetCurrentEntry()
{
    long n1 = 0, n2 = 0;
    GetSel(n1, n2);
    return GetEntryAt(n1);
}

void CChatRichEditCtrl::OnPopupReply()
{
    const ChatEntry* pEntry = m_nMenuPos >= 0 ? GetEntryAt(m_nMenuPos) : GetCurrentEntry();
    if (pEntry)
        ReplyToChatEntry(*pEntry, m_pReplyEdit);
}

void CChatRichEditCtrl::OnPopupCopyContent()
{
    const ChatEntry* pEntry = m_nMenuPos >= 0 ? GetEntryAt(m_nMenuPos) : GetCurrentEntry();
    if (pEntry)
        CopyTextToClipboard(this, pEntry->szContent);
}

void CChatRichEditCtrl::OnPopupCopyAll()
{
    chatentries_t entries;
    for (const auto& line : m_lines)
        entries.push_back(line.entry);
    CopyTextToClipboard(this, JoinChatEntries(entries));
}

BOOL CChatRichEditCtrl::PreTranslateMessage(MSG* pMsg)
{
    if (m_pReplyEdit && pMsg->message == WM_KEYDOWN && pMsg->hwnd == m_hWnd)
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
    }
    return CRichEditCtrl::PreTranslateMessage(pMsg);
}

void CChatRichEditCtrl::OnPopupUndo()
{
    if(CanUndo())
        Undo();
}

void CChatRichEditCtrl::OnPopupSelectall()
{
    if(GetTextLength()>0)
        SetSel(0,GetTextLength()-1);
}

void CChatRichEditCtrl::OnPopupCopy()
{
    long n1 = 0, n2 = 0;
    GetSel(n1, n2);
    if(n1 != n2)
        Copy();
}

void CChatRichEditCtrl::OnPopupClearall()
{
    SetWindowText(_T(""));
    m_lines.clear();
}

void CChatRichEditCtrl::OnPopupDelete()
{
    long n1 = 0, n2 = 0;
    GetSel(n1, n2);
    if(n1 != n2)
        ReplaceSel(_T(""));
}

void CChatRichEditCtrl::OnPopupPaste()
{
    Paste();
}

void CChatRichEditCtrl::OnPopupCut()
{
    long n1 = 0, n2 = 0;
    GetSel(n1, n2);
    if(n1 != n2)
        Cut();
}

int CChatRichEditCtrl::GetVisibleLinesCount()
{
    //this is used for ensuring for filling out the 
    //window before scrolling down

    int num = 0;            //this is the number of visible lines 

    ASSERT(m_bMinimized == FALSE);
    CRect rect;
    GetRect(rect);
    int height = rect.Height();

    for(int i = GetFirstVisibleLine(); 
        i < GetLineCount() && 
        GetCharPos(LineIndex(i)).y < height; 
    i++) 
        num++; 

    return num;
}

void CChatRichEditCtrl::ScrollDown(int nOldLineCount)
{
    int nNewLines = GetLineCount() - nOldLineCount;
    int nLeft = 0;
    if(m_bMinimized)
        nLeft = 0;
    else
        nLeft = GetVisibleLinesCount() - GetLineCount();
    int nScroll = nLeft<=0? nNewLines : nLeft + nNewLines;
    LineScroll(nScroll,0);
}

long CChatRichEditCtrl::GetEndPosition()
{
    GETTEXTLENGTHEX gtl = { GTL_NUMCHARS | GTL_PRECISE, 1200 };
    return long(SendMessage(EM_GETTEXTLENGTHEX, WPARAM(&gtl), 0));
}

CString CChatRichEditCtrl::AddEntry(const ChatEntry& entry)
{
    CHARFORMAT cf = {};
    cf.cbSize = sizeof(CHARFORMAT);
    cf.dwMask = CFM_COLOR | CFM_UNDERLINE | CFM_BOLD;
    cf.dwEffects = entry.bBold ? CFE_BOLD : 0;
    cf.crTextColor = entry.crText;

    long nStartChar, nEndChar;
    GetSel(nStartChar, nEndChar);

    int nOldLineCount = GetLineCount();

    CString szLine = entry.szLine;
    szLine.Replace(_T("\n"), _T("\r\n"));

    long nEnd = GetEndPosition();
    SetSel(nEnd, nEnd);
    SetSelectionCharFormat(cf);
    ReplaceSel(nEnd > 0 ? _T("\r\n") + szLine : szLine);

    ChatLine line;
    line.entry = entry;
    line.nStart = nEnd > 0 ? nEnd + 1 : 0;
    line.nEnd = GetEndPosition();
    m_lines.push_back(line);

    ScrollDown(nOldLineCount);
    SetSel(nStartChar, nStartChar);
    return szLine;
}

CString CChatRichEditCtrl::AddMessage(CString szNick, const MyTextMessage& msg)
{
    return AddEntry(MakeMessageEntry(szNick, msg));
}

void CChatRichEditCtrl::AddBroadcastMessage(CString szNick, const MyTextMessage& msg)
{
    AddEntry(MakeMessageEntry(szNick, msg));
}

void CChatRichEditCtrl::AddLogMesage(CString szMsg)
{
    AddEntry(MakeLogEntry(szMsg));
}

void CChatRichEditCtrl::SetServerInfo(CString szServerName, CString szMOTD)
{
    for (const auto& entry : MakeServerInfoEntries(szServerName, szMOTD))
        AddEntry(entry);
}

void CChatRichEditCtrl::SetChannelInfo(int nChannelID)
{
    for (const auto& entry : MakeChannelInfoEntries(nChannelID))
        AddEntry(entry);
}

void CChatRichEditCtrl::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    //for some odd reason ESC makes the CDialog close although 
    //OnCancel() is overwritten
    //if(nChar != VK_ESCAPE)
        CRichEditCtrl::OnKeyDown(nChar, nRepCnt, nFlags);
}


void CChatRichEditCtrl::OnSize(UINT nType, int cx, int cy)
{
    CRichEditCtrl::OnSize(nType, cx, cy);

    CWnd* pParent = AfxGetApp()->m_pMainWnd;
    if(pParent)
    {
        WINDOWPLACEMENT wndpl;
        pParent->GetWindowPlacement(&wndpl);
        if(wndpl.showCmd != SW_SHOWMINIMIZED && m_bMinimized)
        {
            //an ugly hack to ensure the last line is at the bottom of the window
            SendMessage(EM_SCROLL,SB_PAGEDOWN,NULL);
        }
        m_bMinimized = wndpl.showCmd == SW_SHOWMINIMIZED;
    }
}
