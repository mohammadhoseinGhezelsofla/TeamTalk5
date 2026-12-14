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

// HostManagerDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Resource.h"
#include "HostManagerDlg.h"
#include "ServerDlg.h"
#include "InputDlg.h"
#include "TeamTalkDlg.h"
#include "GenerateTTFileDlg.h"
#include "BearWareLoginDlg.h"
#include "AppInfo.h"

#include <algorithm>
#include <regex>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

using namespace teamtalk;
using namespace std;

enum
{
    TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID,
    TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID,

    TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID,
    TIMER_HTTPREQUEST_PUBLISH_TIMEOUT_ID,

    TIMER_HTTPREQUEST_JOINCODE_UPDATE_ID,
    TIMER_HTTPREQUEST_JOINCODE_TIMEOUT_ID,

    TIMER_HTTPREQUEST_GENJOINCODE_UPDATE_ID,
    TIMER_HTTPREQUEST_GENJOINCODE_TIMEOUT_ID,
};

// context menu commands (TPM_RETURNCMD so no WM_COMMAND is sent)
enum
{
    MENU_CONNECT = 1,
    MENU_DELETE,
    MENU_EDIT,
    MENU_DUPLICATE,
    MENU_PUBLISH,
    MENU_GENTT,
    MENU_REMOVELATEST,
    MENU_ADDSAVED,
    MENU_CLEARLATEST,
    MENU_GENJOINCODE,
};

#define PUBSERVER_ITEMDATA 0x80000000

static CString LatestHostName(const HostEntry& entry)
{
    CString szName;
    if (entry.szUsername.size())
        szName.Format(_T("%s@%s:%d"), STR_UTF8(entry.szUsername.c_str()).GetString(),
                      STR_UTF8(entry.szAddress.c_str()).GetString(), entry.nTcpPort);
    else
        szName.Format(_T("%s:%d"), STR_UTF8(entry.szAddress.c_str()).GetString(), entry.nTcpPort);
    return szName;
}

/////////////////////////////////////////////////////////////////////////////
// CHostManagerDlg dialog

CHostManagerDlg::CHostManagerDlg(ClientXML* xmlSettings, CWnd* pParent /*=NULL*/)
    : CDialog(CHostManagerDlg::IDD, pParent)
    , m_bPubServers(FALSE)
    , m_bPrivServers(FALSE)
{
    m_pSettings = xmlSettings;

    m_bPubServers = m_pSettings->GetShowPublicServers();
    m_bPrivServers = m_pSettings->GetShowPrivateServers();
    m_szSort = m_pSettings->GetListSort("hostmanager", "default", m_bSortAscending);
}

CHostManagerDlg::~CHostManagerDlg()
{
    m_pSettings->SetShowPublicServers(m_bPubServers);
    m_pSettings->SetShowPrivateServers(m_bPrivServers);
}

void CHostManagerDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_LATESTHOSTS, m_wndLatestHosts);
    DDX_Control(pDX, IDC_LIST_HOSTS, m_wndHosts);
    DDX_Control(pDX, IDC_EDIT_SERVERINFO, m_wndServerInfo);
    DDX_Control(pDX, IDC_CHECK_PUBLICSERVERS, m_btnPubServers);
    DDX_Check(pDX, IDC_CHECK_PUBLICSERVERS, m_bPubServers);
    DDX_Control(pDX, IDC_CHECK_PRIVATESERVERS, m_btnPrivServers);
    DDX_Check(pDX, IDC_CHECK_PRIVATESERVERS, m_bPrivServers);
    DDX_Control(pDX, IDC_EDIT_FILTERNAME, m_wndFilterName);
    DDX_Control(pDX, IDC_EDIT_FILTERUSERS, m_wndFilterUsers);
    DDX_Control(pDX, IDC_BUTTON_CONNECT, m_wndConnectBtn);
    DDX_Control(pDX, IDC_BUTTON_EDITSERVER, m_wndEditBtn);
    DDX_Control(pDX, IDC_BUTTON_DUPLICATE, m_wndDuplicateBtn);
    DDX_Control(pDX, IDC_BUTTON_DELETE, m_wndDelete);
    DDX_Control(pDX, IDC_BUTTON_IMPORTTTILE, m_wndImportBtn);
    DDX_Control(pDX, IDC_BUTTON_GENTT, m_wndGenTTBtn);
    DDX_Control(pDX, IDC_BUTTON_PUBLISHSERVER, m_wndPublishBtn);
}


BEGIN_MESSAGE_MAP(CHostManagerDlg, CDialog)
    ON_LBN_SELCHANGE(IDC_LIST_HOSTS, OnSelchangeListHosts)
    ON_LBN_SELCHANGE(IDC_LIST_LATESTHOSTS, OnSelchangeListLatestHosts)
    ON_LBN_DBLCLK(IDC_LIST_HOSTS, OnBnClickedConnect)
    ON_LBN_DBLCLK(IDC_LIST_LATESTHOSTS, OnBnClickedConnect)
    ON_BN_CLICKED(IDC_BUTTON_CONNECT, OnBnClickedConnect)
    ON_BN_CLICKED(IDC_BUTTON_NEWSERVER, OnBnClickedNewServer)
    ON_BN_CLICKED(IDC_BUTTON_EDITSERVER, OnBnClickedEditServer)
    ON_BN_CLICKED(IDC_BUTTON_DUPLICATE, OnBnClickedDuplicate)
    ON_BN_CLICKED(IDC_BUTTON_DELETE, OnBnClickedDelete)
    ON_WM_TIMER()
    ON_WM_CONTEXTMENU()
    ON_BN_CLICKED(IDC_CHECK_PUBLICSERVERS, &CHostManagerDlg::OnBnClickedCheckPublicservers)
    ON_BN_CLICKED(IDC_CHECK_PRIVATESERVERS, &CHostManagerDlg::OnBnClickedCheckPublicservers)
    ON_BN_CLICKED(IDC_BUTTON_PUBLISHSERVER, &CHostManagerDlg::OnBnClickedButtonPublishserver)
    ON_BN_CLICKED(IDC_BUTTON_GENTT, &CHostManagerDlg::OnBnClickedButtonGentt)
    ON_BN_CLICKED(IDC_BUTTON_IMPORTTTILE, &CHostManagerDlg::OnBnClickedButtonImportttile)
    ON_BN_CLICKED(IDC_BUTTON_EXPORTTT, &CHostManagerDlg::OnBnClickedButtonExport)
    ON_BN_CLICKED(IDC_BUTTON_JOINCODE, &CHostManagerDlg::OnBnClickedButtonJoinCode)
    ON_EN_CHANGE(IDC_EDIT_FILTERNAME, &CHostManagerDlg::OnEnChangeEditFilter)
    ON_EN_CHANGE(IDC_EDIT_FILTERUSERS, &CHostManagerDlg::OnEnChangeEditFilter)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHostManagerDlg message handlers

static bool SameHostConnection(const HostEntry& a, const HostEntry& b)
{
    return a.szAddress == b.szAddress &&
           a.nTcpPort == b.nTcpPort &&
           a.nUdpPort == b.nUdpPort &&
           a.bEncrypted == b.bEncrypted &&
           a.szUsername == b.szUsername &&
           a.szPassword == b.szPassword &&
           a.szChannel == b.szChannel &&
           a.szChPasswd == b.szChPasswd;
}

BOOL CHostManagerDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    InstallFocusSafeList(m_wndHosts.GetSafeHwnd(), TRUE);
    InstallFocusSafeList(m_wndLatestHosts.GetSafeHwnd(), TRUE);

    // filter of server list by name (regular expression) and minimum number of users
    m_wndFilterName.SetWindowText(STR_UTF8(m_pSettings->GetServerListFilterName()));
    SetWindowNumber(m_wndFilterUsers, m_pSettings->GetServerListFilterUsers());

    if(m_bPubServers || m_bPrivServers)
        ShowPublicServers();

    ShowLatestHosts();
    SortHostList();

    // Always focus Saved Hosts, and select whichever list contains the most
    // recently connected host (Saved Hosts if matched, otherwise Latest Hosts
    // item 0 while leaving Saved Hosts unselected so Enter reconnects to it).
    if (!m_latesthosts.empty())
    {
        int nMatchedSaved = LB_ERR;
        const HostEntry& lastHost = m_latesthosts[0];
        for (int i = 0; i < m_wndHosts.GetCount(); ++i)
        {
            if (m_wndHosts.GetItemData(i) & PUBSERVER_ITEMDATA)
                continue;
            CString szName;
            m_wndHosts.GetText(i, szName);
            HostEntry saved;
            if (m_pSettings->GetHostManagerEntry(STR_UTF8(szName), saved) &&
                SameHostConnection(saved, lastHost))
            {
                nMatchedSaved = i;
                break;
            }
        }

        if (nMatchedSaved != LB_ERR)
        {
            m_wndLatestHosts.SetCurSel(-1);
            m_wndHosts.SetCurSel(nMatchedSaved);
        }
        else
        {
            m_wndHosts.SetCurSel(-1);
            m_wndLatestHosts.SetCurSel(0);
        }
        m_wndHosts.SetFocus();
    }
    else
    {
        if (m_wndHosts.GetCount())
            m_wndHosts.SetCurSel(0);
        m_wndHosts.SetFocus();
    }
    UpdateControls();

    return FALSE;  // focus set above
}

void CHostManagerDlg::ShowLatestHosts()
{
    m_latesthosts.clear();
    m_wndLatestHosts.ResetContent();
    for (int i=m_pSettings->GetLatestHostEntryCount()-1; i>=0; i--)
    {
        HostEntry entry;
        if (m_pSettings->GetLatestHostEntry(i, entry))
            m_latesthosts.push_back(entry);
    }
    for (size_t i=0;i<m_latesthosts.size();i++)
    {
        int index = m_wndLatestHosts.AddString(LatestHostName(m_latesthosts[i]));
        m_wndLatestHosts.SetItemData(index, i);
    }
}

static const sortcolumns_t& HostListSortColumns()
{
    static const sortcolumns_t columns = {
        { IDS_SORTDEFAULT, "default" },
        { IDS_SORTNAME, "name" },
        { IDS_SORTUSERCOUNT, "usercount" },
        { IDS_SORTCOUNTRY, "country" },
    };
    return columns;
}

void CHostManagerDlg::SortHostList()
{
    CString szSelected;
    int nSel = m_wndHosts.GetCurSel();
    if(nSel != LB_ERR)
        m_wndHosts.GetText(nSel, szSelected);

    const bool asc = m_bSortAscending;
    std::vector<HostEntry> local;
    for(int i=0;i<m_pSettings->GetHostManagerEntryCount();i++)
    {
        HostEntry entry;
        if(m_pSettings->GetHostManagerEntry(i, entry))
            local.push_back(entry);
    }

    // local entries have no user count or country so they keep their order
    if(m_szSort == "name")
    {
        std::stable_sort(local.begin(), local.end(), [asc](const HostEntry& a, const HostEntry& b)
        {
            int cmp = CString(STR_UTF8(a.szEntryName.c_str())).CompareNoCase(STR_UTF8(b.szEntryName.c_str()));
            return asc ? cmp < 0 : cmp > 0;
        });
    }
    else if(m_szSort == "default" && !asc)
        std::reverse(local.begin(), local.end());

    std::stable_sort(m_pubservers.begin(), m_pubservers.end(), [this, asc](const HostEntryEx& a, const HostEntryEx& b)
    {
        int cmp = 0;
        if(m_szSort == "name")
            cmp = CString(STR_UTF8(a.szEntryName.c_str())).CompareNoCase(STR_UTF8(b.szEntryName.c_str()));
        else if(m_szSort == "usercount")
            cmp = a.nUserCount - b.nUserCount;
        else if(m_szSort == "country")
            cmp = CString(STR_UTF8(a.szCountry.c_str())).CompareNoCase(STR_UTF8(b.szCountry.c_str()));
        if(cmp == 0)
            cmp = a.nId - b.nId;
        return asc ? cmp < 0 : cmp > 0;
    });

    // Check if the local host items already match what's in the listbox so we can
    // update only the public server entries at the end without ResetContent/SetCurSel
    // (which causes screen readers to re-announce the focused host when public servers arrive).
    std::vector<CString> localNames;
    for(const auto& entry : local)
    {
        if(MatchServerFilter(entry, -1))
            localNames.push_back(STR_UTF8(entry.szEntryName.c_str()));
    }

    bool bLocalUnchanged = (m_wndHosts.GetCount() >= int(localNames.size()));
    for(size_t i = 0; bLocalUnchanged && i < localNames.size(); ++i)
    {
        if (m_wndHosts.GetItemData(int(i)) & PUBSERVER_ITEMDATA)
            bLocalUnchanged = false;
        else
        {
            CString szCur;
            m_wndHosts.GetText(int(i), szCur);
            if (szCur != localNames[i])
                bLocalUnchanged = false;
        }
    }
    // Also verify no extra local items remain after localNames.size()
    if (bLocalUnchanged && m_wndHosts.GetCount() > int(localNames.size()))
    {
        if ((m_wndHosts.GetItemData(int(localNames.size())) & PUBSERVER_ITEMDATA) == 0)
            bLocalUnchanged = false;
    }

    bool bKeepLocal = bLocalUnchanged && (nSel == LB_ERR || nSel < int(localNames.size()));
    if (bKeepLocal)
    {
        // Remove only old public entries at the tail and append new ones without touching local selection
        while (m_wndHosts.GetCount() > int(localNames.size()))
            m_wndHosts.DeleteString(m_wndHosts.GetCount() - 1);
    }
    else
    {
        m_wndHosts.ResetContent();
        for(const auto& szName : localNames)
            m_wndHosts.AddString(szName);
    }

    for(size_t i=0;i<m_pubservers.size();i++)
    {
        const HostEntryEx& entry = m_pubservers[i];
        if(!MatchServerFilter(entry, entry.nUserCount))
            continue;
        CString szName;
        szName.Format(LoadText(IDS_HOSTMANAGERPUBUSERS, _T("%s (%d users)")),
            STR_UTF8(entry.szEntryName.c_str()), entry.nUserCount);
        CString szPrefix = (entry.szListing == "private") ?
            LoadText(IDS_HOSTMANAGERPRIVATE, _T("Private: ")) : LoadText(IDS_HOSTMANAGERPUBLIC, _T("Public: "));
        int newindex = m_wndHosts.AddString(szPrefix + szName);
        // item data holds index in m_pubservers since filter may hide servers
        m_wndHosts.SetItemData(newindex, PUBSERVER_ITEMDATA | DWORD_PTR(i));
    }

    if (!bKeepLocal)
    {
        if(szSelected.GetLength())
            m_wndHosts.SetCurSel(m_wndHosts.FindStringExact(-1, szSelected));
        OnSelchangeListHosts();
    }
}

void CHostManagerDlg::SelectLocalHost(const std::string& szEntryName)
{
    int index = m_wndHosts.FindStringExact(-1, STR_UTF8(szEntryName.c_str()));
    if (index != LB_ERR)
    {
        m_wndLatestHosts.SetCurSel(-1);
        m_wndHosts.SetCurSel(index);
        OnSelchangeListHosts();
        m_wndHosts.SetFocus();
    }
}

bool CHostManagerDlg::MatchServerFilter(const teamtalk::HostEntry& entry, int nUserCount)
{
    if(nUserCount >= 0 && nUserCount < GetWindowNumber(m_wndFilterUsers))
        return false;

    CString szFilter, szName = STR_UTF8(entry.szEntryName.c_str());
    m_wndFilterName.GetWindowText(szFilter);
    if(szFilter.IsEmpty())
        return true;
    try
    {
        std::wregex rx(std::wstring(szFilter), std::regex_constants::icase);
        return std::regex_search(std::wstring(szName), rx);
    }
    catch(const std::regex_error&)
    {
        // incomplete regular expression, so match as text
        szName.MakeLower();
        szFilter.MakeLower();
        return szName.Find(szFilter) >= 0;
    }
}

void CHostManagerDlg::OnEnChangeEditFilter()
{
    CString szFilter;
    m_wndFilterName.GetWindowText(szFilter);
    m_pSettings->SetServerListFilterName(STR_UTF8(szFilter));
    m_pSettings->SetServerListFilterUsers(GetWindowNumber(m_wndFilterUsers));
    SortHostList();
}

CHostManagerDlg::HostSelection CHostManagerDlg::GetSelectedHost(teamtalk::HostEntryEx& entry)
{
    int index = m_wndHosts.GetCurSel();
    if (index != LB_ERR)
    {
        DWORD_PTR data = m_wndHosts.GetItemData(index);
        if (data & PUBSERVER_ITEMDATA)
        {
            size_t i = size_t(data & ~PUBSERVER_ITEMDATA);
            if (i < m_pubservers.size())
            {
                entry = m_pubservers[i];
                return HOSTSEL_PUBLIC;
            }
            return HOSTSEL_NONE;
        }

        CString szName;
        m_wndHosts.GetText(index, szName);
        HostEntry local;
        if (m_pSettings->GetHostManagerEntry(STR_UTF8(szName), local))
        {
            static_cast<HostEntry&>(entry) = local;
            return HOSTSEL_LOCAL;
        }
        return HOSTSEL_NONE;
    }

    index = m_wndLatestHosts.GetCurSel();
    if (index != LB_ERR)
    {
        size_t i = m_wndLatestHosts.GetItemData(index);
        if (i < m_latesthosts.size())
        {
            static_cast<HostEntry&>(entry) = m_latesthosts[i];
            return HOSTSEL_LATEST;
        }
    }

    return HOSTSEL_NONE;
}

void CHostManagerDlg::UpdateControls()
{
    HostEntryEx entry;
    HostSelection sel = GetSelectedHost(entry);
    m_wndConnectBtn.EnableWindow(sel != HOSTSEL_NONE);
    m_wndEditBtn.EnableWindow(sel != HOSTSEL_NONE);
    m_wndEditBtn.SetWindowText(sel == HOSTSEL_PUBLIC ? LoadText(IDS_HOSTMANAGERVIEWINFO, _T("&View Information")) :
                               sel == HOSTSEL_LATEST ? LoadText(IDS_HOSTMANAGERMENUADDSAVED, _T("&Add to Saved Hosts")) :
                               LoadText(IDS_HOSTMANAGERMENUEDIT, _T("&Edit")));
    m_wndDuplicateBtn.EnableWindow(sel == HOSTSEL_LOCAL || sel == HOSTSEL_PUBLIC);
    m_wndDelete.EnableWindow(sel == HOSTSEL_LOCAL || sel == HOSTSEL_LATEST);
    m_wndGenTTBtn.EnableWindow(sel != HOSTSEL_NONE);
    m_wndPublishBtn.EnableWindow(sel == HOSTSEL_LOCAL);
}

void CHostManagerDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
    if(pWnd != &m_wndHosts && pWnd != &m_wndLatestHosts)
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
        if (nSel != LB_ERR)
        {
            if (pList == &m_wndHosts)
                OnSelchangeListHosts();
            else
                OnSelchangeListLatestHosts();
        }
    }
    else
    {
        // right-click selects item under cursor
        CPoint ptClient = point;
        pList->ScreenToClient(&ptClient);
        BOOL bOutside = TRUE;
        UINT uItem = pList->ItemFromPoint(ptClient, bOutside);
        if (!bOutside && int(uItem) != pList->GetCurSel())
        {
            pList->SetCurSel(uItem);
            if (pList == &m_wndHosts)
                OnSelchangeListHosts();
            else
                OnSelchangeListLatestHosts();
        }
    }

    HostEntryEx entry;
    HostSelection sel = GetSelectedHost(entry);

    CMenu menu, sortMenu;
    menu.CreatePopupMenu();
    UINT uCmd = 0;
    if (pWnd == &m_wndLatestHosts)
    {
        UINT uFlags = MF_STRING | (sel == HOSTSEL_LATEST ? 0 : MF_GRAYED);
        menu.AppendMenu(uFlags, MENU_CONNECT, LoadText(IDS_HOSTMANAGERMENUCONNECT, _T("&Connect")));
        menu.AppendMenu(uFlags, MENU_REMOVELATEST, LoadText(IDS_HOSTMANAGERMENUREMOVELATEST, _T("&Remove from Latest Hosts")));
        menu.AppendMenu(uFlags, MENU_ADDSAVED, LoadText(IDS_HOSTMANAGERMENUADDSAVED, _T("&Add to Saved Hosts")));
        menu.AppendMenu(MF_STRING | (m_wndLatestHosts.GetCount() ? 0 : MF_GRAYED), MENU_CLEARLATEST,
                        LoadText(IDS_HOSTMANAGERMENUCLEARLATEST, _T("C&lear Latest Hosts")));
    }
    else
    {
        bool bSel = sel == HOSTSEL_LOCAL || sel == HOSTSEL_PUBLIC;
        BuildSortMenu(sortMenu, HostListSortColumns(), m_szSort, m_bSortAscending);
        menu.AppendMenu(MF_POPUP, UINT_PTR(sortMenu.Detach()), LoadText(IDS_SORTBY, _T("Sort &By")));
        menu.AppendMenu(MF_STRING | (bSel ? 0 : MF_GRAYED), MENU_CONNECT, LoadText(IDS_HOSTMANAGERMENUCONNECT, _T("&Connect")));
        menu.AppendMenu(MF_STRING | (sel == HOSTSEL_LOCAL ? 0 : MF_GRAYED), MENU_DELETE, LoadText(IDS_HOSTMANAGERMENUDELETE, _T("&Delete")));
        menu.AppendMenu(MF_STRING | (bSel ? 0 : MF_GRAYED), MENU_EDIT,
                        sel == HOSTSEL_PUBLIC ? LoadText(IDS_HOSTMANAGERVIEWINFO, _T("&View Information")) : LoadText(IDS_HOSTMANAGERMENUEDIT, _T("&Edit")));
        menu.AppendMenu(MF_STRING | (bSel ? 0 : MF_GRAYED), MENU_DUPLICATE, LoadText(IDS_HOSTMANAGERMENUDUPLICATE, _T("D&uplicate")));
        menu.AppendMenu(MF_SEPARATOR);
        menu.AppendMenu(MF_STRING | (sel == HOSTSEL_LOCAL ? 0 : MF_GRAYED), MENU_PUBLISH, LoadText(IDS_HOSTMANAGERMENUPUBLISH, _T("&Publish Publicly")));
        menu.AppendMenu(MF_STRING | (bSel ? 0 : MF_GRAYED), MENU_GENTT, LoadText(IDS_HOSTMANAGERMENUGENTT, _T("&Generate .tt file")));
        menu.AppendMenu(MF_STRING | (bSel ? 0 : MF_GRAYED), MENU_GENJOINCODE, LoadText(IDS_HOSTMANAGERMENUJOINCODE, _T("Generate &Join Code")));
    }
    uCmd = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON,
                               point.x, point.y, this);
    switch (uCmd)
    {
    case 0 :
        break;
    case MENU_CONNECT :
        OnBnClickedConnect();
        break;
    case MENU_DELETE :
    case MENU_REMOVELATEST :
        OnBnClickedDelete();
        break;
    case MENU_EDIT :
    case MENU_ADDSAVED :
        OnBnClickedEditServer();
        break;
    case MENU_DUPLICATE :
        OnBnClickedDuplicate();
        break;
    case MENU_PUBLISH :
        OnBnClickedButtonPublishserver();
        break;
    case MENU_GENTT :
        OnBnClickedButtonGentt();
        break;
    case MENU_CLEARLATEST :
        ClearLatestHosts();
        break;
    case MENU_GENJOINCODE :
    {
        HostEntryEx entry;
        if (GetSelectedHost(entry) != HOSTSEL_NONE)
            GenerateJoinCode(entry);
        break;
    }
    default :
        if (HandleSortCommand(uCmd, HostListSortColumns(), m_szSort, m_bSortAscending))
        {
            m_pSettings->SetListSort("hostmanager", m_szSort, m_bSortAscending);
            SortHostList();
        }
        break;
    }
}

BOOL CHostManagerDlg::PreTranslateMessage(MSG* pMsg)
{
    // Delete key in host lists deletes the selected server entry
    if(pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_DELETE &&
       (pMsg->hwnd == m_wndHosts.GetSafeHwnd() || pMsg->hwnd == m_wndLatestHosts.GetSafeHwnd()))
    {
        if (m_wndDelete.IsWindowEnabled())
            OnBnClickedDelete();
        return TRUE;
    }
    return CDialog::PreTranslateMessage(pMsg);
}

void CHostManagerDlg::OnSelchangeListHosts()
{
    if (m_wndHosts.GetCurSel() != LB_ERR)
        m_wndLatestHosts.SetCurSel(-1);

    HostEntryEx entry;
    if (GetSelectedHost(entry) == HOSTSEL_PUBLIC)
        ShowServerInfo(entry);
    else
        m_wndServerInfo.SetWindowText(_T(""));
    UpdateControls();
}

void CHostManagerDlg::OnSelchangeListLatestHosts()
{
    if (m_wndLatestHosts.GetCurSel() != LB_ERR)
        m_wndHosts.SetCurSel(-1);
    m_wndServerInfo.SetWindowText(_T(""));
    UpdateControls();
}

void CHostManagerDlg::ShowServerInfo(const teamtalk::HostEntryEx& entry)
{
    // read-only field instead of tooltip so screen readers can reach it
    CString szInfo, szLine;
    szInfo.Format(LoadText(IDS_HOSTMANAGERUSERCOUNT, _T("Users: %d")), entry.nUserCount);
    szLine.Format(LoadText(IDS_HOSTMANAGERCOUNTRY, _T("Country: %s")), STR_UTF8(entry.szCountry.c_str()));
    szInfo += _T("\r\n") + szLine;
    CString szMotd = STR_UTF8(entry.szMotd.c_str());
    szMotd.Replace(_T("\r\n"), _T("\n"));
    szMotd.Replace(_T("\n"), _T("\r\n"));
    szLine.Format(LoadText(IDS_HOSTMANAGERMOTD, _T("Message of the Day: %s")), szMotd);
    szInfo += _T("\r\n") + szLine;
    m_wndServerInfo.SetWindowText(szInfo);
}

void CHostManagerDlg::OnOK()
{
    OnBnClickedConnect();
}

void CHostManagerDlg::OnBnClickedConnect()
{
    HostEntryEx entry;
    if (GetSelectedHost(entry) == HOSTSEL_NONE)
        return;
    ConnectToHost(entry);
}

void CHostManagerDlg::ConnectToHost(const teamtalk::HostEntry& host)
{
    HostEntry entry = host;
    if (entry.szAddress.empty() || entry.nTcpPort <= 0 || entry.nUdpPort <= 0)
    {
        AfxMessageBox(LoadText(IDS_HOSTMANAGERFILLALLFIELDS, _T("Please fill in all the required fields.\r\n- Entry name\r\n- Host address\r\n- TCP port\r\n- UDP port\r\n")));
        return;
    }

    CString szUsername = STR_UTF8(entry.szUsername.c_str());
    szUsername.Trim();
    if (szUsername == WEBLOGIN_BEARWARE_USERNAME)
    {
        std::string username, token;
        m_pSettings->GetBearWareLogin(username, token);

        if (username.empty())
        {
            CBearWareLoginDlg dlg;
            if (dlg.DoModal() != IDOK)
                return;
            m_pSettings->SetBearWareLogin(STR_UTF8(dlg.m_szUsername), STR_UTF8(dlg.m_szToken));
            m_pSettings->GetBearWareLogin(username, token);
        }
        szUsername = STR_UTF8(username);
        entry.szPassword.clear();
    }
    entry.szUsername = STR_UTF8(szUsername);

    m_hostentry = entry;
    EndDialog(IDOK);
}

bool CHostManagerDlg::EditServer(int type, const teamtalk::HostEntry& entry)
{
    CServerDlg dlg(CServerDlg::ServerDlgType(type), entry, m_pSettings, this);
    if (dlg.DoModal() == IDOK)
    {
        if (type == CServerDlg::SERVER_UPDATE)
            m_pSettings->RemoveHostManagerEntry(entry.szEntryName);
        m_pSettings->AddHostManagerEntry(dlg.m_hostentry);
        SortHostList();
        SelectLocalHost(dlg.m_hostentry.szEntryName);
    }
    if (dlg.m_bConnect)
    {
        ConnectToHost(dlg.m_hostentry);
        return true;
    }
    return false;
}

void CHostManagerDlg::OnBnClickedNewServer()
{
    HostEntry entry;
    entry.nTcpPort = DEFAULT_TEAMTALK_TCPPORT;
    entry.nUdpPort = DEFAULT_TEAMTALK_UDPPORT;
    EditServer(CServerDlg::SERVER_CREATE, entry);
}

void CHostManagerDlg::OnBnClickedEditServer()
{
    HostEntryEx entry;
    switch (GetSelectedHost(entry))
    {
    case HOSTSEL_NONE :
        break;
    case HOSTSEL_LATEST :
        // add latest host to saved hosts
        EditServer(CServerDlg::SERVER_CREATE, entry);
        break;
    case HOSTSEL_LOCAL :
        EditServer(CServerDlg::SERVER_UPDATE, entry);
        break;
    case HOSTSEL_PUBLIC :
        EditServer(CServerDlg::SERVER_READONLY, entry);
        break;
    }
}

void CHostManagerDlg::OnBnClickedDuplicate()
{
    HostEntryEx entry;
    HostSelection sel = GetSelectedHost(entry);
    if (sel != HOSTSEL_LOCAL && sel != HOSTSEL_PUBLIC)
        return;

    CString szName;
    szName.Format(LoadText(IDS_HOSTMANAGERDUPNAME, _T("%s - COPY")), STR_UTF8(entry.szEntryName.c_str()));
    CInputDlg dlg(LoadText(IDS_HOSTMANAGERDUPTITLE, _T("Duplicate Server Entry")),
                  LoadText(IDS_HOSTMANAGERENTRYNAME, _T("Entry name")), szName, this);
    if (dlg.DoModal() != IDOK)
        return;
    szName = dlg.GetInputString();
    szName.Trim();
    if (szName.IsEmpty())
        return;

    HostEntry existing;
    if (m_pSettings->GetHostManagerEntry(STR_UTF8(szName), existing))
    {
        MessageBox(LoadText(IDS_SERVERDLGNAMEUSED, _T("Another server with this name already exists. Please use a different name.")),
                   LoadText(IDS_SERVERDLGNAMEUSEDTITLE, _T("Name already used")), MB_ICONERROR);
        return;
    }

    HostEntry copy = entry;
    copy.szEntryName = STR_UTF8(szName);
    m_pSettings->AddHostManagerEntry(copy);
    SortHostList();
    SelectLocalHost(copy.szEntryName);
}

void CHostManagerDlg::OnBnClickedDelete()
{
    HostEntryEx entry;
    switch (GetSelectedHost(entry))
    {
    case HOSTSEL_LATEST :
        RemoveLatestHost();
        break;
    case HOSTSEL_LOCAL :
        DeleteSelectedServer(true);
        break;
    case HOSTSEL_PUBLIC :
        MessageBox(LoadText(IDS_HOSTMANAGERCANNOTDELPUBSERV, _T("Cannot delete public servers")), LoadText(IDS_HOSTMANAGERDELHOST, _T("Delete Host")));
        break;
    case HOSTSEL_NONE :
        break;
    }
}

void CHostManagerDlg::DeleteSelectedServer(bool bConfirm)
{
    int index = m_wndHosts.GetCurSel();
    HostEntryEx entry;
    if (GetSelectedHost(entry) != HOSTSEL_LOCAL)
        return;

    if (bConfirm)
    {
        CString szMsg;
        szMsg.Format(LoadText(IDS_HOSTMANAGERDELHOSTCONFIRM, _T("Delete server named \"%s\"?")), STR_UTF8(entry.szEntryName.c_str()));
        if (MessageBox(szMsg, LoadText(IDS_HOSTMANAGERDELHOST, _T("Delete Host")), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
    }

    m_pSettings->RemoveHostManagerEntry(entry.szEntryName);
    SortHostList();
    if (m_wndHosts.GetCount() > 0)
    {
        m_wndHosts.SetCurSel(index < m_wndHosts.GetCount() ? index : m_wndHosts.GetCount() - 1);
        OnSelchangeListHosts();
    }
    else
        UpdateControls();
}

void CHostManagerDlg::RemoveLatestHost()
{
    int index = m_wndLatestHosts.GetCurSel();
    HostEntryEx entry;
    if (GetSelectedHost(entry) != HOSTSEL_LATEST)
        return;
    m_pSettings->RemoveLatestHostEntry(entry);
    ShowLatestHosts();
    if (m_wndLatestHosts.GetCount() > 0)
        m_wndLatestHosts.SetCurSel(index < m_wndLatestHosts.GetCount() ? index : m_wndLatestHosts.GetCount() - 1);
    OnSelchangeListLatestHosts();
}

void CHostManagerDlg::ClearLatestHosts()
{
    for (const auto& entry : m_latesthosts)
        m_pSettings->RemoveLatestHostEntry(entry);
    ShowLatestHosts();
    OnSelchangeListLatestHosts();
}

void CHostManagerDlg::OnTimer(UINT_PTR nIDEvent)
{
    CDialog::OnTimer(nIDEvent);

    switch(nIDEvent)
    {
    case TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID :
        ASSERT(m_HttpPubServers);
        if(!m_HttpPubServers)
        {
            KillTimer(TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID);
            break;
        }
        if(m_HttpPubServers->SendReady())
            m_HttpPubServers->Send(_T("<") _T( TT_XML_ROOTNAME ) _T("/>"));
        else if(m_HttpPubServers->ResponseReady())
        {
            CString szResponse = m_HttpPubServers->GetResponse();

            string xml = STR_UTF8(szResponse, szResponse.GetLength()*4);
            TTFile ttfile(TT_XML_ROOTNAME);
            if(ttfile.Parse(xml))
            {
                int i=0;
                HostEntryEx entry;
                while(ttfile.GetHostEntryEx(entry, i++))
                {
                    entry.nId = int(m_pubservers.size());
                    m_pubservers.push_back(entry);
                    entry = HostEntryEx();
                }
            }
            SortHostList();

            KillTimer(TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID);
            KillTimer(TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID);
            m_HttpPubServers.reset();
        }
        break;
    case TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID :
        KillTimer(TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID);
        KillTimer(TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID);
        m_HttpPubServers.reset();
        break;
    case TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID :
        if(!m_HttpPublish)
        {
            KillTimer(TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID);
            break;
        }
        if(m_HttpPublish->SendReady())
            m_HttpPublish->Send(m_szPublishXml);
        else if(m_HttpPublish->ResponseReady())
        {
            int status = m_HttpPublish->Status();
            KillTimer(TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID);
            KillTimer(TIMER_HTTPREQUEST_PUBLISH_TIMEOUT_ID);
            m_HttpPublish.reset();
            if(status == 200)
                MessageBox(LoadText(IDS_PUBLISHSERVERCOMPLETED), LoadText(IDS_PUBLISHSERVER, _T("Publish Server")), MB_ICONINFORMATION);
            else
                MessageBox(LoadText(IDS_PUBLISHSERVERFAILED, _T("Failed to publish server.")), LoadText(IDS_PUBLISHSERVER, _T("Publish Server")), MB_ICONERROR);
        }
        break;
    case TIMER_HTTPREQUEST_PUBLISH_TIMEOUT_ID :
        KillTimer(TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID);
        KillTimer(TIMER_HTTPREQUEST_PUBLISH_TIMEOUT_ID);
        if(m_HttpPublish)
        {
            m_HttpPublish.reset();
            MessageBox(LoadText(IDS_PUBLISHSERVERFAILED, _T("Failed to publish server.")), LoadText(IDS_PUBLISHSERVER, _T("Publish Server")), MB_ICONERROR);
        }
        break;
    case TIMER_HTTPREQUEST_JOINCODE_UPDATE_ID :
    case TIMER_HTTPREQUEST_GENJOINCODE_UPDATE_ID :
    {
        bool bJoin = nIDEvent == TIMER_HTTPREQUEST_JOINCODE_UPDATE_ID;
        std::unique_ptr<CHttpRequest>& http = bJoin ? m_HttpJoinCode : m_HttpGenJoinCode;
        UINT_PTR uTimeoutID = bJoin ? TIMER_HTTPREQUEST_JOINCODE_TIMEOUT_ID : TIMER_HTTPREQUEST_GENJOINCODE_TIMEOUT_ID;
        CString szTitle = bJoin ? LoadText(IDS_JOINCODEENTER, _T("Enter Join Code")) : LoadText(IDS_JOINCODEGENERATE, _T("Generate Join Code"));
        if(!http)
        {
            KillTimer(nIDEvent);
            break;
        }
        if(http->SendReady())
            http->Send(bJoin ? CString(_T("<") _T( TT_XML_ROOTNAME ) _T("/>")) : m_szPublishXml);
        else if(http->ResponseReady())
        {
            KillTimer(nIDEvent);
            KillTimer(uTimeoutID);
            int status = http->Status();
            CString szResponse = http->GetResponse();
            http.reset();
            if (status != 200)
            {
                MessageBox(LoadText(IDS_JOINCODEFAILED, _T("Failed to get server information.")), szTitle, MB_ICONERROR);
                break;
            }
            string xml = STR_UTF8(szResponse, szResponse.GetLength()*4);
            TTFile ttfile(TT_XML_ROOTNAME);
            HostEntryEx entry;
            bool bFound = ttfile.Parse(xml) && ttfile.GetHostEntryEx(entry, 0);
            if (bJoin)
            {
                if (bFound)
                    ConnectToHost(entry);
                else
                    MessageBox(LoadText(IDS_JOINCODEINCORRECT, _T("Join Code incorrect")), szTitle, MB_ICONERROR);
            }
            else if (bFound)
            {
                CInputDlg dlg(szTitle, LoadText(IDS_JOINCODEGENERATED, _T("Enter the following Join Code to connect to server:")),
                              STR_UTF8(entry.szJoinCode.c_str()), this);
                dlg.DoModal();
            }
        }
        break;
    }
    case TIMER_HTTPREQUEST_JOINCODE_TIMEOUT_ID :
    case TIMER_HTTPREQUEST_GENJOINCODE_TIMEOUT_ID :
    {
        bool bJoin = nIDEvent == TIMER_HTTPREQUEST_JOINCODE_TIMEOUT_ID;
        KillTimer(nIDEvent);
        KillTimer(bJoin ? TIMER_HTTPREQUEST_JOINCODE_UPDATE_ID : TIMER_HTTPREQUEST_GENJOINCODE_UPDATE_ID);
        std::unique_ptr<CHttpRequest>& http = bJoin ? m_HttpJoinCode : m_HttpGenJoinCode;
        if (http)
        {
            http.reset();
            MessageBox(LoadText(IDS_JOINCODEFAILED, _T("Failed to get server information.")),
                       bJoin ? LoadText(IDS_JOINCODEENTER, _T("Enter Join Code")) : LoadText(IDS_JOINCODEGENERATE, _T("Generate Join Code")),
                       MB_ICONERROR);
        }
        break;
    }
    }
}

void CHostManagerDlg::ShowPublicServers()
{
    KillTimer(TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID);
    KillTimer(TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID);
    CString szUrl = URL_PUBLICSERVER;
    szUrl.AppendFormat(_T("&official=%d&unofficial=%d"),
        int(m_btnPubServers.GetCheck() == BST_CHECKED),
        int(m_btnPrivServers.GetCheck() == BST_CHECKED));
    m_HttpPubServers.reset(new CHttpRequest(szUrl));
    SetTimer(TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID, 500, NULL);
    SetTimer(TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID, 5000, NULL);
}

void CHostManagerDlg::OnBnClickedCheckPublicservers()
{
    for(int i=0;i<m_wndHosts.GetCount();)
    {
        if(m_wndHosts.GetItemData(i) & PUBSERVER_ITEMDATA)
            m_wndHosts.DeleteString(i);
        else i++;
    }
    m_pubservers.clear();
    m_bPubServers = m_btnPubServers.GetCheck() == BST_CHECKED;
    m_bPrivServers = m_btnPrivServers.GetCheck() == BST_CHECKED;

    if(m_bPubServers || m_bPrivServers)
    {
        ShowPublicServers();
    }
    else
    {
        KillTimer(TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID);
        KillTimer(TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID);
        m_HttpPubServers.reset();
    }
    UpdateControls();
}

void CHostManagerDlg::OnBnClickedButtonPublishserver()
{
    HostEntryEx entry;
    if (GetSelectedHost(entry) != HOSTSEL_LOCAL)
        return;

    CString szMsg;
    szMsg.Format(LoadText(IDS_PUBLISHSERVERCONFIRM, _T("Are you sure you want to publish the server named \"%s\"?")),
        STR_UTF8(entry.szEntryName.c_str()));
    if(MessageBox(szMsg, LoadText(IDS_PUBLISHSERVER, _T("Publish Server")), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    std::string username, token;
    m_pSettings->GetBearWareLogin(username, token);
    if(username.empty())
    {
        CBearWareLoginDlg dlg;
        if(dlg.DoModal() != IDOK)
            return;
        m_pSettings->SetBearWareLogin(STR_UTF8(dlg.m_szUsername), STR_UTF8(dlg.m_szToken));
        m_pSettings->GetBearWareLogin(username, token);
    }

    TTFile ttfile(TT_XML_ROOTNAME);
    ttfile.Parse("<?xml version=\"1.0\" encoding=\"UTF-8\"?><" TT_XML_ROOTNAME " version=\"" TEAMTALK_XML_VERSION "\"></" TT_XML_ROOTNAME ">");
    ttfile.SetHostEntry(entry);
    m_szPublishXml = STR_UTF8(ttfile.GetXML().c_str());

    CString szUrl = URL_PUBLISHSERVER(URLEncode(STR_UTF8(username.c_str())), URLEncode(STR_UTF8(token.c_str())));
    KillTimer(TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID);
    KillTimer(TIMER_HTTPREQUEST_PUBLISH_TIMEOUT_ID);
    m_HttpPublish.reset(new CHttpRequest(szUrl));
    SetTimer(TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID, 500, NULL);
    SetTimer(TIMER_HTTPREQUEST_PUBLISH_TIMEOUT_ID, 10000, NULL);
}

void CHostManagerDlg::OnBnClickedButtonJoinCode()
{
    CInputDlg dlg(LoadText(IDS_JOINCODEENTER, _T("Enter Join Code")), LoadText(IDS_JOINCODE, _T("Join Code")), _T(""), this);
    if (dlg.DoModal() != IDOK)
        return;
    CString szJoinCode = dlg.GetInputString().Trim();
    if (szJoinCode.IsEmpty())
        return;

    CString szUrl = URL_SERVER_JOINCODE(URLEncode(szJoinCode));
    KillTimer(TIMER_HTTPREQUEST_JOINCODE_UPDATE_ID);
    KillTimer(TIMER_HTTPREQUEST_JOINCODE_TIMEOUT_ID);
    m_HttpJoinCode.reset(new CHttpRequest(szUrl));
    SetTimer(TIMER_HTTPREQUEST_JOINCODE_UPDATE_ID, 500, NULL);
    SetTimer(TIMER_HTTPREQUEST_JOINCODE_TIMEOUT_ID, 10000, NULL);
}

void CHostManagerDlg::GenerateJoinCode(const teamtalk::HostEntry& entry)
{
    if (MessageBox(LoadText(IDS_JOINCODEGENERATECONFIRM, _T("This will publish server's login information so others can join it using a generated code. Continue?")),
                   LoadText(IDS_JOINCODEGENERATE, _T("Generate Join Code")), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    std::string username, token;
    m_pSettings->GetBearWareLogin(username, token);
    if(username.empty())
    {
        CBearWareLoginDlg dlg;
        if(dlg.DoModal() != IDOK)
            return;
        m_pSettings->SetBearWareLogin(STR_UTF8(dlg.m_szUsername), STR_UTF8(dlg.m_szToken));
        m_pSettings->GetBearWareLogin(username, token);
    }

    TTFile ttfile(TT_XML_ROOTNAME);
    ttfile.Parse("<?xml version=\"1.0\" encoding=\"UTF-8\"?><" TT_XML_ROOTNAME " version=\"" TEAMTALK_XML_VERSION "\"></" TT_XML_ROOTNAME ">");
    ttfile.SetHostEntry(entry);
    m_szPublishXml = STR_UTF8(ttfile.GetXML().c_str());

    CString szUrl = URL_PUBLISHSERVER_JOINCODE(URLEncode(STR_UTF8(username.c_str())), URLEncode(STR_UTF8(token.c_str())));
    KillTimer(TIMER_HTTPREQUEST_GENJOINCODE_UPDATE_ID);
    KillTimer(TIMER_HTTPREQUEST_GENJOINCODE_TIMEOUT_ID);
    m_HttpGenJoinCode.reset(new CHttpRequest(szUrl));
    SetTimer(TIMER_HTTPREQUEST_GENJOINCODE_UPDATE_ID, 500, NULL);
    SetTimer(TIMER_HTTPREQUEST_GENJOINCODE_TIMEOUT_ID, 10000, NULL);
}

void CHostManagerDlg::OnBnClickedButtonGentt()
{
    HostEntryEx entry;
    if (GetSelectedHost(entry) == HOSTSEL_NONE)
        return;

    if (entry.szEntryName.empty())
        entry.szEntryName = STR_UTF8(LatestHostName(entry));

    CGenerateTTFileDlg dlg(this);
    dlg.m_hostentry = entry;
    dlg.DoModal();
}

void CHostManagerDlg::OnBnClickedButtonImportttile()
{
    CString szFileTypes;
    szFileTypes.Format(LoadText(IDS_HOSTMANAGERHOSTFILES, _T("Host files (*%s)|*%s|All files (*.*)|*.*|")), _T(TTFILE_EXT), _T(TTFILE_EXT));

    CFileDialog dlg(TRUE, 0,0,OFN_FILEMUSTEXIST| OFN_HIDEREADONLY, szFileTypes, this);
    if(dlg.DoModal() == IDOK)
    {
        HostEntry tthost;

        TTFile tt(TT_XML_ROOTNAME);
        if(tt.LoadFile(STR_LOCAL( dlg.GetPathName() )) &&
            VersionSameOrLater(STR_UTF8(tt.GetFileVersion()), _T("5.0")) &&
            !tt.HasErrors() && tt.GetHostEntry(tthost, 0))
        {
            // import all host entries in file (an exported server list)
            int i = 0;
            HostEntry entry;
            while (tt.GetHostEntry(entry, i++))
            {
                // entry names must be unique so replace existing entry
                m_pSettings->RemoveHostManagerEntry(entry.szEntryName);
                m_pSettings->AddHostManagerEntry(entry);
                entry = HostEntry();
            }
            SortHostList();
            SelectLocalHost(tthost.szEntryName);
        }
        else
        {
            CString s, szCaption;
            s.Format(LoadText(IDS_HOSTMANAGERFILENOTCONTAINVALIDENTRY, _T("The file %s\r\ndoes not contain a valid %s host entry.\r\nError message: %s")), dlg.GetPathName(), APPNAME, STR_UTF8(tt.GetError().c_str()));
            m_wndImportBtn.GetWindowText(szCaption);
            MessageBox(s, StripAmpersand(szCaption), MB_ICONERROR);
        }
    }
}

void CHostManagerDlg::OnBnClickedButtonExport()
{
    CString szTitle = LoadText(IDS_HOSTMANAGEREXPORTTITLE, _T("Export Server List"));

    std::vector<HostEntry> hosts;
    for (int i=0;i<m_pSettings->GetHostManagerEntryCount();i++)
    {
        HostEntry entry;
        if (m_pSettings->GetHostManagerEntry(i, entry))
            hosts.push_back(entry);
    }
    if (hosts.empty())
    {
        MessageBox(LoadText(IDS_HOSTMANAGEREXPORTNONE, _T("No server to export.")), szTitle, MB_ICONINFORMATION);
        return;
    }

    enum { EXPORT_SINGLE = 1, EXPORT_MULTI };
    CRect rect;
    GetDlgItem(IDC_BUTTON_EXPORTTT)->GetWindowRect(&rect);
    CMenu menu;
    menu.CreatePopupMenu();
    menu.AppendMenu(MF_STRING, EXPORT_SINGLE, LoadText(IDS_HOSTMANAGEREXPORTSINGLE, _T("Export entire list in single file")));
    menu.AppendMenu(MF_STRING, EXPORT_MULTI, LoadText(IDS_HOSTMANAGEREXPORTMULTI, _T("Export one server per file")));
    UINT uCmd = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON,
                                    rect.left, rect.bottom, this);
    if (uCmd != EXPORT_SINGLE && uCmd != EXPORT_MULTI)
        return;

    CString szWorkDir;
    GetCurrentDirectory(MAX_PATH, szWorkDir.GetBufferSetLength(MAX_PATH));
    szWorkDir.ReleaseBuffer();

    std::vector<CString> failed;
    if (uCmd == EXPORT_SINGLE)
    {
        CString szFileTypes;
        szFileTypes.Format(LoadText(IDS_HOSTMANAGERHOSTFILES, _T("Host files (*%s)|*%s|All files (*.*)|*.*|")), _T(TTFILE_EXT), _T(TTFILE_EXT));
        CString szDefName = _T("TeamTalkServers_") + CTime::GetCurrentTime().Format(_T("%Y%m%d_%H%M%S")) + _T(TTFILE_EXT);
        CFileDialog dlg(FALSE, _T("tt"), szDefName, OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, szFileTypes, this);
        INT_PTR ret = dlg.DoModal();
        SetCurrentDirectory(szWorkDir);
        if (ret != IDOK)
            return;

        CString szFileName = dlg.GetPathName();
        TTFile ttfile(TT_XML_ROOTNAME);
        bool bSaved = ttfile.CreateFile(STR_LOCAL(szFileName));
        if (bSaved)
        {
            for (const auto& entry : hosts)
                ttfile.SetHostEntry(entry);
            bSaved = ttfile.SaveFile();
        }
        if (!bSaved)
            failed.push_back(szFileName);
    }
    else
    {
        CFolderPickerDialog dlg(NULL, 0, this);
        INT_PTR ret = dlg.DoModal();
        SetCurrentDirectory(szWorkDir);
        if (ret != IDOK)
            return;

        CString szDir = dlg.GetPathName();
        for (const auto& entry : hosts)
        {
            CString szName = STR_UTF8(entry.szEntryName.c_str());
            for (LPCTSTR c = _T("\\/:*?\"<>|"); *c; ++c)
                szName.Replace(*c, _T('_'));
            CString szFileName = szDir + _T("\\") + szName + _T(TTFILE_EXT);
            TTFile ttfile(TT_XML_ROOTNAME);
            bool bSaved = ttfile.CreateFile(STR_LOCAL(szFileName));
            if (bSaved)
            {
                ttfile.SetHostEntry(entry);
                bSaved = ttfile.SaveFile();
            }
            if (!bSaved)
                failed.push_back(szFileName);
        }
    }

    if (failed.empty())
        MessageBox(LoadText(IDS_HOSTMANAGEREXPORTDONE, _T("All servers have been exported successfully.")), szTitle, MB_ICONINFORMATION);
    for (const auto& f : failed)
    {
        CString szMsg;
        szMsg.Format(LoadText(IDS_HOSTMANAGEREXPORTFAILED, _T("Unable to save file %s")), f.GetString());
        MessageBox(szMsg, szTitle, MB_ICONERROR);
    }
}
