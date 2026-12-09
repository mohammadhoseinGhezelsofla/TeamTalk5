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

// PlaySoundThread.cpp : implementation file
//

#include "stdafx.h"
#include "PlaySoundThread.h"
#include <Mmsystem.h>

#pragma comment(lib, "winmm.lib")

extern TTInstance* ttInst;

// waveOut device which matches the name of a TeamTalk sound device.
// waveOut device names are truncated to 31 characters
static UINT FindWaveOutDevice(const CString& szDeviceName)
{
    if (szDeviceName.IsEmpty())
        return WAVE_MAPPER;

    UINT nDevs = waveOutGetNumDevs();
    for (UINT i = 0; i < nDevs; ++i)
    {
        WAVEOUTCAPS caps = {};
        if (waveOutGetDevCaps(i, &caps, sizeof(caps)) != MMSYSERR_NOERROR)
            continue;
        CString szName = caps.szPname;
        if (szName.GetLength() && szDeviceName.Left(szName.GetLength()) == szName)
            return i;
    }
    return WAVE_MAPPER;
}

static BOOL LoadWaveFile(LPCTSTR szFilename, std::vector<BYTE>& fmt, std::vector<BYTE>& data)
{
    CString szFile = szFilename;
    HMMIO hmmio = mmioOpen(szFile.GetBuffer(), NULL, MMIO_READ | MMIO_ALLOCBUF);
    szFile.ReleaseBuffer();
    if (!hmmio)
        return FALSE;

    BOOL bSuccess = FALSE;
    MMCKINFO riff = {};
    riff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    if (mmioDescend(hmmio, &riff, NULL, MMIO_FINDRIFF) == MMSYSERR_NOERROR)
    {
        MMCKINFO ck = {};
        ck.ckid = mmioFOURCC('f', 'm', 't', ' ');
        if (mmioDescend(hmmio, &ck, &riff, MMIO_FINDCHUNK) == MMSYSERR_NOERROR &&
            ck.cksize >= sizeof(PCMWAVEFORMAT))
        {
            fmt.assign(max(size_t(ck.cksize), sizeof(WAVEFORMATEX)), 0);
            if (mmioRead(hmmio, reinterpret_cast<HPSTR>(&fmt[0]), ck.cksize) == LONG(ck.cksize))
            {
                mmioAscend(hmmio, &ck, 0);
                MMCKINFO datack = {};
                datack.ckid = mmioFOURCC('d', 'a', 't', 'a');
                if (mmioDescend(hmmio, &datack, &riff, MMIO_FINDCHUNK) == MMSYSERR_NOERROR && datack.cksize)
                {
                    data.resize(datack.cksize);
                    bSuccess = mmioRead(hmmio, reinterpret_cast<HPSTR>(&data[0]), datack.cksize) == LONG(datack.cksize);
                }
            }
        }
    }
    mmioClose(hmmio, 0);
    return bSuccess;
}

// CPlaySoundThread

IMPLEMENT_DYNCREATE(CPlaySoundThread, CWinThread)

CPlaySoundThread::CPlaySoundThread()
    : m_handles()
{
}

CPlaySoundThread::~CPlaySoundThread()
{
}

void CPlaySoundThread::KillThread()
{
    m_mutex.Lock();
    while (m_SoundQueue.size())m_SoundQueue.pop();
    m_mutex.Unlock();

    ::SetEvent(m_handles[KILL_EVENT]);
}

BOOL CPlaySoundThread::InitInstance()
{
    //semaphore
    m_handles[DATA_SEMAPHORE] = ::CreateSemaphore(NULL, 0, 25, NULL);
    m_handles[KILL_EVENT] = ::CreateEvent(NULL, TRUE, FALSE, NULL);
    m_hWaveDone = ::CreateEvent(NULL, FALSE, FALSE, NULL);

	return TRUE;
}

int CPlaySoundThread::ExitInstance()
{
    StopWaveOut();
    ::CloseHandle(m_hWaveDone);
    ::CloseHandle(m_handles[KILL_EVENT]);
    ::CloseHandle(m_handles[DATA_SEMAPHORE]);

	return CWinThread::ExitInstance();
}

void CPlaySoundThread::AddSoundEvent(LPCTSTR szFilename, PlaybackMode mode, int sndVol, LPCTSTR szDeviceName)
{
    m_mutex.Lock();
    
    PlaybackFile pf = {};
    pf.mode = mode;
    pf.szFilename = szFilename;
    pf.sndVol = sndVol;
    if (szDeviceName)
        pf.szDeviceName = szDeviceName;

    m_SoundQueue.push(pf);

    if (m_SoundQueue.size()>5)
    {
        m_SoundQueue.pop();
    }
    
    m_mutex.Unlock();

    ::ReleaseSemaphore(m_handles[DATA_SEMAPHORE], 1, NULL);
}

void CPlaySoundThread::StopWaveOut()
{
    if (!m_hWaveOut)
        return;
    waveOutReset(m_hWaveOut);
    waveOutUnprepareHeader(m_hWaveOut, &m_waveHdr, sizeof(m_waveHdr));
    waveOutClose(m_hWaveOut);
    m_hWaveOut = NULL;
}

BOOL CPlaySoundThread::PlayWaveOut(const PlaybackFile& pf, BOOL bAsync)
{
    StopWaveOut();

    UINT uDevice = FindWaveOutDevice(pf.szDeviceName);
    if (uDevice == WAVE_MAPPER)
        return FALSE;

    std::vector<BYTE> fmt;
    if (!LoadWaveFile(pf.szFilename, fmt, m_waveData))
        return FALSE;

    if (waveOutOpen(&m_hWaveOut, uDevice, reinterpret_cast<LPWAVEFORMATEX>(&fmt[0]),
                    DWORD_PTR(m_hWaveDone), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR)
    {
        m_hWaveOut = NULL;
        return FALSE;
    }

    // stop sound started by PlaySound()
    if (bAsync)
        ::PlaySound(NULL, NULL, 0);

    m_waveHdr = {};
    m_waveHdr.lpData = reinterpret_cast<LPSTR>(&m_waveData[0]);
    m_waveHdr.dwBufferLength = DWORD(m_waveData.size());
    ::ResetEvent(m_hWaveDone);
    if (waveOutPrepareHeader(m_hWaveOut, &m_waveHdr, sizeof(m_waveHdr)) != MMSYSERR_NOERROR ||
        waveOutWrite(m_hWaveOut, &m_waveHdr, sizeof(m_waveHdr)) != MMSYSERR_NOERROR)
    {
        StopWaveOut();
        return FALSE;
    }

    if (!bAsync)
    {
        HANDLE handles[] = { m_handles[KILL_EVENT], m_hWaveDone };
        while ((m_waveHdr.dwFlags & WHDR_DONE) == 0)
        {
            if (::WaitForMultipleObjects(2, handles, FALSE, 1000) == WAIT_OBJECT_0)
                break;
        }
        StopWaveOut();
    }
    return TRUE;
}

BEGIN_MESSAGE_MAP(CPlaySoundThread, CWinThread)
END_MESSAGE_MAP()

// CPlaySoundThread message handlers

int CPlaySoundThread::Run()
{
    while(TRUE)
    {
        switch(::WaitForMultipleObjects(sizeof(m_handles)/sizeof(m_handles[0]), m_handles, FALSE, INFINITE))
        {
        case DATA_SEMAPHORE:
        {
            PlaybackFile pf = {};
            m_mutex.Lock();
            if (m_SoundQueue.size())
            {
                pf = m_SoundQueue.front();
                m_SoundQueue.pop();
            }
            m_mutex.Unlock();
            
            switch (pf.mode)
            {
            case PLAYBACKMODE_SYNC :
                if (!PlayWaveOut(pf, FALSE))
                    PlayWaveFile(pf.szFilename, FALSE);
                break;
            case PLAYBACKMODE_ASYNC :
                if (!PlayWaveOut(pf, TRUE))
                    PlayWaveFile(pf.szFilename, TRUE);
                break;
            case PLAYBACKMODE_TEAMTALK :
            {
                MediaFilePlayback mfp = {};
                mfp.uOffsetMSec = TT_MEDIAPLAYBACK_OFFSET_IGNORE;
                mfp.bPaused = FALSE;
                mfp.audioPreprocessor = InitDefaultAudioPreprocessor(TEAMTALK_AUDIOPREPROCESSOR);
                mfp.audioPreprocessor.ttpreprocessor.nGainLevel = RefGain(pf.sndVol);
                auto inst = TT_InitLocalPlayback(ttInst, pf.szFilename, &mfp);
                break;
            }
            }
            break;
        }
        case KILL_EVENT:
        default:
            return ExitInstance();
        }
    }
}
