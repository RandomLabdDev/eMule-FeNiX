#include "stdafx.h"
#include "emule.h"
#include "PPgMorphXT.h"
#include "Preferences.h"
#include "FenixTheme.h"
#include "EmuleDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

IMPLEMENT_DYNAMIC(CPPgMorphXT, CPropertyPage)

BEGIN_MESSAGE_MAP(CPPgMorphXT, CPropertyPage)
	ON_BN_CLICKED(IDC_MORPH_DESIGN_COLORS, OnSettingsChange)
	ON_BN_CLICKED(IDC_MORPH_COMPACT_TABS, OnSettingsChange)
	ON_WM_HELPINFO()
END_MESSAGE_MAP()

CPPgMorphXT::CPPgMorphXT()
	: CPropertyPage(CPPgMorphXT::IDD)
	, m_bMorphDesignColors(FALSE)
	, m_bMorphCompactTabs(FALSE)
{
}

void CPPgMorphXT::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Check(pDX, IDC_MORPH_DESIGN_COLORS, m_bMorphDesignColors);
	DDX_Check(pDX, IDC_MORPH_COMPACT_TABS, m_bMorphCompactTabs);
}

BOOL CPPgMorphXT::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

	m_bMorphDesignColors = thePrefs.GetFenixMorphDesignColors() ? TRUE : FALSE;
	m_bMorphCompactTabs = thePrefs.GetFenixMorphCompactTabs() ? TRUE : FALSE;
	UpdateData(FALSE);

	Localize();
	return TRUE;
}

void CPPgMorphXT::Localize()
{
	if (GetSafeHwnd() == NULL)
		return;

	SetWindowText(_T("MorphXT"));
	SetDlgItemText(IDC_MORPH_DESIGN_COLORS, _T("Activar colores y diseno MorphXT/Fenix"));
	SetDlgItemText(IDC_MORPH_COMPACT_TABS, _T("Activar pestanas compactas estilo MorphXT"));
	SetDlgItemText(IDC_MORPH_INFO, _T("Estos ajustes controlan la paleta dark, cabeceras, listas y pestanas."));
}

BOOL CPPgMorphXT::OnApply()
{
	if (!UpdateData())
		return FALSE;

	const bool bNewDesignColors = m_bMorphDesignColors != FALSE;
	const bool bNewCompactTabs = m_bMorphCompactTabs != FALSE;
	const bool bChanged = thePrefs.GetFenixMorphDesignColors() != bNewDesignColors
		|| thePrefs.GetFenixMorphCompactTabs() != bNewCompactTabs;

	thePrefs.SetFenixMorphDesignColors(bNewDesignColors);
	thePrefs.SetFenixMorphCompactTabs(bNewCompactTabs);

	SetModified(FALSE);
	if (bChanged)
		ApplyFenixThemeNow();
	return CPropertyPage::OnApply();
}

void CPPgMorphXT::ApplyFenixThemeNow() const
{
	FenixTheme_ApplyToAllThreadWindows(thePrefs.GetFenixDarkMode());
	if (theApp.emuledlg != NULL && theApp.emuledlg->GetSafeHwnd() != NULL)
		theApp.emuledlg->RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void CPPgMorphXT::OnSettingsChange()
{
	SetModified(TRUE);
}

BOOL CPPgMorphXT::OnHelpInfo(HELPINFO*)
{
	theApp.ShowHelp(0, HELP_CONTENTS);
	return TRUE;
}
