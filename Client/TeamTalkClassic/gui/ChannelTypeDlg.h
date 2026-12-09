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

// CChannelTypeDlg: select channel types used when creating a missing channel

class CChannelTypeDlg : public CDialog
{
    DECLARE_DYNAMIC(CChannelTypeDlg)

public:
    CChannelTypeDlg(UINT32 uChannelType, CWnd* pParent = NULL);
    virtual ~CChannelTypeDlg();

    enum { IDD = IDD_DIALOG_CHANNELTYPE };

    UINT32 m_uChannelType;

    static CString ChannelTypeText(UINT32 uChannelType);

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

    DECLARE_MESSAGE_MAP()
};
