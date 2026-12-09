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

#pragma once
#include "afxwin.h"

#include <vector>

// CUserAccountsDlg dialog: list of user accounts. Accounts are
// created, edited or viewed in CUserAccountDlg.

class CUserAccountsDlg : public CDialog
{
	DECLARE_DYNAMIC(CUserAccountsDlg)

public:
	CUserAccountsDlg(CWnd* pParent = NULL);   // standard constructor
	virtual ~CUserAccountsDlg();

// Dialog Data
	enum { IDD = IDD_DIALOG_USERACCOUNTS };

    std::vector<UserAccount> m_accounts;

    void UpdateControls();
    void ShowAccountInfo();
    void ListAccounts(int nSelectIndex = -1);

    // sorting of accounts list
    std::string m_szSort = "username";
    bool m_bSortAscending = true;
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL PreTranslateMessage(MSG* pMsg);

	DECLARE_MESSAGE_MAP()

    int GetSelectedAccount();
public:
    CButton m_btnAdd;
    CButton m_btnEdit;
    CButton m_btnDel;
    CListBox m_wndAccounts;
    CEdit m_wndAccountInfo;
    afx_msg void OnBnClickedButtonAdd();
    afx_msg void OnBnClickedButtonEdit();
    afx_msg void OnBnClickedButtonDel();
    afx_msg void OnLbnSelchangeListAccounts();
    afx_msg void OnLbnDblclkListAccounts();
    virtual BOOL OnInitDialog();
    afx_msg void OnDestroy();
};
