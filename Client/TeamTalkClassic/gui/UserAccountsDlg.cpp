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

// UserAccountsDlg.cpp : implementation file
//

#include "stdafx.h"
#include "../Resource.h"
#include "UserAccountsDlg.h"
#include "UserAccountDlg.h"
#include "AppInfo.h"
#include <vector>
#include <algorithm>

using namespace std;

extern TTInstance* ttInst;

// CUserAccountsDlg dialog

IMPLEMENT_DYNAMIC(CUserAccountsDlg, CDialog)

CUserAccountsDlg::CUserAccountsDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CUserAccountsDlg::IDD, pParent)
{
}

CUserAccountsDlg::~CUserAccountsDlg()
{
}

void CUserAccountsDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_BUTTON_ADD, m_btnAdd);
    DDX_Control(pDX, IDC_BUTTON_EDITACCOUNT, m_btnEdit);
    DDX_Control(pDX, IDC_BUTTON_DEL, m_btnDel);
    DDX_Control(pDX, IDC_LIST_ACCOUNTS, m_wndAccounts);
    DDX_Control(pDX, IDC_EDIT_ACCOUNTINFO, m_wndAccountInfo);
}

void CUserAccountsDlg::OnDestroy()
{
    SaveDialogPlacement(this, "useraccounts");
    CDialog::OnDestroy();
}

BOOL CUserAccountsDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    RestoreDialogPlacement(this, "useraccounts");

    TRANSLATE(*this, IDD);

    InstallFocusSafeList(m_wndAccounts.GetSafeHwnd(), TRUE);

    ListAccounts();
    if (m_wndAccounts.GetCount())
    {
        m_wndAccounts.SetCurSel(0);
        ShowAccountInfo();
    }
    UpdateControls();

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

BEGIN_MESSAGE_MAP(CUserAccountsDlg, CDialog)
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDC_BUTTON_ADD, &CUserAccountsDlg::OnBnClickedButtonAdd)
    ON_BN_CLICKED(IDC_BUTTON_EDITACCOUNT, &CUserAccountsDlg::OnBnClickedButtonEdit)
    ON_BN_CLICKED(IDC_BUTTON_DEL, &CUserAccountsDlg::OnBnClickedButtonDel)
    ON_LBN_SELCHANGE(IDC_LIST_ACCOUNTS, &CUserAccountsDlg::OnLbnSelchangeListAccounts)
    ON_LBN_DBLCLK(IDC_LIST_ACCOUNTS, &CUserAccountsDlg::OnLbnDblclkListAccounts)
    ON_WM_CONTEXTMENU()
END_MESSAGE_MAP()


// CUserAccountsDlg message handlers

int CUserAccountsDlg::GetSelectedAccount()
{
    int index = m_wndAccounts.GetCurSel();
    if (index == LB_ERR)
        return -1;
    size_t i = m_wndAccounts.GetItemData(index);
    return i < m_accounts.size() ? int(i) : -1;
}

void CUserAccountsDlg::OnBnClickedButtonAdd()
{
    UserAccount useraccount = {};
    useraccount.uUserType = USERTYPE_DEFAULT;
    useraccount.uUserRights = USERRIGHT_DEFAULT;
    useraccount.nAudioCodecBpsLimit = DEFAULT_AUDIOCODEC_BPS_LIMIT;

    CUserAccountDlg dlg(CUserAccountDlg::USER_CREATE, useraccount, this);
    if (dlg.DoModal() != IDOK)
        return;

    UserAccount account = dlg.m_account;
    TT_DoNewUserAccount(ttInst, &account);
    _tcsncpy_s(account.szLastModified, CTime::GetCurrentTime().Format(_T("%Y/%m/%d %H:%M")), _TRUNCATE);

    // creating an account with an existing username replaces it
    for(size_t i=0;i<m_accounts.size();i++)
    {
        if(CString(m_accounts[i].szUsername) == account.szUsername)
        {
            m_accounts.erase(m_accounts.begin()+i);
            break;
        }
    }
    m_accounts.push_back(account);

    ListAccounts(int(m_accounts.size() - 1));
}

void CUserAccountsDlg::OnBnClickedButtonEdit()
{
    int i = GetSelectedAccount();
    if (i < 0)
        return;

    CUserAccountDlg dlg(CUserAccountDlg::USER_UPDATE, m_accounts[i], this);
    if (dlg.DoModal() != IDOK)
        return;

    UserAccount account = dlg.m_account;
    // username changed so remove old account
    if (CString(m_accounts[i].szUsername) != account.szUsername)
        TT_DoDeleteUserAccount(ttInst, m_accounts[i].szUsername);
    TT_DoNewUserAccount(ttInst, &account);
    _tcsncpy_s(account.szLastModified, CTime::GetCurrentTime().Format(_T("%Y/%m/%d %H:%M")), _TRUNCATE);

    m_accounts.erase(m_accounts.begin() + i);
    for(size_t j=0;j<m_accounts.size();j++)
    {
        if(CString(m_accounts[j].szUsername) == account.szUsername)
        {
            m_accounts.erase(m_accounts.begin()+j);
            break;
        }
    }
    m_accounts.push_back(account);

    ListAccounts(int(m_accounts.size() - 1));
}

void CUserAccountsDlg::OnBnClickedButtonDel()
{
    int i = GetSelectedAccount();
    if (i < 0)
        return;

    CString szUsername = m_accounts[i].szUsername, szMsg;
    szMsg.Format(LoadText(IDS_USERACCOUNTDELCONFIRM, _T("Are you sure you want to delete user \"%s\"?")), szUsername);
    if (MessageBox(szMsg, LoadText(IDS_USERACCOUNTDELTITLE, _T("Delete user")), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    TT_DoDeleteUserAccount(ttInst, szUsername);

    int nSel = m_wndAccounts.GetCurSel();
    m_accounts.erase(m_accounts.begin()+i);
    ListAccounts();
    if (m_wndAccounts.GetCount())
        m_wndAccounts.SetCurSel(min(nSel, m_wndAccounts.GetCount() - 1));
    ShowAccountInfo();
    UpdateControls();
}

BOOL CUserAccountsDlg::PreTranslateMessage(MSG* pMsg)
{
    // Delete key in accounts list deletes the selected user account
    // and Enter edits it
    if(pMsg->message == WM_KEYDOWN && pMsg->hwnd == m_wndAccounts.GetSafeHwnd())
    {
        if (pMsg->wParam == VK_DELETE)
        {
            if(m_wndAccounts.GetCurSel() != LB_ERR)
                OnBnClickedButtonDel();
            return TRUE;
        }
        if (pMsg->wParam == VK_RETURN)
        {
            if(m_wndAccounts.GetCurSel() != LB_ERR)
                OnBnClickedButtonEdit();
            return TRUE;
        }
    }
    return CDialog::PreTranslateMessage(pMsg);
}

void CUserAccountsDlg::OnLbnSelchangeListAccounts()
{
    ShowAccountInfo();
    UpdateControls();
}

void CUserAccountsDlg::OnLbnDblclkListAccounts()
{
    OnBnClickedButtonEdit();
}

void CUserAccountsDlg::UpdateControls()
{
    BOOL bSel = GetSelectedAccount() >= 0;
    m_btnEdit.EnableWindow(bSel);
    m_btnDel.EnableWindow(bSel);
}

void CUserAccountsDlg::ShowAccountInfo()
{
    // read-only field instead of table columns so screen readers can reach it
    int i = GetSelectedAccount();
    if (i < 0)
    {
        m_wndAccountInfo.SetWindowText(_T(""));
        return;
    }
    const UserAccount& ua = m_accounts[i];
    CString szType;
    if (ua.uUserType & USERTYPE_ADMIN)
        szType = LoadText(IDS_USERTYPEADMIN, _T("Administrator"));
    else if (ua.uUserType & USERTYPE_DEFAULT)
        szType = LoadText(IDS_USERTYPEDEFAULT, _T("Default user"));
    else
        szType = LoadText(IDS_USERTYPEDISABLED, _T("Disabled"));

    CString szInfo, szLine;
    szInfo.Format(LoadText(IDS_USERACCOUNTINFOTYPE, _T("User type: %s")), szType);
    szLine.Format(LoadText(IDS_USERACCOUNTINFOCHANNEL, _T("Initial channel: %s")), ua.szInitChannel);
    szInfo += _T("\r\n") + szLine;
    szLine.Format(LoadText(IDS_USERACCOUNTINFOMODIFIED, _T("Last modified: %s")),
                  _tcslen(ua.szLastModified) ? FormatServerDateTime(ua.szLastModified) : CString());
    szInfo += _T("\r\n") + szLine;
    szLine.Format(LoadText(IDS_USERACCOUNTINFOLOGIN, _T("Last login: %s")),
                  _tcslen(ua.szLastLoginTime) ? FormatServerDateTime(ua.szLastLoginTime) : CString());
    szInfo += _T("\r\n") + szLine;
    CString szNote = ua.szNote;
    szNote.Replace(_T("\r\n"), _T("\n"));
    szNote.Replace(_T("\n"), _T("\r\n"));
    szLine.Format(LoadText(IDS_USERACCOUNTINFONOTE, _T("Note: %s")), szNote);
    szInfo += _T("\r\n") + szLine;
    m_wndAccountInfo.SetWindowText(szInfo);
}

void CUserAccountsDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
    if(pWnd != &m_wndAccounts)
    {
        CDialog::OnContextMenu(pWnd, point);
        return;
    }

    // activated by keyboard
    if (point.x == -1 && point.y == -1)
    {
        CRect rect;
        int nSel = m_wndAccounts.GetCurSel();
        if (nSel != LB_ERR && m_wndAccounts.GetItemRect(nSel, &rect) != LB_ERR)
        {
            m_wndAccounts.ClientToScreen(&rect);
            point.x = rect.left + 15;
            point.y = rect.top + 8;
        }
        else
        {
            m_wndAccounts.GetWindowRect(&rect);
            point.x = rect.left + 15;
            point.y = rect.top + 8;
        }
    }
    else
    {
        CPoint ptClient = point;
        m_wndAccounts.ScreenToClient(&ptClient);
        BOOL bOutside = TRUE;
        UINT uItem = m_wndAccounts.ItemFromPoint(ptClient, bOutside);
        if (!bOutside && int(uItem) != m_wndAccounts.GetCurSel())
        {
            m_wndAccounts.SetCurSel(uItem);
            OnLbnSelchangeListAccounts();
        }
    }

    static const sortcolumns_t columns = {
        { IDS_SORTUSERNAME, "username" },
        { IDS_SORTUSERTYPE, "usertype" },
        { IDS_SORTCHANNEL, "channel" },
        { IDS_SORTMODIFIED, "modified" },
        { IDS_SORTLASTLOGIN, "lastLogin" },
    };

    enum { MENU_CREATE = 1, MENU_DELETE, MENU_EDIT };

    BOOL bSel = GetSelectedAccount() >= 0;
    CMenu menu, sortMenu;
    menu.CreatePopupMenu();
    BuildSortMenu(sortMenu, columns, m_szSort, m_bSortAscending);
    menu.AppendMenu(MF_POPUP, UINT_PTR(sortMenu.Detach()), LoadText(IDS_SORTBY, _T("Sort &By")));
    menu.AppendMenu(MF_STRING, MENU_CREATE, LoadText(IDS_USERACCOUNTMENUCREATE, _T("&Create New User Account")));
    menu.AppendMenu(MF_STRING | (bSel ? 0 : MF_GRAYED), MENU_DELETE, LoadText(IDS_USERACCOUNTMENUDELETE, _T("&Delete Selected User Account")));
    menu.AppendMenu(MF_STRING | (bSel ? 0 : MF_GRAYED), MENU_EDIT, LoadText(IDS_USERACCOUNTMENUEDIT, _T("&Edit Selected User Account")));
    UINT uCmd = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON,
                                    point.x, point.y, this);
    switch (uCmd)
    {
    case MENU_CREATE :
        OnBnClickedButtonAdd();
        break;
    case MENU_DELETE :
        OnBnClickedButtonDel();
        break;
    case MENU_EDIT :
        OnBnClickedButtonEdit();
        break;
    default :
        if (HandleSortCommand(uCmd, columns, m_szSort, m_bSortAscending))
            ListAccounts(GetSelectedAccount());
        break;
    }
}

void CUserAccountsDlg::ListAccounts(int nSelectIndex /*= -1*/)
{
    CString szAnonymous; szAnonymous.LoadString(IDS_ANONYMOUS);
    TRANSLATE_ITEM(IDS_ANONYMOUS, szAnonymous);
    CString szFmt; szFmt.Format(_T("<%s>"), szAnonymous);
    m_wndAccounts.ResetContent();

    std::vector<size_t> order(m_accounts.size());
    for(size_t i=0;i<order.size();i++)
        order[i] = i;
    const bool asc = m_bSortAscending;
    std::stable_sort(order.begin(), order.end(), [this, asc](size_t ia, size_t ib)
    {
        const UserAccount& a = m_accounts[ia];
        const UserAccount& b = m_accounts[ib];
        int cmp = 0;
        if(m_szSort == "usertype")
            cmp = int(a.uUserType) - int(b.uUserType);
        else if(m_szSort == "channel")
            cmp = lstrcmpi(a.szInitChannel, b.szInitChannel);
        else if(m_szSort == "modified")
            cmp = _tcscmp(a.szLastModified, b.szLastModified);
        else if(m_szSort == "lastLogin")
            cmp = _tcscmp(a.szLastLoginTime, b.szLastLoginTime);
        if(cmp == 0)
            cmp = lstrcmpi(a.szUsername, b.szUsername);
        return asc ? cmp < 0 : cmp > 0;
    });

    for(size_t i : order)
    {
        int pos;
        if(_tcslen(m_accounts[i].szUsername) == 0)
            pos = m_wndAccounts.AddString(szFmt);
        else
            pos = m_wndAccounts.AddString(m_accounts[i].szUsername);
        m_wndAccounts.SetItemData(pos, i);
        if (int(i) == nSelectIndex)
            m_wndAccounts.SetCurSel(pos);
    }
    ShowAccountInfo();
    UpdateControls();
}
