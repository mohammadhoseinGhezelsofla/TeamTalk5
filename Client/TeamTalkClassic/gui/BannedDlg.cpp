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

// gui\BannedDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Resource.h"
#include "BannedDlg.h"


static CResizer::CBorderInfo s_bi[] = {

    {IDC_LIST_BANNED,	
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft}, 
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop},  
    {CResizer::eProportional, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 

    {IDC_LIST_UNBANNED,	
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft}, 
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop},  
    {CResizer::eProportional, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 

    {IDC_STATIC_BANNED,	
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft}, 
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop},  
    {CResizer::eProportional, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 

    {IDC_STATIC_UNBANNED,	
    {CResizer::eFixed, IDC_STATIC_BANNED, CResizer::eLeft}, 
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop},  
    {CResizer::eProportional, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 

    {IDC_BUTTON_BAN,	
    {CResizer::eFixed, IDC_STATIC_BANNED, CResizer::eLeft}, 
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},  
    {CResizer::eFixed, IDC_STATIC_BANNED, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 

    {IDC_BUTTON_UNBAN,	
    {CResizer::eFixed, IDC_STATIC_BANNED, CResizer::eLeft}, 
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},  
    {CResizer::eFixed, IDC_STATIC_BANNED, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}}, 

    {IDC_STATIC_NEWBAN,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},
    {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

    {IDC_STATIC_NEWBANTYPE,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

    {IDC_COMBO_NEWBANTYPE,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

    {IDC_STATIC_NEWBANVALUE,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

    {IDC_EDIT_NEWBAN,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},
    {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

    {IDC_STATIC_NEWBANSUBNET,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},
    {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

    {IDC_BUTTON_NEWBAN,
    {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom},
    {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eBottom}},

};

extern TTInstance* ttInst;

// CBannedDlg dialog

IMPLEMENT_DYNAMIC(CBannedDlg, CDialog)
CBannedDlg::CBannedDlg(CWnd* pParent /*=NULL*/)
: CDialog(CBannedDlg::IDD, pParent)
{
}

CBannedDlg::~CBannedDlg()
{
}

void CBannedDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_BANNED, m_wndBanned);
    DDX_Control(pDX, IDC_LIST_UNBANNED, m_wndUnbanned);
    DDX_Control(pDX, IDC_COMBO_NEWBANTYPE, m_wndNewBanType);
    DDX_Control(pDX, IDC_EDIT_NEWBAN, m_wndNewBan);
}

void CBannedDlg::OnDestroy()
{
    SaveDialogPlacement(this, "bannedusers");
    CDialog::OnDestroy();
}

BOOL CBannedDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    RestoreDialogPlacement(this, "bannedusers");

    TRANSLATE(*this, IDD);

    int i = m_wndNewBanType.AddString(LoadText(IDS_BANTYPEDLGIPADDR, _T("Ban IP-address")));
    m_wndNewBanType.SetItemData(i, BANTYPE_IPADDR);
    i = m_wndNewBanType.AddString(LoadText(IDS_BANTYPEDLGUSERNAME, _T("Ban username")));
    m_wndNewBanType.SetItemData(i, BANTYPE_USERNAME);
    m_wndNewBanType.SetCurSel(0);

    Update();

    const int nSize = sizeof(s_bi)/sizeof(s_bi[0]);
    m_resizer.Init(m_hWnd, NULL, s_bi, nSize);

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

CString CBannedDlg::GetBanText(const BannedUser& ban, BOOL bBanType)
{
    CString szUser;
    if (bBanType)
    {
        CString bantype;
        if(ban.uBanTypes & BANTYPE_USERNAME)
            bantype += LoadText(IDS_UNBAN, _T("User"));
        if (ban.uBanTypes & BANTYPE_IPADDR)
            bantype += (bantype.GetLength()? _T(", ") + LoadText(IDS_IPADDRBAN, _T("IP")) : LoadText(IDS_IPADDRBAN, _T("IP")));
        if (ban.uBanTypes & BANTYPE_CHANNEL)
            bantype += (bantype.GetLength()? _T(", ") + LoadText(IDS_CHANNELBAN, _T("Channel")) : LoadText(IDS_CHANNELBAN, _T("Channel")));
        szUser.Format(_T("%s (%s): %s, %s, %s"), ban.szNickname, ban.szUsername, LPCTSTR(bantype),
            ban.szIPAddress, LPCTSTR(FormatServerDateTime(ban.szBanTime)));
    }
    else
    {
        szUser.Format(_T("%s, %s, %s, %s"), ban.szNickname, ban.szUsername,
            ban.szIPAddress, LPCTSTR(FormatServerDateTime(ban.szBanTime)));
    }

    // user who created the ban
    if (_tcslen(ban.szOwner))
    {
        CString szOwner;
        szOwner.Format(LoadText(IDS_BANCREATOR, _T("Creator: %s")), ban.szOwner);
        szUser += _T(", ") + szOwner;
    }
    return szUser;
}

void CBannedDlg::Update()
{
    m_wndBanned.ResetContent();
    m_wndUnbanned.ResetContent();

    for(size_t i=0;i<m_vecBanned.size();i++)
        m_wndBanned.AddString(GetBanText(m_vecBanned[i], TRUE));

    for(size_t i=0;i<m_vecUnBanned.size();i++)
        m_wndUnbanned.AddString(GetBanText(m_vecUnBanned[i], FALSE));
}

BEGIN_MESSAGE_MAP(CBannedDlg, CDialog)
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDOK, OnBnClickedOk)
    ON_BN_CLICKED(IDC_BUTTON_UNBAN, OnBnClickedButtonUnban)
    ON_BN_CLICKED(IDC_BUTTON_BAN, OnBnClickedButtonBan)
    ON_WM_SIZE()
    ON_BN_CLICKED(IDC_BUTTON_NEWBAN, &CBannedDlg::OnBnClickedButtonNewban)
    ON_LBN_SELCHANGE(IDC_LIST_BANNED, &CBannedDlg::OnLbnSelchangeListBanned)
END_MESSAGE_MAP()


// CBannedDlg message handlers

void CBannedDlg::OnBnClickedOk()
{
    OnOK();
}

void CBannedDlg::OnBnClickedButtonUnban()
{
    for(int i=m_wndBanned.GetCount()-1;i>=0;i--)
        if(m_wndBanned.GetSel(i) > 0)
        {
            m_vecUnBanned.push_back(m_vecBanned[i]);
            m_vecBanned.erase(m_vecBanned.begin()+i);
        }

        Update();
}

void CBannedDlg::OnBnClickedButtonBan()
{
    for(int i=m_wndUnbanned.GetCount()-1;i>=0;i--)
        if(m_wndUnbanned.GetSel(i) > 0)
        {
            m_vecBanned.push_back(m_vecUnBanned[i]);
            m_vecUnBanned.erase(m_vecUnBanned.begin()+i);
        }

        Update();
}

void CBannedDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialog::OnSize(nType, cx, cy);

    m_resizer.Move();
}

BOOL CBannedDlg::PreTranslateMessage(MSG* pMsg)
{
    // Enter in new ban text box adds the ban (instead of closing the dialog)
    if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN &&
        pMsg->hwnd == m_wndNewBan.GetSafeHwnd())
    {
        if (m_wndNewBan.GetWindowTextLength())
        {
            OnBnClickedButtonNewban();
            m_wndBanned.SetFocus();
        }
        return TRUE;
    }
    return CDialog::PreTranslateMessage(pMsg);
}

void CBannedDlg::OnBnClickedButtonNewban()
{
    UINT uBanType = UINT(m_wndNewBanType.GetItemData(m_wndNewBanType.GetCurSel()));
    CString szText;
    m_wndNewBan.GetWindowText(szText);
    szText.Trim();
    // IP-address cannot be empty, but username can (anonymous)
    if ((uBanType & BANTYPE_IPADDR) && szText.IsEmpty())
        return;

    BannedUser ban = {};
    ban.uBanTypes = BanTypes(uBanType);
    if (m_szChannelPath.GetLength())
    {
        ban.uBanTypes |= BANTYPE_CHANNEL;
        COPYTTSTR(ban.szChannelPath, m_szChannelPath);
    }
    if (uBanType & BANTYPE_IPADDR)
        COPYTTSTR(ban.szIPAddress, szText);
    if (uBanType & BANTYPE_USERNAME)
        COPYTTSTR(ban.szUsername, szText);

    if (TT_DoBan(ttInst, &ban) > 0)
    {
        m_wndNewBan.SetWindowText(_T(""));
        m_vecBanned.push_back(ban);
        Update();
    }
}

void CBannedDlg::OnLbnSelchangeListBanned()
{
    // show IP-address or username of current selection in new ban text box
    int nIndex = m_wndBanned.GetCaretIndex();
    if (nIndex < 0 || nIndex >= int(m_vecBanned.size()))
        return;

    const BannedUser& ban = m_vecBanned[nIndex];
    UINT uBanType = UINT(m_wndNewBanType.GetItemData(m_wndNewBanType.GetCurSel()));
    if ((uBanType & BANTYPE_IPADDR) && (ban.uBanTypes & BANTYPE_IPADDR))
        m_wndNewBan.SetWindowText(ban.szIPAddress);
    else if ((uBanType & BANTYPE_USERNAME) && (ban.uBanTypes & BANTYPE_USERNAME))
        m_wndNewBan.SetWindowText(ban.szUsername);
}
