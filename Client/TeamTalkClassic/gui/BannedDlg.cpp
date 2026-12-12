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
#include <algorithm>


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

    {IDC_STATIC_BANFILTER,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop},
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop}},

    {IDC_EDIT_BANFILTER,
    {CResizer::eFixed, IDC_MAIN, CResizer::eLeft},
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop},
    {CResizer::eFixed, IDC_MAIN, CResizer::eRight},
    {CResizer::eFixed, IDC_MAIN, CResizer::eTop}},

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
    DDX_Control(pDX, IDC_EDIT_BANFILTER, m_wndFilter);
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

    InstallFocusSafeList(m_wndBanned.GetSafeHwnd(), TRUE);
    InstallFocusSafeList(m_wndUnbanned.GetSafeHwnd(), TRUE);

    int i = m_wndNewBanType.AddString(LoadText(IDS_BANTYPEDLGIPADDR, _T("Ban IP-address")));
    m_wndNewBanType.SetItemData(i, BANTYPE_IPADDR);
    i = m_wndNewBanType.AddString(LoadText(IDS_BANTYPEDLGUSERNAME, _T("Ban username")));
    m_wndNewBanType.SetItemData(i, BANTYPE_USERNAME);
    m_wndNewBanType.SetCurSel(0);

    Update();

    const int nSize = sizeof(s_bi)/sizeof(s_bi[0]);
    m_resizer.Init(m_hWnd, NULL, s_bi, nSize);

    m_wndBanned.SetFocus();

    return FALSE;  // return TRUE unless you set the focus to a control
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
    // item data of list boxes is index in m_vecBanned/m_vecUnBanned
    m_wndBanned.ResetContent();
    m_wndUnbanned.ResetContent();

    // search by IP-address or username
    CString szFilter;
    m_wndFilter.GetWindowText(szFilter);
    szFilter.Trim();
    szFilter.MakeLower();

    std::vector<size_t> order;
    for(size_t i=0;i<m_vecBanned.size();i++)
    {
        if (szFilter.GetLength())
        {
            CString szIPAddr = m_vecBanned[i].szIPAddress, szUsername = m_vecBanned[i].szUsername;
            szIPAddr.MakeLower();
            szUsername.MakeLower();
            if (szIPAddr.Find(szFilter) < 0 && szUsername.Find(szFilter) < 0)
                continue;
        }
        order.push_back(i);
    }

    if (m_szSort.size())
    {
        const bool asc = m_bSortAscending;
        std::stable_sort(order.begin(), order.end(), [this, asc](size_t ia, size_t ib)
        {
            const BannedUser& a = m_vecBanned[ia];
            const BannedUser& b = m_vecBanned[ib];
            int cmp = 0;
            if (m_szSort == "username")
                cmp = lstrcmpi(a.szUsername, b.szUsername);
            else if (m_szSort == "bantype")
                cmp = int(a.uBanTypes) - int(b.uBanTypes);
            else if (m_szSort == "bantime")
                cmp = _tcscmp(a.szBanTime, b.szBanTime);
            else if (m_szSort == "ipaddr")
                cmp = lstrcmpi(a.szIPAddress, b.szIPAddress);
            return asc ? cmp < 0 : cmp > 0;
        });
    }

    for(size_t i : order)
    {
        int pos = m_wndBanned.AddString(GetBanText(m_vecBanned[i], TRUE));
        m_wndBanned.SetItemData(pos, DWORD_PTR(i));
    }

    for(size_t i=0;i<m_vecUnBanned.size();i++)
    {
        int pos = m_wndUnbanned.AddString(GetBanText(m_vecUnBanned[i], FALSE));
        m_wndUnbanned.SetItemData(pos, DWORD_PTR(i));
    }
}

std::vector<size_t> CBannedDlg::GetSelection(CListBox& wndList)
{
    // descending so items can be erased from vector
    std::vector<size_t> indexes;
    for (int i = 0; i < wndList.GetCount(); i++)
    {
        if (wndList.GetSel(i) > 0)
            indexes.push_back(size_t(wndList.GetItemData(i)));
    }
    std::sort(indexes.rbegin(), indexes.rend());
    return indexes;
}

BEGIN_MESSAGE_MAP(CBannedDlg, CDialog)
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDOK, OnBnClickedOk)
    ON_BN_CLICKED(IDC_BUTTON_UNBAN, OnBnClickedButtonUnban)
    ON_BN_CLICKED(IDC_BUTTON_BAN, OnBnClickedButtonBan)
    ON_WM_SIZE()
    ON_BN_CLICKED(IDC_BUTTON_NEWBAN, &CBannedDlg::OnBnClickedButtonNewban)
    ON_LBN_SELCHANGE(IDC_LIST_BANNED, &CBannedDlg::OnLbnSelchangeListBanned)
    ON_WM_CONTEXTMENU()
    ON_EN_CHANGE(IDC_EDIT_BANFILTER, &CBannedDlg::OnEnChangeEditBanfilter)
END_MESSAGE_MAP()


// CBannedDlg message handlers

void CBannedDlg::OnBnClickedOk()
{
    OnOK();
}

void CBannedDlg::OnBnClickedButtonUnban()
{
    for (size_t i : GetSelection(m_wndBanned))
    {
        m_vecUnBanned.push_back(m_vecBanned[i]);
        m_vecBanned.erase(m_vecBanned.begin()+i);
    }

    Update();
}

void CBannedDlg::OnBnClickedButtonBan()
{
    for (size_t i : GetSelection(m_wndUnbanned))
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
    // Enter in search box moves to search result
    if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN &&
        pMsg->hwnd == m_wndFilter.GetSafeHwnd())
    {
        m_wndBanned.SetFocus();
        return TRUE;
    }
    return CDialog::PreTranslateMessage(pMsg);
}

void CBannedDlg::OnEnChangeEditBanfilter()
{
    Update();
}

void CBannedDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
    if (pWnd != &m_wndBanned && pWnd != &m_wndUnbanned)
    {
        CDialog::OnContextMenu(pWnd, point);
        return;
    }

    CListBox* pList = static_cast<CListBox*>(pWnd);
    // activated by keyboard
    if (point.x == -1 && point.y == -1)
    {
        CRect rect;
        int nSel = pList->GetCurSel();
        if (nSel != LB_ERR && pList->GetItemRect(nSel, &rect) != LB_ERR)
        {
            pList->ClientToScreen(&rect);
            point.x = rect.left + 15;
            point.y = rect.top + 8;
        }
        else
        {
            pWnd->GetWindowRect(&rect);
            point.x = rect.left + 15;
            point.y = rect.top + 8;
        }
    }
    else
    {
        CPoint ptClient = point;
        pList->ScreenToClient(&ptClient);
        BOOL bOutside = TRUE;
        UINT uItem = pList->ItemFromPoint(ptClient, bOutside);
        if (!bOutside && int(uItem) != pList->GetCurSel())
        {
            pList->SetCurSel(uItem);
            if (pList == &m_wndBanned)
                OnLbnSelchangeListBanned();
        }
    }

    static const sortcolumns_t columns = {
        { IDS_SORTUSERNAME, "username" },
        { IDS_SORTBANTYPE, "bantype" },
        { IDS_SORTBANTIME, "bantime" },
        { IDS_SORTIPADDRESS, "ipaddr" },
    };

    CMenu menu;
    menu.CreatePopupMenu();
    if (pWnd == &m_wndBanned)
    {
        UINT uFlags = MF_STRING | (m_wndBanned.GetSelCount() > 0 ? MF_ENABLED : MF_GRAYED);
        menu.AppendMenu(uFlags, ID_POPUP_MOVETOUNBANNED,
                        LoadText(ID_POPUP_MOVETOUNBANNED, _T("&Move Selected to Unbanned List")));
        CMenu sortMenu;
        BuildSortMenu(sortMenu, columns, m_szSort, m_bSortAscending);
        menu.AppendMenu(MF_POPUP, UINT_PTR(sortMenu.Detach()), LoadText(IDS_SORTBY, _T("Sort &By")));
    }
    else
    {
        UINT uFlags = MF_STRING | (m_wndUnbanned.GetSelCount() > 0 ? MF_ENABLED : MF_GRAYED);
        menu.AppendMenu(uFlags, ID_POPUP_MOVETOBANNED,
                        LoadText(ID_POPUP_MOVETOBANNED, _T("&Move Selected to Banned List")));
    }

    UINT uCmd = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON,
                                    point.x, point.y, this);
    if (uCmd == ID_POPUP_MOVETOUNBANNED)
        OnBnClickedButtonUnban();
    else if (uCmd == ID_POPUP_MOVETOBANNED)
        OnBnClickedButtonBan();
    else if (HandleSortCommand(uCmd, columns, m_szSort, m_bSortAscending))
    {
        int nCaret = m_wndBanned.GetCaretIndex();
        DWORD_PTR nCaretData = nCaret >= 0 && nCaret < m_wndBanned.GetCount() ? m_wndBanned.GetItemData(nCaret) : DWORD_PTR(-1);
        Update();
        for (int i = 0; i < m_wndBanned.GetCount(); i++)
        {
            if (m_wndBanned.GetItemData(i) == nCaretData)
                m_wndBanned.SetCaretIndex(i);
        }
    }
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
    if (nIndex < 0 || nIndex >= m_wndBanned.GetCount())
        return;
    size_t i = size_t(m_wndBanned.GetItemData(nIndex));
    if (i >= m_vecBanned.size())
        return;

    const BannedUser& ban = m_vecBanned[i];
    UINT uBanType = UINT(m_wndNewBanType.GetItemData(m_wndNewBanType.GetCurSel()));
    if ((uBanType & BANTYPE_IPADDR) && (ban.uBanTypes & BANTYPE_IPADDR))
        m_wndNewBan.SetWindowText(ban.szIPAddress);
    else if ((uBanType & BANTYPE_USERNAME) && (ban.uBanTypes & BANTYPE_USERNAME))
        m_wndNewBan.SetWindowText(ban.szUsername);
}
