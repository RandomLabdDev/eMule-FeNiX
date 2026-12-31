// Emule-Fenix "mejoras": funciones adaptadas de MorphXT, ScarAngel, Xtreme y Sivka.
// Cada una tiene su propio interruptor en Preferencias > Extended.
#pragma once

class CIni;
class CKnownFile;
class CPartFile;
class CUpDownClient;
class CSafeMemFile;
class CClientCredits;

enum EFenixMejora
{
	FM_SUQWT = 0,		// guardar tiempo de espera en cola entre sesiones (Morph/ScarAngel)
	FM_QUICKSTART,		// conexiones extra los primeros minutos (ScarAngel)
	FM_SOURCECACHE,		// guardar fuentes sobrantes para usarlas luego (Morph/Xtreme)
	FM_IPFILTERAUTO,	// actualizar ipfilter.dat automaticamente
	FM_ANTILEECH,		// analisis de comportamiento: ladron de nick, bloqueo de slots
	FM_SPREADBARS,		// barra de difusion en Compartidos (Morph)
	FM_STN,				// Share Only The Need (Morph)
	FM_PAYBACKFIRST,	// devolver primero a quien nos dio (Morph)
	FM_RELEASEBONUS,	// bonus de espera para archivos Release (ScarAngel/Sivka)
	FM_FTM,				// Follow The Majority: nombre de la mayoria (Morph)
	FM_INFINITEQUEUE,	// cola sin limite (Morph)
	FM_CATMASKS,		// mascaras avanzadas de AutoCat (Morph)
	FM_COUNT
};

bool	FM(EFenixMejora eWhat);
void	FM_Set(EFenixMejora eWhat, bool bOn);
LPCTSTR	FM_Label(EFenixMejora eWhat);
void	FenixMejoras_Load(CIni &ini);
void	FenixMejoras_Save(CIni &ini);

// llamado una vez por segundo desde el hilo principal
void	FenixMejoras_Tick1s();
// llamado al cerrar, antes de borrar listas de clientes
void	FenixMejoras_OnShutdown();
// llamado al terminar el arranque
void	FenixMejoras_OnStartupDone();
// llamado al destruir un archivo (CKnownFile/CPartFile)
void	FenixMejoras_ForgetFile(const void *pFile);

// SUQWT
DWORD	FenixSUQWT_AdjustSecureWaitStart(const CClientCredits *pCredits, DWORD dwCurrentStart);

// QuickStart
bool	FenixQuickStart_IsActive();
UINT	FenixQuickStart_MaxConnections(UINT uConfigured);
UINT	FenixQuickStart_MaxConPerFive(UINT uConfigured);

// SourceCache
bool	FenixSourceCache_Add(CPartFile *pFile, uint32 userid, uint16 port, uint32 serverip, uint16 serverport, uint8 byCryptOptions, const uchar *pUserHash);

// AntiLeech
bool	FenixAntiLeech_IsLeecher(const CUpDownClient *pClient);
void	FenixAntiLeech_OnUploadEnded(const CUpDownClient *pClient, bool bEarlyAbort);

// SpreadBars
void	FenixSpread_AddRequested(const CKnownFile *pFile, uint64 uStart, uint64 uEnd);
float	FenixSpread_GetAverage(const CKnownFile *pFile);
void	FenixSpread_Draw(const CKnownFile *pFile, CDC &dc, const RECT &rc);

// STN: escribe el estado de un archivo completo (0 = todo disponible)
void	FenixSTN_WriteCompleteFileStatus(const CKnownFile *pFile, const CUpDownClient *pClient, CSafeMemFile &data);

// PayBackFirst
bool	FenixPBF_IsPayBackClient(const CUpDownClient *pClient);

// ReleaseBonus
float	FenixReleaseBonus_Apply(const CKnownFile *pFile, float fBaseValue);

// FTM
void	FenixFTM_MarkUserRenamed(const CPartFile *pFile);

// Cola infinita
bool	FenixInfiniteQueue_Accept(INT_PTR nWaiting);
