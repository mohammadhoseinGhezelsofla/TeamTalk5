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
#include "EncryptionSetupDlg.h"

#include <wincrypt.h>
#include <vector>

#pragma comment(lib, "crypt32.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

using namespace teamtalk;

namespace {

    // decode first PEM block to DER
    bool PemToDer(const std::string& pem, std::vector<BYTE>& der)
    {
        DWORD cb = 0;
        if (pem.empty() || !CryptStringToBinaryA(pem.c_str(), DWORD(pem.size()), CRYPT_STRING_BASE64HEADER, NULL, &cb, NULL, NULL))
            return false;
        der.resize(cb);
        if (!CryptStringToBinaryA(pem.c_str(), DWORD(pem.size()), CRYPT_STRING_BASE64HEADER, der.data(), &cb, NULL, NULL))
            return false;
        der.resize(cb);
        return true;
    }

    // issuer, subject, effective and expiration date of PEM certificate
    bool GetCertificateInfo(const std::string& pem, CString& szInfo)
    {
        std::vector<BYTE> der;
        if (!PemToDer(pem, der))
            return false;

        PCCERT_CONTEXT ctx = CertCreateCertificateContext(X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, der.data(), DWORD(der.size()));
        if (!ctx)
            return false;

        TCHAR szName[512] = _T("");
        CString szLine;
        CertGetNameString(ctx, CERT_NAME_SIMPLE_DISPLAY_TYPE, CERT_NAME_ISSUER_FLAG, NULL, szName, 512);
        szLine.Format(LoadText(IDS_ENCSETUP_ISSUER, _T("Issuer: %s")), szName);
        szInfo = szLine + _T("\r\n");
        CertGetNameString(ctx, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, NULL, szName, 512);
        szLine.Format(LoadText(IDS_ENCSETUP_SUBJECT, _T("Subject: %s")), szName);
        szInfo += szLine + _T("\r\n");
        // CTime converts from UTC to local time
        szLine.Format(LoadText(IDS_ENCSETUP_EFFECTIVE, _T("Effective date: %s")), CTime(ctx->pCertInfo->NotBefore).Format(_T("%c")));
        szInfo += szLine + _T("\r\n");
        szLine.Format(LoadText(IDS_ENCSETUP_EXPIRATION, _T("Expiration date: %s")), CTime(ctx->pCertInfo->NotAfter).Format(_T("%c")));
        szInfo += szLine;

        CertFreeCertificateContext(ctx);
        return true;
    }

    // bit length of PKCS#1 RSA private key, or -1
    int GetRSAKeyBits(const BYTE* data, DWORD cb)
    {
        BYTE* blob = NULL;
        DWORD cbBlob = 0;
        if (!CryptDecodeObjectEx(X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, PKCS_RSA_PRIVATE_KEY, data, cb,
                                 CRYPT_DECODE_ALLOC_FLAG, NULL, &blob, &cbBlob))
            return -1;
        int bits = -1;
        if (cbBlob >= sizeof(BLOBHEADER) + sizeof(RSAPUBKEY))
            bits = int(reinterpret_cast<const RSAPUBKEY*>(blob + sizeof(BLOBHEADER))->bitlen);
        LocalFree(blob);
        return bits;
    }

    // unencrypted PKCS#1 or PKCS#8 private key in PEM format
    bool GetPrivateKeyInfo(const std::string& pem, CString& szInfo)
    {
        std::vector<BYTE> der;
        if (!PemToDer(pem, der))
            return false;

        int bits = GetRSAKeyBits(der.data(), DWORD(der.size()));
        if (bits < 0)
        {
            CRYPT_PRIVATE_KEY_INFO* pki = NULL;
            DWORD cb = 0;
            if (!CryptDecodeObjectEx(X509_ASN_ENCODING | PKCS_7_ASN_ENCODING, PKCS_PRIVATE_KEY_INFO, der.data(), DWORD(der.size()),
                                     CRYPT_DECODE_ALLOC_FLAG, NULL, &pki, &cb))
                return false;
            if (pki->Algorithm.pszObjId && strcmp(pki->Algorithm.pszObjId, szOID_RSA_RSA) == 0)
                bits = GetRSAKeyBits(pki->PrivateKey.pbData, pki->PrivateKey.cbData);
            LocalFree(pki);
        }

        if (bits >= 0)
        {
            CString szBits;
            szBits.Format(LoadText(IDS_ENCSETUP_KEYBITS, _T("Private key: %d bits")), bits);
            szInfo = LoadText(IDS_ENCSETUP_RSA, _T("RSA encryption")) + _T("\r\n") + szBits;
        }
        else
            szInfo = LoadText(IDS_ENCSETUP_KEY, _T("Private key"));
        return true;
    }
}

// CEncryptionSetupDlg dialog

IMPLEMENT_DYNAMIC(CEncryptionSetupDlg, CDialog)

CEncryptionSetupDlg::CEncryptionSetupDlg(const HostEncryption& encryption, CWnd* pParent /*=NULL*/)
    : CDialog(CEncryptionSetupDlg::IDD, pParent)
    , m_encryption(encryption)
{
}

CEncryptionSetupDlg::~CEncryptionSetupDlg()
{
}

void CEncryptionSetupDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_CA, m_wndCA);
    DDX_Control(pDX, IDC_EDIT_CLIENTCERT, m_wndClientCert);
    DDX_Control(pDX, IDC_EDIT_CLIENTKEY, m_wndClientKey);
    DDX_Control(pDX, IDC_CHECK_VERIFYPEER, m_wndVerifyPeer);
}

BEGIN_MESSAGE_MAP(CEncryptionSetupDlg, CDialog)
    ON_BN_CLICKED(IDC_BUTTON_CABROWSE, &CEncryptionSetupDlg::OnBnClickedButtonCabrowse)
    ON_BN_CLICKED(IDC_BUTTON_CARESET, &CEncryptionSetupDlg::OnBnClickedButtonCareset)
    ON_BN_CLICKED(IDC_BUTTON_CLIENTCERTBROWSE, &CEncryptionSetupDlg::OnBnClickedButtonClientcertbrowse)
    ON_BN_CLICKED(IDC_BUTTON_CLIENTCERTRESET, &CEncryptionSetupDlg::OnBnClickedButtonClientcertreset)
    ON_BN_CLICKED(IDC_BUTTON_CLIENTKEYBROWSE, &CEncryptionSetupDlg::OnBnClickedButtonClientkeybrowse)
    ON_BN_CLICKED(IDC_BUTTON_CLIENTKEYRESET, &CEncryptionSetupDlg::OnBnClickedButtonClientkeyreset)
    ON_BN_CLICKED(IDC_CHECK_VERIFYPEER, &CEncryptionSetupDlg::OnBnClickedCheckVerifypeer)
END_MESSAGE_MAP()

// CEncryptionSetupDlg message handlers

BOOL CEncryptionSetupDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    TRANSLATE(*this, IDD);

    // buttons are named "Browse..."/"Reset" so include what they apply to
    const UINT buttons[][3] = {
        { IDC_STATIC_CA, IDC_BUTTON_CABROWSE, IDC_BUTTON_CARESET },
        { IDC_STATIC_CLIENTCERT, IDC_BUTTON_CLIENTCERTBROWSE, IDC_BUTTON_CLIENTCERTRESET },
        { IDC_STATIC_CLIENTKEY, IDC_BUTTON_CLIENTKEYBROWSE, IDC_BUTTON_CLIENTKEYRESET },
    };
    for (const auto& b : buttons)
    {
        CString szLabel, szText;
        GetDlgItemText(b[0], szLabel);
        for (int i = 1; i < 3; i++)
        {
            CWnd* pWnd = GetDlgItem(b[i]);
            pWnd->GetWindowText(szText);
            SetAccessibleName(*pWnd, StripAmpersand(szText) + _T(" ") + szLabel);
        }
    }

    ShowCA();
    ShowClientCertificate();
    ShowClientPrivateKey();
    UpdateVerifyPeer();

    return TRUE;  // return TRUE unless you set the focus to a control
}

void CEncryptionSetupDlg::ShowCA()
{
    CString szInfo;
    if (m_encryption.szCACertData.size() && !GetCertificateInfo(m_encryption.szCACertData, szInfo))
        szInfo = LoadText(IDS_ENCSETUP_CAINVALID, _T("Certificate Authority is invalid"));
    m_wndCA.SetWindowText(szInfo);
}

void CEncryptionSetupDlg::ShowClientCertificate()
{
    CString szInfo;
    if (m_encryption.szCertData.size() && !GetCertificateInfo(m_encryption.szCertData, szInfo))
        szInfo = LoadText(IDS_ENCSETUP_CERTINVALID, _T("Client certificate is invalid"));
    m_wndClientCert.SetWindowText(szInfo);
}

void CEncryptionSetupDlg::ShowClientPrivateKey()
{
    CString szInfo;
    if (m_encryption.szPrivKeyData.size() && !GetPrivateKeyInfo(m_encryption.szPrivKeyData, szInfo))
        szInfo = LoadText(IDS_ENCSETUP_KEYINVALID, _T("Client private key is invalid"));
    m_wndClientKey.SetWindowText(szInfo);
}

void CEncryptionSetupDlg::UpdateVerifyPeer()
{
    // server certificate can only be verified using a CA
    m_wndVerifyPeer.EnableWindow(m_encryption.szCACertData.size() > 0);
    if (m_encryption.szCACertData.empty())
        m_encryption.bVerifyPeer = false;
    m_wndVerifyPeer.SetCheck(m_encryption.bVerifyPeer ? BST_CHECKED : BST_UNCHECKED);
}

bool CEncryptionSetupDlg::LoadPemFile(UINT nFilterID, LPCTSTR szFilter, std::string& data, CString& szPath)
{
    CFileDialog dlg(TRUE, NULL, NULL, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY, LoadText(nFilterID, szFilter), this);
    if (dlg.DoModal() != IDOK)
        return false;

    szPath = dlg.GetPathName();
    data.clear();
    CFile f;
    if (f.Open(dlg.GetPathName(), CFile::modeRead | CFile::shareDenyWrite))
    {
        ULONGLONG len = f.GetLength();
        if (len > 0 && len < 1024 * 1024)
        {
            data.resize(size_t(len));
            data.resize(f.Read(&data[0], UINT(len)));
        }
    }
    return true;
}

void CEncryptionSetupDlg::OnBnClickedButtonCabrowse()
{
    std::string data;
    CString szPath;
    if (!LoadPemFile(IDS_ENCSETUP_CAFILES, _T("Certificate Authority (*.cer;*.crt;*.pem)|*.cer;*.crt;*.pem|All files (*.*)|*.*||"), data, szPath))
        return;

    CString szInfo;
    if (GetCertificateInfo(data, szInfo))
    {
        m_encryption.szCACertData = data;
        ShowCA();
    }
    else
    {
        CString szCaption, szMsg;
        GetDlgItemText(IDC_STATIC_CA, szCaption);
        szMsg.Format(LoadText(IDS_ENCSETUP_CAERR, _T("The file %s does not contain a valid certificate authority")), szPath);
        MessageBox(szMsg, szCaption, MB_ICONERROR);
    }
    UpdateVerifyPeer();
}

void CEncryptionSetupDlg::OnBnClickedButtonCareset()
{
    m_encryption.szCACertData.clear();
    ShowCA();
    UpdateVerifyPeer();
}

void CEncryptionSetupDlg::OnBnClickedButtonClientcertbrowse()
{
    std::string data;
    CString szPath;
    if (!LoadPemFile(IDS_ENCSETUP_CERTFILES, _T("Client Certificate (*.pem;*.crt;*.cer)|*.pem;*.crt;*.cer|All files (*.*)|*.*||"), data, szPath))
        return;

    CString szInfo;
    if (GetCertificateInfo(data, szInfo))
    {
        m_encryption.szCertData = data;
        ShowClientCertificate();
    }
    else
    {
        CString szCaption, szMsg;
        GetDlgItemText(IDC_STATIC_CLIENTCERT, szCaption);
        szMsg.Format(LoadText(IDS_ENCSETUP_CERTERR, _T("The file %s does not contain a valid client certificate")), szPath);
        MessageBox(szMsg, szCaption, MB_ICONERROR);
    }
}

void CEncryptionSetupDlg::OnBnClickedButtonClientcertreset()
{
    m_encryption.szCertData.clear();
    ShowClientCertificate();
}

void CEncryptionSetupDlg::OnBnClickedButtonClientkeybrowse()
{
    std::string data;
    CString szPath;
    if (!LoadPemFile(IDS_ENCSETUP_KEYFILES, _T("Client Private Key (*.pem;*.key)|*.pem;*.key|All files (*.*)|*.*||"), data, szPath))
        return;

    CString szInfo;
    if (GetPrivateKeyInfo(data, szInfo))
    {
        m_encryption.szPrivKeyData = data;
        ShowClientPrivateKey();
    }
    else
    {
        CString szCaption, szMsg;
        GetDlgItemText(IDC_STATIC_CLIENTKEY, szCaption);
        szMsg.Format(LoadText(IDS_ENCSETUP_KEYERR, _T("The file %s does not contain a valid client private key")), szPath);
        MessageBox(szMsg, szCaption, MB_ICONERROR);
    }
}

void CEncryptionSetupDlg::OnBnClickedButtonClientkeyreset()
{
    m_encryption.szPrivKeyData.clear();
    ShowClientPrivateKey();
}

void CEncryptionSetupDlg::OnBnClickedCheckVerifypeer()
{
    m_encryption.bVerifyPeer = m_wndVerifyPeer.GetCheck() == BST_CHECKED;
}
