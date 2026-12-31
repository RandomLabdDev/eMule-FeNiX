// Emule-Fenix: funciones extra de los mods (ScarAngel, Xtreme, Sivka, endgame).
// GPL-2.0-or-later.
#include "stdafx.h"
#include "emule.h"
#include "FenixModExtras.h"
#include "Preferences.h"
#include "Ini2.h"
#include "OtherFunctions.h"
#include "DownloadQueue.h"
#include "UpDownClient.h"
#include "Log.h"
#include "Opcodes.h"
#include <map>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

namespace
{
	const LPCTSTR kSection = _T("FenixExtras");

	struct SSettings
	{
		bool bLoaded = false;
		int iGlobalHardLimit = 0;
		bool bSpreadReask = true;
		bool bAnalyzer = true;
		bool bAnalyzerBan = true;
		bool bDropNNS = false;
		bool bDropFQ = false;
		bool bDropHQR = false;
		int iHQRLimit = 1500;
		int iDropInterval = 20;
		bool bEndgame = true;
		int iEndgameMB = 20;
	};
	SSettings g_s;

	SSettings& S()
	{
		if (!g_s.bLoaded) {
			g_s.bLoaded = true;
			CIni ini(thePrefs.GetConfigFile(), kSection);
			g_s.iGlobalHardLimit = max(0, ini.GetInt(_T("GlobalHardLimit"), 0));
			g_s.bSpreadReask = ini.GetBool(_T("SpreadReask"), true);
			g_s.bAnalyzer = ini.GetBool(_T("Analyzer"), true);
			g_s.bAnalyzerBan = ini.GetBool(_T("AnalyzerBan"), true);
			g_s.bDropNNS = ini.GetBool(_T("DropNNS"), false);
			g_s.bDropFQ = ini.GetBool(_T("DropFQ"), false);
			g_s.bDropHQR = ini.GetBool(_T("DropHQR"), false);
			g_s.iHQRLimit = max(50, ini.GetInt(_T("HQRLimit"), 1500));
			g_s.iDropInterval = max(1, ini.GetInt(_T("DropInterval"), 20));
			g_s.bEndgame = ini.GetBool(_T("Endgame"), true);
			g_s.iEndgameMB = max(1, ini.GetInt(_T("EndgameMB"), 20));
		}
		return g_s;
	}

	void SaveBool(LPCTSTR pszKey, bool b)
	{
		CIni ini(thePrefs.GetConfigFile(), kSection);
		ini.WriteBool(pszKey, b);
	}

	void SaveInt(LPCTSTR pszKey, int i)
	{
		CIni ini(thePrefs.GetConfigFile(), kSection);
		ini.WriteInt(pszKey, i);
	}

	// opciones Sivka por archivo, en config\FenixFileOptions.ini (una seccion por hash)
	struct SFileOpt
	{
		int aiDrop[FenixExtras::DROP_COUNT] = { -1, -1, -1 };
		int iHQR = 0;
	};
	std::map<CString, SFileOpt> g_mapFileOpts;

	CString FileOptsPath()
	{
		return thePrefs.GetMuleDirectory(EMULE_CONFIGDIR) + _T("FenixFileOptions.ini");
	}

	const LPCTSTR kDropKeys[FenixExtras::DROP_COUNT] = { _T("DropNNS"), _T("DropFQ"), _T("DropHQR") };

	SFileOpt& FileOpt(const uchar *hash)
	{
		const CString strHash(md4str(hash));
		std::map<CString, SFileOpt>::iterator it = g_mapFileOpts.find(strHash);
		if (it != g_mapFileOpts.end())
			return it->second;
		SFileOpt opt;
		CIni ini(FileOptsPath(), strHash);
		for (int i = 0; i < FenixExtras::DROP_COUNT; ++i)
			opt.aiDrop[i] = max(-1, min(1, ini.GetInt(kDropKeys[i], -1)));
		opt.iHQR = max(0, ini.GetInt(_T("HQRLimit"), 0));
		return g_mapFileOpts[strHash] = opt;
	}

	void SaveFileOpt(const uchar *hash)
	{
		const CString strHash(md4str(hash));
		const SFileOpt &opt = FileOpt(hash);
		CIni ini(FileOptsPath(), strHash);
		for (int i = 0; i < FenixExtras::DROP_COUNT; ++i)
			ini.WriteInt(kDropKeys[i], opt.aiDrop[i]);
		ini.WriteInt(_T("HQRLimit"), opt.iHQR);
	}
}

namespace FenixExtras
{
	int		GetGlobalHardLimit()			{ return S().iGlobalHardLimit; }
	void	SetGlobalHardLimit(int i)		{ S().iGlobalHardLimit = max(0, i); SaveInt(_T("GlobalHardLimit"), S().iGlobalHardLimit); }
	bool	GetSpreadReask()				{ return S().bSpreadReask; }
	void	SetSpreadReask(bool b)			{ S().bSpreadReask = b; SaveBool(_T("SpreadReask"), b); }
	bool	GetAnalyzer()					{ return S().bAnalyzer; }
	void	SetAnalyzer(bool b)				{ S().bAnalyzer = b; SaveBool(_T("Analyzer"), b); }
	bool	GetAnalyzerBan()				{ return S().bAnalyzerBan; }
	void	SetAnalyzerBan(bool b)			{ S().bAnalyzerBan = b; SaveBool(_T("AnalyzerBan"), b); }
	bool	GetDropNNS()					{ return S().bDropNNS; }
	void	SetDropNNS(bool b)				{ S().bDropNNS = b; SaveBool(_T("DropNNS"), b); }
	bool	GetDropFQ()						{ return S().bDropFQ; }
	void	SetDropFQ(bool b)				{ S().bDropFQ = b; SaveBool(_T("DropFQ"), b); }
	bool	GetDropHQR()					{ return S().bDropHQR; }
	void	SetDropHQR(bool b)				{ S().bDropHQR = b; SaveBool(_T("DropHQR"), b); }
	int		GetHQRLimit()					{ return S().iHQRLimit; }
	void	SetHQRLimit(int i)				{ S().iHQRLimit = max(50, i); SaveInt(_T("HQRLimit"), S().iHQRLimit); }
	int		GetDropInterval()				{ return S().iDropInterval; }
	void	SetDropInterval(int i)			{ S().iDropInterval = max(1, i); SaveInt(_T("DropInterval"), S().iDropInterval); }
	bool	GetEndgame()					{ return S().bEndgame; }
	void	SetEndgame(bool b)				{ S().bEndgame = b; SaveBool(_T("Endgame"), b); }
	int		GetEndgameMB()					{ return S().iEndgameMB; }
	void	SetEndgameMB(int i)				{ S().iEndgameMB = max(1, i); SaveInt(_T("EndgameMB"), S().iEndgameMB); }

	UINT ApplyGlobalHardLimit(UINT uLimit)
	{
		// ScarAngel: limite global de fuentes repartido entre las descargas activas
		const int iGlobal = GetGlobalHardLimit();
		if (iGlobal <= 0 || theApp.downloadqueue == NULL)
			return uLimit;
		static DWORD s_dwLast = 0;
		static UINT s_uActive = 1;
		const DWORD dwNow = ::GetTickCount();
		if (s_dwLast == 0 || dwNow - s_dwLast >= SEC2MS(5)) {
			s_dwLast = dwNow;
			s_uActive = max(1u, theApp.downloadqueue->GetDownloadingFileCount());
		}
		const UINT uShare = max(20u, (UINT)iGlobal / s_uActive);
		return (uLimit == 0) ? uShare : min(uLimit, uShare);
	}

	DWORD ReaskJitter(const void *pClient)
	{
		// ScarAngel spread reask: hasta 60 s mas por cliente, siempre por encima del
		// minimo, para no preguntar todas las fuentes a la vez.
		if (!GetSpreadReask())
			return 0;
		return (DWORD)(((UINT_PTR)pClient >> 4) % SEC2MS(60));
	}

	int GetFileDrop(const uchar *hash, int iWhich)
	{
		return (iWhich >= 0 && iWhich < DROP_COUNT) ? FileOpt(hash).aiDrop[iWhich] : -1;
	}

	void SetFileDrop(const uchar *hash, int iWhich, int iValue)
	{
		if (iWhich < 0 || iWhich >= DROP_COUNT)
			return;
		FileOpt(hash).aiDrop[iWhich] = max(-1, min(1, iValue));
		SaveFileOpt(hash);
	}

	int GetFileHQR(const uchar *hash)
	{
		return FileOpt(hash).iHQR;
	}

	void SetFileHQR(const uchar *hash, int iValue)
	{
		FileOpt(hash).iHQR = max(0, iValue);
		SaveFileOpt(hash);
	}

	bool EffectiveDrop(const uchar *hash, int iWhich)
	{
		const int iFile = GetFileDrop(hash, iWhich);
		if (iFile >= 0)
			return iFile != 0;
		switch (iWhich) {
		case DROP_NNS:	return GetDropNNS();
		case DROP_FQ:	return GetDropFQ();
		default:		return GetDropHQR();
		}
	}

	int EffectiveHQR(const uchar *hash)
	{
		const int iFile = GetFileHQR(hash);
		return iFile > 0 ? iFile : GetHQRLimit();
	}
}

// Xtreme: analizador de clientes. Quien cambia de nick o de mod una y otra vez
// en la misma sesion suele ser un leecher disfrazado.
void CUpDownClient::FenixAnalyzer_OnHello()
{
	if (!FenixExtras::GetAnalyzer())
		return;
	const CString strNick(GetUserName() != NULL ? GetUserName() : _T(""));
	const CString &strMod = GetClientModVer();
	if (!m_strFenixLastNick.IsEmpty() && !strNick.IsEmpty() && strNick != m_strFenixLastNick)
		++m_uFenixNickChanges;
	if (!m_strFenixLastMod.IsEmpty() && !strMod.IsEmpty() && strMod != m_strFenixLastMod)
		++m_uFenixModChanges;
	if (!strNick.IsEmpty())
		m_strFenixLastNick = strNick;
	if (!strMod.IsEmpty())
		m_strFenixLastMod = strMod;
	LPCTSTR pszReason = NULL;
	if (m_uFenixNickChanges >= 3)
		pszReason = _T("Fenix analizador: cambia de nick continuamente");
	else if (m_uFenixModChanges >= 2)
		pszReason = _T("Fenix analizador: cambia de mod continuamente");
	if (pszReason == NULL)
		return;
	m_uFenixNickChanges = m_uFenixModChanges = 0;
	AddDebugLogLine(false, _T("%s: %s"), pszReason, (LPCTSTR)DbgGetClientInfo());
	if (FenixExtras::GetAnalyzerBan() && !IsBanned())
		Ban(pszReason);
}

// Xtreme: analizador de clientes. Detecta a quien pide fuentes (source exchange)
// mucho mas a menudo de lo que permite el protocolo (XS-exploit).
void CUpDownClient::FenixAnalyzer_OnSourceRequest(DWORD dwTimePassed)
{
	if (!FenixExtras::GetAnalyzer() || GetLastSrcReqTime() == 0)
		return;
	const DWORD dwNow = ::GetTickCount();
	if (m_dwFenixXSWindow == 0 || dwNow - m_dwFenixXSWindow > MIN2MS(60)) {
		m_dwFenixXSWindow = dwNow;
		m_uFenixXSCount = 0;
	}
	if (dwTimePassed >= SOURCECLIENTREASKS / 2)
		return;
	if (++m_uFenixXSCount < 4)
		return;
	m_uFenixXSCount = 0;
	if (thePrefs.GetLogBannedClients() || !FenixExtras::GetAnalyzerBan())
		AddDebugLogLine(false, _T("Fenix analizador: %s pide fuentes demasiado a menudo (XS-exploit)"), (LPCTSTR)DbgGetClientInfo());
	if (FenixExtras::GetAnalyzerBan() && !IsBanned())
		Ban(_T("Fenix analizador: XS-exploit"));
}
