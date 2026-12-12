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
#include "ChatHistoryEventsDlg.h"
#include <queue>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// CChatHistoryEventsDlg dialog

IMPLEMENT_DYNAMIC(CChatHistoryEventsDlg, CDialog)

CChatHistoryEventsDlg::CChatHistoryEventsDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CChatHistoryEventsDlg::IDD, pParent)
    , m_uEvents(CHATHISTORY_DEFAULT)
{
}

CChatHistoryEventsDlg::~CChatHistoryEventsDlg()
{
}

void CChatHistoryEventsDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TREE_CHATHISTORYEVENTS, m_wndTree);
}

BEGIN_MESSAGE_MAP(CChatHistoryEventsDlg, CDialog)
    ON_NOTIFY(NM_CLICK, IDC_TREE_CHATHISTORYEVENTS, &CChatHistoryEventsDlg::OnNMClickTree)
    ON_NOTIFY(TVN_KEYDOWN, IDC_TREE_CHATHISTORYEVENTS, &CChatHistoryEventsDlg::OnTvnKeydownTree)
    ON_WM_TIMER()
END_MESSAGE_MAP()

// CChatHistoryEventsDlg message handlers

BOOL CChatHistoryEventsDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    HTREEITEM hUser = m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_USEREVENTS));
    m_wndTree.SetItemData(hUser, CHATHISTORY_USER_ALL);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_USERLOGIN), hUser), CHATHISTORY_USER_LOGGEDIN);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_USERLOGOUT), hUser), CHATHISTORY_USER_LOGGEDOUT);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_USERJOINED), hUser), CHATHISTORY_USER_JOINED);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_USERLEFT), hUser), CHATHISTORY_USER_LEFT);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_USERJOINED_SAME), hUser), CHATHISTORY_USER_JOINED_SAME);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_USERLEFT_SAME), hUser), CHATHISTORY_USER_LEFT_SAME);
    m_wndTree.Expand(hUser, TVE_EXPAND);

    HTREEITEM hSub = m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_CHANGE));
    m_wndTree.SetItemData(hSub, CHATHISTORY_SUBSCRIPTIONS_ALL);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_TXTMSG_PRIV), hSub), CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_PRIVATE);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_TXTMSG_CHAN), hSub), CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_CHANNEL);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_TXTMSG_BCAST), hSub), CHATHISTORY_SUBSCRIPTIONS_TEXTMSG_BROADCAST);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_VOICE), hSub), CHATHISTORY_SUBSCRIPTIONS_VOICE);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_VIDEO), hSub), CHATHISTORY_SUBSCRIPTIONS_VIDEO);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_DESKTOP), hSub), CHATHISTORY_SUBSCRIPTIONS_DESKTOP);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_DESKTOPINPUT), hSub), CHATHISTORY_SUBSCRIPTIONS_DESKTOPINPUT);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUB_MEDIAFILE), hSub), CHATHISTORY_SUBSCRIPTIONS_MEDIAFILE);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUBINT_TXTMSG_PRIV), hSub), CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_PRIVATE);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUBINT_TXTMSG_CHAN), hSub), CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_CHANNEL);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUBINT_VOICE), hSub), CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_VOICE);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUBINT_VIDEO), hSub), CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_VIDEO);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUBINT_DESKTOP), hSub), CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_DESKTOP);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SUBINT_MEDIAFILE), hSub), CHATHISTORY_SUBSCRIPTIONS_INTERCEPT_MEDIAFILE);
    m_wndTree.Expand(hSub, TVE_EXPAND);

    HTREEITEM hClassroom = m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_CLASSROOM_CHANGE));
    m_wndTree.SetItemData(hClassroom, CHATHISTORY_CLASSROOM_ALL);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_CLASSROOM_CHANMSG), hClassroom), CHATHISTORY_CLASSROOM_CHANMSG_TX);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_CLASSROOM_VOICE), hClassroom), CHATHISTORY_CLASSROOM_VOICE_TX);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_CLASSROOM_VIDEO), hClassroom), CHATHISTORY_CLASSROOM_VIDEO_TX);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_CLASSROOM_DESKTOP), hClassroom), CHATHISTORY_CLASSROOM_DESKTOP_TX);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_CLASSROOM_MEDIAFILE), hClassroom), CHATHISTORY_CLASSROOM_MEDIAFILE_TX);
    m_wndTree.Expand(hClassroom, TVE_EXPAND);

    HTREEITEM hFile = m_wndTree.InsertItem(LoadText(IDS_FILEEVENTS));
    m_wndTree.SetItemData(hFile, CHATHISTORY_FILE_ALL);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_FILEADD), hFile), CHATHISTORY_FILE_ADD);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_FILERM), hFile), CHATHISTORY_FILE_REMOVE);
    m_wndTree.Expand(hFile, TVE_EXPAND);

    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_SERVCONFSAVED, _T("Server configuration saved"))), CHATHISTORY_SAVE_SERVER_CONFIG);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_RECORDINGSTARTED, _T("Recording conversations to disk started"))), CHATHISTORY_START_RECORD);
    m_wndTree.SetItemData(m_wndTree.InsertItem(LoadText(IDS_TXBLOCKED, _T("Transmission blocked by channel operator"))), CHATHISTORY_TRANSMISSION_BLOCKED);

    m_wndTree.SelectItem(hUser);
    m_wndTree.EnsureVisible(hUser);
    // check states can only be set once the tree is visible
    SetTimer(1, 0, NULL);

    return TRUE;  // return TRUE unless you set the focus to a control
}

void CChatHistoryEventsDlg::Sync()
{
    std::queue<HTREEITEM> items;
    for(items.push(m_wndTree.GetRootItem());items.size();items.pop())
    {
        HTREEITEM hItem = items.front();

        ChatHistoryEvents uEvents = ChatHistoryEvents(m_wndTree.GetItemData(hItem));
        BOOL bChecked = (uEvents & m_uEvents) == uEvents;
        if (m_wndTree.GetCheck(hItem) != bChecked)
            m_wndTree.SetCheck(hItem, bChecked);

        hItem = m_wndTree.GetNextSiblingItem(items.front());
        if(hItem != NULL)
            items.push(hItem);
        hItem = m_wndTree.GetChildItem(items.front());
        if(hItem != NULL)
            items.push(hItem);
    }
}

void CChatHistoryEventsDlg::ToggleItem(HTREEITEM hItem)
{
    if(m_wndTree.GetCheck(hItem))
        m_uEvents &= ~ChatHistoryEvents(m_wndTree.GetItemData(hItem));
    else
        m_uEvents |= ChatHistoryEvents(m_wndTree.GetItemData(hItem));
}

void CChatHistoryEventsDlg::OnNMClickTree(NMHDR *pNMHDR, LRESULT *pResult)
{
    UINT uFlags = 0;
    CPoint pt(0, 0);
    GetCursorPos(&pt);
    m_wndTree.ScreenToClient(&pt);
    HTREEITEM hItem = m_wndTree.HitTest(pt, &uFlags);
    if(NULL != hItem && (TVHT_ONITEMSTATEICON & uFlags))
    {
        m_wndTree.SelectItem(hItem);
        ToggleItem(hItem);
        SetTimer(1, 0, NULL);
    }
    *pResult = 0;
}

void CChatHistoryEventsDlg::OnTvnKeydownTree(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMTVKEYDOWN pTVKeyDown = reinterpret_cast<LPNMTVKEYDOWN>(pNMHDR);

    HTREEITEM hItem = m_wndTree.GetSelectedItem();
    if(pTVKeyDown->wVKey == VK_SPACE && hItem)
    {
        ToggleItem(hItem);
        SetTimer(1, 0, NULL);
    }
    *pResult = 0;
}

void CChatHistoryEventsDlg::OnTimer(UINT_PTR nIDEvent)
{
    CDialog::OnTimer(nIDEvent);
    KillTimer(1);
    Sync();
}
