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


#include "stdafx.h"
#include "Resource.h"
#include "ShortcutsPage.h"
#include ".\shortcutspage.h"
#include <algorithm>


// CShortcutsPage dialog

IMPLEMENT_DYNAMIC(CShortcutsPage, CPropertyPage)
CShortcutsPage::CShortcutsPage()
: CPropertyPage(CShortcutsPage::IDD)
{
}

CShortcutsPage::~CShortcutsPage()
{
}

void CShortcutsPage::DoDataExchange(CDataExchange* pDX)
{
    CPropertyPage::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_HKVA, m_wndHKVA);
    DDX_Control(pDX, IDC_EDIT_HKIV, m_wndHKIV);
    DDX_Control(pDX, IDC_EDIT_HKLV, m_wndHKLV);
    DDX_Control(pDX, IDC_EDIT_HKMA, m_wndHKMA);
    DDX_Control(pDX, IDC_EDIT_HKIVG, m_wndHKIVG);
    DDX_Control(pDX, IDC_EDIT_HKLVG, m_wndHKLVG);
    DDX_Control(pDX, IDC_BUTTON_HKVA, m_btnHKVA);
    DDX_Control(pDX, IDC_BUTTON_HKIV, m_btnHKIV);
    DDX_Control(pDX, IDC_BUTTON_HKLV, m_btnHKLV);
    DDX_Control(pDX, IDC_BUTTON_HKMA, m_btnHKMA);
    DDX_Control(pDX, IDC_BUTTON_HKIVG, m_btnHKIVG);
    DDX_Control(pDX, IDC_BUTTON_HKLVG, m_btnHKLVG);
    DDX_Control(pDX, IDC_BUTTON_HKMIN, m_btnHKMin);
    DDX_Control(pDX, IDC_EDIT_HKMIN, m_wndHKMin);
    DDX_Control(pDX, IDC_BUTTON_HKREINITSOUND, m_btnHKReinitSound);
    DDX_Control(pDX, IDC_EDIT_HKREINITSOUND, m_wndHKReinitSound);
    DDX_Control(pDX, IDC_LIST_APPSHORTCUTS, m_wndAppShortcuts);
    DDX_Control(pDX, IDC_BUTTON_CHANGESHORTCUT, m_btnChangeShortcut);
    DDX_Control(pDX, IDC_BUTTON_CLEARSHORTCUT, m_btnClearShortcut);
}


BEGIN_MESSAGE_MAP(CShortcutsPage, CPropertyPage)
    ON_BN_CLICKED(IDC_BUTTON_HKVA, OnBnClickedButtonHkva)
    ON_BN_CLICKED(IDC_BUTTON_HKIV, OnBnClickedButtonHkiv)
    ON_BN_CLICKED(IDC_BUTTON_HKLV, OnBnClickedButtonHklv)
    ON_BN_CLICKED(IDC_BUTTON_HKMA, OnBnClickedButtonHkma)
    ON_BN_CLICKED(IDC_BUTTON_HKIVG, OnBnClickedButtonHkivg)
    ON_BN_CLICKED(IDC_BUTTON_HKLVG, OnBnClickedButtonHklvg)
    ON_BN_CLICKED(IDC_BUTTON_HKMIN, &CShortcutsPage::OnBnClickedButtonHkmin)
    ON_BN_CLICKED(IDC_BUTTON_HKREINITSOUND, &CShortcutsPage::OnBnClickedButtonHkReinitSound)
    ON_BN_CLICKED(IDC_BUTTON_CHANGESHORTCUT, &CShortcutsPage::OnBnClickedButtonChangeShortcut)
    ON_BN_CLICKED(IDC_BUTTON_CLEARSHORTCUT, &CShortcutsPage::OnBnClickedButtonClearShortcut)
    ON_BN_CLICKED(IDC_BUTTON_RESETSHORTCUTS, &CShortcutsPage::OnBnClickedButtonResetShortcuts)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_APPSHORTCUTS, &CShortcutsPage::OnNMDblclkListAppShortcuts)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_APPSHORTCUTS, &CShortcutsPage::OnLvnItemchangedListAppShortcuts)
END_MESSAGE_MAP()


// CShortcutsPage message handlers

BOOL CShortcutsPage::OnInitDialog()
{
    CPropertyPage::OnInitDialog();

    TRANSLATE(*this, IDD);

    UpdateHotKeys();

    m_wndAppShortcuts.SetExtendedStyle(m_wndAppShortcuts.GetExtendedStyle() | LVS_EX_FULLROWSELECT);
    InstallFocusSafeList(m_wndAppShortcuts.GetSafeHwnd(), FALSE);
    m_wndAppShortcuts.InsertColumn(0, LoadText(IDS_SHORTCUTCOMMAND, _T("Command")));
    m_wndAppShortcuts.SetColumnWidth(0, 230);
    m_wndAppShortcuts.InsertColumn(1, LoadText(IDS_SHORTCUTKEYS, _T("Shortcut")));
    m_wndAppShortcuts.SetColumnWidth(1, 150);

    // Build list from the menu, so every menu command can get a shortcut,
    // followed by commands which only exist in the accelerator table.
    m_appShortcuts.clear();
    CMenu* pMenu = CMenu::FromHandle(m_hMenu);
    if (m_hMenu)
        AddMenuCommands(*pMenu, _T(""));
    for (auto& a : m_defaultAccels)
    {
        auto ite = std::find_if(m_appShortcuts.begin(), m_appShortcuts.end(),
                                [a](const AppShortcut& s) { return s.nCmdID == a.first; });
        if (ite != m_appShortcuts.end())
            continue;
        CString szName;
        szName.LoadString(a.first);
        int i = szName.Find('\n');
        if (i >= 0)
            szName = szName.Mid(i + 1);
        TRANSLATE_ITEM(a.first, szName);
        szName = ExtractMenuText(a.first, szName);
        if (szName.IsEmpty())
            szName.Format(_T("%u"), a.first);
        m_appShortcuts.push_back({ a.first, szName });
    }
    for (size_t i = 0; i < m_appShortcuts.size(); ++i)
    {
        int nItem = m_wndAppShortcuts.InsertItem(int(i), m_appShortcuts[i].szName);
        m_wndAppShortcuts.SetItemData(nItem, DWORD_PTR(i));
    }
    UpdateAppShortcuts();
    if (m_wndAppShortcuts.GetItemCount())
        m_wndAppShortcuts.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    UpdateAppShortcutButtons();

    return TRUE;  // return TRUE unless you set the focus to a control
    // EXCEPTION: OCX Property Pages should return FALSE
}

void CShortcutsPage::UpdateHotKeys()
{
    m_wndHKVA.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkVoiceAct));
    m_wndHKIV.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkVolumePlus));
    m_wndHKLV.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkVolumeMinus));
    m_wndHKMA.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkMuteAll));
    m_wndHKIVG.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkGainPlus));
    m_wndHKLVG.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkGainMinus));
    m_wndHKMin.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkMinRestore));
    m_wndHKReinitSound.SetWindowText(CKeyCompDlg::GetHotkeyString(m_hkReinitSound));

    if(m_hkVoiceAct.size())
        m_btnHKVA.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKVA, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
    if(m_hkVolumePlus.size())
        m_btnHKIV.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKIV, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
    if(m_hkVolumeMinus.size())
        m_btnHKLV.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKLV, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
    if(m_hkMuteAll.size())
        m_btnHKMA.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKMA, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
    if(m_hkGainPlus.size())
        m_btnHKIVG.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKIVG, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
    if(m_hkGainMinus.size())
        m_btnHKLVG.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKLVG, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
    if(m_hkMinRestore.size())
        m_btnHKMin.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKMin, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
    if(m_hkReinitSound.size())
        m_btnHKReinitSound.SetWindowText(LoadText(IDS_SHORTCUTPAGECLEAR, _T("Clear")));
    else
        TRANSLATE(m_btnHKReinitSound, IDC_BUTTON_SETUPKEYS, _T("Setup keys"));
}

void CShortcutsPage::OnBnClickedButtonHkva()
{
    if(m_hkVoiceAct.size())
        m_hkVoiceAct.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();
        m_hkVoiceAct = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::OnBnClickedButtonHkiv()
{
    if(m_hkVolumePlus.size())
        m_hkVolumePlus.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();

        m_hkVolumePlus = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::OnBnClickedButtonHklv()
{
    if(m_hkVolumeMinus.size())
        m_hkVolumeMinus.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();

        m_hkVolumeMinus = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::OnBnClickedButtonHkma()
{
    if(m_hkMuteAll.size())
        m_hkMuteAll.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();

        m_hkMuteAll = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::OnBnClickedButtonHkivg()
{
    if(m_hkGainPlus.size())
        m_hkGainPlus.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();

        m_hkGainPlus = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::OnBnClickedButtonHklvg()
{
    if(m_hkGainMinus.size())
        m_hkGainMinus.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();

        m_hkGainMinus = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::OnBnClickedButtonHkmin()
{
    if(m_hkMinRestore.size())
        m_hkMinRestore.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();

        m_hkMinRestore = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::OnBnClickedButtonHkReinitSound()
{
    if(m_hkReinitSound.size())
        m_hkReinitSound.clear();
    else
    {
        CKeyCompDlg dlg;
        dlg.DoModal();

        m_hkReinitSound = dlg.m_Hotkey;
    }
    UpdateHotKeys();
}

void CShortcutsPage::AddMenuCommands(CMenu& menu, const CString& szPath)
{
    for (int i = 0; i < int(menu.GetMenuItemCount()); ++i)
    {
        CString szText;
        menu.GetMenuString(i, szText, MF_BYPOSITION);
        int tab = szText.Find('\t');
        if (tab >= 0)
            szText = szText.Left(tab);
        szText.Replace(_T("&&"), _T("\x01"));
        szText.Remove('&');
        szText.Replace(_T("\x01"), _T("&"));
        szText.Trim();
        CString szName = szPath.IsEmpty() ? szText : szPath + _T(" > ") + szText;

        CMenu* pSubMenu = menu.GetSubMenu(i);
        if (pSubMenu)
        {
            AddMenuCommands(*pSubMenu, szName);
            continue;
        }
        UINT nID = menu.GetMenuItemID(i);
        // skip separators, placeholders and dynamic items (e.g. sound devices)
        if (nID == 0 || nID == UINT(-1) || nID >= 0xD000 || szText.IsEmpty() || szText == _T("-"))
            continue;
        auto ite = std::find_if(m_appShortcuts.begin(), m_appShortcuts.end(),
                                [nID](const AppShortcut& s) { return s.nCmdID == nID; });
        if (ite == m_appShortcuts.end())
            m_appShortcuts.push_back({ nID, szName });
    }
}

void CShortcutsPage::UpdateAppShortcuts()
{
    for (int i = 0; i < m_wndAppShortcuts.GetItemCount(); ++i)
    {
        UINT nCmdID = m_appShortcuts[m_wndAppShortcuts.GetItemData(i)].nCmdID;
        auto ite = m_accels.find(nCmdID);
        CString szKeys;
        if (ite != m_accels.end())
            szKeys = GetAccelString(ite->second);
        if (szKeys.IsEmpty())
            szKeys = LoadText(IDS_SHORTCUTNONE, _T("None"));
        m_wndAppShortcuts.SetItemText(i, 1, szKeys);
    }
}

int CShortcutsPage::GetSelectedAppShortcut()
{
    int nItem = m_wndAppShortcuts.GetNextItem(-1, LVNI_SELECTED);
    if (nItem < 0)
        return -1;
    return int(m_wndAppShortcuts.GetItemData(nItem));
}

void CShortcutsPage::UpdateAppShortcutButtons()
{
    int i = GetSelectedAppShortcut();
    m_btnChangeShortcut.EnableWindow(i >= 0);
    BOOL bHasKeys = FALSE;
    if (i >= 0)
    {
        auto ite = m_accels.find(m_appShortcuts[i].nCmdID);
        bHasKeys = ite != m_accels.end() && ite->second.size();
    }
    m_btnClearShortcut.EnableWindow(bHasKeys);
}

void CShortcutsPage::OnBnClickedButtonChangeShortcut()
{
    int i = GetSelectedAppShortcut();
    if (i < 0)
        return;

    CAccelKeyDlg dlg(this);
    if (dlg.DoModal() != IDOK || !dlg.m_bHasKey)
    {
        m_wndAppShortcuts.SetFocus();
        return;
    }

    ACCEL accel = dlg.m_accel;
    accel.cmd = WORD(m_appShortcuts[i].nCmdID);

    // check whether another command already uses this shortcut
    for (auto& c : m_accels)
    {
        if (c.first == accel.cmd)
            continue;
        auto ite = std::find_if(c.second.begin(), c.second.end(),
                                [accel](const ACCEL& a) { return IsSameAccel(a, accel); });
        if (ite == c.second.end())
            continue;

        CString szOther;
        auto other = std::find_if(m_appShortcuts.begin(), m_appShortcuts.end(),
                                  [c](const AppShortcut& s) { return s.nCmdID == c.first; });
        if (other != m_appShortcuts.end())
            szOther = other->szName;
        else
            szOther.Format(_T("%u"), c.first);

        CString szMsg;
        szMsg.Format(LoadText(IDS_SHORTCUTINUSE, _T("The shortcut %s is already used by \"%s\". Assign it to \"%s\" instead?")),
                     LPCTSTR(GetAccelString(accel)), LPCTSTR(szOther), LPCTSTR(m_appShortcuts[i].szName));
        if (MessageBox(szMsg, LoadText(IDS_SHORTCUTKEYS, _T("Shortcut")), MB_YESNO | MB_ICONQUESTION) != IDYES)
        {
            m_wndAppShortcuts.SetFocus();
            return;
        }
        c.second.erase(ite);
        break;
    }

    m_accels[accel.cmd] = { accel };
    UpdateAppShortcuts();
    UpdateAppShortcutButtons();
    m_wndAppShortcuts.SetFocus();
}

void CShortcutsPage::OnBnClickedButtonClearShortcut()
{
    int i = GetSelectedAppShortcut();
    if (i < 0)
        return;
    m_accels[m_appShortcuts[i].nCmdID].clear();
    UpdateAppShortcuts();
    UpdateAppShortcutButtons();
    m_wndAppShortcuts.SetFocus();
}

void CShortcutsPage::OnBnClickedButtonResetShortcuts()
{
    m_accels = m_defaultAccels;
    UpdateAppShortcuts();
    UpdateAppShortcutButtons();
}

void CShortcutsPage::OnNMDblclkListAppShortcuts(NMHDR* pNMHDR, LRESULT* pResult)
{
    OnBnClickedButtonChangeShortcut();
    *pResult = 0;
}

void CShortcutsPage::OnLvnItemchangedListAppShortcuts(NMHDR* pNMHDR, LRESULT* pResult)
{
    UpdateAppShortcutButtons();
    *pResult = 0;
}

// CAccelKeyDlg

CAccelKeyDlg::CAccelKeyDlg(CWnd* pParent /*= NULL*/)
    : CDialog(CAccelKeyDlg::IDD, pParent)
{
}

BOOL CAccelKeyDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    TRANSLATE(*this, IDD);
    m_wndKey.SubclassDlgItem(IDC_EDIT_ACCELKEY, this);
    m_wndKey.SetWindowText(LoadText(IDS_SHORTCUTNONE, _T("None")));
    m_wndKey.SetFocus();
    return FALSE;
}

BOOL CAccelKeyDlg::PreTranslateMessage(MSG* pMsg)
{
    if ((pMsg->message == WM_KEYDOWN || pMsg->message == WM_SYSKEYDOWN) &&
        pMsg->hwnd == m_wndKey.GetSafeHwnd())
    {
        UINT vk = UINT(pMsg->wParam);
        switch (vk)
        {
        case VK_SHIFT: case VK_CONTROL: case VK_MENU:
        case VK_LSHIFT: case VK_RSHIFT: case VK_LCONTROL: case VK_RCONTROL:
        case VK_LMENU: case VK_RMENU: case VK_LWIN: case VK_RWIN: case VK_APPS:
            return TRUE;
        }
        BYTE fVirt = FVIRTKEY | FNOINVERT;
        if (::GetKeyState(VK_CONTROL) & 0x8000)
            fVirt |= FCONTROL;
        if (::GetKeyState(VK_SHIFT) & 0x8000)
            fVirt |= FSHIFT;
        if (::GetKeyState(VK_MENU) & 0x8000)
            fVirt |= FALT;
        BOOL bModified = (fVirt & (FCONTROL | FALT)) != 0;
        // let unmodified navigation keys work in the dialog
        if (!(fVirt & (FCONTROL | FALT | FSHIFT)) && (vk == VK_TAB || vk == VK_ESCAPE || vk == VK_RETURN))
            return CDialog::PreTranslateMessage(pMsg);
        if ((fVirt & FSHIFT) && !bModified && vk == VK_TAB)
            return CDialog::PreTranslateMessage(pMsg);
        // keys which produce text require Ctrl or Alt, otherwise typing would trigger them
        BOOL bFunctionKey = (vk >= VK_F1 && vk <= VK_F24) || vk == VK_INSERT || vk == VK_DELETE ||
            vk == VK_PAUSE || vk == VK_HOME || vk == VK_END || vk == VK_PRIOR || vk == VK_NEXT;
        if (!bModified && !bFunctionKey)
        {
            ::MessageBeep(MB_OK);
            return TRUE;
        }
        m_accel.fVirt = fVirt;
        m_accel.key = WORD(vk);
        m_bHasKey = TRUE;
        m_wndKey.SetWindowText(GetAccelString(m_accel));
        return TRUE;
    }
    return CDialog::PreTranslateMessage(pMsg);
}
