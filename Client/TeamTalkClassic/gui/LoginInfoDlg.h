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

// CLoginInfoDlg: ask for username and password in a single dialog
// (or only a password) with option to show the password.

class CLoginInfoDlg : public CDialog
{
    DECLARE_DYNAMIC(CLoginInfoDlg)

public:
    // empty 'szUsername' and 'bPasswordOnly' = only ask for password
    CLoginInfoDlg(const CString& szTitle, const CString& szDescription,
                  const CString& szUsername, const CString& szPassword,
                  bool bPasswordOnly, CWnd* pParent = NULL);
    virtual ~CLoginInfoDlg();

    enum { IDD = IDD_DIALOG_LOGININFO };

    CString m_szUsername;
    CString m_szPassword;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    DECLARE_MESSAGE_MAP()

    CString m_szTitle, m_szDescription;
    bool m_bPasswordOnly;
    TCHAR m_cPasswordChar = 0;
    CEdit m_wndUsername, m_wndPassword;
    CButton m_wndShowPassword;

    afx_msg void OnBnClickedShowPassword();
};
