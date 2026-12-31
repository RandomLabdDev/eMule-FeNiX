// Emule-Fenix: una pagina de Preferencias por mod. GPL-2.0-or-later.
#include "stdafx.h"
#include "emule.h"
#include "PPgFenixMod.h"
#include "Preferences.h"
#include "FenixMejoras.h"
#include "OtherFunctions.h"
#include "UserMsgs.h"
#include "FenixModExtras.h"
#include "PPgTweaks.h"
#include "FenixTheme.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

namespace
{
	template<int N> bool FMGet()			{ return FM(static_cast<EFenixMejora>(N)); }
	template<int N> void FMSet(bool bOn)	{ FM_Set(static_cast<EFenixMejora>(N), bOn); }

	CPPgFenixMod::SEntry Check(LPCTSTR pszLabel, bool (*pfnGet)(), void (*pfnSet)(bool))
	{
		CPPgFenixMod::SEntry e = {};
		e.iKind = 0;
		e.pszLabel = pszLabel;
		e.pfnGetBool = pfnGet;
		e.pfnSetBool = pfnSet;
		return e;
	}

	template<int N> CPPgFenixMod::SEntry Mejora()
	{
		return Check(FM_Label(static_cast<EFenixMejora>(N)), &FMGet<N>, &FMSet<N>);
	}

	CPPgFenixMod::SEntry Number(LPCTSTR pszLabel, int (*pfnGet)(), void (*pfnSet)(int), int iMin, int iMax)
	{
		CPPgFenixMod::SEntry e = {};
		e.iKind = 1;
		e.pszLabel = pszLabel;
		e.pfnGetInt = pfnGet;
		e.pfnSetInt = pfnSet;
		e.iMin = iMin;
		e.iMax = iMax;
		return e;
	}

	CPPgFenixMod::SEntry Info(LPCTSTR pszLabel)
	{
		CPPgFenixMod::SEntry e = {};
		e.iKind = 3;
		e.pszLabel = pszLabel;
		return e;
	}

	CPPgFenixMod::SEntry ProcessPriority()
	{
		CPPgFenixMod::SEntry e = {};
		e.iKind = 2;
		e.pszLabel = _T("Prioridad del proceso de eMule");
		return e;
	}
}

IMPLEMENT_DYNAMIC(CPPgFenixMod, CPropertyPage)

BEGIN_MESSAGE_MAP(CPPgFenixMod, CPropertyPage)
	ON_MESSAGE(UM_TREEOPTSCTRL_NOTIFY, OnTreeOptsCtrlNotify)
	ON_WM_DESTROY()
	ON_WM_SIZE()
END_MESSAGE_MAP()

CPPgFenixMod::CPPgFenixMod(EFenixModPage ePage)
	: CPropertyPage(CPPgFenixMod::IDD)
	, m_ePage(ePage)
	, m_htiPrioNormal()
	, m_htiPrioAbove()
	, m_htiPrioHigh()
	, m_bTreeBuilt()
{
	SetModPage(ePage);
}

void CPPgFenixMod::SetModPage(EFenixModPage ePage)
{
	m_ePage = ePage;
	m_strTitle = GetModTitle();
	m_psp.dwFlags |= PSP_USETITLE;
	m_psp.dwFlags &= ~PSP_HASHELP;
	m_psp.pszTitle = m_strTitle;
	BuildEntries();
}

LPCTSTR CPPgFenixMod::GetModTitle() const
{
	switch (m_ePage) {
	case FMP_FENIX:		return _T("Emule-Fenix");
	case FMP_XTREME:	return _T("Xtreme");
	case FMP_MORPHXT:	return _T("MorphXT");
	case FMP_SCARANGEL:	return _T("ScarAngel");
	case FMP_SIVKA:		return _T("Sivka");
	default:			return _T("EastShare / emulEspa\u00F1a");
	}
}

LPCTSTR CPPgFenixMod::GetModIcon() const
{
	switch (m_ePage) {
	case FMP_FENIX:		return _T("AAAEMULEAPP");
	case FMP_XTREME:	return _T("FENIX_XTREME");
	case FMP_MORPHXT:	return _T("FENIX_MORPH");
	case FMP_SCARANGEL:	return _T("FENIX_SCARANGEL");
	case FMP_SIVKA:		return _T("FENIX_SIVKA");
	default:			return _T("FENIX_ESPANA");
	}
}

void CPPgFenixMod::BuildEntries()
{
	m_aEntries.clear();
	switch (m_ePage) {
	case FMP_FENIX:
		m_aEntries.push_back(Info(_T("Opciones propias de Emule-Fenix 0.72a")));
		m_aEntries.push_back(Check(_T("Modo oscuro"), &CPreferences::GetFenixDarkMode, &CPreferences::SetFenixDarkMode));
		m_aEntries.push_back(Check(_T("Textos y filas de descargas grandes para alta resoluci\u00F3n"), &CPreferences::GetFenixLargeDownloadRows, &CPreferences::SetFenixLargeDownloadRows));
		m_aEntries.push_back(Check(_T("Copia de seguridad autom\u00E1tica al salir"), &CPreferences::GetFenixAutoBackup, &CPreferences::SetFenixAutoBackup));
		m_aEntries.push_back(Check(_T("Doble copia de seguridad de la configuraci\u00F3n"), &CPreferences::GetFenixDoubleBackup, &CPreferences::SetFenixDoubleBackup));
		m_aEntries.push_back(Check(_T("Modo endgame: liberar fuentes muy lentas en los \u00FAltimos bloques"), &FenixExtras::GetEndgame, &FenixExtras::SetEndgame));
		m_aEntries.push_back(Number(_T("MB restantes para activar el endgame"), &FenixExtras::GetEndgameMB, &FenixExtras::SetEndgameMB, 1, 2000));
		break;
	case FMP_XTREME:
		m_aEntries.push_back(Info(_T("Funciones adaptadas de eMule Xtreme 8.1 (Xman)")));
		m_aEntries.push_back(ProcessPriority());
		m_aEntries.push_back(Check(_T("Cr\u00E9ditos Xtreme y clases de cola de subida"), &CPreferences::GetFenixXtremeUploadEnabled, &CPreferences::SetFenixXtremeUploadEnabled));
		m_aEntries.push_back(Check(_T("NAFC: ajustar la subida al tr\u00E1fico real del adaptador de red"), &CPreferences::GetFenixNAFCEnabled, &CPreferences::SetFenixNAFCEnabled));
		m_aEntries.push_back(Check(_T("DLP anti-leecher (por mod y programa, nunca por nick)"), &CPreferences::GetFenixDLPEnabled, &CPreferences::SetFenixDLPEnabled));
		m_aEntries.push_back(Mejora<FM_ANTILEECH>());
		m_aEntries.push_back(Mejora<FM_SOURCECACHE>());
		m_aEntries.push_back(Mejora<FM_IPFILTERAUTO>());
		m_aEntries.push_back(Check(_T("Analizador de clientes: detectar a quien abusa del intercambio de fuentes"), &FenixExtras::GetAnalyzer, &FenixExtras::SetAnalyzer));
		m_aEntries.push_back(Check(_T("Analizador: banear a los detectados (si no, solo se anotan en el registro)"), &FenixExtras::GetAnalyzerBan, &FenixExtras::SetAnalyzerBan));
		break;
	case FMP_MORPHXT:
		m_aEntries.push_back(Info(_T("Funciones adaptadas de MorphXT 12.6 (el estilo visual Morph est\u00E1 en Opciones adicionales)")));
		m_aEntries.push_back(Check(_T("MorphShare: impulso para archivos Release"), &CPreferences::GetFenixMorphShareEnabled, &CPreferences::SetFenixMorphShareEnabled));
		m_aEntries.push_back(Mejora<FM_SUQWT>());
		m_aEntries.push_back(Mejora<FM_PAYBACKFIRST>());
		m_aEntries.push_back(Mejora<FM_STN>());
		m_aEntries.push_back(Mejora<FM_SPREADBARS>());
		m_aEntries.push_back(Mejora<FM_FTM>());
		m_aEntries.push_back(Mejora<FM_INFINITEQUEUE>());
		m_aEntries.push_back(Mejora<FM_CATMASKS>());
		m_aEntries.push_back(Check(_T("Colores y texto seminegrita MorphXT"), &CPreferences::GetFenixMorphDesignColors, &CPreferences::SetFenixMorphDesignColors));
		m_aEntries.push_back(Check(_T("Pesta\u00F1as compactas estilo MorphXT"), &CPreferences::GetFenixMorphCompactTabs, &CPreferences::SetFenixMorphCompactTabs));
		m_aEntries.push_back(Info(_T("Filtro de vista por fuentes y A4AF por categor\u00EDa: en Editar categor\u00EDa")));
		break;
	case FMP_SCARANGEL:
		m_aEntries.push_back(Info(_T("Funciones adaptadas de ScarAngel 4.2")));
		m_aEntries.push_back(Check(_T("PowerShare y opciones avanzadas por archivo"), &CPreferences::GetFenixFileAdvancedEnabled, &CPreferences::SetFenixFileAdvancedEnabled));
		m_aEntries.push_back(Check(_T("HideOS: ocultar partes ya muy repartidas"), &CPreferences::GetFenixHideOSEnabled, &CPreferences::SetFenixHideOSEnabled));
		m_aEntries.push_back(Mejora<FM_QUICKSTART>());
		m_aEntries.push_back(Mejora<FM_RELEASEBONUS>());
		m_aEntries.push_back(Number(_T("L\u00EDmite global de fuentes, repartido entre descargas activas (0 = no)"), &FenixExtras::GetGlobalHardLimit, &FenixExtras::SetGlobalHardLimit, 0, 50000));
		m_aEntries.push_back(Check(_T("Repartir las preguntas a las fuentes en el tiempo (spread reask)"), &FenixExtras::GetSpreadReask, &FenixExtras::SetSpreadReask));
		break;
	case FMP_SIVKA:
		m_aEntries.push_back(Info(_T("Funciones adaptadas de Sivka 19b1")));
		m_aEntries.push_back(Check(_T("Slots Sivka y l\u00EDmite +/-5% de fuentes"), &CPreferences::GetFenixSivkaSlotsEnabled, &CPreferences::SetFenixSivkaSlotsEnabled));
		m_aEntries.push_back(Number(_T("M\u00EDnimo de slots de subida (0 = autom\u00E1tico)"), &CPreferences::GetFenixMinUploadSlots, &CPreferences::SetFenixMinUploadSlots, 0, 200));
		m_aEntries.push_back(Number(_T("M\u00E1ximo de slots de subida (0 = sin l\u00EDmite)"), &CPreferences::GetFenixMaxUploadSlots, &CPreferences::SetFenixMaxUploadSlots, 0, 200));
		m_aEntries.push_back(Check(_T("LanCast: compartir con otros eMule de tu red local"), &CPreferences::GetFenixLanCastEnabled, &CPreferences::SetFenixLanCastEnabled));
		m_aEntries.push_back(Check(_T("Quitar solas las fuentes sin partes necesarias (NNS)"), &FenixExtras::GetDropNNS, &FenixExtras::SetDropNNS));
		m_aEntries.push_back(Check(_T("Quitar solas las fuentes con la cola llena"), &FenixExtras::GetDropFQ, &FenixExtras::SetDropFQ));
		m_aEntries.push_back(Check(_T("Quitar solas las fuentes con puesto en cola alto"), &FenixExtras::GetDropHQR, &FenixExtras::SetDropHQR));
		m_aEntries.push_back(Number(_T("Puesto en cola considerado alto"), &FenixExtras::GetHQRLimit, &FenixExtras::SetHQRLimit, 50, 50000));
		m_aEntries.push_back(Number(_T("Cada cu\u00E1ntos minutos se limpian las fuentes"), &FenixExtras::GetDropInterval, &FenixExtras::SetDropInterval, 1, 240));
		m_aEntries.push_back(Info(_T("Por archivo: clic derecho en la descarga > Fuentes > Sivka (este archivo)")));
		break;
	default:
		m_aEntries.push_back(Info(_T("Funciones adaptadas de EastShare y emulEspa\u00F1a")));
		m_aEntries.push_back(Check(_T("EastShare: A4AF m\u00E1s agresivo"), &CPreferences::GetFenixEastShareEnabled, &CPreferences::SetFenixEastShareEnabled));
		m_aEntries.push_back(Check(_T("emulEspa\u00F1a: ajustes de puntuaci\u00F3n de la comunidad (sin bonus por nombre)"), &CPreferences::GetFenixEmulEspanaEnabled, &CPreferences::SetFenixEmulEspanaEnabled));
		break;
	}
}

void CPPgFenixMod::DoDataExchange(CDataExchange *pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_FENIXMOD_OPTS, m_ctrlTreeOptions);
}

void CPPgFenixMod::BuildTree()
{
	if (m_bTreeBuilt)
		return;
	m_bTreeBuilt = true;

	int iImgMod = 8;
	CImageList *piml = m_ctrlTreeOptions.GetImageList(TVSIL_NORMAL);
	if (piml)
		iImgMod = piml->Add(CTempIconLoader(GetModIcon()));

	HTREEITEM htiRoot = TVI_ROOT;	// el nombre del mod ya esta en el marco
	for (size_t i = 0; i < m_aEntries.size(); ++i) {
		SEntry &e = m_aEntries[i];
		switch (e.iKind) {
		case 0:
			e.hItem = m_ctrlTreeOptions.InsertCheckBox(e.pszLabel, htiRoot, e.pfnGetBool() ? TRUE : FALSE);
			break;
		case 1:
			e.hItem = m_ctrlTreeOptions.InsertItem(e.pszLabel, TREEOPTSCTRLIMG_EDIT, TREEOPTSCTRLIMG_EDIT, htiRoot);
			m_ctrlTreeOptions.AddEditBox(e.hItem, RUNTIME_CLASS(CNumTreeOptionsEdit));
			break;
		case 2:
			e.hItem = m_ctrlTreeOptions.InsertGroup(e.pszLabel, iImgMod, htiRoot);
			m_htiPrioNormal = m_ctrlTreeOptions.InsertRadioButton(_T("Normal"), e.hItem, TRUE);
			m_htiPrioAbove = m_ctrlTreeOptions.InsertRadioButton(_T("Por encima de lo normal"), e.hItem, FALSE);
			m_htiPrioHigh = m_ctrlTreeOptions.InsertRadioButton(_T("Alta"), e.hItem, FALSE);
			m_ctrlTreeOptions.Expand(e.hItem, TVE_EXPAND);
			break;
		default:
			break;	// solo opciones, sin textos informativos
		}
	}
}

void CPPgFenixMod::LoadValues()
{
	for (size_t i = 0; i < m_aEntries.size(); ++i) {
		const SEntry &e = m_aEntries[i];
		if (e.hItem == NULL)
			continue;
		switch (e.iKind) {
		case 0:
			m_ctrlTreeOptions.SetCheckBox(e.hItem, e.pfnGetBool() ? TRUE : FALSE);
			break;
		case 1:
			{
				CString s;
				s.Format(_T("%d"), e.pfnGetInt());
				m_ctrlTreeOptions.SetEditText(e.hItem, s);
			}
			break;
		case 2:
			{
				const DWORD dwPrio = thePrefs.GetFenixProcessPriority();
				m_ctrlTreeOptions.SetRadioButton(e.hItem, dwPrio == HIGH_PRIORITY_CLASS ? 2 : (dwPrio == ABOVE_NORMAL_PRIORITY_CLASS ? 1 : 0));
			}
			break;
		}
	}
}

BOOL CPPgFenixMod::OnInitDialog()
{
	m_ctrlTreeOptions.SetImageListColorFlags(theApp.m_iDfltImageListColorFlags);
	CPropertyPage::OnInitDialog();
	InitWindowStyles(this);
	m_ctrlTreeOptions.SetItemHeight(m_ctrlTreeOptions.GetItemHeight() + 2);
	BuildTree();
	LoadValues();
	Localize();
	LayoutControls();
	return TRUE;
}

void CPPgFenixMod::Localize()
{
	if (m_hWnd == NULL)
		return;
	SetWindowText(GetModTitle());
	SetDlgItemText(IDC_FENIXMOD_INFO, _T("Opciones"));
}

BOOL CPPgFenixMod::OnKillActive()
{
	m_ctrlTreeOptions.HandleChildControlLosingFocus();
	return CPropertyPage::OnKillActive();
}

BOOL CPPgFenixMod::OnApply()
{
	m_ctrlTreeOptions.HandleChildControlLosingFocus();
	const bool abThemeBefore[4] = { thePrefs.GetFenixDarkMode(), thePrefs.GetFenixLargeDownloadRows(), thePrefs.GetFenixMorphDesignColors(), thePrefs.GetFenixMorphCompactTabs() };
	for (size_t i = 0; i < m_aEntries.size(); ++i) {
		const SEntry &e = m_aEntries[i];
		if (e.hItem == NULL)
			continue;
		switch (e.iKind) {
		case 0:
			{
				BOOL bCheck = FALSE;
				if (m_ctrlTreeOptions.GetCheckBox(e.hItem, bCheck))
					e.pfnSetBool(bCheck != FALSE);
			}
			break;
		case 1:
			{
				int iValue = _ttoi(m_ctrlTreeOptions.GetEditText(e.hItem));
				e.pfnSetInt(max(e.iMin, min(e.iMax, iValue)));
			}
			break;
		case 2:
			{
				int iIndex = 0;
				HTREEITEM hChecked = NULL;
				if (m_ctrlTreeOptions.GetRadioButton(e.hItem, iIndex, hChecked)) {
					const DWORD dwPrio = iIndex == 2 ? HIGH_PRIORITY_CLASS : (iIndex == 1 ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
					thePrefs.SetFenixProcessPriority(dwPrio);
					::SetPriorityClass(::GetCurrentProcess(), dwPrio);
				}
			}
			break;
		}
	}
	// coherencia de los slots Sivka
	if (thePrefs.GetFenixMaxUploadSlots() > 0 && thePrefs.GetFenixMinUploadSlots() > thePrefs.GetFenixMaxUploadSlots())
		thePrefs.SetFenixMinUploadSlots(thePrefs.GetFenixMaxUploadSlots());
	LoadValues();
	SetModified(FALSE);
	const bool abThemeAfter[4] = { thePrefs.GetFenixDarkMode(), thePrefs.GetFenixLargeDownloadRows(), thePrefs.GetFenixMorphDesignColors(), thePrefs.GetFenixMorphCompactTabs() };
	if (memcmp(abThemeBefore, abThemeAfter, sizeof abThemeBefore) != 0)
		CPPgTweaks::ApplyFenixThemeNow(thePrefs.GetFenixDarkMode(), m_hWnd);
	return CPropertyPage::OnApply();
}

LRESULT CPPgFenixMod::OnTreeOptsCtrlNotify(WPARAM wParam, LPARAM)
{
	if (wParam == IDC_FENIXMOD_OPTS)
		SetModified();
	return 0;
}

void CPPgFenixMod::OnSize(UINT nType, int cx, int cy)
{
	CPropertyPage::OnSize(nType, cx, cy);
	LayoutControls();
}

void CPPgFenixMod::LayoutControls()
{
	// el texto y el arbol ocupan todo el ancho (y el arbol todo el alto) de la pagina
	if (m_hWnd == NULL || m_ctrlTreeOptions.m_hWnd == NULL)
		return;
	CRect rcClient;
	GetClientRect(&rcClient);
	// la pagina puede ser mas grande que la zona visible de Preferencias: limitar
	// a lo que se ve, por encima de los botones Aceptar/Cancelar
	if (CWnd *pSheet = GetParent()) {
		CRect rcSheet;
		pSheet->GetClientRect(&rcSheet);
		pSheet->ClientToScreen(&rcSheet);
		if (CWnd *pOk = pSheet->GetDlgItem(IDOK)) {
			CRect rcOk;
			pOk->GetWindowRect(&rcOk);
			if (rcOk.top > rcSheet.top)
				rcSheet.bottom = min(rcSheet.bottom, rcOk.top - 4);
		}
		ScreenToClient(&rcSheet);
		rcClient.IntersectRect(&rcClient, &rcSheet);
	}
	CWnd *pGroup = GetDlgItem(IDC_FENIXMOD_INFO);
	if (pGroup == NULL)
		return;
	// marco redondeado con el nombre del mod (como las paginas originales) y el
	// arbol dentro, ocupando todo el ancho y alto disponibles
	// "Textos y filas grandes": el titulo del marco tambien al 130%
	if (CFont *pPageFont = GetFont()) {
		if (thePrefs.GetFenixLargeDownloadRows()) {
			if (m_fontLarge.GetSafeHandle() == NULL) {
				LOGFONT lf = {};
				if (pPageFont->GetLogFont(&lf)) {
					lf.lfHeight = MulDiv(lf.lfHeight, 130, 100);
					m_fontLarge.CreateFontIndirect(&lf);
				}
			}
			if (m_fontLarge.GetSafeHandle() != NULL && pGroup->SendMessage(WM_GETFONT) != (LRESULT)m_fontLarge.GetSafeHandle())
				pGroup->SetFont(&m_fontLarge, FALSE);
		} else if (pGroup->SendMessage(WM_GETFONT) != (LRESULT)pPageFont->GetSafeHandle())
			pGroup->SetFont(pPageFont, FALSE);
	}
	CRect rcGroup, rcTree;
	pGroup->GetWindowRect(&rcGroup);
	ScreenToClient(&rcGroup);
	m_ctrlTreeOptions.GetWindowRect(&rcTree);
	ScreenToClient(&rcTree);
	const int iMargin = rcGroup.left;
	const int iInsetX = rcTree.left - rcGroup.left;
	int iInsetTop = rcTree.top - rcGroup.top;
	{
		// la lista empieza debajo del titulo "Opciones", sea cual sea su tamano
		CClientDC dc(pGroup);
		CFont *pOld = dc.SelectObject(CFont::FromHandle((HFONT)pGroup->SendMessage(WM_GETFONT)));
		TEXTMETRIC tm = {};
		if (dc.GetTextMetrics(&tm))
			iInsetTop = max(iInsetTop, (int)tm.tmHeight + 6);
		dc.SelectObject(pOld);
	}
	const int iInsetBottom = max(iInsetX, rcGroup.bottom - rcTree.bottom);
	const int cxGroup = rcClient.Width() - 2 * iMargin;
	const int cyGroup = rcClient.Height() - rcGroup.top - iMargin;
	if (cxGroup <= 2 * iInsetX || cyGroup <= iInsetTop + iInsetBottom)
		return;
	pGroup->SetWindowPos(NULL, 0, 0, cxGroup, cyGroup, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	m_ctrlTreeOptions.SetWindowPos(NULL, rcGroup.left + iInsetX, rcGroup.top + iInsetTop, cxGroup - 2 * iInsetX, cyGroup - iInsetTop - iInsetBottom, SWP_NOZORDER | SWP_NOACTIVATE);
	pGroup->Invalidate();
	// sin fondo propio: la lista usa el mismo fondo que la pagina
	const COLORREF crPage = FenixTheme_GetDialogBackColor(thePrefs.GetFenixDarkMode());
	if (m_ctrlTreeOptions.GetBkColor() != crPage) {
		m_ctrlTreeOptions.SetBkColor(crPage);
		m_ctrlTreeOptions.Invalidate();
	}
}

void CPPgFenixMod::OnDestroy()
{
	m_ctrlTreeOptions.DeleteAllItems();
	m_ctrlTreeOptions.DestroyWindow();
	m_bTreeBuilt = false;
	for (size_t i = 0; i < m_aEntries.size(); ++i)
		m_aEntries[i].hItem = NULL;
	m_htiPrioNormal = m_htiPrioAbove = m_htiPrioHigh = NULL;
	CPropertyPage::OnDestroy();
}
