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
#include "SoundEventsPage.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// CSoundEventsPage dialog

IMPLEMENT_DYNAMIC(CSoundEventsPage, CPropertyPage)
CSoundEventsPage::CSoundEventsPage()
    : CPropertyPage(CSoundEventsPage::IDD)
    , m_uSoundEvents(SOUNDEVENT_NONE)
    , m_nClientSoundsVsVoice(DEFAULT_CLIENT_SOUNDS_VS_VOICE)
    , m_nPlaybackMode(PLAYBACKMODE_SYNC)
    , m_bPlayOnEnable(TRUE)
    , m_bTTDevice(TRUE)
{
}

CSoundEventsPage::~CSoundEventsPage()
{
}

void CSoundEventsPage::DoDataExchange(CDataExchange* pDX)
{
    CPropertyPage::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TREE_SOUNDEVENTS, m_wndTree);
    DDV_MinMaxInt(pDX, m_nClientSoundsVsVoice, 0, 100);
    DDX_Slider(pDX, IDC_SLIDER_CLIENTSOUNDS_VOL, m_nClientSoundsVsVoice);
    DDX_Control(pDX, IDC_SLIDER_CLIENTSOUNDS_VOL, m_wndClientSoundsVsVoice);
    DDX_Control(pDX, IDC_COMBO_PLAYBACK_MODE, m_wndPlaybackMode);
    DDX_Control(pDX, IDC_COMBO_SOUNDPACK, m_wndSoundPack);
    DDX_Control(pDX, IDC_EDIT_SOUNDFILE, m_wndSoundFile);
    int nVal = int(m_nPlaybackMode);
    DDX_CBIndex(pDX, IDC_COMBO_PLAYBACK_MODE, nVal);
    m_nPlaybackMode = PlaybackMode(nVal);
    DDX_Check(pDX, IDC_CHECK_SNDPLAYONENABLE, m_bPlayOnEnable);
    DDX_Check(pDX, IDC_CHECK_SNDEVENTTTDEVICE, m_bTTDevice);
}

BOOL CSoundEventsPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();

    TRANSLATE(*this, IDD);

    // clear out checks of filenames that are not set
    std::map<SoundEvent, CString>::iterator i;
    for(i=m_SoundFiles.begin();i!=m_SoundFiles.end();++i)
    {
        if(i->second.IsEmpty())
            m_uSoundEvents &= ~i->first;
    }

    // Hack for refresh in CTreeCtrl
    SetTimer(1, 0, NULL);

    // sound packs are sub-folders of the Sounds folder
    m_wndSoundPack.AddString(LoadText(IDS_DEFAULT, _T("Default")));
    CFileFind ff;
    BOOL bFound = ff.FindFile(SOUNDSFOLDER _T("\\*"));
    while(bFound)
    {
        bFound = ff.FindNextFile();
        if(ff.IsDirectory() && !ff.IsDots())
            m_wndSoundPack.SetItemData(m_wndSoundPack.AddString(ff.GetFileName()), 1);
    }
    ff.Close();
    int nPack = m_szSoundPack.IsEmpty() ? -1 : m_wndSoundPack.FindStringExact(-1, m_szSoundPack);
    if(nPack < 0 || m_wndSoundPack.GetItemData(nPack) == 0)
        nPack = 0;
    m_wndSoundPack.SetCurSel(nPack);

    int nPos = m_wndPlaybackMode.AddString(LoadText(IDS_FULLY, _T("One by one")));
    ASSERT(nPos == PLAYBACKMODE_SYNC);
    nPos = m_wndPlaybackMode.AddString(LoadText(IDS_STOPPREVIOUS, _T("Interrupt previous")));
    ASSERT(nPos == PLAYBACKMODE_ASYNC);
    nPos = m_wndPlaybackMode.AddString(LoadText(IDS_SIMULTANEOUSLY, _T("All at once")));
    ASSERT(nPos == PLAYBACKMODE_TEAMTALK);
    m_wndPlaybackMode.SetCurSel(m_nPlaybackMode);

    m_wndClientSoundsVsVoice.SetRange(0, 100, TRUE);
    m_wndClientSoundsVsVoice.SetPos(m_nClientSoundsVsVoice);
    OnCbnSelchangeComboPBMode();

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

CString CSoundEventsPage::GetEventFilePath(const CString& szInitFile)
{
    CString filetypes = LoadText(IDS_SOUNDEVENTSWAVFILES, _T("Wave files (*.wav)|*.wav|All files (*.*)|*.*|"));
    CFileDialog dlg(TRUE, 0, szInitFile.IsEmpty()?0:szInitFile, OFN_FILEMUSTEXIST| OFN_HIDEREADONLY, filetypes, this);
    TCHAR s[MAX_PATH];
    CString szFilePath;
    GetCurrentDirectory(MAX_PATH, s);
    if(dlg.DoModal() == IDOK)
        szFilePath = dlg.GetPathName();
    SetCurrentDirectory(s);

    return szFilePath;
}

void CSoundEventsPage::ApplySoundPack()
{
    static const std::map<SoundEvent, LPCTSTR> defaults = {
        { SOUNDEVENT_USER_JOIN, _T(DEFAULT_SOUNDEVENT_USERJOINED) },
        { SOUNDEVENT_USER_LEFT, _T(DEFAULT_SOUNDEVENT_USERLEFT) },
        { SOUNDEVENT_USER_LOGGED_IN, _T(DEFAULT_SOUNDEVENT_USERLOGGEDIN) },
        { SOUNDEVENT_USER_LOGGED_OUT, _T(DEFAULT_SOUNDEVENT_USERLOGGEDOUT) },
        { SOUNDEVENT_USER_TEXTMSG, _T(DEFAULT_SOUNDEVENT_PRIVTEXTMSG) },
        { SOUNDEVENT_USER_TEXTMSGSENT, _T(DEFAULT_SOUNDEVENT_PRIVTEXTMSGSENT) },
        { SOUNDEVENT_USER_CHANNEL_TEXTMSG, _T(DEFAULT_SOUNDEVENT_CHANTEXTMSG) },
        { SOUNDEVENT_USER_CHANNEL_TEXTMSGSENT, _T(DEFAULT_SOUNDEVENT_CHANTEXTMSGSENT) },
        { SOUNDEVENT_USER_BROADCAST_TEXTMSG, _T(DEFAULT_SOUNDEVENT_BCASTTEXTMSG) },
        { SOUNDEVENT_USER_QUESTIONMODE, _T(DEFAULT_SOUNDEVENT_QUESTIONMODE) },
        { SOUNDEVENT_USER_DESKTOP_ACCESS, _T(DEFAULT_SOUNDEVENT_DESKTOPACCESS) },
        { SOUNDEVENT_USER_VIDEOSESSION_NEW, _T(DEFAULT_SOUNDEVENT_VIDEOSESSION) },
        { SOUNDEVENT_USER_DESKTOPSESSION_NEW, _T(DEFAULT_SOUNDEVENT_DESKTOPSESSION) },
        { SOUNDEVENT_CONNECTION_LOST, _T(DEFAULT_SOUNDEVENT_SERVERLOST) },
        { SOUNDEVENT_PUSHTOTALK, _T(DEFAULT_SOUNDEVENT_PTTHOTKEY) },
        { SOUNDEVENT_FILES_UPDATED, _T(DEFAULT_SOUNDEVENT_FILESUPDATE) },
        { SOUNDEVENT_FILETX_COMPLETE, _T(DEFAULT_SOUNDEVENT_FILETXCOMPLETE) },
        { SOUNDEVENT_VOICEACTIVATED, _T(DEFAULT_SOUNDEVENT_VOICEACTIVATED) },
        { SOUNDEVENT_VOICEDEACTIVATED, _T(DEFAULT_SOUNDEVENT_VOICEDEACTIVATED) },
        { SOUNDEVENT_ENABLE_VOICEACTIVATION, _T(DEFAULT_SOUNDEVENT_ENABLEVOICEACT) },
        { SOUNDEVENT_DISABLE_VOICEACTIVATION, _T(DEFAULT_SOUNDEVENT_DISABLEVOICEACT) },
        { SOUNDEVENT_ME_ENABLE_VOICEACTIVATION, _T(DEFAULT_SOUNDEVENT_ME_ENABLEVOICEACT) },
        { SOUNDEVENT_ME_DISABLE_VOICEACTIVATION, _T(DEFAULT_SOUNDEVENT_ME_DISABLEVOICEACT) },
        { SOUNDEVENT_ENABLE_MUTE_ALL, _T(DEFAULT_SOUNDEVENT_ENABLEMUTEALL) },
        { SOUNDEVENT_DISABLE_MUTE_ALL, _T(DEFAULT_SOUNDEVENT_DISABLEMUTEALL) },
        { SOUNDEVENT_TRANSMITQUEUE_HEAD, _T(DEFAULT_SOUNDEVENT_TRANSMITQUEUE_READY) },
        { SOUNDEVENT_TRANSMITQUEUE_STOP, _T(DEFAULT_SOUNDEVENT_TRANSMITQUEUE_STOP) },
        { SOUNDEVENT_INTERCEPT, _T(DEFAULT_SOUNDEVENT_INTERCEPT) },
        { SOUNDEVENT_INTERCEPT_END, _T(DEFAULT_SOUNDEVENT_INTERCEPTEND) },
        { SOUNDEVENT_USER_TYPING, _T(DEFAULT_SOUNDEVENT_USERTYPING) },
    };

    // use default sounds and replace those which the sound pack provides
    for(auto i = defaults.begin(); i != defaults.end(); ++i)
    {
        CString szDefault = i->second;
        m_SoundFiles[i->first] = szDefault;
        if(m_szSoundPack.IsEmpty())
            continue;

        CString szFileName = szDefault.Mid(szDefault.ReverseFind('\\') + 1);
        CString szPackFile = SOUNDSFOLDER _T("\\") + m_szSoundPack + _T("\\") + szFileName;
        DWORD dwAttr = GetFileAttributes(szPackFile);
        if(dwAttr != INVALID_FILE_ATTRIBUTES && (dwAttr & FILE_ATTRIBUTE_DIRECTORY) == 0)
            m_SoundFiles[i->first] = szPackFile;
    }
}

void CSoundEventsPage::OnCbnSelchangeComboSoundPack()
{
    int nSel = m_wndSoundPack.GetCurSel();
    if(nSel < 0)
        return;

    if(m_wndSoundPack.GetItemData(nSel))
        m_wndSoundPack.GetLBText(nSel, m_szSoundPack);
    else
        m_szSoundPack.Empty();

    ApplySoundPack();
    SetTimer(1, 0, NULL);
}

void CSoundEventsPage::ToggleItem(HTREEITEM hItem)
{
    SoundEvent e = SoundEvent(m_wndTree.GetItemData(hItem));
    if(m_wndTree.GetCheck(hItem))
        m_uSoundEvents &= ~e;
    else if(m_SoundFiles[e].GetLength())
        m_uSoundEvents |= e; // file is chosen with the Browse button
    else
    {
        CString szFilePath = GetEventFilePath(m_SoundFiles[e]);
        if(!szFilePath.IsEmpty())
        {
            m_uSoundEvents |= e;
            m_SoundFiles[e] = szFilePath;
            if (IsDlgButtonChecked(IDC_CHECK_SNDPLAYONENABLE) == BST_CHECKED)
                PlayWaveFile(szFilePath, TRUE);
        }
        else
            m_wndTree.SetCheck(hItem, FALSE);
    }

    // only update the toggled item, rebuilding the tree confuses screen readers
    m_hPendingCheckItem = hItem;
    SetTimer(1, 0, NULL);
    UpdateSoundFile();
}

BEGIN_MESSAGE_MAP(CSoundEventsPage, CPropertyPage)
    ON_NOTIFY(TVN_KEYDOWN, IDC_TREE_SOUNDEVENTS, &CSoundEventsPage::OnTvnKeydownTreeSoundevents)
    ON_NOTIFY(NM_CLICK, IDC_TREE_SOUNDEVENTS, &CSoundEventsPage::OnNMClickTreeSoundevents)
    ON_CBN_SELCHANGE(IDC_COMBO_PLAYBACK_MODE, OnCbnSelchangeComboPBMode)
    ON_CBN_SELCHANGE(IDC_COMBO_SOUNDPACK, OnCbnSelchangeComboSoundPack)
    ON_WM_TIMER()
    ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_SOUNDEVENTS, &CSoundEventsPage::OnTvnSelchangedTreeSoundevents)
    ON_BN_CLICKED(IDC_BUTTON_SOUNDBROWSE, &CSoundEventsPage::OnBnClickedButtonSoundBrowse)
    ON_BN_CLICKED(IDC_BUTTON_SOUNDPLAY, &CSoundEventsPage::OnBnClickedButtonSoundPlay)
    ON_BN_CLICKED(IDC_BUTTON_SOUNDDEFAULT, &CSoundEventsPage::OnBnClickedButtonSoundDefault)
END_MESSAGE_MAP()


// CSoundEventsPage message handlers

void CSoundEventsPage::OnNMClickTreeSoundevents(NMHDR *pNMHDR, LRESULT *pResult)
{
    // TODO: Add your control notification handler code here
    *pResult = 0;
    UINT uFlags = 0;
    CPoint pt(0, 0);
    GetCursorPos(&pt);
    m_wndTree.ScreenToClient(&pt);
    HTREEITEM hItem = m_wndTree.HitTest(pt, &uFlags);
    if(NULL != hItem && (TVHT_ONITEMSTATEICON  & uFlags))
    {
        m_wndTree.SelectItem(hItem);
        ToggleItem(hItem);
    }
    *pResult = 0;
}

void CSoundEventsPage::OnTvnKeydownTreeSoundevents(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMTVKEYDOWN pTVKeyDown = reinterpret_cast<LPNMTVKEYDOWN>(pNMHDR);
    
    HTREEITEM hItem = m_wndTree.GetSelectedItem();
    if(pTVKeyDown->wVKey == VK_SPACE && hItem)
        ToggleItem(hItem);
    *pResult = 0;
}


void CSoundEventsPage::OnTimer(UINT_PTR nIDEvent)
{
    CPropertyPage::OnTimer(nIDEvent);
    KillTimer(nIDEvent);

    if(m_hPendingCheckItem)
    {
        HTREEITEM hPending = m_hPendingCheckItem;
        m_hPendingCheckItem = NULL;
        SoundEvent e = SoundEvent(m_wndTree.GetItemData(hPending));
        m_wndTree.SetCheck(hPending, (m_uSoundEvents & e) != 0);
        UpdateSoundFile();
        return;
    }

    DWORD_PTR dwItemData = SOUNDEVENT_NONE;
    if(m_wndTree.GetSelectedItem())
        dwItemData = m_wndTree.GetItemData(m_wndTree.GetSelectedItem());

    m_wndTree.DeleteAllItems();

    CString szText;
    szText = LoadText(IDS_USER_JOIN);
    HTREEITEM hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_JOIN);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_JOIN) != 0);
    
    szText = LoadText(IDS_USER_LEFT);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_LEFT);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_LEFT) != 0);

    szText = LoadText(IDS_USER_LOGGED_IN);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_LOGGED_IN);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_LOGGED_IN) != 0);

    szText = LoadText(IDS_USER_LOGGED_OUT);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_LOGGED_OUT);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_LOGGED_OUT) != 0);

    szText = LoadText(IDS_USER_TEXTMSG);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_TEXTMSG);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_TEXTMSG) != 0);

    szText = LoadText(IDS_USER_TEXTMSGSENT);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_TEXTMSGSENT);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_TEXTMSGSENT) != 0);

    szText = LoadText(IDS_USER_CHANMSG);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_CHANNEL_TEXTMSG);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_CHANNEL_TEXTMSG) != 0);

    szText = LoadText(IDS_USER_CHANMSGSENT);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_CHANNEL_TEXTMSGSENT);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_CHANNEL_TEXTMSGSENT) != 0);

    szText = LoadText(IDS_USER_BCASTMSG);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_BROADCAST_TEXTMSG);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_BROADCAST_TEXTMSG) != 0);

    szText = LoadText(IDS_SNDUSERTYPING, _T("User is typing a private text message in focused window"));
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_TYPING);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_TYPING) != 0);

    szText = LoadText(IDS_USER_QUESTIONMODE);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_QUESTIONMODE);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_QUESTIONMODE) != 0);

    szText = LoadText(IDS_USER_DESKACCESS_REQ);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_DESKTOP_ACCESS);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_DESKTOP_ACCESS) != 0);

    szText = LoadText(IDS_USER_NEWVIDEOSESSION);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_VIDEOSESSION_NEW);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_VIDEOSESSION_NEW) != 0);

    szText = LoadText(IDS_USER_NEWDESKTOPSESSION);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_USER_DESKTOPSESSION_NEW);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_USER_DESKTOPSESSION_NEW) != 0);

    szText = LoadText(IDS_CONNECTION_SERVERLOST);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_CONNECTION_LOST);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_CONNECTION_LOST) != 0);

    szText = LoadText(IDS_HOTKEY);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_PUSHTOTALK);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_PUSHTOTALK) != 0);

    szText = LoadText(IDS_VOICEACTIVATED);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_VOICEACTIVATED);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_VOICEACTIVATED) != 0);

    szText = LoadText(IDS_VOICEDEACTIVATED);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_VOICEDEACTIVATED);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_VOICEDEACTIVATED) != 0);

    szText = LoadText(IDS_ENABLEVOX);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_ENABLE_VOICEACTIVATION);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_ENABLE_VOICEACTIVATION) != 0);

    szText = LoadText(IDS_DISABLEVOX);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_DISABLE_VOICEACTIVATION);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_DISABLE_VOICEACTIVATION) != 0);

    szText = LoadText(IDS_ME_ENABLEVOX);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_ME_ENABLE_VOICEACTIVATION);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_ME_ENABLE_VOICEACTIVATION) != 0);

    szText = LoadText(IDS_ME_DISABLEVOX);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_ME_DISABLE_VOICEACTIVATION);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_ME_DISABLE_VOICEACTIVATION) != 0);

    szText = LoadText(IDS_ENABLEMUTEALL);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_ENABLE_MUTE_ALL);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_ENABLE_MUTE_ALL) != 0);

    szText = LoadText(IDS_DISABLEMUTEALL);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_DISABLE_MUTE_ALL);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_DISABLE_MUTE_ALL) != 0);

    szText = LoadText(IDS_SNDINTERCEPT, _T("Interception by another user"));
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_INTERCEPT);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_INTERCEPT) != 0);

    szText = LoadText(IDS_SNDINTERCEPTEND, _T("End of interception by another user"));
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_INTERCEPT_END);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_INTERCEPT_END) != 0);

    szText = LoadText(IDS_FILES_UPDATED);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_FILES_UPDATED);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_FILES_UPDATED) != 0);

    szText = LoadText(IDS_TRANSFER_COMPLETE);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_FILETX_COMPLETE);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_FILETX_COMPLETE) != 0);

    szText = LoadText(IDS_CHANNELSILENT);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_CHANNEL_SILENT);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_CHANNEL_SILENT) != 0);

    szText = LoadText(IDS_TXQUEUEHEAD);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_TRANSMITQUEUE_HEAD);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_TRANSMITQUEUE_HEAD) != 0);

    szText = LoadText(IDS_TXQUEUESTOP);
    hItem = m_wndTree.InsertItem(szText);
    m_wndTree.SetItemData(hItem, SOUNDEVENT_TRANSMITQUEUE_STOP);
    m_wndTree.SetCheck(hItem, (m_uSoundEvents & SOUNDEVENT_TRANSMITQUEUE_STOP) != 0);

    hItem = GetItemDataItem(m_wndTree, dwItemData);
    if(hItem)
        m_wndTree.SelectItem(hItem);
    UpdateSoundFile();
}

SoundEvent CSoundEventsPage::GetSelectedEvent()
{
    HTREEITEM hItem = m_wndTree.GetSelectedItem();
    if(!hItem)
        return SOUNDEVENT_NONE;
    return SoundEvent(m_wndTree.GetItemData(hItem));
}

void CSoundEventsPage::UpdateSoundFile()
{
    SoundEvent e = GetSelectedEvent();
    CString szFile = e != SOUNDEVENT_NONE ? m_SoundFiles[e] : CString();
    CString szCurrent;
    m_wndSoundFile.GetWindowText(szCurrent);
    if(szCurrent != szFile)
        m_wndSoundFile.SetWindowText(szFile);
    GetDlgItem(IDC_BUTTON_SOUNDBROWSE)->EnableWindow(e != SOUNDEVENT_NONE);
    GetDlgItem(IDC_BUTTON_SOUNDPLAY)->EnableWindow(!szFile.IsEmpty());
    GetDlgItem(IDC_BUTTON_SOUNDDEFAULT)->EnableWindow(e != SOUNDEVENT_NONE);
}

void CSoundEventsPage::OnTvnSelchangedTreeSoundevents(NMHDR *pNMHDR, LRESULT *pResult)
{
    UpdateSoundFile();
    *pResult = 0;
}

void CSoundEventsPage::OnBnClickedButtonSoundBrowse()
{
    HTREEITEM hItem = m_wndTree.GetSelectedItem();
    SoundEvent e = GetSelectedEvent();
    if(!hItem || e == SOUNDEVENT_NONE)
        return;
    CString szFilePath = GetEventFilePath(m_SoundFiles[e]);
    if(szFilePath.IsEmpty())
        return;
    m_SoundFiles[e] = szFilePath;
    m_uSoundEvents |= e;
    m_wndTree.SetCheck(hItem, TRUE);
    UpdateSoundFile();
}

void CSoundEventsPage::OnBnClickedButtonSoundPlay()
{
    SoundEvent e = GetSelectedEvent();
    if(e != SOUNDEVENT_NONE && m_SoundFiles[e].GetLength())
        PlayWaveFile(m_SoundFiles[e], TRUE);
}

void CSoundEventsPage::OnBnClickedButtonSoundDefault()
{
    SoundEvent e = GetSelectedEvent();
    if(e == SOUNDEVENT_NONE)
        return;
    // get the default (or sound pack's) file of this event only
    std::map<SoundEvent, CString> files = m_SoundFiles;
    ApplySoundPack();
    CString szDefault = m_SoundFiles[e];
    m_SoundFiles = files;
    m_SoundFiles[e] = szDefault;
    UpdateSoundFile();
}

void CSoundEventsPage::OnCbnSelchangeComboPBMode()
{
    if (m_wndPlaybackMode.GetCurSel() == PLAYBACKMODE_TEAMTALK)
        m_wndClientSoundsVsVoice.EnableWindow(TRUE);
    else
        m_wndClientSoundsVsVoice.EnableWindow(FALSE);
    // TeamTalk playback mode always uses TeamTalk's sound output device
    GetDlgItem(IDC_CHECK_SNDEVENTTTDEVICE)->EnableWindow(m_wndPlaybackMode.GetCurSel() != PLAYBACKMODE_TEAMTALK);
}
