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
#include "TeamTalkDlg.h"
#include "GenerateTTFileDlg.h"
#include "EncryptionSetupDlg.h"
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

    TIMER_HTTPREQUEST_BEARWARE_LOGIN_UPDATE_ID,
    TIMER_HTTPREQUEST_BEARWARE_LOGIN_TIMEOUT_ID,

    TIMER_HTTPREQUEST_PUBLISH_UPDATE_ID,
    TIMER_HTTPREQUEST_PUBLISH_TIMEOUT_ID,
};

#define PUBSERVER_ITEMDATA 0x80000000

/////////////////////////////////////////////////////////////////////////////
// CHostManagerDlg dialog

CHostManagerDlg::CHostManagerDlg(ClientXML* xmlSettings, CWnd* pParent /*=NULL*/)
    : CDialog(CHostManagerDlg::IDD, pParent)
    , m_szChannel(_T(""))
    , m_szChPassword(_T(""))
    , m_bPubServers(FALSE)
    , m_bEncrypted(FALSE)
    , m_bPrivServers(FALSE)
{
    //{{AFX_DATA_INIT(CHostManagerDlg)
    m_szEntryName = _T("");
    m_nTcpPort = 0;
    m_nUdpPort = 0;
    //}}AFX_DATA_INIT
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
    //{{AFX_DATA_MAP(CHostManagerDlg)
    DDX_Control(pDX, IDC_BUTTON_DELETE, m_wndDelete);
    DDX_Control(pDX, IDC_LIST_HOSTS, m_wndHosts);
    DDX_Control(pDX, IDC_EDIT_HOSTUDPPORT, m_wndHostUdpPort);
    DDX_Control(pDX, IDC_EDIT_HOSTTCPPORT, m_wndHostPort);
    DDX_Control(pDX, IDC_EDIT_ENTRYNAME, m_wndEntryName);
    DDX_Text(pDX, IDC_EDIT_ENTRYNAME, m_szEntryName);
    DDX_Text(pDX, IDC_EDIT_HOSTTCPPORT, m_nTcpPort);
    DDV_MinMaxUInt(pDX, m_nTcpPort, 1, 65535);
    DDX_Text(pDX, IDC_EDIT_HOSTUDPPORT, m_nUdpPort);
    DDV_MinMaxUInt(pDX, m_nUdpPort, 1, 65535);
    //}}AFX_DATA_MAP
    DDX_Text(pDX, IDC_EDIT_CHANNEL, m_szChannel);
    DDX_Text(pDX, IDC_EDIT_CHPASSWD, m_szChPassword);
    DDX_Control(pDX, IDC_EDIT_CHANNEL, m_wndChannel);
    DDX_Control(pDX, IDC_EDIT_CHPASSWD, m_wndChPasswd);
    DDX_Text(pDX, IDC_COMBO_USERNAME, m_szUsername);
    DDX_Text(pDX, IDC_EDIT_PASSWORD, m_szPassword);
    DDX_Control(pDX, IDC_COMBO_USERNAME, m_wndUsername);
    DDX_Control(pDX, IDC_EDIT_PASSWORD, m_wndPassword);
    DDX_Text(pDX, IDC_EDIT_NICKNAME, m_szNickname);
    DDX_Control(pDX, IDC_EDIT_NICKNAME, m_wndNickname);
    DDX_Control(pDX, IDC_EDIT_SERVERINFO, m_wndServerInfo);
    DDX_Control(pDX, IDC_CHECK_PUBLICSERVERS, m_btnPubServers);
    DDX_Check(pDX, IDC_CHECK_PUBLICSERVERS, m_bPubServers);
    DDX_Control(pDX, IDC_CHECK_PRIVATESERVERS, m_btnPrivServers);
    DDX_Check(pDX, IDC_CHECK_PRIVATESERVERS, m_bPrivServers);
    DDX_Control(pDX, IDC_CHECK_ENCRYPTED, m_wndEncrypted);
    DDX_Check(pDX, IDC_CHECK_ENCRYPTED, m_bEncrypted);
    DDX_Control(pDX, IDC_COMBO_HOSTADDRESS, m_wndHostAddress);
    DDX_CBString(pDX, IDC_COMBO_HOSTADDRESS, m_szHostAddress);
    DDX_Control(pDX, IDC_BUTTON_IMPORTTTILE, m_wndImportBtn);
    DDX_Control(pDX, IDC_CHECK_SHOWPASSWORD, m_wndShowPassword);
    DDX_Control(pDX, IDC_CHECK_SHOWCHPASSWORD, m_wndShowChPassword);
    DDX_Control(pDX, IDC_EDIT_FILTERNAME, m_wndFilterName);
    DDX_Control(pDX, IDC_EDIT_FILTERUSERS, m_wndFilterUsers);
    DDX_Control(pDX, IDC_BUTTON_ENCSETUP, m_wndEncSetup);
}


BEGIN_MESSAGE_MAP(CHostManagerDlg, CDialog)
    //{{AFX_MSG_MAP(CHostManagerDlg)
    ON_BN_CLICKED(IDC_BUTTON_NEW, OnButtonNew)
    ON_BN_CLICKED(IDC_BUTTON_ADDUPDATE, OnButtonAdd)
    ON_BN_CLICKED(IDC_BUTTON_DELETE, OnButtonDelete)
    ON_LBN_SELCHANGE(IDC_LIST_HOSTS, OnSelchangeListHosts)
    //}}AFX_MSG_MAP
    ON_BN_CLICKED(IDC_BUTTON_CONNECT, OnBnClickedOk)
    ON_WM_TIMER()
    ON_WM_CONTEXTMENU()
    ON_BN_CLICKED(IDC_CHECK_PUBLICSERVERS, &CHostManagerDlg::OnBnClickedCheckPublicservers)
    ON_BN_CLICKED(IDC_CHECK_PRIVATESERVERS, &CHostManagerDlg::OnBnClickedCheckPublicservers)
    ON_BN_CLICKED(IDC_BUTTON_PUBLISHSERVER, &CHostManagerDlg::OnBnClickedButtonPublishserver)
    ON_LBN_DBLCLK(IDC_LIST_HOSTS, &CHostManagerDlg::OnLbnDblclkListHosts)
    ON_BN_CLICKED(IDC_BUTTON_GENTT, &CHostManagerDlg::OnBnClickedButtonGentt)
    ON_BN_CLICKED(IDC_BUTTON_DELENTRY, &CHostManagerDlg::OnBnClickedButtonDelentry)
    ON_CBN_SELCHANGE(IDC_COMBO_HOSTADDRESS, &CHostManagerDlg::OnCbnSelchangeComboHostaddress)
    ON_BN_CLICKED(IDC_BUTTON_IMPORTTTILE, &CHostManagerDlg::OnBnClickedButtonImportttile)
    ON_CBN_EDITCHANGE(IDC_COMBO_USERNAME, &CHostManagerDlg::OnCbnEditchangeComboUsername)
    ON_CBN_KILLFOCUS(IDC_COMBO_USERNAME, &CHostManagerDlg::OnCbnKillfocusComboUsername)
    ON_EN_SETFOCUS(IDC_EDIT_ENTRYNAME, &CHostManagerDlg::OnEnSetfocusEditEntryname)
    ON_BN_CLICKED(IDC_CHECK_SHOWPASSWORD, &CHostManagerDlg::OnBnClickedCheckShowpassword)
    ON_BN_CLICKED(IDC_CHECK_SHOWCHPASSWORD, &CHostManagerDlg::OnBnClickedCheckShowpassword)
    ON_EN_CHANGE(IDC_EDIT_FILTERNAME, &CHostManagerDlg::OnEnChangeEditFilter)
    ON_EN_CHANGE(IDC_EDIT_FILTERUSERS, &CHostManagerDlg::OnEnChangeEditFilter)
    ON_BN_CLICKED(IDC_CHECK_ENCRYPTED, &CHostManagerDlg::OnBnClickedCheckEncrypted)
    ON_BN_CLICKED(IDC_BUTTON_ENCSETUP, &CHostManagerDlg::OnBnClickedButtonEncsetup)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHostManagerDlg message handlers

BOOL CHostManagerDlg::OnInitDialog() 
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    m_wndDelete.EnableWindow(FALSE);

    m_cPasswordChar = m_wndPassword.GetPasswordChar();

    // filter of server list by name (regular expression) and minimum number of users
    m_wndFilterName.SetWindowText(STR_UTF8(m_pSettings->GetServerListFilterName()));
    SetWindowNumber(m_wndFilterUsers, m_pSettings->GetServerListFilterUsers());

    m_wndUsername.AddString(_T(WEBLOGIN_BEARWARE_USERNAME));

    if(m_bPubServers || m_bPrivServers)
        ShowPublicServers();

    DisplayHosts();
    OnBnClickedCheckEncrypted();

    return TRUE;  // return TRUE unless you set the focus to a control
                  // EXCEPTION: OCX Property Pages should return FALSE
}

void CHostManagerDlg::DisplayHosts()
{
    m_wndHostAddress.ResetContent();

    SortHostList();

    if(m_wndHosts.GetCount()==0)
        OnButtonNew();

    for(size_t i=0;i<m_vecHosts.size();i++)
        m_wndHostAddress.AddString( STR_UTF8(m_vecHosts[i].szAddress.c_str()));

    if(m_vecHosts.size()>0)
    {
        m_wndHostAddress.SetCurSel(0);
        OnCbnSelchangeComboHostaddress();
        /*
        m_wndSrvPasswd.SetWindowText( STR_UTF8(m_vecHosts[0].szSrvPasswd.c_str()) );
        CString s;s.Format(_T("%d"),m_vecHosts[0].nTcpPort);
        m_nTcpPort = m_vecHosts[0].nTcpPort;
        m_wndHostPort.SetWindowText(s);
        s.Format(_T("%d"),m_vecHosts[0].nUdpPort);
        m_nUdpPort = m_vecHosts[0].nUdpPort;
        m_wndHostUdpPort.SetWindowText(s);
        m_wndChannel.SetWindowText(STR_UTF8(m_vecHosts[0].szChannel.c_str()));
        m_wndChPasswd.SetWindowText(STR_UTF8(m_vecHosts[0].szChPasswd.c_str()));
        */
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

    m_wndHosts.ResetContent();
    for(const auto& entry : local)
    {
        // local entries have no user count
        if(MatchServerFilter(entry, -1))
            m_wndHosts.AddString(STR_UTF8(entry.szEntryName.c_str()));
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

    if(szSelected.GetLength())
        m_wndHosts.SetCurSel(m_wndHosts.FindStringExact(-1, szSelected));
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

void CHostManagerDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
    if(pWnd != &m_wndHosts)
    {
        CDialog::OnContextMenu(pWnd, point);
        return;
    }

    if(ShowSortContextMenu(&m_wndHosts, point, HostListSortColumns(), m_szSort, m_bSortAscending))
    {
        m_pSettings->SetListSort("hostmanager", m_szSort, m_bSortAscending);
        SortHostList();
    }
}

void CHostManagerDlg::ShowFieldError()
{
    AfxMessageBox(LoadText(IDS_HOSTMANAGERFILLALLFIELDS, _T("Please fill in all the required fields.\r\n- Entry name\r\n- Host address\r\n- TCP port\r\n- UDP port\r\n")));
}

BOOL CHostManagerDlg::GetHostEntry(teamtalk::HostEntry& entry)
{
    CString szName, szAddress, szSrvPasswd, szUsername, szPassword, szChannel, szChPasswd;
    m_wndEntryName.GetWindowText(szName);
    entry.szEntryName = STR_UTF8( szName );
    m_wndHostAddress.GetWindowText(szAddress);
    entry.szAddress = STR_UTF8( szAddress );
    entry.bEncrypted = m_wndEncrypted.GetCheck() == BST_CHECKED;
    if(entry.bEncrypted)
        entry.encryption = m_encryption;
    m_wndUsername.GetWindowText(szUsername);
    entry.szUsername = STR_UTF8(szUsername);
    m_wndPassword.GetWindowText(szPassword);
    entry.szPassword = STR_UTF8(szPassword);
    CString szNickname;
    m_wndNickname.GetWindowText(szNickname);
    entry.szNickname = STR_UTF8(szNickname);
    m_wndChannel.GetWindowText(szChannel);
    entry.szChannel = STR_UTF8(szChannel);
    m_wndChPasswd.GetWindowText(szChPasswd);
    entry.szChPasswd = STR_UTF8(szChPasswd);

    CString tmp;
    m_wndHostPort.GetWindowText(tmp);
    entry.nTcpPort = _ttoi(tmp);
    m_wndHostUdpPort.GetWindowText(tmp);
    entry.nUdpPort = _ttoi(tmp);
    if(entry.szEntryName.size()==0 ||
        entry.szAddress.size()==0 ||
        (entry.nTcpPort<=0 || entry.nTcpPort>65535) ||
        (entry.nUdpPort<=0 || entry.nUdpPort>65535))
    {
        ShowFieldError();
        return FALSE;
    }
    return TRUE;
}

void CHostManagerDlg::OnButtonNew() 
{
    m_wndEntryName.SetWindowText(_T(""));
    m_wndHostAddress.SetWindowText(_T(""));
    CString s;
    s.Format(_T("%d"),DEFAULT_TEAMTALK_UDPPORT);
    m_wndHostUdpPort.SetWindowText(s);
    s.Format(_T("%d"),DEFAULT_TEAMTALK_TCPPORT);
    m_wndHostPort.SetWindowText(s);
    m_wndEncrypted.SetCheck(BST_UNCHECKED);
    OnBnClickedCheckEncrypted();
    m_encryption = HostEncryption();
    m_wndUsername.SetWindowText(_T(""));
    OnCbnEditchangeComboUsername();
    m_wndPassword.SetWindowText(_T(""));
    m_wndNickname.SetWindowText(_T(""));
    m_wndChannel.SetWindowText(_T(""));
    m_wndChPasswd.SetWindowText(_T(""));
}

void CHostManagerDlg::OnButtonAdd() 
{
    BOOL found = FALSE;

    HostEntry entry;
    if(!GetHostEntry(entry))
        return;

    for(int i=0;i<m_wndHosts.GetCount();i++)
    {
        CString szListEntry;
        CString szEntry;
        m_wndHosts.GetText(i, szListEntry);
        m_wndEntryName.GetWindowText(szEntry);
        if(szListEntry == szEntry)
        {
            const TCHAR* t = szEntry;
            m_pSettings->RemoveHostManagerEntry( STR_UTF8( t ) );
            found = TRUE;
            break;
        }
    }

    m_pSettings->AddHostManagerEntry(entry);
    if(!found)
    {
        SortHostList();
        m_wndHosts.SetCurSel(m_wndHosts.FindStringExact(-1, STR_UTF8(entry.szEntryName.c_str())));
        OnSelchangeListHosts();
    }
}

void CHostManagerDlg::OnButtonDelete() 
{
    int index = m_wndHosts.GetCurSel();
    if(m_wndHosts.GetItemData(index) & PUBSERVER_ITEMDATA)
    {
        MessageBox(LoadText(IDS_HOSTMANAGERCANNOTDELPUBSERV, _T("Cannot delete public servers")), LoadText(IDS_HOSTMANAGERDELHOST, _T("Delete Host")));
        return;
    }

    for(int i=0;i<m_wndHosts.GetCount();i++)
    {
        CString szListEntry;
        CString szEntry;
        m_wndHosts.GetText(i, szListEntry);
        m_wndEntryName.GetWindowText(szEntry);
        if(szListEntry == szEntry)
        {
            const TCHAR* t = szListEntry;
            m_pSettings->RemoveHostManagerEntry( STR_UTF8( t ));
            m_wndHosts.DeleteString(index);
            break;
        }
    }
    if(m_wndHosts.GetCount()>0)
    {
        m_wndHosts.SetCurSel(index<m_wndHosts.GetCount()? index : m_wndHosts.GetCount()-1);
        OnSelchangeListHosts();
    }
}

BOOL CHostManagerDlg::PreTranslateMessage(MSG* pMsg)
{
    // Delete key in host list deletes the selected server entry
    if(pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_DELETE &&
       pMsg->hwnd == m_wndHosts.GetSafeHwnd())
    {
        int index = m_wndHosts.GetCurSel();
        if(index != LB_ERR && m_wndDelete.IsWindowEnabled())
        {
            CString szEntry, szMsg;
            m_wndHosts.GetText(index, szEntry);
            szMsg.Format(LoadText(IDS_HOSTMANAGERDELHOSTCONFIRM, _T("Delete server named \"%s\"?")), szEntry);
            if(MessageBox(szMsg, LoadText(IDS_HOSTMANAGERDELHOST, _T("Delete Host")), MB_YESNO | MB_ICONQUESTION) == IDYES)
                OnButtonDelete();
        }
        return TRUE;
    }
    return CDialog::PreTranslateMessage(pMsg);
}

void CHostManagerDlg::OnSelchangeListHosts()
{
    int index = m_wndHosts.GetCurSel();
    if(index != LB_ERR)
    {
        BOOL ok = FALSE;
        CString entryname;
        m_wndHosts.GetText(index, entryname);
        HostEntry entry;
        const TCHAR* t = entryname;
        if(m_wndHosts.GetItemData(index) & PUBSERVER_ITEMDATA)
        {
            index = int(m_wndHosts.GetItemData(index) & ~PUBSERVER_ITEMDATA);
            ASSERT(index < int(m_pubservers.size()));
            if(index < int(m_pubservers.size()))
            {
                entry = m_pubservers[index];
                ShowServerInfo(m_pubservers[index]);
                ok = TRUE;
            }
            m_wndDelete.EnableWindow(FALSE);
        }
        else if(m_pSettings->GetHostManagerEntry( STR_UTF8( t ), entry))
        {
            m_wndServerInfo.SetWindowText(_T(""));
            ok = TRUE;
            m_wndDelete.EnableWindow();
        }
        else ASSERT(0);
        if(ok)
        {
            m_wndEntryName.SetWindowText( STR_UTF8( entry.szEntryName.c_str() ));
            m_wndHostAddress.SetWindowText( STR_UTF8( entry.szAddress.c_str() ));
            CString s;s.Format(_T("%d"),entry.nTcpPort);
            m_wndHostPort.SetWindowText(s);
            s.Format(_T("%d"),entry.nUdpPort);
            m_wndHostUdpPort.SetWindowText(s);
            m_wndEncrypted.SetCheck(entry.bEncrypted?BST_CHECKED:BST_UNCHECKED);
            OnBnClickedCheckEncrypted();
            m_encryption = entry.bEncrypted ? entry.encryption : HostEncryption();
            m_wndUsername.SetWindowText(STR_UTF8(entry.szUsername.c_str()));
            OnCbnEditchangeComboUsername();
            m_wndPassword.SetWindowText(STR_UTF8(entry.szPassword.c_str()));
            m_wndNickname.SetWindowText(STR_UTF8(entry.szNickname.c_str()));
            m_wndChannel.SetWindowText(STR_UTF8(entry.szChannel.c_str()));
            m_wndChPasswd.SetWindowText(STR_UTF8(entry.szChPasswd.c_str()));
        }
    }
    else
    {
        m_wndDelete.EnableWindow(FALSE);
        m_wndServerInfo.SetWindowText(_T(""));
    }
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

void CHostManagerDlg::OnBnClickedOk()
{
    if(m_wndHostAddress.GetWindowTextLength() == 0 ||
        m_wndHostPort.GetWindowTextLength() == 0 ||
        m_wndHostUdpPort.GetWindowTextLength() == 0)
    {
        ShowFieldError();
    }
    else
    {
        CString szChannel, szUsername;
        m_wndChannel.GetWindowText(szChannel);
        m_wndUsername.GetWindowText(szUsername);

        szUsername.Trim();
        szChannel.Trim();
        m_wndUsername.SetWindowText(szUsername);
        m_wndChannel.SetWindowText(szChannel);

        if (szUsername == WEBLOGIN_BEARWARE_USERNAME)
        {
            std::string username, token;
            m_pSettings->GetBearWareLogin(username, token);

            if (username.empty())
            {
                CBearWareLoginDlg dlg;
                if (dlg.DoModal() == IDOK)
                {
                    szUsername = dlg.m_szUsername;
                    m_pSettings->SetBearWareLogin(STR_UTF8(dlg.m_szUsername), STR_UTF8(dlg.m_szToken));
                }
                else
                    return;
            }
            szUsername = STR_UTF8(username);
            m_wndUsername.SetWindowText(szUsername);
            m_wndPassword.SetWindowText(_T(""));
        }

        OnOK();
    }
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

    if(m_btnPubServers.GetCheck() == BST_CHECKED ||
       m_btnPrivServers.GetCheck() == BST_CHECKED)
    {
        ShowPublicServers();
    }
    else
    {
        KillTimer(TIMER_HTTPREQUEST_SERVERLIST_UPDATE_ID);
        KillTimer(TIMER_HTTPREQUEST_SERVERLIST_TIMEOUT_ID);
        m_HttpPubServers.reset();
    }
}

void CHostManagerDlg::OnBnClickedButtonPublishserver()
{
    HostEntry entry;
    if(!GetHostEntry(entry))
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

void CHostManagerDlg::OnLbnDblclkListHosts()
{
    OnBnClickedOk();
}

void CHostManagerDlg::OnBnClickedButtonGentt()
{
    HostEntry entry;
    if(!GetHostEntry(entry))
        return;

    CGenerateTTFileDlg dlg(this);
    dlg.m_hostentry = entry;
    dlg.DoModal();
}

void CHostManagerDlg::OnBnClickedButtonDelentry()
{
    int index = m_wndHostAddress.GetCurSel();
    if(index == CB_ERR)
        return;
    if(index < int(m_vecHosts.size()))
    {
        m_delHosts.push_back(m_vecHosts[index]);
        m_vecHosts.erase(m_vecHosts.begin()+index);
    }
    DisplayHosts();
}

void CHostManagerDlg::OnCbnSelchangeComboHostaddress()
{
    int index = m_wndHostAddress.GetCurSel();
    if(index != CB_ERR && index < int(m_vecHosts.size()))
    {
        CString s;s.Format(_T("%d"),m_vecHosts[index].nTcpPort);
        m_wndHostPort.SetWindowText(s);
        s.Format(_T("%d"),m_vecHosts[index].nUdpPort);
        m_wndHostUdpPort.SetWindowText(s);
        m_wndEncrypted.SetCheck(m_vecHosts[index].bEncrypted?BST_CHECKED:BST_UNCHECKED);
        OnBnClickedCheckEncrypted();
        m_encryption = m_vecHosts[index].bEncrypted ? m_vecHosts[index].encryption : HostEncryption();
        m_wndUsername.SetWindowText(STR_UTF8(m_vecHosts[index].szUsername.c_str()));
        OnCbnEditchangeComboUsername();
        m_wndPassword.SetWindowText(STR_UTF8(m_vecHosts[index].szPassword.c_str()));
        m_wndNickname.SetWindowText(STR_UTF8(m_vecHosts[index].szNickname.c_str()));
        m_wndChannel.SetWindowText(STR_UTF8(m_vecHosts[index].szChannel.c_str()));
        m_wndChPasswd.SetWindowText(STR_UTF8(m_vecHosts[index].szChPasswd.c_str()));
    }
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
            m_pSettings->AddHostManagerEntry(tthost);
            SortHostList();
            m_wndHosts.SetCurSel(m_wndHosts.FindStringExact(-1, STR_UTF8( tthost.szEntryName.c_str())));
            OnSelchangeListHosts();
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

void CHostManagerDlg::OnCbnEditchangeComboUsername()
{
    CString szUsername;
    m_wndUsername.GetWindowText(szUsername);
    m_wndPassword.EnableWindow(!IsWebLogin(szUsername));
    m_wndShowPassword.EnableWindow(!IsWebLogin(szUsername));
    if (IsWebLogin(szUsername))
        m_wndPassword.SetWindowText(_T(""));
}

void CHostManagerDlg::OnCbnKillfocusComboUsername()
{
    OnCbnEditchangeComboUsername();
}

void CHostManagerDlg::OnBnClickedCheckShowpassword()
{
    m_wndPassword.SetPasswordChar(m_wndShowPassword.GetCheck() == BST_CHECKED ? 0 : m_cPasswordChar);
    m_wndPassword.Invalidate();
    m_wndChPasswd.SetPasswordChar(m_wndShowChPassword.GetCheck() == BST_CHECKED ? 0 : m_cPasswordChar);
    m_wndChPasswd.Invalidate();
}

void CHostManagerDlg::OnEnSetfocusEditEntryname()
{
    CString szName, szHost, szUsername, szPort;
    m_wndEntryName.GetWindowText(szName);
    m_wndHostAddress.GetWindowText(szHost);
    m_wndUsername.GetWindowText(szUsername);
    m_wndHostPort.GetWindowText(szPort);
    if (szName.IsEmpty() && szHost.GetLength() && szUsername.GetLength() && szPort.GetLength())
    {
        szName.Format(_T("%s@%s:%s"), szUsername, szHost, szPort);
        m_wndEntryName.SetWindowText(szName);
    }
}

void CHostManagerDlg::OnBnClickedCheckEncrypted()
{
    m_wndEncSetup.EnableWindow(m_wndEncrypted.GetCheck() == BST_CHECKED);
}

void CHostManagerDlg::OnBnClickedButtonEncsetup()
{
    CEncryptionSetupDlg dlg(m_encryption, this);
    if(dlg.DoModal() == IDOK)
        m_encryption = dlg.m_encryption;
}
