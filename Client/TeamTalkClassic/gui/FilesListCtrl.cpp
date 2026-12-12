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

// gui\FilesListCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "FilesListCtrl.h"
#include ".\fileslistctrl.h"
#include <afxole.h>

extern TTInstance* ttInst;

// CFilesListCtrl

IMPLEMENT_DYNAMIC(CFilesListCtrl, CListCtrl)

CFilesListCtrl::CFilesListCtrl()
{
}

CFilesListCtrl::~CFilesListCtrl()
{
}


BEGIN_MESSAGE_MAP(CFilesListCtrl, CListCtrl)
    ON_WM_DROPFILES()
    ON_NOTIFY(HDN_DIVIDERDBLCLICKA, 0, OnHdnDividerdblclick)
    ON_NOTIFY(HDN_DIVIDERDBLCLICKW, 0, OnHdnDividerdblclick)
    ON_NOTIFY_REFLECT(LVN_BEGINDRAG, OnLvnBegindrag)
    ON_WM_CONTEXTMENU()
END_MESSAGE_MAP()



// CFilesListCtrl message handlers

static int CALLBACK CompareFiles(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
    const CFilesListCtrl* pList = reinterpret_cast<const CFilesListCtrl*>(lParamSort);
    RemoteFile a = {}, b = {};
    TT_GetChannelFile(ttInst, pList->m_nChannelID, INT32(lParam1), &a);
    TT_GetChannelFile(ttInst, pList->m_nChannelID, INT32(lParam2), &b);

    int cmp = 0;
    if (pList->m_szSort == "size")
        cmp = a.nFileSize < b.nFileSize ? -1 : (a.nFileSize > b.nFileSize ? 1 : 0);
    else if (pList->m_szSort == "owner")
        cmp = lstrcmpi(a.szUsername, b.szUsername);
    else if (pList->m_szSort == "upload")
        cmp = _tcscmp(a.szUploadTime, b.szUploadTime);
    if (cmp == 0)
        cmp = lstrcmpi(a.szFileName, b.szFileName);
    return pList->m_bSortAscending ? cmp : -cmp;
}

void CFilesListCtrl::SortFiles()
{
    if (m_szSort.empty())
        return;
    SortItems(CompareFiles, reinterpret_cast<DWORD_PTR>(this));
}


void CFilesListCtrl::OnDropFiles(HDROP hDropInfo)
{
    TCHAR szFilePath[MAX_PATH] = {};
    UINT count = DragQueryFile(hDropInfo, 0xFFFFFFFF, szFilePath, MAX_PATH);
    for(UINT i=0;i<count;i++)
    {
        DragQueryFile(hDropInfo, i, szFilePath, MAX_PATH);
        m_Files.AddTail(szFilePath);
    }

    CWnd *pMenuParent = AfxGetMainWnd();
    if(pMenuParent)
        pMenuParent->SendMessage(WM_FILESLISTCTRL_FILESDROPPED);

    m_Files.RemoveAll();

    CListCtrl::OnDropFiles(hDropInfo);
}

void CFilesListCtrl::OnHdnDividerdblclick(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMHEADER phdr = reinterpret_cast<LPNMHEADER>(pNMHDR);
    *pResult = 0;
    //int maxWidth = 0;
    //for(int i=0;i<GetItemCount();i++)
    //{
    //    CRect rect;
    //    GetItemRect(i, rect, LVIR_LABEL);
    //    maxWidth = max(rect.Width(), maxWidth);
    //}
    CHeaderCtrl* ctrl = GetHeaderCtrl();
    if(ctrl)
    {
        ::SendMessage( m_hWnd, // handle to destination control 
            (UINT) LVM_SETCOLUMNWIDTH, // message ID 
            (WPARAM) phdr->iItem, // = (WPARAM) (int) iCol 
            (LPARAM) LVSCW_AUTOSIZE_USEHEADER  // = (LPARAM) MAKELPARAM ((int) cx, 0) 
            );
    }
}

void CFilesListCtrl::OnLvnBegindrag(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    //CString szFileName = GetItemText(pNMLV->iItem,0);
    //HANDLE hData = ::GlobalAlloc (GMEM_MOVEABLE | GMEM_SHARE, (1 + szFileName.GetLength()) * sizeof(TCHAR));
    //LPTSTR pString = (LPTSTR)::GlobalLock (hData);
    //_tcscpy(pString,szFileName.GetBuffer());

    //COleDataSource ods;
    //ods.CacheGlobalData (CF_HDROP, hData);
    //ods.DoDragDrop (DROPEFFECT_COPY);

    //::GlobalUnlock (hData);

    *pResult = 0;
}


void CFilesListCtrl::OnContextMenu(CWnd* /*pWnd*/, CPoint point)
{
    CMenu* menu = AfxGetMainWnd()->GetMenu();

    CMenu* pop;
    pop = menu->GetSubMenu(TEAMTALK_MENU_CHANNELS);

    /* If activated by the keyboard, get
        * the position of the selected item
        */
    if (point.x == -1 && point.y == -1)
    {
        RECT rect;
        POSITION pos = GetFirstSelectedItemPosition();
        int nItem = pos ? GetNextSelectedItem(pos) : -1;
        if (nItem >= 0 && GetItemRect(nItem, &rect, LVIR_LABEL))
        {
            ClientToScreen(&rect);
            point.x = rect.left + 15;
            point.y = rect.top + 8;
        }
        else
        {
            GetWindowRect(&rect);
            point.x = rect.left + 15;
            point.y = rect.top + 8;
        }
    }

    // add "Sort By" submenu temporarily to the Channels menu
    static const sortcolumns_t columns = {
        { IDS_SORTNAME, "name" },
        { IDS_SORTSIZE, "size" },
        { IDS_SORTOWNER, "owner" },
        { IDS_SORTUPLOADDATE, "upload" },
    };
    CMenu sortMenu;
    BuildSortMenu(sortMenu, columns, m_szSort, m_bSortAscending);
    pop->InsertMenu(0, MF_BYPOSITION | MF_SEPARATOR);
    pop->InsertMenu(0, MF_BYPOSITION | MF_POPUP, UINT_PTR(sortMenu.GetSafeHmenu()), LoadText(IDS_SORTBY, _T("Sort &By")));

    /* To ensure that commands and menu update handling is done
     * properly, make the parent of the menu the main frame window
     */
    CWnd* pMenuParent = AfxGetMainWnd();
    UINT uCmd = pop->TrackPopupMenu(TPM_RETURNCMD | TPM_LEFTALIGN |
        TPM_RIGHTBUTTON, point.x, point.y,
        pMenuParent, NULL);

    pop->RemoveMenu(0, MF_BYPOSITION); // submenu is destroyed by 'sortMenu'
    pop->RemoveMenu(0, MF_BYPOSITION); // separator

    if (HandleSortCommand(uCmd, columns, m_szSort, m_bSortAscending))
    {
        SortFiles();
        return;
    }

    /* Menu item chosen ? */
    if (uCmd != 0)
    {
        /* Execute the selected menu command */
        pMenuParent->SendMessage(WM_COMMAND, uCmd, 0);
    }
}
