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

// TextToSpeechPage.cpp : implementation file
//

#include "stdafx.h"
#include "Resource.h"
#include "TextToSpeechPage.h"
#include "CustomMessagesDlg.h"
#include <queue>

// CTextToSpeechPage dialog

IMPLEMENT_DYNAMIC(CTextToSpeechPage, CPropertyPage)

CTextToSpeechPage::CTextToSpeechPage()
	: CPropertyPage(CTextToSpeechPage::IDD)
    , m_uTTSEvents(TTS_ALL)
    , m_nOutputMode(TTSOUTPUTMODE_SPEECHBRAILLE)
    , m_bToast(FALSE)
    , m_bInterrupt(FALSE)
{

}

CTextToSpeechPage::~CTextToSpeechPage()
{
}

void CTextToSpeechPage::DoDataExchange(CDataExchange* pDX)
{
    CPropertyPage::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TREE_TTS, m_wndTree);
    DDX_Control(pDX, IDC_COMBO_TTSOUTPUTMODE, m_wndOutputMode);
    DDX_Control(pDX, IDC_COMBO_TTSBACKEND, m_wndBackend);
    DDX_Check(pDX, IDC_CHECK_TTSTOAST, m_bToast);
    DDX_Check(pDX, IDC_CHECK_TTSINTERRUPT, m_bInterrupt);
}


BEGIN_MESSAGE_MAP(CTextToSpeechPage, CPropertyPage)
    ON_NOTIFY(NM_CLICK, IDC_TREE_TTS, &CTextToSpeechPage::OnNMClickTreeTts)
    ON_NOTIFY(TVN_KEYDOWN, IDC_TREE_TTS, &CTextToSpeechPage::OnTvnKeydownTreeTts)
    ON_WM_TIMER()
    ON_BN_CLICKED(IDC_BUTTON_TTSCUSTOMMSG, &CTextToSpeechPage::OnBnClickedButtonTtscustommsg)
END_MESSAGE_MAP()


// CTextToSpeechPage message handlers


BOOL CTextToSpeechPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();

    TRANSLATE(*this, IDD);

    CString szText;
    szText = LoadText(IDS_PROPPAGE_USEREVENTS);
    HTREEITEM hUser = m_wndTree.InsertItem(szText);
    SetItemEvents(hUser, TTS_USER_ALL);

    szText = LoadText(IDS_PROPPAGE_USERLOGIN);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_LOGGEDIN);
    szText = LoadText(IDS_PROPPAGE_USERLOGOUT);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_LOGGEDOUT);
    szText = LoadText(IDS_PROPPAGE_USERJOINED);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_JOINED);
    szText = LoadText(IDS_PROPPAGE_USERLEFT);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_LEFT);
    szText = LoadText(IDS_PROPPAGE_USERJOINED_SAME);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_JOINED_SAME);
    szText = LoadText(IDS_PROPPAGE_USERLEFT_SAME);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_LEFT_SAME);
    szText = LoadText(IDS_PROPPAGE_TXTMSG_PRIV);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_TEXTMSG_PRIVATE);
    szText = LoadText(IDS_PROPPAGE_TXTMSG_TYPING, _T("User is typing a private text message in focused window"));
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_TEXTMSG_PRIVATE_TYPING);
    szText = LoadText(IDS_PROPPAGE_TXTMSG_TYPING_GLOBAL, _T("User is typing a private text message"));
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_TEXTMSG_PRIVATE_TYPING_GLOBAL);
    szText = LoadText(IDS_PROPPAGE_TXTMSG_CHAN);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_TEXTMSG_CHANNEL);
    szText = LoadText(IDS_PROPPAGE_TXTMSG_BCAST);
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_TEXTMSG_BROADCAST);
    szText = LoadText(IDS_PROPPAGE_QUESTIONMODE, _T("User enabled question mode"));
    SetItemEvents(m_wndTree.InsertItem(szText, hUser), TTS_USER_QUESTIONMODE);
    m_wndTree.Expand(hUser, TVE_EXPAND);

    szText = LoadText(IDS_PROPPAGE_SUB_CHANGE);
    HTREEITEM hSubscriptions = m_wndTree.InsertItem(szText);
    SetItemEvents(hSubscriptions, TTS_SUBSCRIPTIONS_ALL);
    szText = LoadText(IDS_PROPPAGE_SUB_TXTMSG_PRIV);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_TEXTMSG_PRIVATE);
    szText = LoadText(IDS_PROPPAGE_SUB_TXTMSG_CHAN);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_TEXTMSG_CHANNEL);
    szText = LoadText(IDS_PROPPAGE_SUB_TXTMSG_BCAST);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_TEXTMSG_BROADCAST);
    szText = LoadText(IDS_PROPPAGE_SUB_VOICE);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_VOICE);
    szText = LoadText(IDS_PROPPAGE_SUB_VIDEO);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_VIDEO);
    szText = LoadText(IDS_PROPPAGE_SUB_DESKTOP);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_DESKTOP);
    szText = LoadText(IDS_PROPPAGE_SUB_DESKTOPINPUT);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_DESKTOPINPUT);
    szText = LoadText(IDS_PROPPAGE_SUB_MEDIAFILE);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_MEDIAFILE);
    szText = LoadText(IDS_PROPPAGE_SUBINT_TXTMSG_PRIV);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_PRIVATE);
    szText = LoadText(IDS_PROPPAGE_SUBINT_TXTMSG_CHAN);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_INTERCEPT_TEXTMSG_CHANNEL);
    szText = LoadText(IDS_PROPPAGE_SUBINT_VOICE);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_INTERCEPT_VOICE);
    szText = LoadText(IDS_PROPPAGE_SUBINT_VIDEO);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_INTERCEPT_VIDEO);
    szText = LoadText(IDS_PROPPAGE_SUBINT_DESKTOP);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_INTERCEPT_DESKTOP);
    szText = LoadText(IDS_PROPPAGE_SUBINT_DESKTOPINPUT);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_INTERCEPT_DESKTOPINPUT);
    szText = LoadText(IDS_PROPPAGE_SUBINT_MEDIAFILE);
    SetItemEvents(m_wndTree.InsertItem(szText, hSubscriptions), TTS_SUBSCRIPTIONS_INTERCEPT_MEDIAFILE);
    m_wndTree.Expand(hSubscriptions, TVE_EXPAND);

    szText = LoadText(IDS_PROPPAGE_CLASSROOM_CHANGE);
    HTREEITEM hClassroom = m_wndTree.InsertItem(szText);
    SetItemEvents(hClassroom, TTS_CLASSROOM_ALL);
    szText = LoadText(IDS_PROPPAGE_CLASSROOM_CHANMSG);
    SetItemEvents(m_wndTree.InsertItem(szText, hClassroom), TTS_CLASSROOM_CHANMSG_TX);
    szText = LoadText(IDS_PROPPAGE_CLASSROOM_VOICE);
    SetItemEvents(m_wndTree.InsertItem(szText, hClassroom), TTS_CLASSROOM_VOICE_TX);
    szText = LoadText(IDS_PROPPAGE_CLASSROOM_VIDEO);
    SetItemEvents(m_wndTree.InsertItem(szText, hClassroom), TTS_CLASSROOM_VIDEO_TX);
    szText = LoadText(IDS_PROPPAGE_CLASSROOM_DESKTOP);
    SetItemEvents(m_wndTree.InsertItem(szText, hClassroom), TTS_CLASSROOM_DESKTOP_TX);
    szText = LoadText(IDS_PROPPAGE_CLASSROOM_MEDIAFILE);
    SetItemEvents(m_wndTree.InsertItem(szText, hClassroom), TTS_CLASSROOM_MEDIAFILE_TX);
    m_wndTree.Expand(hClassroom, TVE_EXPAND);

    HTREEITEM hFile = m_wndTree.InsertItem(LoadText(IDS_FILEEVENTS));
    SetItemEvents(hFile, TTS_FILE_ALL);
    SetItemEvents(m_wndTree.InsertItem(LoadText(IDS_FILEADD), hFile), TTS_FILE_ADD);
    SetItemEvents(m_wndTree.InsertItem(LoadText(IDS_FILERM), hFile), TTS_FILE_REMOVE);
    m_wndTree.Expand(hFile, TVE_EXPAND);

    HTREEITEM hMenuActions = m_wndTree.InsertItem(LoadText(IDS_MENUACTIONS));
    SetItemEvents(hMenuActions, TTS_MENU_ACTIONS);

    SetItemEvents(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_TOGGLEVOICETX, _T("Voice transmission mode toggled"))), TTS_TOGGLE_VOICETRANSMISSION);
    SetItemEvents(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_TOGGLEVIDEOTX, _T("Video transmission toggled"))), TTS_TOGGLE_VIDEOTRANSMISSION);
    SetItemEvents(m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_TOGGLEDESKTOPTX, _T("Desktop sharing toggled"))), TTS_TOGGLE_DESKTOPTRANSMISSION);

    HTREEITEM hConnectivity = m_wndTree.InsertItem(LoadText(IDS_PROPPAGE_SERVERCONNECTIVITY, _T("Server connectivity")));
    SetItemEvents(hConnectivity, TTS_SERVER_CONNECTIVITY);

    int nIndex = m_wndOutputMode.AddString(LoadText(IDS_TTSOUTPUT_SPEECHBRAILLE, _T("Speech and Braille")));
    m_wndOutputMode.SetItemData(nIndex, TTSOUTPUTMODE_SPEECHBRAILLE);
    nIndex = m_wndOutputMode.AddString(LoadText(IDS_TTSOUTPUT_SPEECH, _T("Speech only")));
    m_wndOutputMode.SetItemData(nIndex, TTSOUTPUTMODE_SPEECH);
    nIndex = m_wndOutputMode.AddString(LoadText(IDS_TTSOUTPUT_BRAILLE, _T("Braille only")));
    m_wndOutputMode.SetItemData(nIndex, TTSOUTPUTMODE_BRAILLE);
    m_wndOutputMode.SetCurSel(0);
    for (int i = 0; i < m_wndOutputMode.GetCount(); ++i)
    {
        if (int(m_wndOutputMode.GetItemData(i)) == m_nOutputMode)
            m_wndOutputMode.SetCurSel(i);
    }

    // screen reader backend (Prism)
    m_prismBackends.clear();
#if defined(ENABLE_PRISM)
    m_prismBackends.push_back(UINT64(PRISM_BACKEND_INVALID));
    m_wndBackend.SetItemData(m_wndBackend.AddString(LoadText(IDS_TTSBACKEND_AUTO, _T("Auto"))), 0);
    {
        PrismConfig cfg = prism_config_init();
        PrismContext* ctx = prism_init(&cfg);
        if (ctx)
        {
            size_t count = prism_registry_count(ctx);
            for (size_t i = 0; i < count; i++)
            {
                PrismBackendId id = prism_registry_id_at(ctx, i);
                const char* name = prism_registry_name(ctx, id);
                if (name)
                {
                    m_wndBackend.SetItemData(m_wndBackend.AddString(STR_UTF8(name)), m_prismBackends.size());
                    m_prismBackends.push_back(UINT64(id));
                }
            }
            prism_shutdown(ctx);
        }
    }
    m_wndBackend.SetCurSel(0);
    for (int i = 0; i < m_wndBackend.GetCount(); ++i)
    {
        if (m_prismBackends[m_wndBackend.GetItemData(i)] == m_uPrismBackend)
            m_wndBackend.SetCurSel(i);
    }
#else
    m_wndBackend.ShowWindow(SW_HIDE);
    GetDlgItem(IDC_STATIC_TTSBACKEND)->ShowWindow(SW_HIDE);
#endif

    m_wndTree.EnsureVisible(hUser);
    // The MFC tree control stinks so we have to schedule a timer to do updates...
    SetTimer(1, 0, NULL);

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

void CTextToSpeechPage::SetItemEvents(HTREEITEM hItem, TTSEvents uEvents)
{
    m_wndTree.SetItemData(hItem, m_itemEvents.size());
    m_itemEvents.push_back(uEvents);
}

TTSEvents CTextToSpeechPage::GetItemEvents(HTREEITEM hItem)
{
    size_t i = m_wndTree.GetItemData(hItem);
    return i < m_itemEvents.size() ? m_itemEvents[i] : 0;
}

void CTextToSpeechPage::Sync()
{
    std::queue<HTREEITEM> items;
    for(items.push(m_wndTree.GetRootItem());items.size();items.pop())
    {
        HTREEITEM hItem = items.front();

        TTSEvents uEvents = GetItemEvents(hItem);
        BOOL bChecked = (uEvents & m_uTTSEvents) == uEvents;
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

BOOL CTextToSpeechPage::OnKillActive()
{
    if (m_wndOutputMode.GetCurSel() >= 0)
        m_nOutputMode = int(m_wndOutputMode.GetItemData(m_wndOutputMode.GetCurSel()));
    if (m_wndBackend.GetCurSel() >= 0 && m_wndBackend.GetItemData(m_wndBackend.GetCurSel()) < m_prismBackends.size())
        m_uPrismBackend = m_prismBackends[m_wndBackend.GetItemData(m_wndBackend.GetCurSel())];
    return CPropertyPage::OnKillActive();
}

void CTextToSpeechPage::OnNMClickTreeTts(NMHDR *pNMHDR, LRESULT *pResult)
{
    UINT uFlags = 0;
    CPoint pt(0, 0);
    GetCursorPos(&pt);
    m_wndTree.ScreenToClient(&pt);
    HTREEITEM hItem = m_wndTree.HitTest(pt, &uFlags);
    if(NULL != hItem && (TVHT_ONITEMSTATEICON  & uFlags))
    {
        m_wndTree.SelectItem(hItem);
        if(m_wndTree.GetCheck(hItem))
            m_uTTSEvents &= ~GetItemEvents(hItem);
        else
            m_uTTSEvents |= GetItemEvents(hItem);
        TRACE(_T("Hit %s, check %d\n"), m_wndTree.GetItemText(hItem), m_wndTree.GetCheck(hItem));
        SetTimer(1, 0, NULL);
    }
    *pResult = 0;
}


void CTextToSpeechPage::OnTvnKeydownTreeTts(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMTVKEYDOWN pTVKeyDown = reinterpret_cast<LPNMTVKEYDOWN>(pNMHDR);

    HTREEITEM hItem = m_wndTree.GetSelectedItem();
    if(pTVKeyDown->wVKey == VK_SPACE && hItem)
    {
        if(m_wndTree.GetCheck(hItem))
            m_uTTSEvents &= ~GetItemEvents(hItem);
        else
            m_uTTSEvents |= GetItemEvents(hItem);
        SetTimer(1, 0, NULL);
    }
    *pResult = 0;
}


void CTextToSpeechPage::OnTimer(UINT_PTR nIDEvent)
{
    CPropertyPage::OnTimer(nIDEvent);
    KillTimer(1);
    Sync();
}

void CTextToSpeechPage::OnBnClickedButtonTtscustommsg()
{
    CCustomMessagesDlg dlg(this);
    dlg.DoModal();
}
