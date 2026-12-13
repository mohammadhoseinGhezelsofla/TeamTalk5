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
#include "WindowPage.h"
#include "Helper.h"
#include "ChatHistoryEventsDlg.h"
#include "ChatTemplatesDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// CWindowPage dialog

IMPLEMENT_DYNAMIC(CWindowPage, CPropertyPage)
CWindowPage::CWindowPage()
    : CPropertyPage(CWindowPage::IDD)
    , m_bPopMsg(FALSE)
    , m_bAlwaysOnTop(FALSE)
  , m_bShowUserCount(FALSE)
    , m_nChanDbClick(DBCLICK_CHANNEL_JOIN)
    , m_bServnameDisp(FALSE)
    , m_bQuitClearChannels(FALSE)
    , m_szLanguage(_T(""))
    , m_bCheckUpdates(FALSE)
    , m_bCheckBetaUpdates(FALSE)
    , m_bVuMeter(FALSE)
    , m_nTextLen(TT_STRLEN)
    , m_nUserDisplayMode(USERDISPLAY_NICKNAME)
    , m_nSorting(0)
    , m_bEmoji(FALSE)
    , m_bShiftEnterNewLine(FALSE)
    , m_bRestoreDlgPlacement(FALSE)
    , m_uChatHistoryEvents(CHATHISTORY_DEFAULT)
    , m_bAutoExpand(FALSE)
    , m_bActivateMsgDlg(TRUE)
    , m_bSubChanUserCount(FALSE)
    , m_bShowTreeIcons(TRUE)
    , m_bLocalFormat(TRUE)
    , m_bShowChanTopic(FALSE)
{
    m_bTray = FALSE;
    m_bStartMinimized = FALSE;
    memset(&m_lf, 0, sizeof(LOGFONT) );
    m_Font.bBold = m_Font.bItalic = m_Font.bUnderline = FALSE;
    m_Font.nSize = 0;
}

CWindowPage::~CWindowPage()
{
}

void CWindowPage::DoDataExchange(CDataExchange* pDX)
{
    CPropertyPage::DoDataExchange(pDX);
    DDX_Check(pDX, IDC_CHECK_STARTMINIMIZED, m_bStartMinimized);
    DDX_Check(pDX, IDC_CHECK_TRAY, m_bTray);
    DDX_Control(pDX, IDC_STATIC_FONTNAME, m_wndFontName);
    DDX_Check(pDX, IDC_CHECK_POPUPMSG, m_bPopMsg);
    DDX_Check(pDX, IDC_CHECK_ALWAYSONTOP, m_bAlwaysOnTop);
    DDX_Check(pDX, IDC_CHECK_SHOWUSERCOUNT, m_bShowUserCount);
    DDX_Control(pDX, IDC_COMBO_CHANDBCLICK, m_wndChanDbClick);
    if(pDX->m_bSaveAndValidate)
        m_nChanDbClick = int(GetItemData(m_wndChanDbClick, m_nChanDbClick));
    DDX_Check(pDX, IDC_CHECK_SERVNAMEDISP, m_bServnameDisp);
    DDX_Check(pDX, IDC_CHECK_QUITCLEAR, m_bQuitClearChannels);
    DDX_CBString(pDX, IDC_COMBO_LANGUAGE, m_szLanguage);
    DDX_Control(pDX, IDC_COMBO_LANGUAGE, m_wndLanguages);
    DDX_Check(pDX, IDC_CHECK_CHECKUPDATES, m_bCheckUpdates);
    DDX_Check(pDX, IDC_CHECK_CHECKBETAUPDATES, m_bCheckBetaUpdates);
    DDX_Check(pDX, IDC_CHECK_VUMETER, m_bVuMeter);
    DDX_Text(pDX, IDC_EDIT_LIMITTEXT, m_nTextLen);
    DDX_Control(pDX, IDC_SPIN_TEXTLEN, m_wndSpinTextLen);
    DDV_MinMaxInt(pDX, m_nTextLen, 1, TT_STRLEN);
    DDX_Control(pDX, IDC_COMBO_USERDISPLAYMODE, m_wndUserDisplayMode);
    DDX_CBIndex(pDX, IDC_COMBO_USERDISPLAYMODE, m_nUserDisplayMode);
    DDX_Control(pDX, IDC_COMBO_SORTCHANNELS, m_wndSorting);
    DDX_CBIndex(pDX, IDC_COMBO_SORTCHANNELS, m_nSorting);
    DDX_Check(pDX, IDC_CHECK_EMOJI, m_bEmoji);
    DDX_Check(pDX, IDC_CHECK_SHIFTENTERNEWLINE, m_bShiftEnterNewLine);
    DDX_Check(pDX, IDC_CHECK_RESTOREDLGPLACEMENT, m_bRestoreDlgPlacement);
    DDX_Check(pDX, IDC_CHECK_AUTOEXPANDCHANNELS, m_bAutoExpand);
    DDX_Check(pDX, IDC_CHECK_ACTIVATEMSGDLG, m_bActivateMsgDlg);
    DDX_Check(pDX, IDC_CHECK_SUBCHANUSERCOUNT, m_bSubChanUserCount);
    DDX_Check(pDX, IDC_CHECK_SHOWTREEICONS, m_bShowTreeIcons);
    DDX_Check(pDX, IDC_CHECK_LOCALFORMAT, m_bLocalFormat);
    DDX_Check(pDX, IDC_CHECK_SHOWCHANTOPIC, m_bShowChanTopic);
    DDX_Text(pDX, IDC_EDIT_TIMESTAMPFORMAT, m_szTimestampFormat);
    DDX_Check(pDX, IDC_CHECK_CHATHISTORYLIST, m_bChatHistoryList);
    DDX_Control(pDX, IDC_EDIT_TIMESTAMPFORMAT, m_wndTimestampFormat);
    DDX_Control(pDX, IDC_CHECK_SHOWUSERCOUNT, m_wndShowUserCount);
    DDX_Control(pDX, IDC_CHECK_SUBCHANUSERCOUNT, m_wndSubChanUserCount);
}

void CWindowPage::ShowFont()
{
    if(m_Font.nSize==0)
    {
        CString szDefault;
        szDefault.LoadString(IDS_DEFAULT);
        m_wndFontName.SetWindowText(szDefault);
        TRANSLATE(m_wndFontName, IDS_DEFAULT);
    }
    else
    {
        CString szFontName = m_Font.szFaceName;
        if(    m_Font.bBold )
            szFontName += ", B";
        if(    m_Font.bItalic )
            szFontName += ", I";
        if(    m_Font.bUnderline )
            szFontName += ", U";
        CString s;s.Format(_T(", %d"), m_Font.nSize);
        szFontName += s;
        m_wndFontName.SetWindowText(szFontName);
    }
}

BEGIN_MESSAGE_MAP(CWindowPage, CPropertyPage)
    ON_BN_CLICKED(IDC_BUTTON_FONT, OnBnClickedButtonFont)
    ON_BN_CLICKED(IDC_BUTTON_CHATHISTORYEVENTS, OnBnClickedButtonChatHistoryEvents)
    ON_BN_CLICKED(IDC_BUTTON_CHATTEMPLATES, OnBnClickedButtonChatTemplates)
    ON_BN_CLICKED(IDC_BUTTON_TIMESTAMPFORMATVARS, OnBnClickedButtonTimestampFormatVars)
    ON_BN_CLICKED(IDC_CHECK_SHOWUSERCOUNT, OnBnClickedCheckShowusercount)
END_MESSAGE_MAP()


// CWindowPage message handlers


void CWindowPage::OnBnClickedButtonFont()
{
    CFontDialog dlg(&m_lf);

    if(dlg.DoModal() == IDOK)
    {
        LOGFONT f;
        dlg.GetCurrentFont(&f);
        m_Font.szFaceName = f.lfFaceName;
        if(dlg.GetSize()>0)
            m_Font.nSize = dlg.GetSize()/10;
        else
            m_Font.nSize = 12;
        m_Font.bBold = dlg.IsBold();
        m_Font.bItalic = dlg.IsItalic();
        m_Font.bUnderline = dlg.IsUnderline();

        ShowFont();
        //CClientDC hDC(this);
        //f.lfHeight = -MulDiv(1, GetDeviceCaps(hDC, LOGPIXELSY), 72);
        memcpy( &m_lf, &f, sizeof(LOGFONT) );
    }
}

void CWindowPage::OnBnClickedCheckShowusercount()
{
    m_wndSubChanUserCount.EnableWindow(m_wndShowUserCount.GetCheck() == BST_CHECKED);
}

void CWindowPage::OnBnClickedButtonChatHistoryEvents()
{
    CChatHistoryEventsDlg dlg(this);
    dlg.m_uEvents = m_uChatHistoryEvents;
    if(dlg.DoModal() == IDOK)
        m_uChatHistoryEvents = dlg.m_uEvents;
}

void CWindowPage::OnBnClickedButtonChatTemplates()
{
    CChatTemplatesDlg dlg(this);
    dlg.DoModal();
}

void CWindowPage::OnBnClickedButtonTimestampFormatVars()
{
    timestampvars_t vars = GetTimestampFormatVariables();
    CMenu menu;
    menu.CreatePopupMenu();
    for (size_t i = 0; i < vars.size(); ++i)
        menu.AppendMenu(MF_STRING, i + 1, vars[i].second + _T("\t") + vars[i].first);

    CRect rect;
    GetDlgItem(IDC_BUTTON_TIMESTAMPFORMATVARS)->GetWindowRect(&rect);
    UINT uCmd = menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RETURNCMD | TPM_NONOTIFY, rect.left, rect.bottom, this);
    if (uCmd > 0 && uCmd <= vars.size())
    {
        m_wndTimestampFormat.SetFocus();
        m_wndTimestampFormat.ReplaceSel(vars[uCmd - 1].first, TRUE);
    }
}

BOOL CWindowPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();

    CString szAsc = LoadText(IDS_ASCENDING, _T("Ascending"));
    CString szPop = LoadText(IDS_POPULATED, _T("Population"));

    m_wndSorting.AddString(szAsc);
    m_wndSorting.AddString(szPop);
    m_wndSorting.SetCurSel(m_nSorting);

    m_wndUserDisplayMode.AddString(LoadText(IDS_USERDISPLAY_NICKNAME, _T("Nickname")));
    m_wndUserDisplayMode.AddString(LoadText(IDS_USERDISPLAY_USERNAME, _T("Username")));
    m_wndUserDisplayMode.AddString(LoadText(IDS_USERDISPLAY_BOTH, _T("Nickname (Username)")));
    if (m_nUserDisplayMode < 0 || m_nUserDisplayMode > USERDISPLAY_NICKNAME_USERNAME)
        m_nUserDisplayMode = USERDISPLAY_NICKNAME;
    m_wndUserDisplayMode.SetCurSel(m_nUserDisplayMode);

    m_wndChanDbClick.SetItemData(m_wndChanDbClick.AddString(LoadText(IDS_DBCLICK_NOTHING, _T("Do nothing"))), DBCLICK_CHANNEL_NOTHING);
    m_wndChanDbClick.SetItemData(m_wndChanDbClick.AddString(LoadText(IDS_DBCLICK_JOIN, _T("Join only"))), DBCLICK_CHANNEL_JOIN);
    m_wndChanDbClick.SetItemData(m_wndChanDbClick.AddString(LoadText(IDS_DBCLICK_LEAVE, _T("Leave only"))), DBCLICK_CHANNEL_LEAVE);
    m_wndChanDbClick.SetItemData(m_wndChanDbClick.AddString(LoadText(IDS_DBCLICK_JOINLEAVE, _T("Join or leave"))), DBCLICK_CHANNEL_JOINLEAVE);
    SetCurSelItemData(m_wndChanDbClick, m_nChanDbClick);

    TRANSLATE(*this, IDD);

    m_wndSpinTextLen.SetRange32(1, TT_STRLEN);

    OnBnClickedCheckShowusercount();

    //convert font to LOGFONT
    ConvertFont(m_Font, m_lf);

    ShowFont();

    CStringList strings;
    GetLanguageFiles(strings);
    strings.AddHead(_T(""));

    for(POSITION pos=strings.GetHeadPosition();pos!=NULL;)
        m_wndLanguages.AddString(strings.GetNext(pos));

    if(!m_szLanguage.IsEmpty())
        m_wndLanguages.SelectString(-1, m_szLanguage);

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}
