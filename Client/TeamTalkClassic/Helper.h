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

#if !defined(HELPER_H)
#define HELPER_H

#include "settings/ClientXML.h"
#include <map>
#include <vector>

#if defined(ENABLE_PRISM)
#include <prism.h>
#endif

typedef struct
{
    CString szFaceName;
    int nSize;
    BOOL bBold;
    BOOL bItalic;
    BOOL bUnderline;
} MyFont;

BOOL ConvertFont(const MyFont font, LOGFONT& destination);

BOOL FileExists(LPCTSTR szFileName);
CString GetExecutableFolder();
BOOL DirectoryExists(LPCTSTR szPath);

BOOL VersionSameOrLater(const CString& szCheck, const CString& szAgainst);

#if defined(UNICODE) || defined(_UNICODE)
//Unicode to UTF-8 conversion and back
CString STR_UTF8(LPCSTR str, int max_str_len = TT_STRLEN);
CString STR_UTF8(const std::string& str);
std::string STR_UTF8(LPCWSTR str, int max_str_len = TT_STRLEN);
std::string STR_LOCAL(LPCWSTR str, int max_str_len = TT_STRLEN);
void COPYSTR(LPWSTR lpTarget, LPCSTR lpSource, int nLength);
void COPYSTR(LPSTR lpTarget, LPCWSTR lpSource, int nLength);

#define COPYTTSTR(dst,src)\
    do {\
    _tcsncpy(dst, src, TT_STRLEN);\
    } while(0)

#else
#define STR_UTF8
#define STR_LOCAL
#define COPYSTR strncpy
#endif

#define ZERO_STRUCT(a) memset(&a, 0, sizeof(a))

BOOL BrowseForFolder(HWND hwnd, LPCTSTR szCurrent, LPTSTR szPath);

void SetWindowNumber(CWnd& wnd, int nNumber);
int GetWindowNumber(CWnd& wnd);
void AddString(CComboBox& wnd, LPCTSTR szText, DWORD_PTR nItemData);
DWORD_PTR GetItemData(CComboBox& wnd, DWORD_PTR dwDefault);
void SetCurSelItemData(CComboBox& wnd, DWORD_PTR nItemData);
DWORD_PTR GetItemData(CListBox& wnd, DWORD_PTR dwDefault);
HTREEITEM GetItemDataItem(CTreeCtrl& wnd, DWORD_PTR dwItemData);
void PlayWaveFile(LPCTSTR szFilePath, BOOL bAsync);
CString LimitText(const CString& szName);
CString StripAmpersand(const CString& szText);
CString ExtractMenuText(int nID, CString szText);
CString LoadText(int nID, CString szInitial = _T(""));
void RemoveString(CStringList& strList, const CString& szStr);
void UpdateAllowTransmitMenuItem(int nUserID, const Channel& chan, StreamTypes uStreamType, CCmdUI *pCmdUI);
CString GetDisplayName(const User& user);
BOOL EndsWith(const CString& szText, LPCTSTR szEnd, BOOL bCaseSensitive = TRUE);
BOOL StartsWith(const CString& szText, LPCTSTR szStart, BOOL bCaseSensitive = TRUE);
BOOL IsWebLogin(const CString& szUsername); // Facebook or BearWare.dk
CString URLEncode(const CString& szText);
CString URLDecode(const CString& szUrlText);

CString GetLogTimeStamp();
CString GetLogFileName(LPCTSTR szFolder, LPCTSTR szName);
CString TrimForPath(LPCTSTR szPath);
BOOL OpenLogFile(CFile& file, LPCTSTR szFolder, LPCTSTR szName, CString& szLogFileName = CString());
void CloseLogFile(CFile& file);
void WriteLogMsg(CFile& file, LPCTSTR szMsg);
void SetAccessibleName(CWnd& wnd, LPCTSTR szHint);
// set accessible name of 'nCtrlID' to "<label> <suffix>" using the dialog's (translated) label texts, e.g. "Voice TX max KBytes/sec"
void SetAccessibleLabelSuffix(CWnd& dlg, UINT nCtrlID, UINT nLabelID, UINT nSuffixID);
BOOL CopyTextToClipboard(CWnd* pWnd, const CString& szText);
// e.g. "Windows 11 Version 24H2"
CString GetOSName();
// convert server date/time "yyyy/MM/dd hh:mm" to user's locale format

// Like TT_GetDefaultSoundDevices() but favours the Windows default communication device if 'bCommunication'
BOOL GetDefaultSoundDevices(BOOL bCommunication, INT32* pnInputDeviceID, INT32* pnOutputDeviceID);
int GetSoundInputDevice(teamtalk::ClientXML& xmlSettings, SoundDevice* pSoundDev = NULL);
int GetSoundOutputDevice(teamtalk::ClientXML& xmlSettings, SoundDevice* pSoundDev = NULL);
BOOL GetSoundDevice(int nSoundDeviceID, const CString& szDeviceID, BOOL bInput, SoundDevice& dev);
int GetSoundDuplexSampleRate(const SoundDevice& indev, const SoundDevice& outdev);
BOOL IsSoundDeviceEchoCapable(const SoundDevice& indev, const SoundDevice& outdev);
BOOL InitSoundSystem(teamtalk::ClientXML& xmlSettings, SoundDevice& indev, SoundDevice& outdev);

void AddTextToSpeechMessage(const CString& szMsg);
// Windows notification (balloon/toast) from a notification area icon
void ShowToastNotification(const CString& szMsg);
void RemoveToastNotificationIcon();

// "Sort By" context menu for lists. 'columns' are pairs of
// string-ID of menu text and column key (max 5)
typedef std::vector< std::pair<int, std::string> > sortcolumns_t;
// fill 'sortMenu' with sort items (command IDs ID_SORT_ITEM1...)
void BuildSortMenu(CMenu& sortMenu, const sortcolumns_t& columns, const std::string& szColumn, bool bAscending);
// returns true if 'nCmd' was a sort command. Selecting the current column toggles sort order
bool HandleSortCommand(UINT nCmd, const sortcolumns_t& columns, std::string& szColumn, bool& bAscending);
// show popup menu containing only "Sort By" submenu. Returns true if sorting changed
bool ShowSortContextMenu(CWnd* pWnd, CPoint point, const sortcolumns_t& columns, std::string& szColumn, bool& bAscending);
// Save/restore position (and size if resizable) of a dialog, if enabled in settings
void RestoreDialogPlacement(CWnd* pWnd, const char* szName);
// save/restore the order of list view columns (reordered by dragging the header)
void RestoreListColumnOrder(CListCtrl& list, const char* szName);
void SaveListColumnOrder(CListCtrl& list, const char* szName);
void SaveDialogPlacement(CWnd* pWnd, const char* szName);
// If 'pMsg' is a printable WM_CHAR sent to 'hHistory' then move focus to
// 'wndMessage' and type the character there. Returns TRUE if handled.
BOOL RedirectPrintableChar(const MSG* pMsg, HWND hHistory, CWnd& wndMessage);
// Convert date/time from server ("yyyy/MM/dd hh:mm") to user's locale.
// Returns input unchanged if it cannot be parsed.
CString FormatServerDateTime(LPCTSTR szDateTime);
// "Show file sizes and dates in local format" option (Q119/Q174)
BOOL IsLocalFormatEnabled();

// Application (menu) shortcuts (Q009): command ID -> accelerators
typedef std::map<UINT, std::vector<ACCEL>> accelmap_t;
// load accelerator table resource into a map
accelmap_t LoadAccelMap(UINT nResourceID);
// apply user overrides from settings on top of 'defaults'
accelmap_t ApplyMenuShortcuts(const accelmap_t& defaults, const teamtalk::MenuShortcuts& overrides);
// get the user overrides which differ from 'defaults'
teamtalk::MenuShortcuts GetMenuShortcutOverrides(const accelmap_t& defaults, const accelmap_t& current);
HACCEL CreateAccelTable(const accelmap_t& accels);
// e.g. "Ctrl+Shift+F7"
CString GetAccelString(const ACCEL& accel);
CString GetAccelString(const std::vector<ACCEL>& accels);
BOOL IsSameAccel(const ACCEL& a, const ACCEL& b);
// update text after tab in menu items for the commands in 'accels'
void UpdateMenuShortcutText(CMenu& menu, const accelmap_t& accels);
// Size in bytes as bytes, KB, MB or GB in user's locale (StrFormatByteSize)
CString FormatByteSize(INT64 nBytes);
// Subclass a Win32 ListBox or ListView so NVDA does not announce the focused item twice
// on WM_SETFOCUS (accFocus CHILDID_SELF workaround), and optionally add 1-second
// incremental letter navigation for ListBox controls.
void InstallFocusSafeList(HWND hwnd, BOOL bLetterNav = FALSE);
#endif
