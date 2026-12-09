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

#include "settings/ClientXML.h"

// CEncryptionSetupDlg dialog
// Setup CA certificate, client certificate and private key (PEM) of host entry

class CEncryptionSetupDlg : public CDialog
{
    DECLARE_DYNAMIC(CEncryptionSetupDlg)

public:
    CEncryptionSetupDlg(const teamtalk::HostEncryption& encryption, CWnd* pParent = NULL);   // standard constructor
    virtual ~CEncryptionSetupDlg();

// Dialog Data
    enum { IDD = IDD_DIALOG_ENCRYPTIONSETUP };

    teamtalk::HostEncryption m_encryption;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    virtual BOOL OnInitDialog();

    DECLARE_MESSAGE_MAP()

    void ShowCA();
    void ShowClientCertificate();
    void ShowClientPrivateKey();
    void UpdateVerifyPeer();
    bool LoadPemFile(UINT nFilterID, LPCTSTR szFilter, std::string& data, CString& szPath);

    CEdit m_wndCA;
    CEdit m_wndClientCert;
    CEdit m_wndClientKey;
    CButton m_wndVerifyPeer;

    afx_msg void OnBnClickedButtonCabrowse();
    afx_msg void OnBnClickedButtonCareset();
    afx_msg void OnBnClickedButtonClientcertbrowse();
    afx_msg void OnBnClickedButtonClientcertreset();
    afx_msg void OnBnClickedButtonClientkeybrowse();
    afx_msg void OnBnClickedButtonClientkeyreset();
    afx_msg void OnBnClickedCheckVerifypeer();
};
