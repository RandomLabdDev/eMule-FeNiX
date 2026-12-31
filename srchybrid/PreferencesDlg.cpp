//this file is part of eMule
//Copyright (C)2002-2024 Merkur ( strEmail.Format("%s@%s", "devteam", "emule-project.net") / https://www.emule-project.net )
//
//This program is free software; you can redistribute it and/or
//modify it under the terms of the GNU General Public License
//as published by the Free Software Foundation; either
//version 2 of the License, or (at your option) any later version.
//
//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.
//
//You should have received a copy of the GNU General Public License
//along with this program; if not, write to the Free Software
//Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
#include "stdafx.h"
#include "emule.h"
#include "PreferencesDlg.h"
#include "FenixTheme.h"
#include "Preferences.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

IMPLEMENT_DYNAMIC(CPreferencesDlg, CTreePropSheet)

BEGIN_MESSAGE_MAP(CPreferencesDlg, CTreePropSheet)
	ON_WM_CTLCOLOR()
	ON_WM_ERASEBKGND()
	ON_WM_DESTROY()
	ON_WM_SIZE()
	ON_WM_HELPINFO()
	ON_NOTIFY(TVN_SELCHANGEDA, 0x7EEE, OnPageTreeSelChangedThemed)
	ON_NOTIFY(TVN_SELCHANGEDW, 0x7EEE, OnPageTreeSelChangedThemed)
	ON_MESSAGE(UM_PREFERENCES_RELAYOUT, OnDeferredRelayout)
	ON_MESSAGE(WM_THEMECHANGED, OnThemeChanged)
END_MESSAGE_MAP()

CPreferencesDlg::CPreferencesDlg()
{
	m_bPageScalingReady = false;
	m_bRelayoutPending = false;
	m_szBasePageClient = CSize(0, 0);
	m_szBaseSheetClient = CSize(0, 0);
	m_szMinimumTrack = CSize(0, 0);
	m_hPageFrame = NULL;
	m_psh.dwFlags &= ~PSH_HASHELP;
	m_wndGeneral.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndDisplay.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndConnection.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndServer.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndDirectories.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndFiles.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndStats.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndIRC.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndWebServer.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndTweaks.m_psp.dwFlags &= ~PSH_HASHELP;
	for (int i = 0; i < FMP_COUNT; ++i)
		m_awndFenixMod[i].SetModPage(static_cast<EFenixModPage>(i));
	m_wndSecurity.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndScheduler.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndProxy.m_psp.dwFlags &= ~PSH_HASHELP;
	m_wndMessages.m_psp.dwFlags &= ~PSH_HASHELP;
#if defined(_DEBUG) || defined(USE_DEBUG_DEVICE)
	m_wndDebug.m_psp.dwFlags &= ~PSH_HASHELP;
#endif

	CTreePropSheet::SetPageIcon(&m_wndGeneral, _T("Preferences"));
	CTreePropSheet::SetPageIcon(&m_wndDisplay, _T("DISPLAY"));
	CTreePropSheet::SetPageIcon(&m_wndConnection, _T("CONNECTION"));
	CTreePropSheet::SetPageIcon(&m_wndProxy, _T("PROXY"));
	CTreePropSheet::SetPageIcon(&m_wndServer, _T("SERVER"));
	CTreePropSheet::SetPageIcon(&m_wndDirectories, _T("FOLDERS"));
	CTreePropSheet::SetPageIcon(&m_wndFiles, _T("Transfer"));
	CTreePropSheet::SetPageIcon(&m_wndNotify, _T("NOTIFICATIONS"));
	CTreePropSheet::SetPageIcon(&m_wndStats, _T("STATISTICS"));
	CTreePropSheet::SetPageIcon(&m_wndIRC, _T("IRC"));
	CTreePropSheet::SetPageIcon(&m_wndSecurity, _T("SECURITY"));
	CTreePropSheet::SetPageIcon(&m_wndScheduler, _T("SCHEDULER"));
	CTreePropSheet::SetPageIcon(&m_wndWebServer, _T("WEB"));
	CTreePropSheet::SetPageIcon(&m_wndTweaks, _T("TWEAK"));
	for (int i = 0; i < FMP_COUNT; ++i)
		CTreePropSheet::SetPageIcon(&m_awndFenixMod[i], m_awndFenixMod[i].GetModIcon());
	CTreePropSheet::SetPageIcon(&m_wndMessages, _T("MESSAGES"));
#if defined(_DEBUG) || defined(USE_DEBUG_DEVICE)
	CTreePropSheet::SetPageIcon(&m_wndDebug, _T("Preferences"));
#endif

	AddPage(&m_wndGeneral);
	AddPage(&m_wndDisplay);
	AddPage(&m_wndConnection);
	AddPage(&m_wndProxy);
	AddPage(&m_wndServer);
	AddPage(&m_wndDirectories);
	AddPage(&m_wndFiles);
	AddPage(&m_wndNotify);
	AddPage(&m_wndStats);
	AddPage(&m_wndIRC);
	AddPage(&m_wndMessages);
	AddPage(&m_wndSecurity);
	AddPage(&m_wndScheduler);
	AddPage(&m_wndWebServer);
	AddPage(&m_wndTweaks);
	for (int i = 0; i < FMP_COUNT; ++i)
		AddPage(&m_awndFenixMod[i]);
#if defined(_DEBUG) || defined(USE_DEBUG_DEVICE)
	AddPage(&m_wndDebug);
#endif

	// The height of the option dialog is already too large for 640x480. To show as much as
	// possible we do not show a page caption (which is a decorative element only anyway).
	SetTreeViewMode(TRUE, ::GetSystemMetrics(SM_CYSCREEN) >= 600, TRUE);
	SetTreeWidth(170);

	m_pPshStartPage = NULL;
	m_bSaveIniFile = false;
}

// ---------------------------------------------------------------------------
// TEMPORARY layout diagnostics (Fenix 0.70a): records the last layout passes
// of this sheet and, when it closes, dumps the window trees of the sheet and
// of the main window to config\fenix_layout_diag.txt. Remove once the
// Preferences/Transfer layout issues are confirmed fixed.
#include "StringConversion.h"
#include "EmuleDlg.h"
static CStringArray s_astrFenixLayoutPasses;

static void FenixDiag_DumpTree(CString &strOut, HWND hRoot, HWND hParent, int iDepth, int iMaxDepth)
{
	for (HWND hChild = ::GetWindow(hParent, GW_CHILD); hChild != NULL; hChild = ::GetWindow(hChild, GW_HWNDNEXT)) {
		TCHAR szClass[64] = {};
		::GetClassName(hChild, szClass, _countof(szClass));
		TCHAR szText[48] = {};
		::GetWindowText(hChild, szText, _countof(szText));
		CRect rc;
		::GetWindowRect(hChild, &rc);
		::MapWindowPoints(NULL, hRoot, reinterpret_cast<LPPOINT>(&rc), 2);
		CRect rcClient;
		::GetClientRect(hChild, &rcClient);
		strOut.AppendFormat(_T("%*s%s id=0x%04X vis=%d rc=(%ld,%ld,%ld,%ld) %ldx%ld cl=%ldx%ld st=0x%08IX \"%s\""),
			iDepth * 2, _T(""), szClass, (UINT)::GetDlgCtrlID(hChild), ::IsWindowVisible(hChild) ? 1 : 0,
			rc.left, rc.top, rc.right, rc.bottom, rc.Width(), rc.Height(), rcClient.Width(), rcClient.Height(),
			(ULONG_PTR)::GetWindowLongPtr(hChild, GWL_STYLE), szText);
		if (_tcsicmp(szClass, _T("ToolbarWindow32")) == 0) {
			const DWORD dwBtn = (DWORD)::SendMessage(hChild, TB_GETBUTTONSIZE, 0, 0);
			SIZE szMax = {};
			::SendMessage(hChild, TB_GETMAXSIZE, 0, reinterpret_cast<LPARAM>(&szMax));
			strOut.AppendFormat(_T(" tbBtn=%ux%u tbMax=%ldx%ld n=%d"), LOWORD(dwBtn), HIWORD(dwBtn),
				szMax.cx, szMax.cy, (int)::SendMessage(hChild, TB_BUTTONCOUNT, 0, 0));
		}
		strOut += _T("\r\n");
		if (iDepth < iMaxDepth)
			FenixDiag_DumpTree(strOut, hRoot, hChild, iDepth + 1, iMaxDepth);
	}
}

static void FenixDiag_RecordPass(HWND hSheet, LPCTSTR pszWhat, int cx, int cy, const CSize &szBase, HWND hFrame)
{
	CString str;
	str.Format(_T("=== pass %s tick=%lu cx=%d cy=%d base=%ldx%ld frameHwnd=%p dpi=%u\r\n"), pszWhat, ::GetTickCount(),
		cx, cy, szBase.cx, szBase.cy, (void*)hFrame, (UINT)::GetDeviceCaps(CClientDC(NULL), LOGPIXELSX));
	FenixDiag_DumpTree(str, hSheet, hSheet, 0, 0);
	s_astrFenixLayoutPasses.Add(str);
	while (s_astrFenixLayoutPasses.GetCount() > 12)
		s_astrFenixLayoutPasses.RemoveAt(0);
}

static void FenixDiag_WriteFile(HWND hSheet)
{
	CString str(_T("Emule-Fenix layout diagnostics\r\n"));
	for (INT_PTR i = 0; i < s_astrFenixLayoutPasses.GetCount(); ++i)
		str += s_astrFenixLayoutPasses[i];
	str += _T("\r\n=== Preferences window tree at close\r\n");
	FenixDiag_DumpTree(str, hSheet, hSheet, 0, 2);
	if (theApp.emuledlg != NULL && theApp.emuledlg->GetSafeHwnd() != NULL) {
		str += _T("\r\n=== Main window tree\r\n");
		FenixDiag_DumpTree(str, theApp.emuledlg->GetSafeHwnd(), theApp.emuledlg->GetSafeHwnd(), 0, 5);
	}
	CFile file;
	if (file.Open(thePrefs.GetMuleDirectory(EMULE_CONFIGDIR) + _T("fenix_layout_diag.txt"), CFile::modeCreate | CFile::modeWrite | CFile::shareDenyWrite)) {
		const CStringA strUtf8(StrToUtf8(str));
		file.Write((LPCSTR)strUtf8, (UINT)strUtf8.GetLength());
		file.Close();
	}
	s_astrFenixLayoutPasses.RemoveAll();
}
// ---------------------------------------------------------------------------

void CPreferencesDlg::OnDestroy()
{
	::RemoveProp(m_hWnd, FENIX_THEME_OWN_ZOOM_PROP_NAME);
	m_bRelayoutPending = false;
	m_bPageScalingReady = false;
	m_pageLayouts.clear();
	m_sheetButtons.clear();
	CTreePropSheet::OnDestroy();
	if (m_bSaveIniFile) {
		thePrefs.Save();
		m_bSaveIniFile = false;
	}
	m_pPshStartPage = GetPage(GetActiveIndex())->m_psp.pszTemplate;
}

BOOL CPreferencesDlg::OnInitDialog()
{
	m_bPageScalingReady = false;
	ASSERT(!m_bSaveIniFile);
	// Preferencias amplia sus paginas ella misma con "Textos grandes"
	::SetProp(m_hWnd, FENIX_THEME_OWN_ZOOM_PROP_NAME, reinterpret_cast<HANDLE>(1));
	BOOL bResult = CTreePropSheet::OnInitDialog();
	InitWindowStyles(this);
	FenixTheme_ApplyToWindow(this, thePrefs.GetFenixDarkMode());

	for (int i = (int)m_pages.GetCount(); --i >= 0;)
		if (GetPage(i)->m_psp.pszTemplate == m_pPshStartPage) {
			SetActivePage(i);
			break;
		}

	Localize();
	FitPageTreeWidth();

	// CResizableSheet supplies the real sizing frame during WM_CREATE.
	// Keep the maximize command available as a convenient alternative to
	// dragging a border or corner.
	ModifyStyle(DS_MODALFRAME, WS_POPUP | WS_THICKFRAME | WS_MAXIMIZEBOX);
	SetWindowPos(NULL, 0, 0, 0, 0,
		SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

	CPropertyPage *pPage = GetActivePage();
	if (pPage != NULL && ::IsWindow(pPage->GetSafeHwnd())) {
		CRect rcPage;
		pPage->GetClientRect(rcPage);
		m_szBasePageClient = rcPage.Size();
		CapturePageLayout(pPage);
	}
	CaptureSheetLayout();
	CRect rcMinimumWindow;
	GetWindowRect(rcMinimumWindow);
	m_szMinimumTrack = rcMinimumWindow.Size();
	// The initial sheet is sized after its tallest page (Tweaks) and can be
	// almost the whole screen: using it as the minimum made the window
	// impossible to shrink. Use a sane DPI-scaled minimum instead.
	{
		const int iDpi = max(96, ::GetDeviceCaps(CClientDC(this), LOGPIXELSX));
		m_szMinimumTrack.cx = min(m_szMinimumTrack.cx, (LONG)MulDiv(820, iDpi, 96));
		m_szMinimumTrack.cy = min(m_szMinimumTrack.cy, (LONG)MulDiv(620, iDpi, 96));
		// Nunca mas pequena que el contenido: todas las paginas miden como mucho
		// 231x241 unidades de dialogo, y con "Textos grandes" se amplian al 130%.
		// La ventana no crecia con ellas y las cortaba por la derecha y por abajo.
		if (pPage != NULL && ::IsWindow(pPage->GetSafeHwnd())) {
			CRect rcNeed(0, 0, 231, 241);
			::MapDialogRect(pPage->GetSafeHwnd(), &rcNeed);
			const int iZoom = thePrefs.GetFenixLargeDownloadRows() ? 130 : 100;
			CRect rcFrameNow, rcClientNow;
			GetWindowRect(rcFrameNow);
			GetClientRect(rcClientNow);
			const LONG cxTree = m_rcBaseFrame.left + 24;
			const LONG cyRest = (m_rcBasePage.top - m_rcBaseFrame.top) + m_rcBaseTree.top + MulDiv(75, iDpi, 96);
			LONG cxNeed = cxTree + MulDiv(rcNeed.right, iZoom, 100) + rcFrameNow.Width() - rcClientNow.Width();
			LONG cyNeed = cyRest + MulDiv(rcNeed.bottom, iZoom, 100) + rcFrameNow.Height() - rcClientNow.Height();
			MONITORINFO mi = {};
			mi.cbSize = sizeof mi;
			if (::GetMonitorInfo(::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST), &mi)) {
				cxNeed = min(cxNeed, mi.rcWork.right - mi.rcWork.left);
				cyNeed = min(cyNeed, mi.rcWork.bottom - mi.rcWork.top);
			}
			m_szMinimumTrack.cx = max(m_szMinimumTrack.cx, cxNeed);
			m_szMinimumTrack.cy = max(m_szMinimumTrack.cy, cyNeed);
		}
	}
	SetMinTrackSize(m_szMinimumTrack);
	m_bPageScalingReady = true;
	// Store size, position and maximized state in eMule's profile. The
	// application profile is already redirected to the portable INI.
	EnableSaveRestore(_T("PreferencesDlg"), FALSE, FALSE);
	// Loading a previous placement must never turn that (possibly maximized)
	// size into the new minimum. Keep the compact pre-restore size as the
	// lower limit, so every border and corner can shrink the window again.
	if (m_szMinimumTrack.cx > 0 && m_szMinimumTrack.cy > 0)
		SetMinTrackSize(m_szMinimumTrack);
	// un tamano guardado mas pequeno que el contenido se agranda, sin salirse
	{
		CRect rcNow;
		GetWindowRect(rcNow);
		const int cxNew = max(rcNow.Width(), (int)m_szMinimumTrack.cx);
		const int cyNew = max(rcNow.Height(), (int)m_szMinimumTrack.cy);
		if (!IsZoomed() && (cxNew != rcNow.Width() || cyNew != rcNow.Height())) {
			MONITORINFO mi = {};
			mi.cbSize = sizeof mi;
			CPoint pt(rcNow.TopLeft());
			if (::GetMonitorInfo(::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST), &mi)) {
				pt.x = max(mi.rcWork.left, min(pt.x, mi.rcWork.right - cxNew));
				pt.y = max(mi.rcWork.top, min(pt.y, mi.rcWork.bottom - cyNew));
			}
			SetWindowPos(NULL, pt.x, pt.y, cxNew, cyNew, SWP_NOZORDER | SWP_NOACTIVATE);
		}
	}
	// LoadWindowRect restores immediately, but maximized/restored placements do
	// not always produce a final WM_SIZE after the property sheet has finished
	// creating its active page. Apply the restored client size explicitly.
	CRect rcRestoredClient;
	GetClientRect(rcRestoredClient);
	ArrangeSheetLayout(rcRestoredClient.Width(), rcRestoredClient.Height());
	AdaptActivePageLayout();
	QueueRelayout();
	return bResult;
}

void CPreferencesDlg::FitPageTreeWidth()
{
	CTreeCtrl *pTree = GetPageTreeControl();
	if (pTree == NULL || !::IsWindow(pTree->GetSafeHwnd()))
		return;

	HDC hDC = ::GetDC(pTree->GetSafeHwnd());
	HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(pTree->GetSafeHwnd(), WM_GETFONT, 0, 0));
	HGDIOBJ hOldFont = hDC != NULL && hFont != NULL ? ::SelectObject(hDC, hFont) : NULL;
	int iRequiredWidth = 0;
	for (HTREEITEM hItem = pTree->GetRootItem(); hItem != NULL;
		hItem = pTree->GetNextVisibleItem(hItem)) {
		const CString strText = pTree->GetItemText(hItem);
		SIZE sizeText = {};
		if (hDC != NULL)
			::GetTextExtentPoint32(hDC, strText, strText.GetLength(), &sizeText);
		iRequiredWidth = max(iRequiredWidth, sizeText.cx);
	}
	if (hOldFont != NULL)
		::SelectObject(hDC, hOldFont);
	if (hDC != NULL)
		::ReleaseDC(pTree->GetSafeHwnd(), hDC);

	// Icon, selection padding, borders and a deliberate breathing margin after
	// the longest page name. The navigation tree never needs horizontal scroll.
	iRequiredWidth = min(420, max(210, iRequiredWidth + 72));
	CRect rcTree;
	pTree->GetWindowRect(rcTree);
	ScreenToClient(rcTree);
	const int iDelta = max(0, iRequiredWidth - rcTree.Width());
	if (thePrefs.GetFenixDarkMode())
		// The sunken WS_EX_CLIENTEDGE border is painted light by uxtheme and
		// no Fenix code can repaint the non-client area.
		pTree->ModifyStyleEx(WS_EX_CLIENTEDGE, WS_EX_STATICEDGE, SWP_FRAMECHANGED);
	pTree->ModifyStyle(WS_HSCROLL, TVS_NOHSCROLL, SWP_FRAMECHANGED);
	pTree->ShowScrollBar(SB_HORZ, FALSE);
	if (iDelta == 0)
		return;

	CTabCtrl *pTab = GetTabControl();
	CPropertyPage *pPage = GetActivePage();
	HWND hFrame = ::GetDlgItem(m_hWnd, 0xFFFF);
	const UINT auButtonIDs[] = { IDOK, IDCANCEL, ID_APPLY_NOW, IDHELP, ID_HELP };
	HWND ahMove[_countof(auButtonIDs) + 3] = {};
	int iMoveCount = 0;
	if (pTab != NULL)
		ahMove[iMoveCount++] = pTab->GetSafeHwnd();
	if (pPage != NULL)
		ahMove[iMoveCount++] = pPage->GetSafeHwnd();
	ahMove[iMoveCount++] = hFrame;
	for (int i = 0; i < _countof(auButtonIDs); ++i) {
		HWND hButton = ::GetDlgItem(m_hWnd, auButtonIDs[i]);
		bool bDuplicate = false;
		for (int j = 0; j < iMoveCount; ++j)
			bDuplicate |= ahMove[j] == hButton;
		if (::IsWindow(hButton) && !bDuplicate)
			ahMove[iMoveCount++] = hButton;
	}

	CRect arcMove[_countof(ahMove)];
	for (int i = 0; i < iMoveCount; ++i) {
		::GetWindowRect(ahMove[i], &arcMove[i]);
		::MapWindowPoints(NULL, m_hWnd, reinterpret_cast<LPPOINT>(&arcMove[i]), 2);
	}
	CRect rcWindow;
	GetWindowRect(rcWindow);
	SetWindowPos(NULL, 0, 0, rcWindow.Width() + iDelta, rcWindow.Height(),
		SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

	::SetWindowPos(pTree->GetSafeHwnd(), NULL, rcTree.left, rcTree.top,
		rcTree.Width() + iDelta, rcTree.Height(),
		SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
	for (int i = 0; i < iMoveCount; ++i)
		::SetWindowPos(ahMove[i], NULL, arcMove[i].left + iDelta, arcMove[i].top,
			arcMove[i].Width(), arcMove[i].Height(),
			SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);

	GetWindowRect(rcWindow);
	SetMinTrackSize(rcWindow.Size());

	// The tree, page frame, hidden tab, active page and command buttons all
	// moved, so every anchor margin captured by CTreePropSheet::OnInitDialog
	// is stale: without this the next WM_SIZE pulls the page frame back under
	// the widened tree and its caption gets cut off on the left.
	RebuildSheetAnchors();
}

void CPreferencesDlg::CaptureSheetLayout()
{
	CRect rcClient;
	GetClientRect(rcClient);
	m_szBaseSheetClient = rcClient.Size();

	const auto CaptureRect = [this](HWND hWnd, CRect &rc) {
		rc.SetRectEmpty();
		if (!::IsWindow(hWnd))
			return;
		::GetWindowRect(hWnd, &rc);
		::MapWindowPoints(NULL, m_hWnd, reinterpret_cast<LPPOINT>(&rc), 2);
	};

	CTreeCtrl *pTree = GetPageTreeControl();
	CaptureRect(pTree != NULL ? pTree->GetSafeHwnd() : NULL, m_rcBaseTree);
	CTabCtrl *pTab = GetTabControl();
	CaptureRect(pTab != NULL ? pTab->GetSafeHwnd() : NULL, m_rcBaseTab);
	m_hPageFrame = ::GetDlgItem(m_hWnd, 0xFFFF);
	CaptureRect(m_hPageFrame, m_rcBaseFrame);
	CPropertyPage *pPage = GetActivePage();
	CaptureRect(pPage != NULL ? pPage->GetSafeHwnd() : NULL, m_rcBasePage);

	m_sheetButtons.clear();
	const UINT auButtonIDs[] = { IDOK, IDCANCEL, ID_APPLY_NOW, IDHELP, ID_HELP };
	for (int iButton = 0; iButton < _countof(auButtonIDs); ++iButton) {
		const UINT uButtonID = auButtonIDs[iButton];
		HWND hButton = ::GetDlgItem(m_hWnd, uButtonID);
		if (!::IsWindow(hButton) || !::IsWindowVisible(hButton)
			|| m_sheetButtons.find(uButtonID) != m_sheetButtons.end())
			continue;
		CRect rcButton;
		CaptureRect(hButton, rcButton);
		m_sheetButtons[uButtonID] = rcButton;
	}
}

void CPreferencesDlg::ArrangeSheetLayout(int cx, int cy)
{
	if (m_szBaseSheetClient.cx <= 0 || m_szBaseSheetClient.cy <= 0)
		return;

	// CResizableSheet::OnPageChanging posts a bare WM_SIZE (cx = cy = 0);
	// always work with the real client size.
	if (cx <= 0 || cy <= 0) {
		CRect rcClient;
		GetClientRect(rcClient);
		cx = rcClient.Width();
		cy = rcClient.Height();
		if (cx <= 0 || cy <= 0)
			return;
	}
	// The layout below is absolute, so it is valid for any client size.

	const auto PlaceRect = [this](HWND hWnd, const CRect &rcNew, UINT uExtraFlags) {
		if (!::IsWindow(hWnd) || rcNew.Width() <= 0 || rcNew.Height() <= 0)
			return;
		CRect rcOld;
		::GetWindowRect(hWnd, &rcOld);
		::MapWindowPoints(NULL, m_hWnd, reinterpret_cast<LPPOINT>(&rcOld), 2);
		if (rcOld == rcNew && uExtraFlags == 0)
			return;
		::SetWindowPos(hWnd, (uExtraFlags & SWP_SHOWWINDOW) ? HWND_TOP : NULL,
			rcNew.left, rcNew.top, rcNew.Width(), rcNew.Height(),
			SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOCOPYBITS
			| ((uExtraFlags & SWP_SHOWWINDOW) ? 0u : SWP_NOZORDER) | uExtraFlags);
		CRect rcDirty;
		rcDirty.UnionRect(rcOld, rcNew);
		// CResizableSheet::OnEraseBkgnd only fills the child-clipped region:
		// whatever this child uncovers after the erase would never be repainted.
		::InvalidateRect(m_hWnd, rcDirty, TRUE);
		// The child itself must repaint completely too: the page frame draws
		// its caption band only over the area that was invalid, so after a
		// resize the band stopped at its previous width.
		::RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
	};

	// 1) Command buttons: one right-aligned row at the bottom. Reserve a
	//    clear area for the size grip and enlarge each button to its text.
	const UINT auButtonIDs[] = { IDOK, IDCANCEL, ID_APPLY_NOW, IDHELP, ID_HELP };
	HWND ahButtons[_countof(auButtonIDs)] = {};
	CRect arcButtons[_countof(auButtonIDs)];
	int aiWidths[_countof(auButtonIDs)] = {};
	int iButtonCount = 0;
	int iTotalWidth = 0;
	int iBaseButtonTop = m_szBaseSheetClient.cy;
	const int iSpacing = 10;
	for (int iButton = 0; iButton < _countof(auButtonIDs); ++iButton) {
		const UINT uButtonID = auButtonIDs[iButton];
		HWND hButton = ::GetDlgItem(m_hWnd, uButtonID);
		std::map<UINT, CRect>::const_iterator itBase = m_sheetButtons.find(uButtonID);
		bool bDuplicate = false;
		for (int i = 0; i < iButtonCount; ++i)
			bDuplicate |= ahButtons[i] == hButton;
		// Buttons MFC hid (Help without PSH_HASHELP) must not reserve width.
		if (!::IsWindow(hButton) || bDuplicate || !::IsWindowVisible(hButton))
			continue;

		CRect rcButton;
		if (itBase != m_sheetButtons.end())
			rcButton = itBase->second;
		else {
			::GetWindowRect(hButton, rcButton);
			::MapWindowPoints(NULL, m_hWnd, reinterpret_cast<LPPOINT>(&rcButton), 2);
		}
		if (rcButton.Width() <= 0 || rcButton.Height() <= 0)
			rcButton.SetRect(0, 0, 90, 28);
		iBaseButtonTop = min(iBaseButtonTop, (int)rcButton.top);
		// "Large texts and rows": the command buttons follow the zoomed page
		{
			const HFONT hLarge = static_cast<HFONT>(m_fontFenixPageLarge.GetSafeHandle());
			const HFONT hSheet = GetFont() != NULL ? static_cast<HFONT>(GetFont()->GetSafeHandle()) : NULL;
			const HFONT hCurrent = reinterpret_cast<HFONT>(::SendMessage(hButton, WM_GETFONT, 0, 0));
			const bool bLargeButtons = thePrefs.GetFenixLargeDownloadRows() && hLarge != NULL;
			if (bLargeButtons && hCurrent != hLarge)
				::SendMessage(hButton, WM_SETFONT, reinterpret_cast<WPARAM>(hLarge), FALSE);
			else if (!bLargeButtons && hLarge != NULL && hCurrent == hLarge && hSheet != NULL)
				::SendMessage(hButton, WM_SETFONT, reinterpret_cast<WPARAM>(hSheet), FALSE);
			if (bLargeButtons)
				rcButton.bottom = rcButton.top + MulDiv(rcButton.Height(), 130, 100);
		}

		TCHAR szText[256] = {};
		::GetWindowText(hButton, szText, _countof(szText));
		HDC hDC = ::GetDC(hButton);
		SIZE sizeText = {};
		HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(hButton, WM_GETFONT, 0, 0));
		HGDIOBJ hOldFont = hDC != NULL && hFont != NULL ? ::SelectObject(hDC, hFont) : NULL;
		if (hDC != NULL)
			::GetTextExtentPoint32(hDC, szText, (int)_tcslen(szText), &sizeText);
		if (hOldFont != NULL)
			::SelectObject(hDC, hOldFont);
		if (hDC != NULL)
			::ReleaseDC(hButton, hDC);

		ahButtons[iButtonCount] = hButton;
		arcButtons[iButtonCount] = rcButton;
		aiWidths[iButtonCount] = max(max(90, rcButton.Width()), sizeText.cx + 28);
		iTotalWidth += aiWidths[iButtonCount];
		++iButtonCount;
	}

	int iButtonTop = cy - max(12, min(40, m_szBaseSheetClient.cy - (int)m_rcBaseFrame.bottom));
	if (iButtonCount > 0) {
		iTotalWidth += iSpacing * (iButtonCount - 1);
		const int iGripMargin = max(28, ::GetSystemMetrics(SM_CXVSCROLL) + 12);
		int iLeft = max(8, cx - iGripMargin - iTotalWidth);
		iButtonTop = cy;
		for (int i = 0; i < iButtonCount; ++i) {
			const int iBottomMargin = max(12,
				min(40, m_szBaseSheetClient.cy - (int)arcButtons[i].bottom));
			const int iTop = cy - iBottomMargin - arcButtons[i].Height();
			iButtonTop = min(iButtonTop, iTop);
			PlaceRect(ahButtons[i], CRect(iLeft, iTop, iLeft + aiWidths[i], iTop + arcButtons[i].Height()),
				SWP_SHOWWINDOW);
			::InvalidateRect(ahButtons[i], NULL, TRUE);
			iLeft += aiWidths[i] + iSpacing;
		}
	}

	// 2) Everything above the buttons uses ABSOLUTE positions. The captured
	//    tab/page rects cannot be used as a reference: the property sheet sizes
	//    the hidden tab and every page after its tallest page (Tweaks, several
	//    thousand pixels), so "template offsets" made the active page run far
	//    below the window and cover the command buttons, and the derived right
	//    margin (~1000 px) kept the caption frame narrow.
	const int iDpi = max(96, ::GetDeviceCaps(CClientDC(this), LOGPIXELSX));
	const int iMargin = max(6, min(20, (int)m_rcBaseTree.left));
	const int iInset = max(2, MulDiv(2, iDpi, 96));
	const int iGapAboveButtons = max(6, MulDiv(6, iDpi, 96));
	const int iContentBottom = iButtonTop - iGapAboveButtons;
	const int iTop = max(4, min(30, (int)m_rcBaseTree.top));

	CTreeCtrl *pTree = GetPageTreeControl();
	CRect rcTree(m_rcBaseTree.left, iTop, m_rcBaseTree.right, iContentBottom);
	if (rcTree.left < iMargin)
		rcTree.OffsetRect(iMargin - rcTree.left, 0);
	if (pTree != NULL && ::IsWindow(pTree->GetSafeHwnd())) {
		rcTree.bottom = max(rcTree.top + 50, rcTree.bottom);
		PlaceRect(pTree->GetSafeHwnd(), rcTree, 0);
		// TreeView may recreate a horizontal scrollbar after SetWindowTheme or
		// SetWindowPos. Reassert the no-scroll style after its final size.
		pTree->ModifyStyle(WS_HSCROLL, TVS_NOHSCROLL, SWP_FRAMECHANGED);
		pTree->ShowScrollBar(SB_HORZ, FALSE);
	}

	const int iGapTreeFrame = max(4, min(16, (int)(m_rcBaseFrame.left - m_rcBaseTree.right)));
	CRect rcFrame(rcTree.right + iGapTreeFrame, iTop, cx - iMargin, iContentBottom);
	rcFrame.right = max(rcFrame.left + 100, rcFrame.right);
	rcFrame.bottom = max(rcFrame.top + 100, rcFrame.bottom);
	PlaceRect(m_hPageFrame, rcFrame, 0);

	// Page sits inside the frame, below its caption band (the only template
	// offset that is reliable: frame and page tops are set by CTreePropSheet).
	const int iCaption = max(0, min(MulDiv(48, iDpi, 96), (int)(m_rcBasePage.top - m_rcBaseFrame.top)));
	CRect rcPage(rcFrame.left + iInset, rcFrame.top + iCaption + iInset,
		rcFrame.right - iInset, rcFrame.bottom - iInset);
	// The hidden tab control is what CResizableSheet sizes the active page
	// from (tab rect -> AdjustRect): give it exactly the window rect whose
	// display area is rcPage, so its page callback lands on the same place.
	CTabCtrl *pTab = GetTabControl();
	if (pTab != NULL && ::IsWindow(pTab->GetSafeHwnd())) {
		CRect rcTab(rcPage);
		pTab->AdjustRect(TRUE, &rcTab);
		PlaceRect(pTab->GetSafeHwnd(), rcTab, 0);
	}
	CPropertyPage *pPage = GetActivePage();
	if (pPage != NULL)
		PlaceRect(pPage->GetSafeHwnd(), rcPage, 0);
}

void CPreferencesDlg::RefreshLayoutAfterThemeChange()
{
	if (!::IsWindow(m_hWnd) || !m_bPageScalingReady)
		return;

	// Native light/dark transitions can recreate the non-client frame of a
	// property sheet. Reassert the resize border and its original minimum.
	ModifyStyle(DS_MODALFRAME, WS_POPUP | WS_THICKFRAME | WS_MAXIMIZEBOX);
	SetWindowPos(NULL, 0, 0, 0, 0,
		SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE
		| SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
	if (m_szMinimumTrack.cx > 0 && m_szMinimumTrack.cy > 0)
		SetMinTrackSize(m_szMinimumTrack);

	CRect rcClient;
	GetClientRect(rcClient);
	ArrangeSheetLayout(rcClient.Width(), rcClient.Height());
	AdaptActivePageLayout();
	m_wndTweaks.RefreshLayoutAfterThemeChange();

	// Coalesce late WM_THEMECHANGED/size notifications into one queued
	// layout pass. Correctness no longer depends on timing or repeated timers.
	QueueRelayout();
	RedrawWindow(NULL, NULL,
		RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void CPreferencesDlg::CapturePageLayout(CPropertyPage *pPage)
{
	if (pPage == NULL || !::IsWindow(pPage->GetSafeHwnd()))
		return;

	PageLayout &layout = m_pageLayouts[pPage->GetSafeHwnd()];
	if (!layout.controls.empty())
		return;

	CRect rcPageClient;
	pPage->GetClientRect(rcPageClient);
	layout.szBaseClient = rcPageClient.Size();

	for (HWND hChild = ::GetWindow(pPage->GetSafeHwnd(), GW_CHILD);
		hChild != NULL; hChild = ::GetWindow(hChild, GW_HWNDNEXT)) {
		RECT rc = {};
		if (::GetWindowRect(hChild, &rc)) {
			::MapWindowPoints(NULL, pPage->GetSafeHwnd(),
				reinterpret_cast<LPPOINT>(&rc), 2);
			layout.controls[hChild] = rc;
		}
	}
}

void CPreferencesDlg::AdaptActivePageLayout()
{
	if (!m_bPageScalingReady || m_szBasePageClient.cx <= 0 || m_szBasePageClient.cy <= 0)
		return;

	CPropertyPage *pPage = GetActivePage();
	if (pPage == NULL || !::IsWindow(pPage->GetSafeHwnd()))
		return;

	// CPPgTweaks has a dedicated layout routine for its tree and lower
	// controls. Let that page keep its purpose-built arrangement.
	if (pPage == &m_wndTweaks)
		return;
	// Las paginas de los mods colocan su marco y su lista ellas mismas (WM_SIZE).
	if (DYNAMIC_DOWNCAST(CPPgFenixMod, pPage) != NULL) {
		pPage->SendMessage(WM_SIZE, SIZE_RESTORED, 0);
		return;
	}

	CapturePageLayout(pPage);
	PageLayout &layout = m_pageLayouts[pPage->GetSafeHwnd()];

	CRect rcPage;
	pPage->GetClientRect(rcPage);
	const CSize szCurrent = rcPage.Size();
	if (szCurrent.cx <= 0 || szCurrent.cy <= 0)
		return;

	// Scale against the size this page was captured at, not the size of the
	// first page: pages opened for the first time on an already stretched
	// sheet were captured stretched, and scaling them again piled their
	// controls on top of each other.
	const CSize szBase = (layout.szBaseClient.cx > 0 && layout.szBaseClient.cy > 0)
		? layout.szBaseClient : m_szBasePageClient;

	// Never scale below 1:1. The captured rects are the resource positions, so
	// a factor under one squeezes every control into the top-left corner --
	// which is what happened after opening a page maximized and restoring the
	// window. Growing is safe; shrinking must leave the design layout alone.
	const CSize szEffective(max(szCurrent.cx, szBase.cx), max(szCurrent.cy, szBase.cy));

	// "Large texts and rows for high resolution": zoom the whole page by 130%
	// (font, position and size of every control) so it matches the enlarged
	// lists/trees instead of mixing small and big text. The zoom is the lower
	// bound of the scale factor; a page larger than that still grows to fill.
	const bool bLargePage = thePrefs.GetFenixLargeDownloadRows();
	const int iZoom = bLargePage ? 130 : 100;
	const bool bZoomX = (LONGLONG)szEffective.cx * 100 < (LONGLONG)szBase.cx * iZoom;
	const bool bZoomY = (LONGLONG)szEffective.cy * 100 < (LONGLONG)szBase.cy * iZoom;
	const auto ScaleX = [&](int v) { return bZoomX ? MulDiv(v, iZoom, 100) : MulDiv(v, szEffective.cx, szBase.cx); };
	const auto ScaleY = [&](int v) { return bZoomY ? MulDiv(v, iZoom, 100) : MulDiv(v, szEffective.cy, szBase.cy); };

	CFont *pPageFont = pPage->GetFont();
	const HFONT hPageFont = pPageFont != NULL ? static_cast<HFONT>(pPageFont->GetSafeHandle()) : NULL;
	if (bLargePage && hPageFont != NULL && m_fontFenixPageLarge.GetSafeHandle() == NULL) {
		LOGFONT lf = {};
		if (pPageFont->GetLogFont(&lf)) {
			lf.lfHeight = MulDiv(lf.lfHeight, 130, 100);
			m_fontFenixPageLarge.CreateFontIndirect(&lf);
		}
	}
	const HFONT hLargeFont = static_cast<HFONT>(m_fontFenixPageLarge.GetSafeHandle());

	::SendMessage(pPage->GetSafeHwnd(), WM_SETREDRAW, FALSE, 0);
	for (std::map<HWND, CRect>::const_iterator it = layout.controls.begin();
		it != layout.controls.end(); ++it) {
		if (!::IsWindow(it->first))
			continue;

		const CRect &rcBase = it->second;
		TCHAR szClassName[64] = {};
		::GetClassName(it->first, szClassName, _countof(szClassName));
		const bool bListOrTree = _tcsicmp(szClassName, _T("SysListView32")) == 0
			|| _tcsicmp(szClassName, _T("SysTreeView32")) == 0;
		const bool bGrowContent = bListOrTree
			|| _tcsicmp(szClassName, _T("SysTabControl32")) == 0
			|| _tcsstr(szClassName, _T("RichEdit")) != NULL;
		const LONG_PTR lStyle = ::GetWindowLongPtr(it->first, GWL_STYLE);
		const bool bGrowFrame = _tcsicmp(szClassName, _T("Button")) == 0
			&& (lStyle & BS_TYPEMASK) == BS_GROUPBOX;
		// Lists and trees get their large font from FenixTheme (window props).
		// Only controls using the plain page font are zoomed (special fonts such
		// as bold titles stay), and only our zoomed ones are restored.
		if (!bListOrTree && hPageFont != NULL && hLargeFont != NULL) {
			const HFONT hCurrent = reinterpret_cast<HFONT>(::SendMessage(it->first, WM_GETFONT, 0, 0));
			if (bLargePage && hCurrent == hPageFont)
				::SendMessage(it->first, WM_SETFONT, reinterpret_cast<WPARAM>(hLargeFont), FALSE);
			else if (!bLargePage && hCurrent == hLargeFont)
				::SendMessage(it->first, WM_SETFONT, reinterpret_cast<WPARAM>(hPageFont), FALSE);
		}
		// Every control participates in horizontal expansion. Fixed-height
		// controls keep their (zoomed) height; containers and sizeable content
		// scale both vertical anchors so they never run through what follows.
		const int iLeft = ScaleX(rcBase.left);
		const int iRight = ScaleX(rcBase.right);
		const int iTop = ScaleY(rcBase.top);
		int iHeight = MulDiv(rcBase.Height(), iZoom, 100);
		if (bGrowContent || bGrowFrame) {
			const int iBottom = ScaleY(rcBase.bottom);
			iHeight = max(1, iBottom - iTop);
		}
		::SetWindowPos(it->first, NULL, iLeft, iTop,
			max(1, iRight - iLeft),
			max(1, iHeight),
			SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
	}
	::SendMessage(pPage->GetSafeHwnd(), WM_SETREDRAW, TRUE, 0);
	pPage->RedrawWindow(NULL, NULL,
		RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
	// Invalid regions generated while WM_SETREDRAW was off are lost; repaint
	// the page frame behind the page as well.
	if (::IsWindow(m_hPageFrame))
		::RedrawWindow(m_hPageFrame, NULL, NULL, RDW_INVALIDATE | RDW_ERASE);
}

void CPreferencesDlg::OnSize(UINT nType, int cx, int cy)
{
	CResizableSheet::OnSize(nType, cx, cy);
	if (m_bPageScalingReady && nType != SIZE_MINIMIZED) {
		ArrangeSheetLayout(cx, cy);
		AdaptActivePageLayout();
		if (GetActivePage() == &m_wndTweaks)
			m_wndTweaks.RefreshLayoutAfterThemeChange();
		RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
	}
}

HBRUSH CPreferencesDlg::OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor)
{
	HBRUSH hbr = FenixTheme_GetCtlColor(pDC, nCtlColor, thePrefs.GetFenixDarkMode());
	return hbr != NULL ? hbr : __super::OnCtlColor(pDC, pWnd, nCtlColor);
}

BOOL CPreferencesDlg::OnEraseBkgnd(CDC *pDC)
{
	// CResizableSheet::OnEraseBkgnd only fills the child-clipped region, which
	// leaves ghost rectangles wherever the Fenix relayout moved a child after
	// the erase. Fill the whole client area in dark mode.
	if (thePrefs.GetFenixDarkMode()) {
		CRect rcClient;
		GetClientRect(rcClient);
		// A property sheet has no WS_CLIPCHILDREN: filling the whole client
		// area painted over the OK/Cancel/Apply/Help buttons, which were not
		// repainted afterwards. Leave every visible child out of the fill.
		const int iSavedDC = pDC->SaveDC();
		for (HWND hChild = ::GetWindow(m_hWnd, GW_CHILD); hChild != NULL;
			hChild = ::GetWindow(hChild, GW_HWNDNEXT)) {
			if (!::IsWindowVisible(hChild))
				continue;
			CRect rcChild;
			::GetWindowRect(hChild, &rcChild);
			ScreenToClient(rcChild);
			pDC->ExcludeClipRect(rcChild);
		}
		pDC->FillSolidRect(rcClient, FenixTheme_GetDialogBackColor(true));
		pDC->RestoreDC(iSavedDC);
		return TRUE;
	}
	return CTreePropSheet::OnEraseBkgnd(pDC);
}

void CPreferencesDlg::OnPageTreeSelChangedThemed(LPNMHDR pNotifyStruct, LRESULT *plResult)
{
	CTreePropSheet::OnPageTreeSelChanged(pNotifyStruct, plResult);
	CPropertyPage *pPage = GetActivePage();
	if (pPage != NULL && pPage->GetSafeHwnd() != NULL) {
		FenixTheme_ApplyToWindow(pPage, thePrefs.GetFenixDarkMode());
		CRect rcClient;
		GetClientRect(rcClient);
		ArrangeSheetLayout(rcClient.Width(), rcClient.Height());
		AdaptActivePageLayout();
		// A property page can be created lazily while handling the tree
		// notification. Repeat the layout after activation has completed
		// so every newly opened section receives the current sheet width.
		QueueRelayout();
	}
}

void CPreferencesDlg::QueueRelayout()
{
	if (!::IsWindow(m_hWnd) || m_bRelayoutPending)
		return;
	m_bRelayoutPending = true;
	PostMessage(UM_PREFERENCES_RELAYOUT);
}

LRESULT CPreferencesDlg::OnThemeChanged(WPARAM, LPARAM)
{
	const LRESULT lResult = Default();
	QueueRelayout();
	return lResult;
}

LRESULT CPreferencesDlg::OnDeferredRelayout(WPARAM, LPARAM)
{
	m_bRelayoutPending = false;
	if (!m_bPageScalingReady)
		return 0;

	CRect rcClient;
	GetClientRect(rcClient);
	ArrangeSheetLayout(rcClient.Width(), rcClient.Height());
	AdaptActivePageLayout();
	m_wndTweaks.RefreshLayoutAfterThemeChange();
	RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
	return 0;
}

void CPreferencesDlg::LocalizeItemText(int i, UINT strid)
{
	GetPageTreeControl()->SetItemText(GetPageTreeItem(i), GetResNoAmp(strid));
}

void CPreferencesDlg::Localize()
{
	SetTitle(GetResNoAmp(IDS_EM_PREFS));

	m_wndGeneral.Localize();
	m_wndDisplay.Localize();
	m_wndConnection.Localize();
	m_wndServer.Localize();
	m_wndDirectories.Localize();
	m_wndFiles.Localize();
	m_wndStats.Localize();
	m_wndNotify.Localize();
	m_wndIRC.Localize();
	m_wndSecurity.Localize();
	m_wndTweaks.Localize();
	m_wndWebServer.Localize();
	m_wndScheduler.Localize();
	m_wndProxy.Localize();
	m_wndMessages.Localize();

	// Windows pone estos botones en su propio idioma
	if (m_hWnd != NULL) {
		SetDlgItemText(IDOK, GetResString(IDS_TREEOPTIONS_OK));
		SetDlgItemText(IDCANCEL, GetResString(IDS_CANCEL));
		SetDlgItemText(ID_APPLY_NOW, GetResString(IDS_PW_APPLY));
		SetDlgItemText(IDHELP, GetResNoAmp(IDS_EM_HELP));
	}

	if (GetPageTreeControl()) {
		static const UINT uids[15] =
		{
			IDS_PW_GENERAL, IDS_PW_DISPLAY, IDS_CONNECTION, IDS_PW_PROXY, IDS_PW_SERVER,
			IDS_PW_DIR, IDS_PW_FILES, IDS_PW_EKDEV_OPTIONS, IDS_STATSSETUPINFO, IDS_IRC,
			IDS_MESSAGESCOMMENTS, IDS_SECURITY, IDS_SCHEDULER, IDS_PW_WS, IDS_PW_TWEAK
		};

		int c;
		for (c = 0; c < _countof(uids); ++c)
			LocalizeItemText(c, uids[c]);
		for (int i = 0; i < FMP_COUNT; ++i, ++c) {
			m_awndFenixMod[i].Localize();
			GetPageTreeControl()->SetItemText(GetPageTreeItem(c), m_awndFenixMod[i].GetModTitle());
		}
#if defined(_DEBUG) || defined(USE_DEBUG_DEVICE)
		GetPageTreeControl()->SetItemText(GetPageTreeItem(c), _T("Debug"));
#endif
	}

	UpdateCaption();
}

void CPreferencesDlg::OnHelp()
{
	int iCurSel = GetActiveIndex();
	if (iCurSel >= 0) {
		CPropertyPage *pPage = GetPage(iCurSel);
		if (pPage) {
			HELPINFO hi = {};
			hi.cbSize = (UINT)sizeof hi;
			hi.iContextType = HELPINFO_WINDOW;
			//hi.iCtrlId = 0;
			hi.hItemHandle = pPage->m_hWnd;
			//hi.dwContextId = 0;
			pPage->SendMessage(WM_HELP, 0, (LPARAM)&hi);
			return;
		}
	}

	theApp.ShowHelp(0, HELP_CONTENTS);
}

BOOL CPreferencesDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
	switch (LOWORD(wParam)) {
	case ID_HELP:
		return OnHelpInfo(NULL);
	case IDOK:
	case ID_APPLY_NOW:
		m_bSaveIniFile = true;
	}
	return __super::OnCommand(wParam, lParam);
}

BOOL CPreferencesDlg::OnHelpInfo(HELPINFO*)
{
	OnHelp();
	return TRUE;
}
