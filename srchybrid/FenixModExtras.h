// Emule-Fenix: funciones extra de los mods (ScarAngel, Xtreme, Sivka, endgame).
// GPL-2.0-or-later.
#pragma once

class CPartFile;

namespace FenixExtras
{
	// ScarAngel
	int		GetGlobalHardLimit();			// 0 = desactivado
	void	SetGlobalHardLimit(int iValue);
	bool	GetSpreadReask();
	void	SetSpreadReask(bool bOn);
	// Xtreme: analizador de clientes
	bool	GetAnalyzer();
	void	SetAnalyzer(bool bOn);
	bool	GetAnalyzerBan();
	void	SetAnalyzerBan(bool bOn);
	// Sivka: valores globales de limpieza automatica de fuentes
	bool	GetDropNNS();
	void	SetDropNNS(bool bOn);
	bool	GetDropFQ();
	void	SetDropFQ(bool bOn);
	bool	GetDropHQR();
	void	SetDropHQR(bool bOn);
	int		GetHQRLimit();
	void	SetHQRLimit(int iValue);
	int		GetDropInterval();				// minutos
	void	SetDropInterval(int iValue);
	// Endgame
	bool	GetEndgame();
	void	SetEndgame(bool bOn);
	int		GetEndgameMB();
	void	SetEndgameMB(int iValue);

	UINT	ApplyGlobalHardLimit(UINT uLimit);
	DWORD	ReaskJitter(const void *pClient);

	// Sivka por archivo. iWhich: 0 NNS, 1 cola llena, 2 QR alto.
	// Valor: -1 = usar el global, 0 = no, 1 = si.
	enum { DROP_NNS = 0, DROP_FQ, DROP_HQR, DROP_COUNT };
	int		GetFileDrop(const uchar *hash, int iWhich);
	void	SetFileDrop(const uchar *hash, int iWhich, int iValue);
	int		GetFileHQR(const uchar *hash);	// 0 = usar el global
	void	SetFileHQR(const uchar *hash, int iValue);
	bool	EffectiveDrop(const uchar *hash, int iWhich);
	int		EffectiveHQR(const uchar *hash);
}
