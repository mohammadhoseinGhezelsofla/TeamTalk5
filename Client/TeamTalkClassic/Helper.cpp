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
#include <Mmsystem.h>
#include <queue>
#include <algorithm>
#include <WinInet.h>

extern TTInstance* ttInst;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

using namespace std;
using namespace teamtalk;

BOOL ConvertFont( const MyFont font, LOGFONT& destination)
{
    if( font.szFaceName.IsEmpty() || font.nSize <= 0)
        return FALSE;

    memset(&destination, 0, sizeof(LOGFONT));
    _tcscpy(destination.lfFaceName, font.szFaceName);
    destination.lfItalic = font.bItalic;
    destination.lfUnderline = font.bUnderline;
    if( font.bBold )
        destination.lfWeight = destination.lfWeight | FW_BOLD;

    HDC hdc = ::GetDC(NULL);
    POINT pt;
    pt.y = MulDiv(::GetDeviceCaps(hdc, LOGPIXELSY), font.nSize, 72);
    ::DPtoLP(hdc, &pt, 1);
    destination.lfHeight = -pt.y;
    ::ReleaseDC(NULL, hdc);
    return TRUE;
}

BOOL FileExists(LPCTSTR szFileName)
{
    FILE* pFile = _tfopen(szFileName, _T("r"));
    if(pFile == NULL)
        return FALSE;
    else
    {
        fclose(pFile);
        return TRUE;
    }
}

CString GetExecutableFolder()
{
    // get folder of executing file
    CString path;
    GetModuleFileName(NULL, path.GetBufferSetLength(MAX_PATH), MAX_PATH);
    return path.Left(path.ReverseFind('\\')+1);
}

BOOL DirectoryExists(LPCTSTR szPath)
{
    DWORD dwAttrib = GetFileAttributes(szPath);

    return (dwAttrib != INVALID_FILE_ATTRIBUTES &&
        (dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
}

BOOL VersionSameOrLater(const CString& szCheck, const CString& szAgainst)
{
    if(szCheck == szAgainst) return true;

    int i = 0;
    CStringList chk_tokens;
    CString szToken = szCheck.Tokenize(_T("."), i);
    while(!szToken.IsEmpty())
    {
        chk_tokens.AddTail(szToken);
        szToken = szCheck.Tokenize(_T("."), i);
    }

    i = 0;
    CStringList against_tokens;
    szToken = szAgainst.Tokenize(_T("."), i);
    while(!szToken.IsEmpty())
    {
        against_tokens.AddTail(szToken);
        szToken = szAgainst.Tokenize(_T("."), i);
    }

    vector<int> vec_chk, vec_against;
    for(POSITION pos = chk_tokens.GetHeadPosition();pos != NULL;)
        vec_chk.push_back(_ttoi(chk_tokens.GetNext(pos)));
    for(POSITION pos = against_tokens.GetHeadPosition();pos != NULL;)
        vec_against.push_back(_ttoi(against_tokens.GetNext(pos)));

    size_t less = vec_chk.size() < vec_against.size()?vec_chk.size():vec_against.size();
    
    for(size_t i=0;i<less;i++)
        if(vec_chk[i] < vec_against[i])
            return false;
        else if(vec_chk[i] > vec_against[i])
            return true;

    return true;
}

#if defined(UNICODE) || defined(_UNICODE)
CString STR_UTF8(LPCSTR str, int max_str_len/* = TT_STRLEN*/)
{
    ASSERT(str);
    wstring buff;
    buff.resize(max_str_len);
    if(buff.size())
    {
        int ret = MultiByteToWideChar(CP_UTF8, 0, str, -1, &buff[0], TT_STRLEN);
        //int ret = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, str, -1, buff, TT_STRLEN);
        //if(ret == 0 && GetLastError() == ERROR_NO_UNICODE_TRANSLATION)
        //    mbstowcs(buff, str, TT_STRLEN); 
    }
    return buff.c_str();
}

CString STR_UTF8(const std::string& str) { return STR_UTF8(str.c_str()); }

std::string STR_UTF8(LPCWSTR str, int max_str_len/* = TT_STRLEN*/)
{
    ASSERT(str);
    string buff;
    buff.resize(max_str_len);
    if(buff.size())
    {
        int ret = WideCharToMultiByte(CP_UTF8, 0, str, -1, &buff[0], int(buff.size()-1), NULL, NULL);
        ASSERT(ret>0);
    }
    return buff.c_str();
}

std::string STR_LOCAL(LPCWSTR str, int max_str_len/* = TT_STRLEN*/)
{
    ASSERT(str);
    string buff;
    buff.resize(max_str_len);
    if(buff.size())
        wcstombs(&buff[0], str, buff.size()-1);
    return buff.c_str();
}

void COPYSTR(LPWSTR lpTarget, LPCSTR lpSource, int nLength)
{
    ASSERT(lpTarget);
    ASSERT(lpSource);
    wcsncpy(lpTarget, STR_UTF8(lpSource).GetBuffer(), nLength);
}

void COPYSTR(LPSTR lpTarget, LPCWSTR lpSource, int nLength)
{
    ASSERT(lpTarget);
    ASSERT(lpSource);
    strncpy(lpTarget, STR_UTF8(lpSource).c_str(), nLength);
}

#endif

static int CALLBACK BrowseCallbackProc(HWND hwnd,UINT uMsg, LPARAM lParam, LPARAM lpData)
{
	// If the BFFM_INITIALIZED message is received
	// set the path to the start path.
	switch (uMsg)
	{
		case BFFM_INITIALIZED:
		{
			if (NULL != lpData)
			{
				SendMessage(hwnd, BFFM_SETSELECTION, TRUE, lpData);
			}
		}
	}

	return 0; // The function should always return 0.
}

// HWND is the parent window.
// szCurrent is an optional start folder. Can be NULL.
// szPath receives the selected path on success. Must be MAX_PATH characters in length.
BOOL BrowseForFolder(HWND hwnd, LPCTSTR szCurrent, LPTSTR szPath)
{
	BROWSEINFO   bi = { 0 };
	LPITEMIDLIST pidl;
	TCHAR        szDisplay[MAX_PATH];
	BOOL         retval;

	//CoInitialize(NULL);

	bi.hwndOwner      = hwnd;
	bi.pszDisplayName = szDisplay;
	bi.lpszTitle      = TEXT("Please choose a folder.");
	bi.ulFlags        = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
	bi.lpfn           = BrowseCallbackProc;
	bi.lParam         = (LPARAM) szCurrent;

	pidl = SHBrowseForFolder(&bi);

	if (NULL != pidl)
	{
		retval = SHGetPathFromIDList(pidl, szPath);
		CoTaskMemFree(pidl);
	}
	else
	{
		retval = FALSE;
	}

	if (!retval)
	{
		szPath[0] = TEXT('\0');
	}

	//CoUninitialize();
	return retval;
}

void SetWindowNumber(CWnd& wnd, int nNumber)
{
    CString s;
    s.Format(_T("%d"), nNumber);
    wnd.SetWindowText(s);
}

int GetWindowNumber(CWnd& wnd)
{
    CString s;
    wnd.GetWindowText(s);
    return _ttoi(s);
}

void AddString(CComboBox& wnd, LPCTSTR szText, DWORD_PTR nItemData)
{
    int nIndex = wnd.AddString(szText);
    wnd.SetItemData(nIndex, nItemData);
}

DWORD_PTR GetItemData(CComboBox& wnd, DWORD_PTR dwDefault)
{
    int nCur = wnd.GetCurSel();
    if(nCur != CB_ERR)
        return wnd.GetItemData(nCur);
    return dwDefault;
}

void SetCurSelItemData(CComboBox& wnd, DWORD_PTR nItemData)
{
    int nItems = wnd.GetCount();
    for(int i=0;i<nItems;i++)
    {
        if(wnd.GetItemData(i) == nItemData)
        {
            wnd.SetCurSel(i);
            return;
        }
    }
}

DWORD_PTR GetItemData(CListBox& wnd, DWORD_PTR dwDefault)
{
    int nCur = wnd.GetCurSel();
    if(nCur != LB_ERR)
        return wnd.GetItemData(nCur);
    return dwDefault;
}

HTREEITEM GetItemDataItem(CTreeCtrl& wnd, DWORD_PTR dwItemData)
{
    HTREEITEM hItem = wnd.GetRootItem();
    HTREEITEM hResult = 0;
    std::queue<HTREEITEM> items;

    items.push(hItem);

    while(items.size() && hResult == 0)
    {
        hItem = items.front();
        items.pop();

        if(dwItemData == wnd.GetItemData(hItem))
        {
            hResult = hItem;
            break;
        }
        else if(wnd.ItemHasChildren(hItem))
            items.push(wnd.GetChildItem(hItem));
        else if(wnd.GetNextSiblingItem(hItem))
            items.push(wnd.GetNextSiblingItem(hItem));
    }
    return hResult;
}

void PlayWaveFile(LPCTSTR szFilePath, BOOL bAsync)
{
    ::PlaySound(szFilePath, NULL, SND_FILENAME | (bAsync ? SND_ASYNC : SND_SYNC));
    TRACE(_T("PLAY %s\n"), szFilePath);
}

int nTextLimit = TT_STRLEN;
int nUserDisplayMode = USERDISPLAY_NICKNAME;

CString LimitText(const CString& szName)
{
    if(szName.GetLength() <= nTextLimit)
        return szName;
    return szName.Left(nTextLimit) + _T("...");
}

CString StripAmpersand(const CString& szText)
{
    CString szResult = szText;
    szResult.Replace(_T("&"), _T(""));
    return szResult;
}

CString ExtractMenuText(int nID, CString szText)
{
    TRANSLATE_ITEM(nID, szText);
    szText.Replace(_T("&"), _T(""));
    int i = szText.ReverseFind('\t');
    if(i >= 0)
        szText = szText.Left(i);
    return szText;
}

CString LoadText(int nID, CString szInitial)
{
    szInitial.LoadString(nID);
    TRANSLATE_ITEM(nID, szInitial);
    return szInitial;
}

void RemoveString(CStringList& strList, const CString& szStr)
{
    POSITION pos;
    while((pos = strList.Find(szStr)) != NULL)
        strList.RemoveAt(pos);
}

CString GetLogTimeStamp()
{
    CTime tm = CTime::GetCurrentTime();
    CString szTime;
    szTime.Format(_T("%.4d%.2d%.2d-%.2d%.2d%.2d"), tm.GetYear(), tm.GetMonth(),
                  tm.GetDay(), tm.GetHour(), tm.GetMinute(), tm.GetSecond());
    return szTime;
}

CString GetLogFileName(LPCTSTR szFolder, LPCTSTR szName)
{
    CString szPath = szFolder;
    szPath.Format(_T("%s\\%s - %s"), szFolder, GetLogTimeStamp(),
                  TrimForPath(szName).GetBuffer());
    return szPath;
}

CString TrimForPath(LPCTSTR szPath)
{
    CString szTmp = szPath;
    szTmp.Trim(_T("\\/:?\"<>|"));
    return szTmp;
}

BOOL OpenLogFile(CFile& file, LPCTSTR szFolder, LPCTSTR szName, CString& szLogFileName)
{
    CloseLogFile(file);

    CString szFileName = GetLogFileName(szFolder, szName);
    szLogFileName = szFileName;
    return file.Open(szFileName,
                     CFile::modeCreate|CFile::modeWrite|CFile::modeNoTruncate);
}

void CloseLogFile(CFile& file)
{
    if(file.m_hFile != CFile::hFileNull)
    {
        CString szFileName = file.GetFilePath();
        ULONGLONG uSize = file.GetLength();
        file.Close();
        if(uSize == 0)
            CFile::Remove(szFileName);
    }
}

void WriteLogMsg(CFile& file, LPCTSTR szMsg)
{
    if(file.m_hFile == CFile::hFileNull)
        return;

    std::string utf8 = STR_UTF8(szMsg);
    file.Write(utf8.c_str(), (UINT)utf8.size());
}

void UpdateAllowTransmitMenuItem(int nUserID, const Channel& chan, 
                                 StreamTypes uStreamType, CCmdUI *pCmdUI)
{
    BOOL b = FALSE;
    
    transmitusers_t users;
    b = (GetTransmitUsers(chan, users)[nUserID] & uStreamType);

    if (chan.uChannelType & CHANNEL_CLASSROOM)
    {
        pCmdUI->Enable(CanToggleTransmitUsers(chan.nChannelID));
        pCmdUI->SetCheck(b);
    }
    else
    {
        pCmdUI->Enable(CanToggleTransmitUsers(chan.nChannelID) && nUserID != TT_CLASSROOM_FREEFORALL);
        pCmdUI->SetCheck(!b && nUserID != TT_CLASSROOM_FREEFORALL);
    }
}

CString GetDisplayName(const User& user)
{
    CString szUsername = LimitText(user.szUsername);
    if (nUserDisplayMode == USERDISPLAY_USERNAME)
        return szUsername;

    CString szNickname = LimitText(user.szNickname);
    if (szNickname.IsEmpty())
    {
        szNickname.Format(_T("%s - #%d"), LoadText(IDS_DEFAULTNICKNAME, DEFAULT_NICKNAME), user.nUserID);
    }
    if (nUserDisplayMode == USERDISPLAY_NICKNAME_USERNAME && !szUsername.IsEmpty())
    {
        CString szBoth;
        szBoth.Format(_T("%s (%s)"), szNickname.GetString(), szUsername.GetString());
        return LimitText(szBoth);
    }
    return LimitText(szNickname);
}

BOOL EndsWith(const CString& szText, LPCTSTR szEnd, BOOL bCaseSensitive)
{
    return bCaseSensitive? szText.Right(int(_tcslen(szEnd))) == szEnd : szText.Right(int(_tcslen(szEnd))).CompareNoCase(szEnd) == 0;
}

BOOL StartsWith(const CString& szText, LPCTSTR szStart, BOOL bCaseSensitive)
{
    return bCaseSensitive ? szText.Left(int(_tcslen(szStart))) == szStart : szText.Left(int(_tcslen(szStart))).CompareNoCase(szStart) == 0;
}

BOOL IsWebLogin(const CString& szUsername)
{
    return szUsername == WEBLOGIN_BEARWARE_USERNAME || EndsWith(szUsername, _T(WEBLOGIN_BEARWARE_USERNAMEPOSTFIX));
}

CString URLEncode(const CString& szText)
{
    TCHAR szEncodedText[INTERNET_MAX_URL_LENGTH] = _T("");
    DWORD dwNewLen = INTERNET_MAX_URL_LENGTH;
    UrlEscape(szText, szEncodedText, &dwNewLen, URL_ESCAPE_PERCENT | URL_ESCAPE_AS_UTF8);
    return szEncodedText;
}

CString URLDecode(const CString& szUrlText)
{
    TCHAR szDecodedText[INTERNET_MAX_URL_LENGTH] = _T("");
    _tcsncpy(szDecodedText, szUrlText, INTERNET_MAX_URL_LENGTH);
    DWORD dwNewLen = INTERNET_MAX_URL_LENGTH;
    HRESULT hr = UrlUnescape(szDecodedText, szDecodedText, &dwNewLen, URL_UNESCAPE_INPLACE);
    return szDecodedText;
}

// The horror... initguid.h must be included before oleacc.h but oleacc.h is included
// by afxwin.h which has to be the first include file in a MFC project...
#undef INITGUID
#include <InitGuid.h>
DEFINE_GUID(CLSID_AccPropServices,   0xb5f8350b, 0x0548, 0x48b1, 0xa6, 0xee, 0x88, 0xbd, 0x00, 0xb4, 0xa5, 0xe7);
DEFINE_GUID( PROPID_ACC_NAME             , 0x608d3df8, 0x8128, 0x4aa7, 0xa4, 0x28, 0xf5, 0x5e, 0x49, 0x26, 0x72, 0x91);

void SetAccessibleName(CWnd& wnd, LPCTSTR szHint)
{
    // COM is assumed to be initialized...
    IAccPropServices* pAccPropServices = NULL;
    HRESULT hr = CoCreateInstance(CLSID_AccPropServices,
        NULL, CLSCTX_SERVER, IID_IAccPropServices, 
        (void**)&pAccPropServices);

    if (SUCCEEDED(hr))
    {
        hr = pAccPropServices->SetHwndPropStr(wnd, OBJID_CLIENT, CHILDID_SELF, PROPID_ACC_NAME, szHint);
        pAccPropServices->Release();
    }
}

extern teamtalk::ClientXML* g_pClientXML;

void RestoreListColumnOrder(CListCtrl& list, const char* szName)
{
    list.SetExtendedStyle(list.GetExtendedStyle() | LVS_EX_HEADERDRAGDROP);
    if (!g_pClientXML)
        return;
    std::vector<int> order = g_pClientXML->GetListColumnOrder(szName);
    int nColumns = list.GetHeaderCtrl() ? list.GetHeaderCtrl()->GetItemCount() : 0;
    if (int(order.size()) != nColumns)
        return;
    // must be a permutation of the columns
    std::vector<int> sorted = order;
    std::sort(sorted.begin(), sorted.end());
    for (int i = 0; i < nColumns; ++i)
    {
        if (sorted[i] != i)
            return;
    }
    list.SetColumnOrderArray(nColumns, order.data());
}

void SaveListColumnOrder(CListCtrl& list, const char* szName)
{
    if (!g_pClientXML || !list.GetHeaderCtrl())
        return;
    int nColumns = list.GetHeaderCtrl()->GetItemCount();
    std::vector<int> order(nColumns);
    if (nColumns && list.GetColumnOrderArray(order.data(), nColumns))
        g_pClientXML->SetListColumnOrder(szName, order);
}

void SetAccessibleLabelSuffix(CWnd& dlg, UINT nCtrlID, UINT nLabelID, UINT nSuffixID)
{
    CWnd* pCtrl = dlg.GetDlgItem(nCtrlID);
    if (!pCtrl)
        return;
    CString szLabel, szSuffix;
    dlg.GetDlgItemText(nLabelID, szLabel);
    dlg.GetDlgItemText(nSuffixID, szSuffix);
    szLabel = StripAmpersand(szLabel);
    szLabel.Trim();
    szSuffix.Trim();
    SetAccessibleName(*pCtrl, szLabel + _T(" ") + szSuffix);
}

BOOL GetDefaultSoundDevices(BOOL bCommunication, INT32* pnInputDeviceID, INT32* pnOutputDeviceID)
{
    BOOL bSuccess = TT_GetDefaultSoundDevices(pnInputDeviceID, pnOutputDeviceID);
    if (!bCommunication)
        return bSuccess;

    int count = 0;
    TT_GetSoundDevices(NULL, &count);
    std::vector<SoundDevice> devices(count);
    if (count)
        TT_GetSoundDevices(&devices[0], &count);
    devices.resize(count);

    bool bInputFound = false, bOutputFound = false;
    for (const auto& dev : devices)
    {
        if ((dev.uSoundDeviceFeatures & SOUNDDEVICEFEATURE_DEFAULTCOMDEVICE) == 0)
            continue;
        if (pnInputDeviceID && !bInputFound && dev.nMaxInputChannels > 0)
        {
            *pnInputDeviceID = dev.nDeviceID;
            bInputFound = true;
        }
        if (pnOutputDeviceID && !bOutputFound && dev.nMaxOutputChannels > 0)
        {
            *pnOutputDeviceID = dev.nDeviceID;
            bOutputFound = true;
        }
    }
    return bSuccess || bInputFound || bOutputFound;
}

BOOL CopyTextToClipboard(CWnd* pWnd, const CString& szText)
{
    if (!pWnd->OpenClipboard())
        return FALSE;
    EmptyClipboard();
    BOOL bSuccess = FALSE;
    HGLOBAL hglbCopy = GlobalAlloc(GMEM_MOVEABLE, (szText.GetLength() + 1) * sizeof(TCHAR));
    if (hglbCopy)
    {
        LPVOID szStr = GlobalLock(hglbCopy);
        memcpy(szStr, LPCTSTR(szText), (szText.GetLength() + 1) * sizeof(TCHAR));
        GlobalUnlock(hglbCopy);
#if defined(UNICODE) || defined(_UNICODE)
        bSuccess = SetClipboardData(CF_UNICODETEXT, hglbCopy) != NULL;
#else
        bSuccess = SetClipboardData(CF_TEXT, hglbCopy) != NULL;
#endif
        if (!bSuccess)
            GlobalFree(hglbCopy);
    }
    CloseClipboard();
    return bSuccess;
}

CString GetOSName()
{
    // GetVersionEx() lies without a manifest so use RtlGetVersion()
    typedef LONG (WINAPI* RtlGetVersion_t)(OSVERSIONINFOW*);
    OSVERSIONINFOW osvi = {};
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    HMODULE hNtDll = ::GetModuleHandle(_T("ntdll.dll"));
    RtlGetVersion_t pRtlGetVersion = hNtDll ? (RtlGetVersion_t)::GetProcAddress(hNtDll, "RtlGetVersion") : NULL;
    if (!pRtlGetVersion || pRtlGetVersion(&osvi) != 0)
        return _T("Windows");

    CString szOS;
    if (osvi.dwMajorVersion == 10 && osvi.dwBuildNumber >= 22000)
        szOS = _T("Windows 11");
    else if (osvi.dwMajorVersion == 10)
        szOS = _T("Windows 10");
    else if (osvi.dwMajorVersion == 6 && osvi.dwMinorVersion == 3)
        szOS = _T("Windows 8.1");
    else if (osvi.dwMajorVersion == 6 && osvi.dwMinorVersion == 2)
        szOS = _T("Windows 8");
    else if (osvi.dwMajorVersion == 6 && osvi.dwMinorVersion == 1)
        szOS = _T("Windows 7");
    else
        szOS.Format(_T("Windows %u.%u"), osvi.dwMajorVersion, osvi.dwMinorVersion);

    // Windows 10+ release, e.g. "24H2"
    TCHAR szDisplayVersion[64] = _T("");
    DWORD dwSize = sizeof(szDisplayVersion);
    if (osvi.dwMajorVersion >= 10 &&
        ::RegGetValue(HKEY_LOCAL_MACHINE, _T("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"),
                      _T("DisplayVersion"), RRF_RT_REG_SZ, NULL, szDisplayVersion, &dwSize) == ERROR_SUCCESS &&
        _tcslen(szDisplayVersion))
    {
        szOS.AppendFormat(_T(" Version %s"), szDisplayVersion);
    }
    return szOS;
}

int GetSoundInputDevice(teamtalk::ClientXML& xmlSettings, SoundDevice* pSoundDev/* = NULL*/)
{
    int nInputDevice = xmlSettings.GetSoundInputDevice(-1);
    if(nInputDevice == -1)
        GetDefaultSoundDevices(xmlSettings.GetDefaultCommunicationDevice(), &nInputDevice, NULL);
    CString szInputDevice = STR_UTF8(xmlSettings.GetSoundInputDevice());
    SoundDevice dev;
    if(!pSoundDev)
        pSoundDev = &dev;
    if(GetSoundDevice(nInputDevice, szInputDevice, TRUE, *pSoundDev))
        return pSoundDev->nDeviceID;
    return nInputDevice;
}

int GetSoundOutputDevice(teamtalk::ClientXML& xmlSettings, SoundDevice* pSoundDev/* = NULL*/)
{
    int nOutputDevice = xmlSettings.GetSoundOutputDevice(-1);
    if(nOutputDevice == -1)
        GetDefaultSoundDevices(xmlSettings.GetDefaultCommunicationDevice(), NULL, &nOutputDevice);
    CString szOutputDevice = STR_UTF8(xmlSettings.GetSoundOutputDevice());
    SoundDevice dev;
    if(!pSoundDev)
        pSoundDev = &dev;
    if(GetSoundDevice(nOutputDevice, szOutputDevice, FALSE, *pSoundDev))
        return pSoundDev->nDeviceID;
    return nOutputDevice;
}

BOOL GetSoundDevice(int nSoundDeviceID, const CString& szDeviceID, BOOL bInput, SoundDevice& dev)
{
    int count = 25;
    std::vector<SoundDevice> devices(count);
    TT_GetSoundDevices(&devices[0], &count);
    if (count == 25)
    {
        TT_GetSoundDevices(NULL, &count);
        devices.resize(count);
        TT_GetSoundDevices(&devices[0], &count);
    }
    devices.resize(count);
    size_t i;
    for (i = 0; i < devices.size() && szDeviceID.GetLength(); i++)
    {
        if (devices[i].szDeviceID == szDeviceID &&
            ((bInput && devices[i].nMaxInputChannels > 0) || (!bInput && devices[i].nMaxOutputChannels > 0)))
        {
            dev = devices[i];
            return true;
        }
    }
    for (i = 0; i < devices.size(); i++)
    {
        if (devices[i].nDeviceID == nSoundDeviceID)
        {
            dev = devices[i];
            return true;
        }
    }
    return false;
}

int GetSoundDuplexSampleRate(const SoundDevice& indev, const SoundDevice& outdev)
{
    if ((indev.uSoundDeviceFeatures & SOUNDDEVICEFEATURE_DUPLEXMODE) == SOUNDDEVICEFEATURE_NONE)
        return 0;

    auto isend = indev.inputSampleRates + sizeof(indev.inputSampleRates);
    auto isr = std::find_if(indev.inputSampleRates, isend,
        [outdev](int sr)
        {
            return sr == outdev.nDefaultSampleRate && 
                   (outdev.uSoundDeviceFeatures & SOUNDDEVICEFEATURE_DUPLEXMODE) == SOUNDDEVICEFEATURE_DUPLEXMODE;
        });

    return isr != isend ? outdev.nDefaultSampleRate : 0;
}

BOOL IsSoundDeviceEchoCapable(const SoundDevice& indev, const SoundDevice& outdev)
{
    return GetSoundDuplexSampleRate(indev, outdev) > 0 || (indev.uSoundDeviceFeatures & SOUNDDEVICEFEATURE_AEC);
}

BOOL InitSoundSystem(teamtalk::ClientXML& xmlSettings, SoundDevice& indev, SoundDevice& outdev)
{
    TT_CloseSoundInputDevice(ttInst);
    TT_CloseSoundOutputDevice(ttInst);
    TT_CloseSoundDuplexDevices(ttInst);

    //Restart sound system so we have the latest sound devices
    TT_RestartSoundSystem();

    int nInputDevice = GetSoundInputDevice(xmlSettings, &indev);
    int nOutputDevice = GetSoundOutputDevice(xmlSettings, &outdev);

    BOOL bEchoCancel = xmlSettings.GetEchoCancel(DEFAULT_ECHO_ENABLE);
    int nEchoAlgo = xmlSettings.GetEchoCancelAlgorithm();
    BOOL bDuplex = GetSoundDuplexSampleRate(indev, outdev) > 0;

    SoundDeviceEffects effects = {};

    if (bEchoCancel && (indev.uSoundDeviceFeatures & SOUNDDEVICEFEATURE_AEC) &&
        (nEchoAlgo == ECHOCANCEL_HARDWARE || !bDuplex))
    {
        effects.bEnableEchoCancellation = TRUE;
    }
    TT_SetSoundDeviceEffects(ttInst, &effects);

    BOOL bSuccess = FALSE;

    if (bDuplex || (effects.bEnableEchoCancellation && (indev.nSoundSystem == SOUNDSYSTEM_WASAPI)))
    {
        bSuccess = TT_InitSoundDuplexDevices(ttInst, nInputDevice, nOutputDevice);
    }
    else
    {
        bSuccess = TT_InitSoundInputDevice(ttInst, nInputDevice) &&
            TT_InitSoundOutputDevice(ttInst, nOutputDevice);
    }

    if (!bSuccess)
    {
        TT_CloseSoundInputDevice(ttInst);
        TT_CloseSoundOutputDevice(ttInst);
        TT_CloseSoundDuplexDevices(ttInst);

        indev = {};
        outdev = {};

        if (GetDefaultSoundDevices(xmlSettings.GetDefaultCommunicationDevice(), &nInputDevice, &nOutputDevice))
        {
            if (TT_InitSoundInputDevice(ttInst, nInputDevice))
                GetSoundDevice(nInputDevice, _T(""), TRUE, indev);

            if (TT_InitSoundOutputDevice(ttInst, nOutputDevice))
                GetSoundDevice(nOutputDevice, _T(""), FALSE, outdev);
        }
    }
    return bSuccess;
}

extern BOOL g_bSpeech;
extern teamtalk::ClientXML* g_pClientXML;

void RestoreDialogPlacement(CWnd* pWnd, const char* szName)
{
    if (!g_pClientXML || !g_pClientXML->GetRestoreDialogPlacement())
        return;

    int x, y, cx, cy;
    if (!g_pClientXML->GetDialogPlacement(szName, x, y, cx, cy))
        return;

    // don't place dialog outside the visible screen area
    CRect rect(x, y, x + cx, y + cy);
    if (!::MonitorFromRect(&rect, MONITOR_DEFAULTTONULL))
        return;

    UINT uFlags = SWP_NOZORDER | SWP_NOACTIVATE;
    if ((pWnd->GetStyle() & WS_THICKFRAME) == 0)
        uFlags |= SWP_NOSIZE;
    pWnd->SetWindowPos(NULL, x, y, cx, cy, uFlags);
}

void SaveDialogPlacement(CWnd* pWnd, const char* szName)
{
    if (!g_pClientXML || !g_pClientXML->GetRestoreDialogPlacement())
        return;

    if (pWnd->IsIconic() || pWnd->IsZoomed())
        return;

    CRect rect;
    pWnd->GetWindowRect(&rect);
    g_pClientXML->SetDialogPlacement(szName, rect.left, rect.top, rect.Width(), rect.Height());
}

BOOL IsLocalFormatEnabled()
{
    extern teamtalk::ClientXML* g_pClientXML;
    return !g_pClientXML || g_pClientXML->GetLocalFormat();
}

CString FormatServerDateTime(LPCTSTR szDateTime)
{
    if (!IsLocalFormatEnabled())
        return szDateTime;
    int nYear = 0, nMonth = 0, nDay = 0, nHour = 0, nMinute = 0, nSecond = 0;
    if (_stscanf_s(szDateTime, _T("%d/%d/%d %d:%d:%d"), &nYear, &nMonth, &nDay, &nHour, &nMinute, &nSecond) < 5)
        return szDateTime;

    SYSTEMTIME st = {};
    st.wYear = WORD(nYear);
    st.wMonth = WORD(nMonth);
    st.wDay = WORD(nDay);
    st.wHour = WORD(nHour);
    st.wMinute = WORD(nMinute);
    st.wSecond = WORD(nSecond);

    TCHAR szDate[128] = {}, szTime[128] = {};
    if (!::GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, &st, NULL, szDate, _countof(szDate), NULL) ||
        !::GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &st, NULL, szTime, _countof(szTime)))
        return szDateTime;

    return CString(szDate) + _T(" ") + szTime;
}

CString FormatByteSize(INT64 nBytes)
{
    TCHAR szSize[64] = {};
    if (!::StrFormatByteSize(nBytes, szSize, _countof(szSize)))
        _stprintf_s(szSize, _T("%I64d"), nBytes);
    return szSize;
}

BOOL RedirectPrintableChar(const MSG* pMsg, HWND hHistory, CWnd& wndMessage)
{
    if (pMsg->message != WM_CHAR || pMsg->hwnd != hHistory || !wndMessage.GetSafeHwnd())
        return FALSE;

    // control characters (Ctrl+C, Tab, Enter, Escape, etc.) are left to the history field
    TCHAR c = TCHAR(pMsg->wParam);
    if (c < 0x20 || c == 0x7F)
        return FALSE;

    if (!wndMessage.IsWindowEnabled() || (wndMessage.GetStyle() & ES_READONLY))
        return FALSE;

    wndMessage.SetFocus();
    wndMessage.SendMessage(WM_CHAR, pMsg->wParam, pMsg->lParam);
    return TRUE;
}

void AddTextToSpeechMessage(const CString& szMsg)
{
#if defined(ENABLE_PRISM)
    extern PrismBackend* g_prismBackend;
    if (g_bSpeech && g_prismBackend && !szMsg.IsEmpty())
    {
        std::string utf8;
        int nLen = WideCharToMultiByte(CP_UTF8, 0, szMsg, szMsg.GetLength(), NULL, 0, NULL, NULL);
        if (nLen > 0)
        {
            utf8.resize(nLen);
            WideCharToMultiByte(CP_UTF8, 0, szMsg, szMsg.GetLength(), &utf8[0], nLen, NULL, NULL);
        }
        int nMode = g_pClientXML ? g_pClientXML->GetTTSOutputMode() : TTSOUTPUTMODE_SPEECHBRAILLE;
        bool bInterrupt = g_pClientXML ? g_pClientXML->GetTTSInterrupt() : false;
        switch (nMode)
        {
        case TTSOUTPUTMODE_SPEECH :
            prism_backend_speak(g_prismBackend, utf8.c_str(), bInterrupt);
            break;
        case TTSOUTPUTMODE_BRAILLE :
            prism_backend_braille(g_prismBackend, utf8.c_str());
            break;
        case TTSOUTPUTMODE_SPEECHBRAILLE :
        default :
            prism_backend_output(g_prismBackend, utf8.c_str(), bInterrupt);
            break;
        }
    }
#endif

    if (g_bSpeech && g_pClientXML && g_pClientXML->GetTTSToast())
        ShowToastNotification(szMsg);
}

#define TOAST_NOTIFYICON_ID 0x7454
static HWND g_hToastWnd = NULL;

void ShowToastNotification(const CString& szMsg)
{
    CWnd* pWnd = AfxGetMainWnd();
    if (!pWnd || !pWnd->GetSafeHwnd())
        return;

    NOTIFYICONDATA nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = pWnd->GetSafeHwnd();
    nid.uID = TOAST_NOTIFYICON_ID;
    if (!g_hToastWnd)
    {
        // notifications must belong to a notification area icon
        nid.uFlags = NIF_ICON | NIF_TIP;
        nid.hIcon = pWnd->GetIcon(FALSE);
        _tcsncpy_s(nid.szTip, APPNAME, _TRUNCATE);
        if (!Shell_NotifyIcon(NIM_ADD, &nid))
            return;
        g_hToastWnd = nid.hWnd;
    }

    nid.uFlags = NIF_INFO;
    _tcsncpy_s(nid.szInfoTitle, APPNAME, _TRUNCATE);
    _tcsncpy_s(nid.szInfo, szMsg, _TRUNCATE);
    nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND | NIIF_RESPECT_QUIET_TIME;
    Shell_NotifyIcon(NIM_MODIFY, &nid);
}

void RemoveToastNotificationIcon()
{
    if (!g_hToastWnd)
        return;
    NOTIFYICONDATA nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hToastWnd;
    nid.uID = TOAST_NOTIFYICON_ID;
    Shell_NotifyIcon(NIM_DELETE, &nid);
    g_hToastWnd = NULL;
}

void BuildSortMenu(CMenu& sortMenu, const sortcolumns_t& columns, const std::string& szColumn, bool bAscending)
{
    sortMenu.CreatePopupMenu();
    CString szOrder = bAscending ? LoadText(IDS_SORTASCENDING, _T("Ascending")) : LoadText(IDS_SORTDESCENDING, _T("Descending"));
    for (size_t i = 0; i < columns.size() && i <= ID_SORT_ITEM5 - ID_SORT_ITEM1; ++i)
    {
        CString szText;
        szText.Format(LoadText(IDS_SORTITEM, _T("%s (%s)")), LoadText(columns[i].first), szOrder);
        UINT uFlags = MF_STRING;
        if (columns[i].second == szColumn)
            uFlags |= MF_CHECKED;
        sortMenu.AppendMenu(uFlags, ID_SORT_ITEM1 + UINT(i), szText);
    }
}

bool HandleSortCommand(UINT nCmd, const sortcolumns_t& columns, std::string& szColumn, bool& bAscending)
{
    if (nCmd < ID_SORT_ITEM1 || nCmd > ID_SORT_ITEM5)
        return false;
    size_t i = nCmd - ID_SORT_ITEM1;
    if (i >= columns.size())
        return false;

    if (columns[i].second == szColumn)
        bAscending = !bAscending;
    else
    {
        szColumn = columns[i].second;
        bAscending = true;
    }
    return true;
}

bool ShowSortContextMenu(CWnd* pWnd, CPoint point, const sortcolumns_t& columns, std::string& szColumn, bool& bAscending)
{
    // activated by keyboard
    if (point.x == -1 && point.y == -1)
    {
        CRect rect;
        pWnd->GetWindowRect(&rect);
        point.x = rect.left + 15;
        point.y = rect.top + 8;
    }

    CMenu menu, sortMenu;
    menu.CreatePopupMenu();
    BuildSortMenu(sortMenu, columns, szColumn, bAscending);
    menu.AppendMenu(MF_POPUP, UINT_PTR(sortMenu.Detach()), LoadText(IDS_SORTBY, _T("Sort &By")));
    UINT uCmd = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON,
                                    point.x, point.y, pWnd);
    return HandleSortCommand(uCmd, columns, szColumn, bAscending);
}

#define ACCEL_MODIFIERS (FVIRTKEY | FSHIFT | FCONTROL | FALT)

accelmap_t LoadAccelMap(UINT nResourceID)
{
    accelmap_t accels;
    HACCEL hAccel = ::LoadAccelerators(AfxGetResourceHandle(), MAKEINTRESOURCE(nResourceID));
    if (!hAccel)
        return accels;
    int n = ::CopyAcceleratorTable(hAccel, NULL, 0);
    std::vector<ACCEL> table(n);
    if (n)
        ::CopyAcceleratorTable(hAccel, table.data(), n);
    for (auto& a : table)
        accels[a.cmd].push_back(a);
    return accels;
}

accelmap_t ApplyMenuShortcuts(const accelmap_t& defaults, const teamtalk::MenuShortcuts& overrides)
{
    accelmap_t accels = defaults;
    for (auto& o : overrides)
    {
        std::vector<ACCEL>& v = accels[UINT(o.first)];
        v.clear();
        for (auto& k : o.second)
        {
            ACCEL a = {};
            a.fVirt = BYTE((k.first & ACCEL_MODIFIERS) | FVIRTKEY | FNOINVERT);
            a.key = WORD(k.second);
            a.cmd = WORD(o.first);
            v.push_back(a);
        }
    }
    return accels;
}

static bool SameAccels(const std::vector<ACCEL>& a, const std::vector<ACCEL>& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (!IsSameAccel(a[i], b[i]))
            return false;
    }
    return true;
}

teamtalk::MenuShortcuts GetMenuShortcutOverrides(const accelmap_t& defaults, const accelmap_t& current)
{
    teamtalk::MenuShortcuts overrides;
    static const std::vector<ACCEL> empty;
    for (auto& c : current)
    {
        auto d = defaults.find(c.first);
        if (SameAccels(c.second, d != defaults.end() ? d->second : empty))
            continue;
        auto& o = overrides[int(c.first)];
        for (auto& a : c.second)
            o.push_back(std::make_pair(int(a.fVirt & ACCEL_MODIFIERS), int(a.key)));
    }
    return overrides;
}

HACCEL CreateAccelTable(const accelmap_t& accels)
{
    std::vector<ACCEL> table;
    for (auto& c : accels)
        table.insert(table.end(), c.second.begin(), c.second.end());
    if (table.empty())
        return NULL;
    return ::CreateAcceleratorTable(table.data(), int(table.size()));
}

BOOL IsSameAccel(const ACCEL& a, const ACCEL& b)
{
    return (a.fVirt & ACCEL_MODIFIERS) == (b.fVirt & ACCEL_MODIFIERS) && a.key == b.key;
}

CString GetAccelString(const ACCEL& accel)
{
    CString szText;
    if (accel.fVirt & FCONTROL)
        szText += _T("Ctrl+");
    if (accel.fVirt & FSHIFT)
        szText += _T("Shift+");
    if (accel.fVirt & FALT)
        szText += _T("Alt+");

    UINT vk = accel.key;
    CString szKey;
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z'))
        szKey = TCHAR(vk);
    else if (vk >= VK_F1 && vk <= VK_F24)
        szKey.Format(_T("F%u"), vk - VK_F1 + 1);
    else
    {
        LONG lParam = LONG(::MapVirtualKey(vk, MAPVK_VK_TO_VSC)) << 16;
        switch (vk)
        {
        case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END:
        case VK_PRIOR: case VK_NEXT: case VK_LEFT: case VK_RIGHT:
        case VK_UP: case VK_DOWN: case VK_DIVIDE: case VK_NUMLOCK:
            lParam |= (1 << 24); // extended key
            break;
        }
        TCHAR szName[64] = {};
        if (::GetKeyNameText(lParam, szName, 64) > 0)
            szKey = szName;
        else
            szKey.Format(_T("0x%02X"), vk);
    }
    return szText + szKey;
}

CString GetAccelString(const std::vector<ACCEL>& accels)
{
    CString szText;
    for (auto& a : accels)
    {
        if (szText.GetLength())
            szText += _T(", ");
        szText += GetAccelString(a);
    }
    return szText;
}

void UpdateMenuShortcutText(CMenu& menu, const accelmap_t& accels)
{
    int count = menu.GetMenuItemCount();
    for (int i = 0; i < count; ++i)
    {
        CMenu* pSubMenu = menu.GetSubMenu(i);
        if (pSubMenu)
        {
            UpdateMenuShortcutText(*pSubMenu, accels);
            continue;
        }
        UINT nID = menu.GetMenuItemID(i);
        auto ite = accels.find(nID);
        if (nID == 0 || ite == accels.end())
            continue;

        MENUITEMINFO mii = {};
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_FTYPE;
        if (!menu.GetMenuItemInfo(i, &mii, TRUE) || (mii.fType & (MFT_SEPARATOR | MFT_OWNERDRAW | MFT_BITMAP)))
            continue;

        CString szText, szNewText;
        menu.GetMenuString(i, szText, MF_BYPOSITION);
        int tab = szText.Find('\t');
        szNewText = tab >= 0 ? szText.Left(tab) : szText;
        if (ite->second.size())
            szNewText += _T("\t") + GetAccelString(ite->second[0]);
        if (szNewText == szText)
            continue;

        mii.fMask = MIIM_STRING;
        mii.dwTypeData = const_cast<LPTSTR>(LPCTSTR(szNewText));
        menu.SetMenuItemInfo(i, &mii, TRUE);
    }
}

#pragma comment(lib, "oleacc.lib")
#pragma comment(lib, "comctl32.lib")

namespace
{
    const UINT_PTR FOCUS_SAFE_SUBCLASS_ID = 0x54544653; // 'TTFS'
    const ULONGLONG FOCUS_SAFE_WINDOW_MS = 500;
    const ULONGLONG LETTER_NAV_TIMEOUT_MS = 1000;

    struct FocusSafeListState
    {
        ULONGLONG uFocusTick = 0;
        BOOL bRecentlyFocused = FALSE;
        BOOL bLetterNav = FALSE;
        CString szSearch;
        ULONGLONG uSearchAt = 0;

        BOOL IsInFocusWindow()
        {
            if (bRecentlyFocused && (GetTickCount64() - uFocusTick) > FOCUS_SAFE_WINDOW_MS)
                bRecentlyFocused = FALSE;
            return bRecentlyFocused;
        }
    };

    LRESULT CALLBACK FocusSafeListProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                       UINT_PTR uIdSubclass, DWORD_PTR dwRefData);

    class CFocusSafeAccessible : public IAccessible
    {
        LONG m_cRef;
        IAccessible* m_pInner;
        HWND m_hwnd;
    public:
        CFocusSafeAccessible(IAccessible* pInner, HWND hwnd)
            : m_cRef(1), m_pInner(pInner), m_hwnd(hwnd)
        {
            if (m_pInner)
                m_pInner->AddRef();
        }
        ~CFocusSafeAccessible()
        {
            if (m_pInner)
                m_pInner->Release();
        }

        // IUnknown
        STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override
        {
            if (!ppv) return E_POINTER;
            if (riid == IID_IUnknown || riid == IID_IDispatch || riid == IID_IAccessible)
            {
                *ppv = static_cast<IAccessible*>(this);
                AddRef();
                return S_OK;
            }
            return m_pInner ? m_pInner->QueryInterface(riid, ppv) : E_NOINTERFACE;
        }
        STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&m_cRef); }
        STDMETHODIMP_(ULONG) Release() override
        {
            ULONG r = InterlockedDecrement(&m_cRef);
            if (r == 0) delete this;
            return r;
        }

        // IDispatch
        STDMETHODIMP GetTypeInfoCount(UINT* pctinfo) override { return m_pInner->GetTypeInfoCount(pctinfo); }
        STDMETHODIMP GetTypeInfo(UINT iTInfo, LCID lcid, ITypeInfo** ppTInfo) override { return m_pInner->GetTypeInfo(iTInfo, lcid, ppTInfo); }
        STDMETHODIMP GetIDsOfNames(REFIID riid, LPOLESTR* rgszNames, UINT cNames, LCID lcid, DISPID* rgDispId) override { return m_pInner->GetIDsOfNames(riid, rgszNames, cNames, lcid, rgDispId); }
        STDMETHODIMP Invoke(DISPID dispIdMember, REFIID riid, LCID lcid, WORD wFlags, DISPPARAMS* pDispParams, VARIANT* pVarResult, EXCEPINFO* pExcepInfo, UINT* puArgErr) override { return m_pInner->Invoke(dispIdMember, riid, lcid, wFlags, pDispParams, pVarResult, pExcepInfo, puArgErr); }

        // IAccessible
        STDMETHODIMP get_accParent(IDispatch** ppdispParent) override { return m_pInner->get_accParent(ppdispParent); }
        STDMETHODIMP get_accChildCount(long* pcountChildren) override { return m_pInner->get_accChildCount(pcountChildren); }
        STDMETHODIMP get_accChild(VARIANT varChild, IDispatch** ppdispChild) override { return m_pInner->get_accChild(varChild, ppdispChild); }
        STDMETHODIMP get_accName(VARIANT varChild, BSTR* pszName) override { return m_pInner->get_accName(varChild, pszName); }
        STDMETHODIMP get_accValue(VARIANT varChild, BSTR* pszValue) override { return m_pInner->get_accValue(varChild, pszValue); }
        STDMETHODIMP get_accDescription(VARIANT varChild, BSTR* pszDescription) override { return m_pInner->get_accDescription(varChild, pszDescription); }
        STDMETHODIMP get_accRole(VARIANT varChild, VARIANT* pvarRole) override { return m_pInner->get_accRole(varChild, pvarRole); }
        STDMETHODIMP get_accState(VARIANT varChild, VARIANT* pvarState) override { return m_pInner->get_accState(varChild, pvarState); }
        STDMETHODIMP get_accHelp(VARIANT varChild, BSTR* pszHelp) override { return m_pInner->get_accHelp(varChild, pszHelp); }
        STDMETHODIMP get_accHelpTopic(BSTR* pszHelpFile, VARIANT varChild, long* pidTopic) override { return m_pInner->get_accHelpTopic(pszHelpFile, varChild, pidTopic); }
        STDMETHODIMP get_accKeyboardShortcut(VARIANT varChild, BSTR* pszKeyboardShortcut) override { return m_pInner->get_accKeyboardShortcut(varChild, pszKeyboardShortcut); }
        STDMETHODIMP get_accFocus(VARIANT* pvarChild) override
        {
            if (pvarChild && ::IsWindow(m_hwnd) && ::GetFocus() == m_hwnd)
            {
                DWORD_PTR dwRef = 0;
                if (GetWindowSubclass(m_hwnd, FocusSafeListProc, FOCUS_SAFE_SUBCLASS_ID, &dwRef) && dwRef)
                {
                    FocusSafeListState* pState = reinterpret_cast<FocusSafeListState*>(dwRef);
                    if (pState->IsInFocusWindow())
                    {
                        VariantInit(pvarChild);
                        pvarChild->vt = VT_I4;
                        pvarChild->lVal = CHILDID_SELF;
                        return S_OK;
                    }
                }
            }
            return m_pInner->get_accFocus(pvarChild);
        }
        STDMETHODIMP get_accSelection(VARIANT* pvarChildren) override { return m_pInner->get_accSelection(pvarChildren); }
        STDMETHODIMP get_accDefaultAction(VARIANT varChild, BSTR* pszDefaultAction) override { return m_pInner->get_accDefaultAction(varChild, pszDefaultAction); }
        STDMETHODIMP accSelect(long flagsSelect, VARIANT varChild) override { return m_pInner->accSelect(flagsSelect, varChild); }
        STDMETHODIMP accLocation(long* pxLeft, long* pyTop, long* pcxWidth, long* pcyHeight, VARIANT varChild) override { return m_pInner->accLocation(pxLeft, pyTop, pcxWidth, pcyHeight, varChild); }
        STDMETHODIMP accNavigate(long navDir, VARIANT varStart, VARIANT* pvarEndUpAt) override { return m_pInner->accNavigate(navDir, varStart, pvarEndUpAt); }
        STDMETHODIMP accHitTest(long xLeft, long yTop, VARIANT* pvarChild) override { return m_pInner->accHitTest(xLeft, yTop, pvarChild); }
        STDMETHODIMP accDoDefaultAction(VARIANT varChild) override { return m_pInner->accDoDefaultAction(varChild); }
        STDMETHODIMP put_accName(VARIANT varChild, BSTR szName) override { return m_pInner->put_accName(varChild, szName); }
        STDMETHODIMP put_accValue(VARIANT varChild, BSTR szValue) override { return m_pInner->put_accValue(varChild, szValue); }
    };

    static CString GetListBoxItemText(HWND hwnd, int nIndex)
    {
        LRESULT nLen = ::SendMessage(hwnd, LB_GETTEXTLEN, nIndex, 0);
        if (nLen <= 0 || nLen == LB_ERR)
            return CString();
        CString sz;
        LPTSTR pBuf = sz.GetBuffer(int(nLen) + 1);
        ::SendMessage(hwnd, LB_GETTEXT, nIndex, reinterpret_cast<LPARAM>(pBuf));
        sz.ReleaseBuffer();
        return sz;
    }

    static BOOL StartsWithNoCase(const CString& szText, const CString& szPrefix)
    {
        if (szPrefix.IsEmpty() || szText.GetLength() < szPrefix.GetLength())
            return FALSE;
        return CompareString(LOCALE_USER_DEFAULT, NORM_IGNORECASE,
                             szText, szPrefix.GetLength(),
                             szPrefix, szPrefix.GetLength()) == CSTR_EQUAL;
    }

    LRESULT CALLBACK FocusSafeListProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                       UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
    {
        FocusSafeListState* pState = reinterpret_cast<FocusSafeListState*>(dwRefData);
        switch (uMsg)
        {
        case WM_SETFOCUS :
            if (pState)
            {
                pState->uFocusTick = GetTickCount64();
                pState->bRecentlyFocused = TRUE;
            }
            {
                LRESULT lr = DefSubclassProc(hwnd, uMsg, wParam, lParam);
                if (pState)
                    pState->uFocusTick = GetTickCount64();
                return lr;
            }
        case WM_GETOBJECT :
            if (DWORD(lParam) == DWORD(OBJID_CLIENT))
            {
                IAccessible* pInner = nullptr;
                if (SUCCEEDED(CreateStdAccessibleObject(hwnd, OBJID_CLIENT, IID_IAccessible,
                                                        reinterpret_cast<void**>(&pInner))) && pInner)
                {
                    CFocusSafeAccessible* pProxy = new CFocusSafeAccessible(pInner, hwnd);
                    pInner->Release();
                    LRESULT lr = LresultFromObject(IID_IAccessible, wParam, pProxy);
                    pProxy->Release();
                    return lr;
                }
            }
            break;
        case WM_CHAR :
            if (pState && pState->bLetterNav)
            {
                TCHAR ch = TCHAR(wParam);
                BOOL bCtrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
                BOOL bAlt = (GetKeyState(VK_MENU) & 0x8000) != 0;
                if (!bCtrl && !bAlt && ch >= 0x20 && ch != 0x7F)
                {
                    ULONGLONG uNow = GetTickCount64();
                    if (uNow - pState->uSearchAt > LETTER_NAV_TIMEOUT_MS)
                        pState->szSearch.Empty();
                    if (ch == _T(' ') && pState->szSearch.IsEmpty())
                        break;

                    int nCount = int(::SendMessage(hwnd, LB_GETCOUNT, 0, 0));
                    if (nCount <= 0)
                        break;

                    pState->uSearchAt = uNow;
                    CString szChar(ch);
                    BOOL bCycle = FALSE;
                    if (pState->szSearch.GetLength() == 1 && StartsWithNoCase(pState->szSearch, szChar))
                        bCycle = TRUE;
                    else
                        pState->szSearch += ch;

                    LONG style = GetWindowLong(hwnd, GWL_STYLE);
                    BOOL bMultiSel = (style & (LBS_MULTIPLESEL | LBS_EXTENDEDSEL)) != 0;
                    int nCur = int(::SendMessage(hwnd, bMultiSel ? LB_GETCARETINDEX : LB_GETCURSEL, 0, 0));
                    if (nCur == LB_ERR)
                        nCur = -1;

                    if (!bCycle && pState->szSearch.GetLength() == 1 && nCur >= 0 &&
                        StartsWithNoCase(GetListBoxItemText(hwnd, nCur), pState->szSearch))
                    {
                        bCycle = TRUE;
                    }

                    int nStart = bCycle ? (nCur + 1) : (nCur >= 0 ? nCur : 0);
                    if (nStart < 0 || nStart >= nCount)
                        nStart = 0;

                    int nFound = -1;
                    for (int i = nStart; i < nCount; ++i)
                    {
                        if (StartsWithNoCase(GetListBoxItemText(hwnd, i), pState->szSearch))
                        {
                            nFound = i;
                            break;
                        }
                    }
                    if (nFound < 0)
                    {
                        for (int i = 0; i < nStart; ++i)
                        {
                            if (StartsWithNoCase(GetListBoxItemText(hwnd, i), pState->szSearch))
                            {
                                nFound = i;
                                break;
                            }
                        }
                    }

                    if (nFound >= 0 && nFound != nCur)
                    {
                        if (bMultiSel)
                            ::SendMessage(hwnd, LB_SETCARETINDEX, nFound, FALSE);
                        else
                        {
                            ::SendMessage(hwnd, LB_SETCURSEL, nFound, 0);
                            HWND hParent = ::GetParent(hwnd);
                            if (hParent)
                                ::SendMessage(hParent, WM_COMMAND, MAKEWPARAM(::GetDlgCtrlID(hwnd), LBN_SELCHANGE),
                                              reinterpret_cast<LPARAM>(hwnd));
                        }
                    }
                    return 0;
                }
            }
            break;
        case WM_NCDESTROY :
            RemoveWindowSubclass(hwnd, FocusSafeListProc, uIdSubclass);
            delete pState;
            break;
        }
        return DefSubclassProc(hwnd, uMsg, wParam, lParam);
    }
}

void InstallFocusSafeList(HWND hwnd, BOOL bLetterNav /*= FALSE*/)
{
    if (!::IsWindow(hwnd))
        return;
    DWORD_PTR dwExisting = 0;
    if (GetWindowSubclass(hwnd, FocusSafeListProc, FOCUS_SAFE_SUBCLASS_ID, &dwExisting) && dwExisting)
    {
        reinterpret_cast<FocusSafeListState*>(dwExisting)->bLetterNav = bLetterNav;
        return;
    }
    FocusSafeListState* pState = new FocusSafeListState();
    pState->bLetterNav = bLetterNav;
    if (!SetWindowSubclass(hwnd, FocusSafeListProc, FOCUS_SAFE_SUBCLASS_ID, reinterpret_cast<DWORD_PTR>(pState)))
        delete pState;
}
