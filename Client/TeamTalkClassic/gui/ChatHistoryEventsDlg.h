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
#include "afxcmn.h"

// CChatHistoryEventsDlg dialog

class CChatHistoryEventsDlg : public CDialog
{
    DECLARE_DYNAMIC(CChatHistoryEventsDlg)

public:
    CChatHistoryEventsDlg(CWnd* pParent = NULL);   // standard constructor
    virtual ~CChatHistoryEventsDlg();

// Dialog Data
    enum { IDD = IDD_DIALOG_CHATHISTORYEVENTS };

    ChatHistoryEvents m_uEvents;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL OnInitDialog();

    void Sync();
    void ToggleItem(HTREEITEM hItem);

    DECLARE_MESSAGE_MAP()

    CTreeCtrl m_wndTree;
    afx_msg void OnNMClickTree(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnTvnKeydownTree(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
};
