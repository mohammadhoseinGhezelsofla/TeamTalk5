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

#if !defined(AFX_HOSTMANAGERDLG_H__D07010E5_5BF8_4705_AB4B_E3858BB4FD68__INCLUDED_)
#define AFX_HOSTMANAGERDLG_H__D07010E5_5BF8_4705_AB4B_E3858BB4FD68__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// HostManagerDlg.h : header file
//


#include "settings/ClientXML.h"
#include "HttpRequest.h"

#include <memory>

#include "afxwin.h"

/////////////////////////////////////////////////////////////////////////////
// CHostManagerDlg dialog ("Connect to a Server"). Server entries are
// added, edited and viewed in CServerDlg.

class CHostManagerDlg : public CDialog
{
// Construction
public:
    CHostManagerDlg(teamtalk::ClientXML* xmlSettings, CWnd* pParent = NULL);   // standard constructor
    ~CHostManagerDlg();

    // the server to connect to when dialog returns IDOK
    teamtalk::HostEntry m_hostentry;

// Dialog Data
    enum { IDD = IDD_DIALOG_HOSTMANAGER };

// Overrides
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

// Implementation
protected:
    DECLARE_MESSAGE_MAP()

    enum HostSelection
    {
        HOSTSEL_NONE,
        HOSTSEL_LATEST,
        HOSTSEL_LOCAL,
        HOSTSEL_PUBLIC,
    };
    HostSelection GetSelectedHost(teamtalk::HostEntryEx& entry);

    void ShowPublicServers();
    void ShowLatestHosts();
    void SortHostList();
    void SelectLocalHost(const std::string& szEntryName);
    void ShowServerInfo(const teamtalk::HostEntryEx& entry);
    void UpdateControls();
    void ConnectToHost(const teamtalk::HostEntry& entry);
    // returns true if dialog should close and connect
    bool EditServer(int type, const teamtalk::HostEntry& entry);
    void RemoveLatestHost();
    void ClearLatestHosts();
    void DeleteSelectedServer(bool bConfirm);

    afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
    afx_msg void OnSelchangeListHosts();
    afx_msg void OnSelchangeListLatestHosts();
    afx_msg void OnBnClickedConnect();
    afx_msg void OnBnClickedNewServer();
    afx_msg void OnBnClickedEditServer();
    afx_msg void OnBnClickedDuplicate();
    afx_msg void OnBnClickedDelete();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnBnClickedCheckPublicservers();
    afx_msg void OnBnClickedButtonPublishserver();
    afx_msg void OnBnClickedButtonGentt();
    afx_msg void OnBnClickedButtonJoinCode();
    void GenerateJoinCode(const teamtalk::HostEntry& entry);
    afx_msg void OnBnClickedButtonImportttile();
    afx_msg void OnBnClickedButtonExport();
    afx_msg void OnEnChangeEditFilter();

private:
    teamtalk::ClientXML* m_pSettings;
    std::unique_ptr<CHttpRequest> m_HttpPubServers, m_HttpPublish, m_HttpJoinCode, m_HttpGenJoinCode;
    CString m_szPublishXml;
    std::string m_szSort;
    bool m_bSortAscending = true;
    std::vector<teamtalk::HostEntryEx> m_pubservers;
    // latest hosts, most recent first
    std::vector<teamtalk::HostEntry> m_latesthosts;
    bool MatchServerFilter(const teamtalk::HostEntry& entry, int nUserCount);

public:
    CListBox m_wndLatestHosts;
    CListBox m_wndHosts;
    CEdit m_wndServerInfo;
    CButton m_btnPubServers;
    CButton m_btnPrivServers;
    BOOL m_bPubServers;
    BOOL m_bPrivServers;
    CEdit m_wndFilterName;
    CEdit m_wndFilterUsers;
    CButton m_wndConnectBtn;
    CButton m_wndEditBtn;
    CButton m_wndDuplicateBtn;
    CButton m_wndDelete;
    CButton m_wndImportBtn;
    CButton m_wndGenTTBtn;
    CButton m_wndPublishBtn;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_HOSTMANAGERDLG_H__D07010E5_5BF8_4705_AB4B_E3858BB4FD68__INCLUDED_)
