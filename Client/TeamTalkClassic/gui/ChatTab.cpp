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

// ChatTab.cpp : implementation file
//
#include "stdafx.h"
#include "Resource.h"
#include "ChatTab.h"
#include "RichEditThemed.h"
#include ".\chattab.h"


// CChatTab dialog

IMPLEMENT_DYNAMIC(CChatTab, CMyTab)
CChatTab::CChatTab(CWnd* pParent /*=NULL*/)
    : CMyTab(CChatTab::IDD, pParent)
    , m_hAccel(0)
{
}

CChatTab::~CChatTab()
{
}

void CChatTab::DoDataExchange(CDataExchange* pDX)
{
    CMyTab::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_RICHEDIT_CHANMESSAGES, m_wndRichEdit);
    DDX_Control(pDX, IDC_LIST_CHANMESSAGES, m_wndChatList);
    DDX_Control(pDX, IDC_EDIT_CHANMESSAGE, m_wndChanMessage);
}


BEGIN_MESSAGE_MAP(CChatTab, CMyTab)
    ON_WM_SIZE()
END_MESSAGE_MAP()


// CChatTab message handlers

BOOL CChatTab::OnInitDialog()
{
    CMyTab::OnInitDialog();

    InstallFocusSafeList(m_wndChatList.GetSafeHwnd(), FALSE);

    static CResizer::CBorderInfo s_bi[] = {

        {IDC_RICHEDIT_CHANMESSAGES,    
        {CResizer::eFixed, IDC_MAIN, CResizer::eLeft}, 
        {CResizer::eFixed, IDC_MAIN, CResizer::eTop},  
        {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
        {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 

        {IDC_LIST_CHANMESSAGES,
        {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
        {CResizer::eFixed, IDC_MAIN, CResizer::eTop},
        {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
        {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

        {IDC_EDIT_CHANMESSAGE,    
        {CResizer::eFixed, IDC_MAIN, CResizer::eLeft}, 
        {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},  
        {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
        {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 
    };
    const int nSize = sizeof(s_bi)/sizeof(s_bi[0]);
    m_resizer.Init(m_hWnd, NULL, s_bi, nSize);

    //enable link detection in CRichEdit
#if !defined(_WIN64)
    HWND hRichEdit = ::GetDlgItem(m_hWnd, IDC_RICHEDIT_CHANMESSAGES);
    CRichEditThemed::Attach(hRichEdit);    //xp look
#endif
    m_wndRichEdit.SendMessage(EM_AUTOURLDETECT, TRUE, 0);
    m_wndRichEdit.SetEventMask(m_wndRichEdit.GetEventMask() | ENM_LINK) ;

    TRANSLATE(*this, IDD);
    m_wndChanMessage.EnableWindow(FALSE);
    m_wndRichEdit.m_pReplyEdit = &m_wndChanMessage;
    m_wndChatList.m_pReplyEdit = &m_wndChanMessage;
    SetAccessibleName(m_wndRichEdit, LoadText(IDS_CHANHISTORYLAB, _T("History")));
    SetAccessibleName(m_wndChatList, LoadText(IDS_CHANHISTORYLAB, _T("History")));
    SetAccessibleName(m_wndChanMessage, LoadText(IDS_CHANMESSAGELAB, _T("Message")));

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

void CChatTab::OnSize(UINT nType, int cx, int cy)
{
    CMyTab::OnSize(nType, cx, cy);

    m_resizer.Move();
}

void CChatTab::OnOK()
{
    CMyTab::OnOK();
    HWND hWnd = AfxGetMainWnd()->m_hWnd;
    AfxGetMainWnd()->SendMessage(WM_COMMAND, IDOK, (LPARAM)hWnd);
}

BOOL CChatTab::PreTranslateMessage(MSG* pMsg)
{
    if (RedirectPrintableChar(pMsg, m_wndRichEdit.GetSafeHwnd(), m_wndChanMessage))
        return TRUE;
    if (RedirectPrintableChar(pMsg, m_wndChatList.GetSafeHwnd(), m_wndChanMessage))
        return TRUE;

    if (WM_KEYFIRST <= pMsg->message && pMsg->message <= WM_KEYLAST)
        if (m_hAccel && ::TranslateAccelerator(AfxGetMainWnd()->m_hWnd, m_hAccel, pMsg))
            return TRUE;

    return CMyTab::PreTranslateMessage(pMsg);
}

CString CChatTab::AddEntry(const ChatEntry& entry)
{
    m_wndChatList.AddEntry(entry);
    return m_wndRichEdit.AddEntry(entry);
}

CString CChatTab::AddMessage(const CString& szNick, const MyTextMessage& msg)
{
    return AddEntry(MakeMessageEntry(szNick, msg));
}

void CChatTab::AddLogMessage(const CString& szMsg)
{
    AddEntry(MakeLogEntry(szMsg));
}

void CChatTab::SetServerInfo(const CString& szServerName, const CString& szMOTD)
{
    for (const auto& entry : MakeServerInfoEntries(szServerName, szMOTD))
        AddEntry(entry);
}

void CChatTab::SetChannelInfo(int nChannelID)
{
    for (const auto& entry : MakeChannelInfoEntries(nChannelID))
        AddEntry(entry);
}

void CChatTab::SetListView(BOOL bListView)
{
    BOOL bFocus = GetFocus() == &GetHistoryWnd();
    m_bListView = bListView;
    m_wndRichEdit.ShowWindow(bListView ? SW_HIDE : SW_SHOW);
    m_wndChatList.ShowWindow(bListView ? SW_SHOW : SW_HIDE);
    if (bFocus)
        GetHistoryWnd().SetFocus();
}

CWnd& CChatTab::GetHistoryWnd()
{
    if (m_bListView)
        return m_wndChatList;
    return m_wndRichEdit;
}

void CChatTab::SetHistoryFont(CFont* pFont)
{
    m_wndRichEdit.SetFont(pFont);
    m_wndChatList.SetFont(pFont);
}
