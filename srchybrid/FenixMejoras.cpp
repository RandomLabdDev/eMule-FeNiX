// Emule-Fenix "mejoras": funciones adaptadas de MorphXT, ScarAngel, Xtreme y Sivka.
// GPL-2.0-or-later, como el resto de eMule.
#include "stdafx.h"
#include <map>
#include <set>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <urlmon.h>
#include "emule.h"
#include "FenixMejoras.h"
#include "FenixModLookup.h"
#include "Opcodes.h"
#include "Preferences.h"
#include "Ini2.h"
#include "OtherFunctions.h"
#include "StringConversion.h"
#include "SafeFile.h"
#include "KnownFile.h"
#include "PartFile.h"
#include "UpDownClient.h"
#include "ClientCredits.h"
#include "ClientList.h"
#include "DownloadQueue.h"
#include "UploadQueue.h"
#include "IPFilter.h"
#include "ZIPFile.h"
#include "GZipFile.h"
#include "Log.h"
#include "KnownFileList.h"
#include "SharedFileList.h"
#include "FenixLanCast.h"

#pragma comment(lib, "urlmon.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

///////////////////////////////////////////////////////////////////////////////
// Interruptores
///////////////////////////////////////////////////////////////////////////////

namespace
{
	struct SMejoraDef
	{
		LPCTSTR pszKey;
		LPCTSTR pszLabel;
		bool bDefault;
	};

	const SMejoraDef s_aDefs[FM_COUNT] =
	{
		{ _T("FenixSUQWT"),			_T("Guardar tiempo de espera en cola entre sesiones (SUQWT, Morph/ScarAngel)"), true },
		{ _T("FenixQuickStart"),	_T("QuickStart: mas conexiones los 10 primeros minutos (ScarAngel)"), true },
		{ _T("FenixSourceCache"),	_T("Cache de fuentes sobrantes (Morph/Xtreme)"), true },
		{ _T("FenixIPFilterAuto"),	_T("Actualizar ipfilter.dat automaticamente cada 7 dias"), true },
		{ _T("FenixAntiLeech"),		_T("Anti-leech por comportamiento: ladron de nick y bloqueo de slots (Xtreme)"), true },
		{ _T("FenixSpreadBars"),	_T("Barra de difusion en Compartidos (Morph)"), true },
		{ _T("FenixSTN"),			_T("Compartir solo lo necesario / Share Only The Need (Morph)"), true },
		{ _T("FenixPayBackFirst"),	_T("Devolver primero a quien nos ha dado mas (PayBackFirst, Morph)"), true },
		{ _T("FenixReleaseBonus"),	_T("Bonus de 12 h de espera para archivos Release (ScarAngel)"), true },
		{ _T("FenixFTM"),			_T("Renombrar descargas con el nombre de la mayoria (FTM, Morph)"), false },
		{ _T("FenixInfiniteQueue"),	_T("Cola de subida sin limite (Morph)"), false },
		{ _T("FenixCatMasks"),		_T("Mascaras avanzadas de AutoCat <all()><any()><none()> (Morph)"), true },
	};

	bool s_abOn[FM_COUNT] = {};

	std::string HashKey(const uchar *pHash)
	{
		return std::string(reinterpret_cast<const char*>(pHash), MDX_DIGEST_SIZE);
	}

	CString ConfigFile(LPCTSTR pszName)
	{
		return thePrefs.GetMuleDirectory(EMULE_CONFIGDIR) + pszName;
	}

	bool AppRunning()
	{
		return theApp.m_app_state == APP_STATE_RUNNING && !theApp.IsClosing()
			&& theApp.downloadqueue != NULL && theApp.uploadqueue != NULL;
	}
}

bool FM(EFenixMejora eWhat)
{
	return eWhat >= 0 && eWhat < FM_COUNT && s_abOn[eWhat];
}

void FM_Set(EFenixMejora eWhat, bool bOn)
{
	if (eWhat >= 0 && eWhat < FM_COUNT)
		s_abOn[eWhat] = bOn;
}

LPCTSTR FM_Label(EFenixMejora eWhat)
{
	return (eWhat >= 0 && eWhat < FM_COUNT) ? s_aDefs[eWhat].pszLabel : _T("");
}

void FenixMejoras_Load(CIni &ini)
{
	for (int i = 0; i < FM_COUNT; ++i)
		s_abOn[i] = ini.GetBool(s_aDefs[i].pszKey, s_aDefs[i].bDefault);
}

void FenixMejoras_Save(CIni &ini)
{
	for (int i = 0; i < FM_COUNT; ++i)
		ini.WriteBool(s_aDefs[i].pszKey, s_abOn[i]);
}

///////////////////////////////////////////////////////////////////////////////
// SUQWT: el tiempo de espera de clientes con SecureIdent verificado se guarda
// al cerrar y se recupera la siguiente sesion (solo clientes identificados,
// para que nadie pueda suplantar a otro y heredar su espera).
///////////////////////////////////////////////////////////////////////////////

namespace
{
	struct SSavedWait
	{
		uint32 uWaitSec;
		uint32 uSavedAt;
	};
	std::map<std::string, SSavedWait> s_mapSUQWT;
	bool s_bSUQWTLoaded = false;
	const uint32 SUQWT_MAX_WAIT_SEC = 2 * 24 * 3600;	// nunca mas de 2 dias de espera
	const uint32 SUQWT_EXPIRE_SEC = 3 * 24 * 3600;		// olvidar entradas de mas de 3 dias

	void SUQWT_Load()
	{
		if (s_bSUQWTLoaded)
			return;
		s_bSUQWTLoaded = true;
		FILE *fp = _tfsopen(ConfigFile(_T("fenix_suqwt.dat")), _T("r"), _SH_DENYWR);
		if (fp == NULL)
			return;
		const uint32 uNow = static_cast<uint32>(time(NULL));
		char szHash[64];
		unsigned long uWait, uSaved;
		while (fscanf(fp, "%40s %lu %lu", szHash, &uWait, &uSaved) == 3) {
			uchar abyHash[MDX_DIGEST_SIZE];
			if (strlen(szHash) != 32 || !strmd4(CString(szHash), abyHash))
				continue;
			if (uSaved > uNow || uNow - uSaved > SUQWT_EXPIRE_SEC || uWait == 0)
				continue;
			s_mapSUQWT[HashKey(abyHash)] = SSavedWait{ min(static_cast<uint32>(uWait), SUQWT_MAX_WAIT_SEC), static_cast<uint32>(uSaved) };
		}
		fclose(fp);
	}

	void SUQWT_Save()
	{
		if (!s_bSUQWTLoaded)
			SUQWT_Load();
		const uint32 uNow = static_cast<uint32>(time(NULL));
		const DWORD dwNow = ::GetTickCount();
		if (theApp.uploadqueue != NULL) {
			for (POSITION pos = theApp.uploadqueue->GetFirstFromWaitingList(); pos != NULL;) {
				const CUpDownClient *pClient = theApp.uploadqueue->GetNextFromWaitingList(pos);
				CClientCredits *pCredits = pClient ? pClient->Credits() : NULL;
				if (pCredits == NULL || pCredits->GetCurrentIdentState(pClient->GetIP()) != IS_IDENTIFIED)
					continue;
				const DWORD dwStart = pClient->GetWaitStartTime();
				if (dwStart == 0 || dwNow - dwStart < SEC2MS(60))
					continue;
				const uint32 uWait = min(static_cast<uint32>((dwNow - dwStart) / SEC2MS(1)), SUQWT_MAX_WAIT_SEC);
				s_mapSUQWT[HashKey(pCredits->GetKey())] = SSavedWait{ uWait, uNow };
			}
		}
		const CString strPath(ConfigFile(_T("fenix_suqwt.dat")));
		const CString strTmp(strPath + _T(".tmp"));
		FILE *fp = _tfsopen(strTmp, _T("w"), _SH_DENYWR);
		if (fp == NULL)
			return;
		for (std::map<std::string, SSavedWait>::const_iterator it = s_mapSUQWT.begin(); it != s_mapSUQWT.end(); ++it) {
			if (uNow - it->second.uSavedAt > SUQWT_EXPIRE_SEC)
				continue;
			const CStringA strHash(md4str(reinterpret_cast<const uchar*>(it->first.data())));
			fprintf(fp, "%s %lu %lu\n", (LPCSTR)strHash, static_cast<unsigned long>(it->second.uWaitSec), static_cast<unsigned long>(it->second.uSavedAt));
		}
		fclose(fp);
		::MoveFileEx(strTmp, strPath, MOVEFILE_REPLACE_EXISTING);
	}
}

DWORD FenixSUQWT_AdjustSecureWaitStart(const CClientCredits *pCredits, DWORD dwCurrentStart)
{
	if (!FM(FM_SUQWT) || pCredits == NULL || dwCurrentStart == 0)
		return dwCurrentStart;
	SUQWT_Load();
	if (s_mapSUQWT.empty())
		return dwCurrentStart;
	std::map<std::string, SSavedWait>::iterator it = s_mapSUQWT.find(HashKey(pCredits->GetKey()));
	if (it == s_mapSUQWT.end())
		return dwCurrentStart;
	DWORD dwSaved = SEC2MS(it->second.uWaitSec);
	s_mapSUQWT.erase(it);
	const DWORD dwNow = ::GetTickCount();
	if (dwSaved >= dwNow)
		dwSaved = dwNow - 1;
	if (dwSaved <= dwNow - dwCurrentStart)
		return dwCurrentStart;	// ya lleva mas tiempo esperando en esta sesion
	if (thePrefs.GetVerbose())
		AddDebugLogLine(false, _T("SUQWT: recuperados %s de espera en cola"), (LPCTSTR)CastSecondsToHM(dwSaved / SEC2MS(1)));
	return dwNow - dwSaved;
}

///////////////////////////////////////////////////////////////////////////////
// QuickStart: durante los 10 primeros minutos tras conectar se permiten mas
// conexiones totales y por cada 5 segundos, para encontrar fuentes antes.
///////////////////////////////////////////////////////////////////////////////

namespace
{
	DWORD s_dwQuickStartBegin = 0;
	bool s_bQuickStartDone = false;
	const DWORD QUICKSTART_DURATION = MIN2MS(10);

	void QuickStart_Tick()
	{
		if (!FM(FM_QUICKSTART) || s_bQuickStartDone)
			return;
		if (s_dwQuickStartBegin == 0) {
			if (theApp.IsConnected()) {
				s_dwQuickStartBegin = ::GetTickCount();
				AddLogLine(false, _T("QuickStart activo durante 10 minutos"));
			}
		} else if (::GetTickCount() - s_dwQuickStartBegin >= QUICKSTART_DURATION) {
			s_bQuickStartDone = true;
			AddLogLine(false, _T("QuickStart terminado, se vuelve a los limites normales"));
		}
	}
}

bool FenixQuickStart_IsActive()
{
	return FM(FM_QUICKSTART) && !s_bQuickStartDone && s_dwQuickStartBegin != 0
		&& ::GetTickCount() - s_dwQuickStartBegin < QUICKSTART_DURATION;
}

UINT FenixQuickStart_MaxConnections(UINT uConfigured)
{
	if (!FenixQuickStart_IsActive())
		return uConfigured;
	return max(uConfigured, min(uConfigured * 2, 1000u));
}

UINT FenixQuickStart_MaxConPerFive(UINT uConfigured)
{
	if (!FenixQuickStart_IsActive())
		return uConfigured;
	return max(uConfigured, min(uConfigured * 3, 200u));
}

///////////////////////////////////////////////////////////////////////////////
// Cache de fuentes: las fuentes que llegan cuando un archivo ya tiene el maximo
// se guardan (hasta 300 por archivo, 45 minutos) y se usan cuando baja el numero.
///////////////////////////////////////////////////////////////////////////////

namespace
{
	struct SCachedSource
	{
		uint32 userid;
		uint16 port;
		uint32 serverip;
		uint16 serverport;
		uint8 byCrypt;
		bool bHasHash;
		uchar abyHash[MDX_DIGEST_SIZE];
		DWORD dwAdded;
	};
	std::map<const void*, std::vector<SCachedSource>> s_mapSourceCache;
	const size_t SOURCECACHE_MAX = 300;
	const DWORD SOURCECACHE_EXPIRE = MIN2MS(45);

	void SourceCache_Feed()
	{
		if (s_mapSourceCache.empty())
			return;
		const DWORD dwNow = ::GetTickCount();
		POSITION pos = NULL;
		for (INT_PTR i = theApp.downloadqueue->GetFileCount(); --i >= 0;) {
			CPartFile *pFile = theApp.downloadqueue->GetFileNext(pos);
			if (pFile == NULL)
				break;
			std::map<const void*, std::vector<SCachedSource>>::iterator it = s_mapSourceCache.find(pFile);
			if (it == s_mapSourceCache.end())
				continue;
			std::vector<SCachedSource> &vec = it->second;
			for (size_t j = vec.size(); j-- > 0;)
				if (dwNow - vec[j].dwAdded > SOURCECACHE_EXPIRE)
					vec.erase(vec.begin() + j);
			if (pFile->IsStopped() || (pFile->GetStatus() != PS_READY && pFile->GetStatus() != PS_EMPTY)) {
				if (vec.empty())
					s_mapSourceCache.erase(it);
				continue;
			}
			UINT uAdded = 0;
			while (!vec.empty() && pFile->GetMaxSources() > pFile->GetSourceCount() && uAdded < 50) {
				const SCachedSource src = vec.back();
				vec.pop_back();
				if (!::IsLowID(src.userid) && (theApp.ipfilter->IsFiltered(src.userid) || theApp.clientlist->IsBannedClient(src.userid)))
					continue;
				if (!CPartFile::CanAddSource(src.userid, src.port, src.serverip, src.serverport))
					continue;
				CUpDownClient *pNew = new CUpDownClient(pFile, src.port, src.userid, src.serverip, src.serverport, true);
				pNew->SetConnectOptions(src.byCrypt, true, false);
				if (src.bHasHash)
					pNew->SetUserHash(src.abyHash);
				theApp.downloadqueue->CheckAndAddSource(pFile, pNew);
				++uAdded;
			}
			if (uAdded && thePrefs.GetVerbose())
				AddDebugLogLine(false, _T("SourceCache: %u fuentes recuperadas para %s"), uAdded, (LPCTSTR)pFile->GetFileName());
			if (vec.empty())
				s_mapSourceCache.erase(it);
		}
	}
}

bool FenixSourceCache_Add(CPartFile *pFile, uint32 userid, uint16 port, uint32 serverip, uint16 serverport, uint8 byCryptOptions, const uchar *pUserHash)
{
	if (!FM(FM_SOURCECACHE) || pFile == NULL)
		return false;
	std::vector<SCachedSource> &vec = s_mapSourceCache[pFile];
	if (vec.size() >= SOURCECACHE_MAX)
		return false;
	for (size_t j = 0; j < vec.size(); ++j)
		if (vec[j].userid == userid && vec[j].port == port)
			return true;
	SCachedSource src = {};
	src.userid = userid;
	src.port = port;
	src.serverip = serverip;
	src.serverport = serverport;
	src.byCrypt = byCryptOptions;
	src.bHasHash = (pUserHash != NULL);
	if (pUserHash)
		md4cpy(src.abyHash, pUserHash);
	src.dwAdded = ::GetTickCount();
	vec.push_back(src);
	return true;
}

///////////////////////////////////////////////////////////////////////////////
// Anti-leech por comportamiento (no por nombre de mod ni comunidad):
//  - ladron de nick: usa nuestro propio nick sin ser nosotros;
//  - bloqueo de slots: recibe slot 3 veces y no descarga nada (1 h sin slot).
///////////////////////////////////////////////////////////////////////////////

namespace
{
	struct SSlotBlocker
	{
		UINT uCount;
		DWORD dwLast;
	};
	std::map<std::string, SSlotBlocker> s_mapSlotBlockers;
	const DWORD SLOTBLOCKER_PENALTY = HR2MS(1);
	const UINT SLOTBLOCKER_LIMIT = 3;

	// Un nick comun (el de fabrica, una web, el nombre del programa) lo comparten
	// muchos usuarios honrados: que alguien lo lleve no prueba nada.
	bool IsDistinctiveNick(CString strNick)
	{
		strNick.Trim();
		strNick.MakeLower();
		if (strNick.GetLength() < 6)
			return false;
		static LPCTSTR const s_apszCommon[] = { _T("emule"), _T("e-mule"), _T("edonkey"), _T("fenix"), _T("http"), _T("www."), _T("user"), _T("usuario"), _T("anonym"), _T("anonim") };
		for (size_t i = 0; i < _countof(s_apszCommon); ++i)
			if (strNick.Find(s_apszCommon[i]) >= 0)
				return false;
		return true;
	}

	bool IsNickThief(const CUpDownClient *pClient)
	{
		LPCTSTR pszName = pClient->GetUserName();
		const CString &strOwn(thePrefs.GetUserNick());
		if (pszName == NULL || pClient->IsFriend() || !IsDistinctiveNick(strOwn))
			return false;
		if (md4equ(pClient->GetUserHash(), thePrefs.GetUserHash()))
			return false;
		CString strName(pszName);
		CString strNick(strOwn);
		strName.MakeLower();
		strNick.MakeLower();
		return strName.Find(strNick) >= 0;
	}
}

bool FenixAntiLeech_IsLeecher(const CUpDownClient *pClient)
{
	if (!FM(FM_ANTILEECH) || pClient == NULL)
		return false;
	if (IsNickThief(pClient))
		return true;
	if (s_mapSlotBlockers.empty())
		return false;
	std::map<std::string, SSlotBlocker>::const_iterator it = s_mapSlotBlockers.find(HashKey(pClient->GetUserHash()));
	return it != s_mapSlotBlockers.end() && it->second.uCount >= SLOTBLOCKER_LIMIT
		&& ::GetTickCount() - it->second.dwLast < SLOTBLOCKER_PENALTY;
}

void FenixAntiLeech_OnUploadEnded(const CUpDownClient *pClient, bool bEarlyAbort)
{
	if (!FM(FM_ANTILEECH) || pClient == NULL || bEarlyAbort)
		return;
	if (pClient->GetSessionUp() >= 1024 || pClient->GetUpStartTimeDelay() < SEC2MS(60))
		return;
	SSlotBlocker &entry = s_mapSlotBlockers[HashKey(pClient->GetUserHash())];
	const DWORD dwNow = ::GetTickCount();
	if (entry.uCount > 0 && dwNow - entry.dwLast > SLOTBLOCKER_PENALTY)
		entry.uCount = 0;
	++entry.uCount;
	entry.dwLast = dwNow;
	if (entry.uCount == SLOTBLOCKER_LIMIT)
		AddDebugLogLine(false, _T("Anti-leech: %s bloquea slots sin descargar, sin slot durante 1 hora"), (LPCTSTR)pClient->DbgGetClientInfo());
}

///////////////////////////////////////////////////////////////////////////////
// Barras de difusion: bytes pedidos por parte en esta sesion.
///////////////////////////////////////////////////////////////////////////////

namespace
{
	std::map<const void*, std::vector<uint64>> s_mapSpread;
}

void FenixSpread_AddRequested(const CKnownFile *pFile, uint64 uStart, uint64 uEnd)
{
	if (!FM(FM_SPREADBARS) || pFile == NULL || uEnd <= uStart || pFile->GetPartCount() == 0)
		return;
	std::vector<uint64> &vec = s_mapSpread[pFile];
	if (vec.size() != pFile->GetPartCount())
		vec.assign(pFile->GetPartCount(), 0);
	while (uStart < uEnd) {
		const UINT uPart = static_cast<UINT>(uStart / PARTSIZE);
		if (uPart >= vec.size())
			break;
		const uint64 uPartEnd = min(static_cast<uint64>(uPart + 1) * PARTSIZE, uEnd);
		vec[uPart] += uPartEnd - uStart;
		uStart = uPartEnd;
	}
}

float FenixSpread_GetAverage(const CKnownFile *pFile)
{
	std::map<const void*, std::vector<uint64>>::const_iterator it = s_mapSpread.find(pFile);
	if (it == s_mapSpread.end() || (uint64)pFile->GetFileSize() == 0)
		return 0.0f;
	uint64 uTotal = 0;
	for (size_t i = 0; i < it->second.size(); ++i)
		uTotal += it->second[i];
	return static_cast<float>(static_cast<double>(uTotal) / static_cast<double>((uint64)pFile->GetFileSize()));
}

void FenixSpread_Draw(const CKnownFile *pFile, CDC &dc, const RECT &rc)
{
	const int iWidth = rc.right - rc.left;
	if (iWidth <= 0 || pFile == NULL || pFile->GetPartCount() == 0)
		return;
	std::map<const void*, std::vector<uint64>>::const_iterator it = s_mapSpread.find(pFile);
	const COLORREF crEmpty = RGB(104, 104, 104);
	if (it == s_mapSpread.end()) {
		dc.FillSolidRect(&rc, crEmpty);
		return;
	}
	const std::vector<uint64> &vec = it->second;
	const UINT uParts = static_cast<UINT>(vec.size());
	const uint64 uFileSize = (uint64)pFile->GetFileSize();
	for (int x = 0; x < iWidth; ++x) {
		const UINT uPart = static_cast<UINT>((static_cast<uint64>(x) * uParts) / iWidth);
		const uint64 uPartStart = static_cast<uint64>(uPart) * PARTSIZE;
		const uint64 uPartLen = min(PARTSIZE, uFileSize - uPartStart);
		const double dCopies = uPartLen ? static_cast<double>(vec[uPart]) / static_cast<double>(uPartLen) : 0.0;
		COLORREF cr;
		if (dCopies <= 0.0)
			cr = crEmpty;
		else {
			// 0..4 copias: de azul claro a azul intenso
			const double f = min(dCopies, 4.0) / 4.0;
			cr = RGB(static_cast<int>(170 - 170 * f), static_cast<int>(210 - 120 * f), 255);
		}
		dc.FillSolidRect(rc.left + x, rc.top, 1, rc.bottom - rc.top, cr);
	}
}

///////////////////////////////////////////////////////////////////////////////
// STN: a quien pide un archivo completo solo se le anuncian las partes que le
// faltan. Nunca se ocultan partes que necesita.
///////////////////////////////////////////////////////////////////////////////

void FenixSTN_WriteCompleteFileStatus(const CKnownFile *pFile, const CUpDownClient *pClient, CSafeMemFile &data)
{
	// HideOS por partes tiene prioridad si oculta algo
	if (pFile != NULL && !pFile->IsPartFile() && pFile->FenixWritePartStatus(data, pClient))
		return;
	const uint8 *pStatus = pClient ? pClient->GetUpPartStatus() : NULL;
	if (!FM(FM_STN) || pFile == NULL || pFile->IsPartFile() || pStatus == NULL
		|| pClient->GetUpPartCount() != pFile->GetPartCount()
		|| pClient->GetUploadFileID() == NULL || !md4equ(pClient->GetUploadFileID(), pFile->GetFileHash()))
	{
		data.WriteUInt16(0);
		return;
	}
	const UINT uParts = pFile->GetPartCount();
	UINT uNeeded = 0;
	for (UINT i = 0; i < uParts; ++i)
		uNeeded += static_cast<UINT>(!pStatus[i]);
	if (uNeeded == 0 || uNeeded == uParts) {
		data.WriteUInt16(0);
		return;
	}
	const uint16 uED2KParts = pFile->GetED2KPartCount();
	data.WriteUInt16(uED2KParts);
	for (UINT uPart = 0; uPart < uED2KParts;) {
		uint8 towrite = 0;
		for (UINT i = 0; i < 8 && uPart < uED2KParts; ++i, ++uPart)
			if (uPart < uParts && !pStatus[uPart])
				towrite |= 1 << i;
		data.WriteUInt8(towrite);
	}
}

///////////////////////////////////////////////////////////////////////////////
// PayBackFirst: clientes identificados que nos han dado al menos 10 MB mas de
// lo que les hemos dado pasan delante en la cola.
///////////////////////////////////////////////////////////////////////////////

bool FenixPBF_IsPayBackClient(const CUpDownClient *pClient)
{
	if (!FM(FM_PAYBACKFIRST) || pClient == NULL)
		return false;
	const CClientCredits *pCredits = pClient->Credits();
	if (pCredits == NULL || pCredits->GetCurrentIdentState(pClient->GetIP()) != IS_IDENTIFIED)
		return false;
	return pCredits->GetDownloadedTotal() > pCredits->GetUploadedTotal() + 10ull * 1024 * 1024;
}

///////////////////////////////////////////////////////////////////////////////
// Release bonus
///////////////////////////////////////////////////////////////////////////////

float FenixReleaseBonus_Apply(const CKnownFile *pFile, float fBaseValue)
{
	if (FM(FM_RELEASEBONUS) && pFile != NULL && !pFile->IsPartFile() && pFile->FenixIsUserRelease())
		return fBaseValue + 12.0f * 3600.0f;
	return fBaseValue;
}

///////////////////////////////////////////////////////////////////////////////
// FTM: si la mayoria de fuentes usa otro nombre (misma extension) y el usuario
// no ha renombrado la descarga, se adopta ese nombre.
///////////////////////////////////////////////////////////////////////////////

namespace
{
	std::set<std::string> s_setUserRenamed;
	bool s_bFTMLoaded = false;

	void FTM_Load()
	{
		if (s_bFTMLoaded)
			return;
		s_bFTMLoaded = true;
		FILE *fp = _tfsopen(ConfigFile(_T("fenix_ftm.dat")), _T("r"), _SH_DENYWR);
		if (fp == NULL)
			return;
		char szHash[64];
		while (fscanf(fp, "%40s", szHash) == 1) {
			uchar abyHash[MDX_DIGEST_SIZE];
			if (strlen(szHash) == 32 && strmd4(CString(szHash), abyHash))
				s_setUserRenamed.insert(HashKey(abyHash));
		}
		fclose(fp);
	}

	void FTM_Save()
	{
		if (!s_bFTMLoaded)
			return;
		FILE *fp = _tfsopen(ConfigFile(_T("fenix_ftm.dat")), _T("w"), _SH_DENYWR);
		if (fp == NULL)
			return;
		for (std::set<std::string>::const_iterator it = s_setUserRenamed.begin(); it != s_setUserRenamed.end(); ++it)
			fprintf(fp, "%s\n", (LPCSTR)CStringA(md4str(reinterpret_cast<const uchar*>(it->data()))));
		fclose(fp);
	}

	void FTM_Process()
	{
		FTM_Load();
		POSITION pos = NULL;
		for (INT_PTR i = theApp.downloadqueue->GetFileCount(); --i >= 0;) {
			CPartFile *pFile = theApp.downloadqueue->GetFileNext(pos);
			if (pFile == NULL)
				break;
			if (pFile->GetStatus() == PS_COMPLETE || pFile->GetStatus() == PS_COMPLETING || pFile->IsStopped())
				continue;
			if (s_setUserRenamed.find(HashKey(pFile->GetFileHash())) != s_setUserRenamed.end())
				continue;
			std::map<CString, std::pair<UINT, CString>> mapNames;
			UINT uNamed = 0;
			for (POSITION pos2 = pFile->srclist.GetHeadPosition(); pos2 != NULL;) {
				const CUpDownClient *pSrc = pFile->srclist.GetNext(pos2);
				const CString &strName(pSrc->GetClientFilename());
				if (strName.IsEmpty() || !IsValidEd2kString(strName))
					continue;
				CString strKey(strName);
				strKey.MakeLower();
				std::pair<UINT, CString> &entry = mapNames[strKey];
				if (entry.first++ == 0)
					entry.second = strName;
				++uNamed;
			}
			if (uNamed < 6)
				continue;
			const std::pair<UINT, CString> *pBest = NULL;
			for (std::map<CString, std::pair<UINT, CString>>::const_iterator it = mapNames.begin(); it != mapNames.end(); ++it)
				if (pBest == NULL || it->second.first > pBest->first)
					pBest = &it->second;
			if (pBest == NULL || pBest->first * 100 < uNamed * 60)
				continue;
			const CString &strBest(pBest->second);
			if (strBest.CompareNoCase(pFile->GetFileName()) == 0)
				continue;
			if (CString(::PathFindExtension(strBest)).CompareNoCase(::PathFindExtension(pFile->GetFileName())) != 0)
				continue;
			AddLogLine(false, _T("FTM: \"%s\" renombrado a \"%s\" (%u de %u fuentes)"), (LPCTSTR)pFile->GetFileName(), (LPCTSTR)strBest, pBest->first, uNamed);
			pFile->SetFileName(strBest, true);
			pFile->UpdateDisplayedInfo();
			pFile->SavePartFile();
		}
	}
}

void FenixFTM_MarkUserRenamed(const CPartFile *pFile)
{
	if (pFile == NULL)
		return;
	FTM_Load();
	if (s_setUserRenamed.insert(HashKey(pFile->GetFileHash())).second)
		FTM_Save();
}

///////////////////////////////////////////////////////////////////////////////
// Cola infinita (con un tope de seguridad de memoria)
///////////////////////////////////////////////////////////////////////////////

bool FenixInfiniteQueue_Accept(INT_PTR nWaiting)
{
	return FM(FM_INFINITEQUEUE) && nWaiting < 20000;
}

///////////////////////////////////////////////////////////////////////////////
// Actualizacion automatica de ipfilter.dat (en segundo plano)
///////////////////////////////////////////////////////////////////////////////

namespace
{
	volatile LONG s_lIPFilterReady = 0;
	volatile LONG s_lIPFilterRunning = 0;
	CString s_strIPFilterURL;
	CString s_strIPFilterDest;
	CString s_strIPFilterConfDir;
	const LPCTSTR IPFILTER_DEFAULT_URL = _T("http://upd.emule-security.org/ipfilter.zip");

	CString IPFilter_GetURL()
	{
		// primera URL usada en Preferencias > Seguridad, si existe
		CString strURL;
		FILE *fp = _tfsopen(ConfigFile(_T("AC_IPFilterUpdateURLs.dat")), _T("r, ccs=UNICODE"), _SH_DENYWR);
		if (fp != NULL) {
			TCHAR szLine[1024];
			while (_fgetts(szLine, _countof(szLine), fp) != NULL) {
				strURL = szLine;
				strURL.Trim();
				if (!strURL.IsEmpty())
					break;
			}
			fclose(fp);
		}
		if (strURL.Left(7).CompareNoCase(_T("http://")) != 0 && strURL.Left(8).CompareNoCase(_T("https://")) != 0)
			strURL = IPFILTER_DEFAULT_URL;
		return strURL;
	}

	// Solo se acepta un archivo cuyas lineas sean, en su mayoria, rangos de IP
	// (formato ipfilter.dat o PeerGuardian). Una pagina de error no lo es.
	bool IPFilter_LooksValid(LPCTSTR pszPath)
	{
		FILE *fp = _tfsopen(pszPath, _T("rb"), _SH_DENYWR);
		if (fp == NULL)
			return false;
		UINT uGood = 0, uLines = 0;
		char szLine[2048];
		while (fgets(szLine, _countof(szLine), fp) != NULL) {
			const char *p = szLine + strspn(szLine, " \t\r\n");
			if (*p == '\0' || *p == '#' || *p == '/')
				continue;
			++uLines;
			const char *pColon = strrchr(p, ':');
			for (int i = 0; i < 2; ++i) {
				const char *q = i ? (pColon ? pColon + 1 : NULL) : p;
				UINT a[8];
				if (q != NULL && sscanf(q, "%3u.%3u.%3u.%3u - %3u.%3u.%3u.%3u", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7]) == 8) {
					bool bOk = true;
					for (int j = 0; j < 8; ++j)
						bOk = bOk && a[j] <= 255;
					uGood += static_cast<UINT>(bOk);
					break;
				}
			}
		}
		fclose(fp);
		return uGood >= 10 && uGood >= uLines / 2;
	}

	// Guarda el filtro anterior (.bak) y conserva para siempre el primero que
	// habia (.original), por si era uno propio del usuario.
	bool IPFilter_Install(LPCTSTR pszNew)
	{
		if (!IPFilter_LooksValid(pszNew))
			return false;
		if (::PathFileExists(s_strIPFilterDest)) {
			::CopyFile(s_strIPFilterDest, s_strIPFilterDest + _T(".original"), TRUE);
			if (!::CopyFile(s_strIPFilterDest, s_strIPFilterDest + _T(".bak"), FALSE))
				return false;
		}
		return ::MoveFileEx(pszNew, s_strIPFilterDest, MOVEFILE_REPLACE_EXISTING) != FALSE;
	}

	UINT AFX_CDECL IPFilter_Thread(LPVOID)
	{
		const CString strTmp(s_strIPFilterConfDir + _T("ipfilter.download.tmp"));
		const CString strUnzip(s_strIPFilterConfDir + _T("ipfilter.unzip.tmp"));
		bool bOk = false;
		if (SUCCEEDED(::URLDownloadToFile(NULL, s_strIPFilterURL, strTmp, 0, NULL))) {
			CZIPFile zip;
			if (zip.Open(strTmp)) {
				CZIPFile::File *zfile = zip.GetFile(_T("ipfilter.dat"));
				if (zfile == NULL)
					zfile = zip.GetFile(_T("guarding.p2p"));
				if (zfile == NULL)
					zfile = zip.GetFile(_T("guardian.p2p"));
				if (zfile != NULL && zfile->Extract(strUnzip)) {
					zip.Close();
					bOk = IPFilter_Install(strUnzip);
				} else
					zip.Close();
				::DeleteFile(strTmp);
			} else {
				// .gz o texto sin comprimir
				CGZIPFile gz;
				if (gz.Open(strTmp)) {
					if (gz.Extract(strUnzip))
						bOk = IPFilter_Install(strUnzip);
					gz.Close();
				} else
					bOk = IPFilter_Install(strTmp);
				::DeleteFile(strTmp);
			}
		}
		::DeleteFile(strUnzip);
		::InterlockedExchange(&s_lIPFilterReady, bOk ? 1 : 2);
		::InterlockedExchange(&s_lIPFilterRunning, 0);
		return 0;
	}

	void IPFilter_StartIfNeeded()
	{
		if (!FM(FM_IPFILTERAUTO) || theApp.ipfilter == NULL)
			return;
		s_strIPFilterDest = CIPFilter::GetDefaultFilePath();
		struct _stat64 st;
		if (_tstat64(s_strIPFilterDest, &st) == 0 && time(NULL) - st.st_mtime < 7 * 24 * 3600)
			return;
		if (::InterlockedExchange(&s_lIPFilterRunning, 1) != 0)
			return;
		s_strIPFilterURL = IPFilter_GetURL();
		s_strIPFilterConfDir = thePrefs.GetMuleDirectory(EMULE_CONFIGDIR);
		AddLogLine(false, _T("Actualizando filtro IP desde %s"), (LPCTSTR)s_strIPFilterURL);
		if (AfxBeginThread(IPFilter_Thread, NULL, THREAD_PRIORITY_BELOW_NORMAL) == NULL)
			::InterlockedExchange(&s_lIPFilterRunning, 0);
	}
}

///////////////////////////////////////////////////////////////////////////////
// Ciclo de vida
///////////////////////////////////////////////////////////////////////////////

void FenixMejoras_OnStartupDone()
{
	Fenix_PreloadModDatabases();
	IPFilter_StartIfNeeded();
}

namespace
{
	void LanCast_Tick(); // definida mas abajo, junto a LanCast
}

void FenixMejoras_Tick1s()
{
	if (!AppRunning())
		return;
	static UINT s_uSeconds = 0;
	++s_uSeconds;

	QuickStart_Tick();
	LanCast_Tick();

	const LONG lIPFilterResult = ::InterlockedExchange(&s_lIPFilterReady, 0);
	if (lIPFilterResult == 2)
		AddLogLine(false, _T("Filtro IP no actualizado: la descarga ha fallado o no contiene una lista de IP. Se mantiene el actual."));
	if (lIPFilterResult == 1 && theApp.ipfilter != NULL) {
		const INT_PTR nRanges = theApp.ipfilter->LoadFromDefaultFile(false);
		AddLogLine(true, _T("Filtro IP actualizado: %Iu rangos"), static_cast<size_t>(nRanges));
	}

	if (s_uSeconds % 30 == 0) {
		if (FM(FM_SOURCECACHE))
			SourceCache_Feed();
		else
			s_mapSourceCache.clear();
	}
	if (s_uSeconds % 300 == 0 && FM(FM_FTM))
		FTM_Process();
	if (s_uSeconds % 3600 == 0) {
		const DWORD dwNow = ::GetTickCount();
		for (std::map<std::string, SSlotBlocker>::iterator it = s_mapSlotBlockers.begin(); it != s_mapSlotBlockers.end();)
			if (dwNow - it->second.dwLast > SLOTBLOCKER_PENALTY)
				it = s_mapSlotBlockers.erase(it);
			else
				++it;
		IPFilter_StartIfNeeded();
	}
}

///////////////////////////////////////////////////////////////////////////////
// LanCast (moosetea/Sivka): fuentes de la red local por multicast, solo si se activa
///////////////////////////////////////////////////////////////////////////////

namespace
{
	FenixLanCast *s_pLanCast = NULL;

	void LanCast_Tick()
	{
		const bool bEnabled = thePrefs.GetFenixLanCastEnabled();
		if (!bEnabled && s_pLanCast == NULL)
			return;
		if (s_pLanCast == NULL)
			s_pLanCast = new FenixLanCast();
		const uint32_t now = ::GetTickCount();
		std::vector<std::array<uint8_t, 16>> hashes;
		if (bEnabled && theApp.sharedfiles != NULL && s_pLanCast->NeedsHashSnapshot(now)) {
			CKnownFilesMap shared;
			theApp.sharedfiles->CopySharedFileMap(shared);
			for (POSITION pos = shared.GetStartPosition(); pos != NULL;) {
				CCKey key;
				CKnownFile *file = NULL;
				shared.GetNextAssoc(pos, key, file);
				if (file) {
					std::array<uint8_t, 16> hash;
					memcpy(hash.data(), file->GetFileHash(), hash.size());
					hashes.push_back(hash);
				}
			}
		}
		std::vector<FenixLanPeer> peers;
		s_pLanCast->Tick(bEnabled, thePrefs.GetPort(), now, hashes, peers);
		for (size_t i = 0; i < peers.size(); ++i) {
			CPartFile *file = theApp.downloadqueue->GetFileByID(peers[i].hash.data());
			if (file && (file->GetStatus() == PS_READY || file->GetStatus() == PS_EMPTY)) {
				CUpDownClient *source = new CUpDownClient(file, peers[i].tcpPort, peers[i].address, 0, 0, true);
				theApp.downloadqueue->CheckAndAddSource(file, source);
			}
		}
	}
}

void FenixMejoras_OnShutdown()
{
	if (s_pLanCast != NULL) {
		s_pLanCast->Stop();
		delete s_pLanCast;
		s_pLanCast = NULL;
	}
	if (FM(FM_SUQWT))
		SUQWT_Save();
}

void FenixMejoras_ForgetFile(const void *pFile)
{
	// Los hilos de hash destruyen archivos que nunca llegaron a estos mapas;
	// los mapas son solo del hilo principal.
	if (::GetCurrentThreadId() != theApp.m_nThreadID)
		return;
	s_mapSourceCache.erase(pFile);
	s_mapSpread.erase(pFile);
}
