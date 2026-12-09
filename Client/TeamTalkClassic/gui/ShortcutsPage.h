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
#include "KeyCompDlg.h"
#include "Helper.h"

// Dialog which captures a key combination for an application shortcut
class CAccelKeyDlg : public CDialog
{
public:
    CAccelKeyDlg(CWnd* pParent = NULL);
    enum { IDD = IDD_DIALOG_ACCELKEY };
    ACCEL m_accel = {};
    BOOL m_bHasKey = FALSE;
protected:
    virtual BOOL OnInitDialog();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    CEdit m_wndKey;
};

// CShortcutsPage dialog

class CShortcutsPage : public CPropertyPage
{
    DECLARE_DYNAMIC(CShortcutsPage)

public:
    CShortcutsPage();
    virtual ~CShortcutsPage();

// Dialog Data
    enum { IDD = IDD_PROPPAGE_SHORTCUTS };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

    DECLARE_MESSAGE_MAP()
    void UpdateHotKeys();
public:
    CEdit m_wndHKVA;
    CEdit m_wndHKIV;
    CEdit m_wndHKLV;
    CEdit m_wndHKMA;
    CEdit m_wndHKIVG;
    CEdit m_wndHKLVG;
    teamtalk::HotKey m_hkVoiceAct;
    teamtalk::HotKey m_hkVolumePlus;
    teamtalk::HotKey m_hkVolumeMinus;
    teamtalk::HotKey m_hkMuteAll;
    teamtalk::HotKey m_hkGainPlus;
    teamtalk::HotKey m_hkGainMinus;
    teamtalk::HotKey m_hkMinRestore;
    teamtalk::HotKey m_hkReinitSound;
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedButtonHkva();
    afx_msg void OnBnClickedButtonHkiv();
    afx_msg void OnBnClickedButtonHklv();
    afx_msg void OnBnClickedButtonHkma();
    afx_msg void OnBnClickedButtonHkivg();
    afx_msg void OnBnClickedButtonHklvg();
    CButton m_btnHKVA;
    CButton m_btnHKIV;
    CButton m_btnHKLV;
    CButton m_btnHKMA;
    CButton m_btnHKIVG;
    CButton m_btnHKLVG;
    CButton m_btnHKMin;
    CEdit m_wndHKMin;
    afx_msg void OnBnClickedButtonHkmin();
    CButton m_btnHKReinitSound;
    CEdit m_wndHKReinitSound;
    afx_msg void OnBnClickedButtonHkReinitSound();

    // application (menu) shortcuts
    HMENU m_hMenu = NULL;
    accelmap_t m_defaultAccels;
    accelmap_t m_accels;
protected:
    struct AppShortcut
    {
        UINT nCmdID;
        CString szName;
    };
    std::vector<AppShortcut> m_appShortcuts;
    CListCtrl m_wndAppShortcuts;
    CButton m_btnChangeShortcut;
    CButton m_btnClearShortcut;
    void AddMenuCommands(CMenu& menu, const CString& szPath);
    void UpdateAppShortcuts();
    int GetSelectedAppShortcut();
    void UpdateAppShortcutButtons();
public:
    afx_msg void OnBnClickedButtonChangeShortcut();
    afx_msg void OnBnClickedButtonClearShortcut();
    afx_msg void OnBnClickedButtonResetShortcuts();
    afx_msg void OnNMDblclkListAppShortcuts(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnLvnItemchangedListAppShortcuts(NMHDR* pNMHDR, LRESULT* pResult);
};
