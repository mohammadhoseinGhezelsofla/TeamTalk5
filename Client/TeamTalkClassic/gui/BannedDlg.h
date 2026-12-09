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

#include "Resizer.h"
#include "afxwin.h"
#include "ExListbox.h"

// CBannedDlg dialog

class CBannedDlg : public CDialog
{
    DECLARE_DYNAMIC(CBannedDlg)

public:
    CBannedDlg(CWnd* pParent = NULL);   // standard constructor
    virtual ~CBannedDlg();

    std::vector<BannedUser> m_vecBanned;
    std::vector<BannedUser> m_vecUnBanned;
    // non-empty if bans are for a channel
    CString m_szChannelPath;
    // sorting of banned list ("" = server order)
    std::string m_szSort;
    bool m_bSortAscending = true;

    // Dialog Data
    enum { IDD = IDD_DIALOG_BANNEDDLG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

    DECLARE_MESSAGE_MAP()

    void Update();
    CString GetBanText(const BannedUser& ban, BOOL bBanType);
    std::vector<size_t> GetSelection(CListBox& wndList);

    CResizer m_resizer;
public:
    afx_msg void OnBnClickedOk();
    afx_msg void OnBnClickedButtonUnban();
    afx_msg void OnBnClickedButtonBan();
    virtual BOOL OnInitDialog();
    afx_msg void OnDestroy();
    CExListBox m_wndBanned;
    CExListBox m_wndUnbanned;
    afx_msg void OnSize(UINT nType, int cx, int cy);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    CComboBox m_wndNewBanType;
    CEdit m_wndNewBan;
    afx_msg void OnBnClickedButtonNewban();
    afx_msg void OnLbnSelchangeListBanned();
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
    CEdit m_wndFilter;
    afx_msg void OnEnChangeEditBanfilter();
};
