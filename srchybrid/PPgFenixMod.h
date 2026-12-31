// Emule-Fenix: una pagina de Preferencias para Emule-Fenix y otra por mod (Xtreme,
// MorphXT, ScarAngel, Sivka, EastShare/emulEspana), debajo de "Opciones adicionales".
#pragma once
#include "TreeOptionsCtrlEx.h"
#include <vector>

enum EFenixModPage
{
	FMP_FENIX = 0,
	FMP_XTREME,
	FMP_MORPHXT,
	FMP_SCARANGEL,
	FMP_SIVKA,
	FMP_EASTSHARE,
	FMP_COUNT
};

class CPPgFenixMod : public CPropertyPage
{
	DECLARE_DYNAMIC(CPPgFenixMod)

	enum
	{
		IDD = IDD_PPG_FENIXMOD
	};

public:
	explicit CPPgFenixMod(EFenixModPage ePage = FMP_FENIX);

	void SetModPage(EFenixModPage ePage);
	EFenixModPage GetModPage() const		{ return m_ePage; }
	LPCTSTR GetModTitle() const;
	LPCTSTR GetModIcon() const;
	void Localize();

	struct SEntry
	{
		int iKind;					// 0 casilla, 1 numero, 2 prioridad de proceso, 3 texto informativo
		LPCTSTR pszLabel;
		bool (*pfnGetBool)();
		void (*pfnSetBool)(bool);
		int (*pfnGetInt)();
		void (*pfnSetInt)(int);
		int iMin;
		int iMax;
		HTREEITEM hItem;
	};

protected:
	EFenixModPage m_ePage;
	CTreeOptionsCtrlEx m_ctrlTreeOptions;
	std::vector<SEntry> m_aEntries;
	HTREEITEM m_htiPrioNormal;
	HTREEITEM m_htiPrioAbove;
	HTREEITEM m_htiPrioHigh;
	bool m_bTreeBuilt;
	CString m_strTitle;
	CFont m_fontLarge;

	void BuildEntries();
	void BuildTree();
	void LoadValues();

	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	virtual BOOL OnApply();
	virtual BOOL OnKillActive();

	DECLARE_MESSAGE_MAP()
	afx_msg LRESULT OnTreeOptsCtrlNotify(WPARAM wParam, LPARAM lParam);
	afx_msg void OnDestroy();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	void LayoutControls();
};
