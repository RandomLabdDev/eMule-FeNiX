#include "stdafx.h"
#include "FenixTheme.h"
#include "Preferences.h"
#include "resource.h"
#include <CommCtrl.h>
#include <afxocc.h>
#include <afxpriv.h>

typedef HRESULT (WINAPI *DwmSetWindowAttributeFn)(HWND, DWORD, LPCVOID, DWORD);
typedef HRESULT (WINAPI *SetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);
typedef int (WINAPI *SetPreferredAppModeFn)(int);
typedef void (WINAPI *FlushMenuThemesFn)();

// A neutral dark palette with enough luminance separation to keep panels,
// controls and borders readable without turning the application almost black.
static const COLORREF FENIX_DARK_BACK = RGB(45, 48, 52);
static const COLORREF FENIX_DARK_CONTROL_BACK = RGB(54, 58, 63);
static const COLORREF FENIX_DARK_TEXT = RGB(238, 241, 244);
static const COLORREF FENIX_DARK_DISABLED_TEXT = RGB(164, 171, 179);
static const COLORREF FENIX_DARK_LIST_BACK = RGB(35, 39, 43);
static const COLORREF FENIX_DARK_HEADER_BACK = RGB(55, 60, 66);
static const COLORREF FENIX_DARK_BORDER = RGB(88, 96, 105);
static const COLORREF FENIX_DARK_ACCENT = RGB(76, 126, 176);
static const UINT_PTR FENIX_THEME_SUBCLASS_ID = 0xF70B;
static const TCHAR FENIX_THEME_FONT_PROP[] = _T("FenixThemeFont");
static const TCHAR FENIX_THEME_OWN_ZOOM_PROP[] = _T("FenixThemeOwnZoom");
static const TCHAR FENIX_THEME_ORIGINAL_FONT_PROP[] = _T("FenixThemeOriginalFont");

#ifndef SB_GETICON
#define SB_GETICON (WM_USER + 20)
#endif

static const UINT_PTR FENIX_HEADER_SUBCLASS_ID = 0xF70C;

static COLORREF FenixTheme_DarkBack()
{
	return thePrefs.GetFenixMorphDesignColors() ? RGB(42, 47, 52) : FENIX_DARK_BACK;
}

static COLORREF FenixTheme_DarkListBack()
{
	return thePrefs.GetFenixMorphDesignColors() ? RGB(32, 38, 44) : FENIX_DARK_LIST_BACK;
}

static COLORREF FenixTheme_DarkControlBack()
{
	return thePrefs.GetFenixMorphDesignColors() ? RGB(54, 63, 72) : FENIX_DARK_CONTROL_BACK;
}

static COLORREF FenixTheme_DarkHeaderBack()
{
	return thePrefs.GetFenixMorphDesignColors() ? RGB(58, 68, 78) : FENIX_DARK_HEADER_BACK;
}

static COLORREF FenixTheme_DarkText()
{
	return thePrefs.GetFenixMorphDesignColors() ? RGB(242, 245, 248) : FENIX_DARK_TEXT;
}

static COLORREF FenixTheme_DarkBorder()
{
	return thePrefs.GetFenixMorphDesignColors() ? RGB(91, 105, 118) : FENIX_DARK_BORDER;
}

static COLORREF FenixTheme_DarkAccent()
{
	return thePrefs.GetFenixMorphDesignColors() ? RGB(73, 126, 178) : FENIX_DARK_ACCENT;
}

static HBRUSH FenixTheme_GetCachedBrush(CBrush& brush, COLORREF& cachedColor, COLORREF color)
{
	if (brush.GetSafeHandle() == NULL || cachedColor != color) {
		if (brush.GetSafeHandle() != NULL)
			brush.DeleteObject();
		brush.CreateSolidBrush(color);
		cachedColor = color;
	}
	return static_cast<HBRUSH>(brush.GetSafeHandle());
}

static HBRUSH FenixTheme_GetDialogBrush()
{
	static CBrush s_brushDarkDlg;
	static COLORREF s_crDarkDlg = CLR_NONE;
	return FenixTheme_GetCachedBrush(s_brushDarkDlg, s_crDarkDlg, FenixTheme_DarkBack());
}

static HBRUSH FenixTheme_GetEditBrush()
{
	static CBrush s_brushDarkEdit;
	static COLORREF s_crDarkEdit = CLR_NONE;
	return FenixTheme_GetCachedBrush(s_brushDarkEdit, s_crDarkEdit, FenixTheme_DarkListBack());
}

static bool FenixTheme_IsContainerWindow(HWND hWnd)
{
	TCHAR szClassName[64] = {};
	if (!::GetClassName(hWnd, szClassName, _countof(szClassName)))
		return false;

	return _tcsicmp(szClassName, _T("#32770")) == 0
		|| _tcsnicmp(szClassName, _T("Afx:"), 4) == 0
		|| _tcsicmp(szClassName, _T("SysTabControl32")) == 0;
}

static bool FenixTheme_IsClass(HWND hWnd, LPCTSTR pszClassName)
{
	TCHAR szClassName[64] = {};
	return ::GetClassName(hWnd, szClassName, _countof(szClassName)) != 0
		&& _tcsicmp(szClassName, pszClassName) == 0;
}

static bool FenixTheme_IsSizeGrip(HWND hWnd)
{
	return FenixTheme_IsClass(hWnd, _T("ScrollBar"))
		&& (::GetWindowLongPtr(hWnd, GWL_STYLE) & SBS_SIZEGRIP) != 0;
}

static bool FenixTheme_PaintSizeGrip(HWND hWnd)
{
	if (!FenixTheme_IsSizeGrip(hWnd))
		return false;

	PAINTSTRUCT ps = {};
	HDC hDC = ::BeginPaint(hWnd, &ps);
	if (hDC == NULL)
		return false;

	RECT rcClient = {};
	::GetClientRect(hWnd, &rcClient);
	::FillRect(hDC, &rcClient, FenixTheme_GetDialogBrush());

	HPEN hPen = ::CreatePen(PS_SOLID, 1, FenixTheme_DarkBorder());
	HPEN hOldPen = hPen != NULL
		? reinterpret_cast<HPEN>(::SelectObject(hDC, hPen)) : NULL;
	const int iRight = rcClient.right - 2;
	const int iBottom = rcClient.bottom - 2;
	for (int iOffset = 4; iOffset <= 12; iOffset += 4) {
		::MoveToEx(hDC, max(rcClient.left, iRight - iOffset), iBottom, NULL);
		::LineTo(hDC, iRight, max(rcClient.top, iBottom - iOffset));
	}
	if (hOldPen != NULL)
		::SelectObject(hDC, hOldPen);
	if (hPen != NULL)
		::DeleteObject(hPen);

	::EndPaint(hWnd, &ps);
	return true;
}

static bool FenixTheme_IsToolbarWindow(HWND hWnd)
{
	return FenixTheme_IsClass(hWnd, _T("ReBarWindow32"))
		|| FenixTheme_IsClass(hWnd, _T("ToolbarWindow32"));
}

static bool FenixTheme_IsPaintableButton(HWND hWnd)
{
	if (!FenixTheme_IsClass(hWnd, _T("Button")))
		return false;

	const LONG_PTR lStyle = ::GetWindowLongPtr(hWnd, GWL_STYLE);
	const UINT uType = (UINT)(lStyle & BS_TYPEMASK);
	if (uType == BS_OWNERDRAW || (lStyle & (BS_ICON | BS_BITMAP)) != 0)
		return false;

	return uType == BS_PUSHBUTTON
		|| uType == BS_DEFPUSHBUTTON
		|| uType == BS_GROUPBOX
		|| uType == BS_CHECKBOX
		|| uType == BS_AUTOCHECKBOX
		|| uType == BS_3STATE
		|| uType == BS_AUTO3STATE
		|| uType == BS_RADIOBUTTON
		|| uType == BS_AUTORADIOBUTTON;
}

static bool FenixTheme_IsTextLikeControl(HWND hWnd)
{
	return FenixTheme_IsClass(hWnd, _T("Static"))
		|| FenixTheme_IsClass(hWnd, _T("Button"))
		|| FenixTheme_IsClass(hWnd, _T("ComboBox"))
		|| FenixTheme_IsClass(hWnd, _T("Edit"));
}

static void FenixTheme_PrepareCtlColor(HDC hDC, HWND hChild, bool bEdit)
{
	::SetTextColor(hDC, hChild == NULL || ::IsWindowEnabled(hChild) ? FenixTheme_DarkText() : FENIX_DARK_DISABLED_TEXT);
	::SetBkColor(hDC, bEdit ? FenixTheme_DarkListBack() : FenixTheme_DarkBack());
	::SetBkMode(hDC, TRANSPARENT);
}

static void FenixTheme_DrawButtonText(HDC hDC, HWND hWnd, LPCTSTR pszText,
	RECT rcText, bool bPressed, bool bAlignLeft = false)
{
	HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(hWnd, WM_GETFONT, 0, 0));
	HGDIOBJ hOldFont = hFont != NULL ? ::SelectObject(hDC, hFont) : NULL;
	::SetTextColor(hDC, ::IsWindowEnabled(hWnd) ? FenixTheme_DarkText() : FENIX_DARK_DISABLED_TEXT);
	::SetBkMode(hDC, TRANSPARENT);
	if (bPressed)
		::OffsetRect(&rcText, 1, 1);
	UINT uFlags = (bAlignLeft ? DT_LEFT : DT_CENTER)
		| DT_VCENTER | DT_END_ELLIPSIS | DT_HIDEPREFIX;
	const LONG_PTR lStyle = ::GetWindowLongPtr(hWnd, GWL_STYLE);
	if ((lStyle & BS_MULTILINE) == 0)
		uFlags |= DT_SINGLELINE;
	else {
		// varias lineas: repartir el texto en vez de cortarlo con "..."
		uFlags = (uFlags & ~DT_VCENTER) | DT_WORDBREAK;
		RECT rcCalc = rcText;
		::DrawText(hDC, pszText, -1, &rcCalc, uFlags | DT_CALCRECT);
		if ((lStyle & BS_VCENTER) != BS_TOP)
			rcText.top += max(0L, ((rcText.bottom - rcText.top) - (rcCalc.bottom - rcCalc.top)) / 2);
	}
	// flechas "5"/"6" de la fuente de simbolos (Marlett): no se dibuja en todos
	// los equipos y salia un cuadro vacio
	LOGFONT lf = {};
	if (hFont != NULL && ::GetObject(hFont, sizeof lf, &lf) != 0 && pszText[0] != _T('\0') && pszText[1] == _T('\0')
		&& (pszText[0] == _T('\x25BC') || (_tcsicmp(lf.lfFaceName, _T("Marlett")) == 0 && (pszText[0] == _T('5') || pszText[0] == _T('6')))))
	{
		const bool bUp = pszText[0] == _T('5');
		const int cx = (rcText.left + rcText.right) / 2;
		const int cy = (rcText.top + rcText.bottom) / 2;
		const int r = max(3, min((int)(rcText.bottom - rcText.top) / 4, 7));
		POINT apt[3] = { { cx - r, cy + (bUp ? r / 2 : -r / 2) }, { cx + r, cy + (bUp ? r / 2 : -r / 2) }, { cx, cy + (bUp ? -(r + 1) / 2 : (r + 1) / 2) } };
		HBRUSH hArrow = ::CreateSolidBrush(::GetTextColor(hDC));
		HGDIOBJ hOldBrush = ::SelectObject(hDC, hArrow);
		HGDIOBJ hOldPen = ::SelectObject(hDC, ::GetStockObject(NULL_PEN));
		::Polygon(hDC, apt, 3);
		::SelectObject(hDC, hOldPen);
		::SelectObject(hDC, hOldBrush);
		::DeleteObject(hArrow);
	} else
		::DrawText(hDC, pszText, -1, &rcText, uFlags);
	if (hOldFont != NULL)
		::SelectObject(hDC, hOldFont);
}

static bool FenixTheme_PaintButton(HWND hWnd)
{
	if (!FenixTheme_IsPaintableButton(hWnd))
		return false;

	// The Button class has no CS_HREDRAW/CS_VREDRAW: after a resizing
	// SetWindowPos only the new strip is invalidated and BeginPaint would clip
	// our FillRect/RoundRect/DrawText, leaving the previous themed bitmap and
	// a shifted second copy of the text (visible on the disabled Apply button).
	::InvalidateRect(hWnd, NULL, FALSE);
	PAINTSTRUCT ps = {};
	HDC hDC = ::BeginPaint(hWnd, &ps);
	if (hDC == NULL)
		return false;

	RECT rcClient = {};
	::GetClientRect(hWnd, &rcClient);

	TCHAR szText[512] = {};
	::GetWindowText(hWnd, szText, _countof(szText));
	const LONG_PTR lStyle = ::GetWindowLongPtr(hWnd, GWL_STYLE);
	const UINT uType = (UINT)(lStyle & BS_TYPEMASK);
	if (uType != BS_GROUPBOX)
		::FillRect(hDC, &rcClient, FenixTheme_GetDialogBrush());
	const LRESULT lState = ::SendMessage(hWnd, BM_GETSTATE, 0, 0);
	const bool bPressed = (lState & BST_PUSHED) != 0;
	const bool bChecked = (lState & BST_CHECKED) != 0;
	const bool bFocused = (::GetFocus() == hWnd);

	HPEN hPen = ::CreatePen(PS_SOLID, 1, bFocused ? FenixTheme_DarkAccent() : FenixTheme_DarkBorder());
	HGDIOBJ hOldPen = hPen != NULL ? ::SelectObject(hDC, hPen) : NULL;
	HBRUSH hSurface = ::CreateSolidBrush((bPressed || bChecked) ? FenixTheme_DarkAccent() : FenixTheme_DarkControlBack());
	HGDIOBJ hOldBrush = hSurface != NULL ? ::SelectObject(hDC, hSurface) : NULL;

	if (uType == BS_GROUPBOX) {
		::SelectObject(hDC, ::GetStockObject(HOLLOW_BRUSH));
		HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(hWnd, WM_GETFONT, 0, 0));
		HGDIOBJ hOldFont = hFont != NULL ? ::SelectObject(hDC, hFont) : NULL;
		// altura real del titulo: con letra grande no debe cortarse
		int iCaption = 18;
		TEXTMETRIC tmCaption = {};
		if (::GetTextMetrics(hDC, &tmCaption))
			iCaption = max(iCaption, (int)tmCaption.tmHeight + 2);
		RECT rcBox = rcClient;
		rcBox.top += max(7, iCaption / 2 - 2);
		rcBox.right -= 1;
		rcBox.bottom -= 1;
		::RoundRect(hDC, rcBox.left, rcBox.top, rcBox.right, rcBox.bottom, 7, 7);

		RECT rcText = rcClient;
		rcText.left += 10;
		rcText.right -= 8;
		rcText.bottom = rcText.top + iCaption;
		RECT rcCalc = rcText;
		::DrawText(hDC, szText, -1, &rcCalc, DT_SINGLELINE | DT_LEFT | DT_VCENTER | DT_CALCRECT | DT_HIDEPREFIX);
		rcCalc.left -= 3;
		rcCalc.right += 4;
		::FillRect(hDC, &rcCalc, FenixTheme_GetDialogBrush());
		::SetTextColor(hDC, ::IsWindowEnabled(hWnd) ? FenixTheme_DarkText() : FENIX_DARK_DISABLED_TEXT);
		::SetBkMode(hDC, TRANSPARENT);
		::DrawText(hDC, szText, -1, &rcText, DT_SINGLELINE | DT_LEFT | DT_VCENTER | DT_HIDEPREFIX);
		// Some group boxes delegate their caption to a child window (CIconStatic
		// blanks the real text and shows a bitmap child at y=0): the frame line
		// above would cross that child, so clear the gap under it too.
		for (HWND hChild = ::GetWindow(hWnd, GW_CHILD); hChild != NULL;
			hChild = ::GetWindow(hChild, GW_HWNDNEXT))
		{
			if (!::IsWindowVisible(hChild))
				continue;
			RECT rcChild;
			::GetWindowRect(hChild, &rcChild);
			::MapWindowPoints(NULL, hWnd, reinterpret_cast<LPPOINT>(&rcChild), 2);
			if (rcChild.top > rcClient.top + 14)
				continue; // not a caption substitute
			::InflateRect(&rcChild, 2, 0);
			::FillRect(hDC, &rcChild, FenixTheme_GetDialogBrush());
		}
		if (hOldFont != NULL)
			::SelectObject(hDC, hOldFont);
	} else if (uType == BS_PUSHBUTTON || uType == BS_DEFPUSHBUTTON) {
		RECT rcButton = rcClient;
		::InflateRect(&rcButton, -1, -1);
		::RoundRect(hDC, rcButton.left, rcButton.top, rcButton.right, rcButton.bottom, 7, 7);
		::InflateRect(&rcButton, -6, -2);
		FenixTheme_DrawButtonText(hDC, hWnd, szText, rcButton, bPressed);
	} else {
		// Same size as the check/radio images of the option trees
		// (CTreeOptionsCtrlEx): DPI-scaled, +30% with "large texts and rows",
		// never taller than the control itself.
		const int iGlyph = max(9, min(FenixTheme_GetCheckGlyphSize(hDC), (int)(rcClient.bottom - rcClient.top) - 2));
		const int iGlyphInset = max(3, iGlyph / 5);
		RECT rcGlyph = { 2, (rcClient.bottom - iGlyph) / 2, 2 + iGlyph, (rcClient.bottom - iGlyph) / 2 + iGlyph };
		if ((lStyle & BS_MULTILINE) != 0 && (lStyle & BS_VCENTER) == BS_TOP)
			::OffsetRect(&rcGlyph, 0, 2 - rcGlyph.top);
		const bool bRadio = uType == BS_RADIOBUTTON || uType == BS_AUTORADIOBUTTON;
		if (bRadio)
			::Ellipse(hDC, rcGlyph.left, rcGlyph.top, rcGlyph.right, rcGlyph.bottom);
		else
			::RoundRect(hDC, rcGlyph.left, rcGlyph.top, rcGlyph.right, rcGlyph.bottom, 3, 3);
		if (bChecked) {
			HPEN hCheckPen = ::CreatePen(PS_SOLID, max(2, iGlyph / 8), FenixTheme_DarkText());
			HGDIOBJ hOldCheckPen = hCheckPen != NULL ? ::SelectObject(hDC, hCheckPen) : NULL;
			if (bRadio) {
				HBRUSH hCheckBrush = ::CreateSolidBrush(FenixTheme_DarkText());
				RECT rcDot = rcGlyph;
				::InflateRect(&rcDot, -iGlyphInset, -iGlyphInset);
				::FillRect(hDC, &rcDot, hCheckBrush);
				::DeleteObject(hCheckBrush);
			} else {
				::MoveToEx(hDC, rcGlyph.left + iGlyphInset, rcGlyph.top + iGlyph / 2, NULL);
				::LineTo(hDC, rcGlyph.left + iGlyph / 2 - 1, rcGlyph.bottom - iGlyphInset);
				::LineTo(hDC, rcGlyph.right - iGlyphInset + 1, rcGlyph.top + iGlyphInset);
			}
			if (hOldCheckPen != NULL)
				::SelectObject(hDC, hOldCheckPen);
			if (hCheckPen != NULL)
				::DeleteObject(hCheckPen);
		}
		RECT rcText = rcClient;
		rcText.left = rcGlyph.right + max(5, iGlyph / 3);
		FenixTheme_DrawButtonText(hDC, hWnd, szText, rcText, false, true);
	}

	if (hOldBrush != NULL)
		::SelectObject(hDC, hOldBrush);
	if (hOldPen != NULL)
		::SelectObject(hDC, hOldPen);
	if (hSurface != NULL)
		::DeleteObject(hSurface);
	if (hPen != NULL)
		::DeleteObject(hPen);
	::EndPaint(hWnd, &ps);
	return true;
}

static void FenixTheme_DrawComboBoxOverlay(HWND hWnd)
{
	COMBOBOXINFO cbi = {};
	cbi.cbSize = sizeof cbi;
	if (!::GetComboBoxInfo(hWnd, &cbi))
		return;

	HDC hDC = ::GetDC(hWnd);
	if (hDC == NULL)
		return;

	RECT rcClient = {};
	::GetClientRect(hWnd, &rcClient);
	RECT rcButton = cbi.rcButton;
	::MapWindowPoints(NULL, hWnd, reinterpret_cast<LPPOINT>(&rcButton), 2);
	HBRUSH hBrush = ::CreateSolidBrush(FenixTheme_DarkControlBack());
	HPEN hPen = ::CreatePen(PS_SOLID, 1, FenixTheme_DarkBorder());
	HGDIOBJ hOldPen = hPen != NULL ? ::SelectObject(hDC, hPen) : NULL;
	HGDIOBJ hOldBrush = hBrush != NULL ? ::SelectObject(hDC, hBrush) : NULL;
	::Rectangle(hDC, rcButton.left, rcButton.top, rcButton.right, rcButton.bottom);

	const int iMidX = (rcButton.left + rcButton.right) / 2;
	const int iMidY = (rcButton.top + rcButton.bottom) / 2;
	HPEN hArrowPen = ::CreatePen(PS_SOLID, 2, FenixTheme_DarkText());
	if (hArrowPen != NULL) {
		::SelectObject(hDC, hArrowPen);
		::MoveToEx(hDC, iMidX - 4, iMidY - 2, NULL);
		::LineTo(hDC, iMidX, iMidY + 2);
		::LineTo(hDC, iMidX + 4, iMidY - 2);
	}
	::SelectObject(hDC, hPen);
	::MoveToEx(hDC, rcClient.left, rcClient.top, NULL);
	::LineTo(hDC, rcClient.right - 1, rcClient.top);
	::LineTo(hDC, rcClient.right - 1, rcClient.bottom - 1);
	::LineTo(hDC, rcClient.left, rcClient.bottom - 1);
	::LineTo(hDC, rcClient.left, rcClient.top);

	if (hOldBrush != NULL)
		::SelectObject(hDC, hOldBrush);
	if (hOldPen != NULL)
		::SelectObject(hDC, hOldPen);
	if (hArrowPen != NULL)
		::DeleteObject(hArrowPen);
	if (hBrush != NULL)
		::DeleteObject(hBrush);
	if (hPen != NULL)
		::DeleteObject(hPen);
	::ReleaseDC(hWnd, hDC);
}

static void FenixTheme_DrawHeaderItem(HWND hHeader, HDC hDC, int iItem, const RECT &rcItem)
{
	static CBrush s_brushDarkHeader;
	static COLORREF s_crDarkHeader = CLR_NONE;
	HBRUSH hHeaderBrush = FenixTheme_GetCachedBrush(s_brushDarkHeader, s_crDarkHeader, FenixTheme_DarkHeaderBack());
	::FillRect(hDC, &rcItem, hHeaderBrush);

	HPEN hPen = ::CreatePen(PS_SOLID, 1, FenixTheme_DarkBorder());
	HPEN hOldPen = hPen != NULL ? static_cast<HPEN>(::SelectObject(hDC, hPen)) : NULL;
	::MoveToEx(hDC, rcItem.left, rcItem.bottom - 1, NULL);
	::LineTo(hDC, rcItem.right, rcItem.bottom - 1);
	::MoveToEx(hDC, rcItem.right - 1, rcItem.top, NULL);
	::LineTo(hDC, rcItem.right - 1, rcItem.bottom);
	if (hOldPen != NULL)
		::SelectObject(hDC, hOldPen);
	if (hPen != NULL)
		::DeleteObject(hPen);

	TCHAR szText[256] = {};
	HDITEM hdi = {};
	hdi.mask = HDI_TEXT | HDI_FORMAT;
	hdi.pszText = szText;
	hdi.cchTextMax = _countof(szText);
	Header_GetItem(hHeader, iItem, &hdi);

	RECT rcText = rcItem;
	rcText.left += 6;
	rcText.right -= 6;
	UINT uFormat = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
	if ((hdi.fmt & HDF_CENTER) != 0)
		uFormat |= DT_CENTER;
	else if ((hdi.fmt & HDF_RIGHT) != 0)
		uFormat |= DT_RIGHT;
	else
		uFormat |= DT_LEFT;

	::SetBkMode(hDC, TRANSPARENT);
	::SetTextColor(hDC, FenixTheme_DarkText());
	HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(hHeader, WM_GETFONT, 0, 0));
	HGDIOBJ hOldFont = hFont != NULL ? ::SelectObject(hDC, hFont) : NULL;
	::DrawText(hDC, szText, -1, &rcText, uFormat);
	if (hOldFont != NULL)
		::SelectObject(hDC, hOldFont);
}

static LRESULT FenixTheme_OnNotify(LPARAM lParam)
{
	LPNMHDR pNMHDR = reinterpret_cast<LPNMHDR>(lParam);
	if (pNMHDR == NULL || pNMHDR->hwndFrom == NULL)
		return 0;

	if (pNMHDR->code == NM_CUSTOMDRAW && FenixTheme_IsClass(pNMHDR->hwndFrom, _T("SysHeader32"))) {
		LPNMCUSTOMDRAW pNMCD = reinterpret_cast<LPNMCUSTOMDRAW>(lParam);
		if (pNMCD->dwDrawStage == CDDS_PREPAINT) {
			RECT rcHeader = {};
			::GetClientRect(pNMHDR->hwndFrom, &rcHeader);
			HBRUSH hBrush = ::CreateSolidBrush(FenixTheme_DarkHeaderBack());
			if (hBrush != NULL) {
				::FillRect(pNMCD->hdc, &rcHeader, hBrush);
				::DeleteObject(hBrush);
			}
			return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
		}
		if (pNMCD->dwDrawStage == CDDS_ITEMPREPAINT) {
			FenixTheme_DrawHeaderItem(pNMHDR->hwndFrom, pNMCD->hdc, (int)pNMCD->dwItemSpec, pNMCD->rc);
			return CDRF_SKIPDEFAULT;
		}
		if (pNMCD->dwDrawStage == CDDS_POSTPAINT) {
			RECT rcHeader = {};
			::GetClientRect(pNMHDR->hwndFrom, &rcHeader);
			const int iItems = Header_GetItemCount(pNMHDR->hwndFrom);
			if (iItems > 0) {
				RECT rcLast = {};
				if (Header_GetItemRect(pNMHDR->hwndFrom, iItems - 1, &rcLast))
					rcHeader.left = max(rcHeader.left, rcLast.right);
			}
			if (rcHeader.left < rcHeader.right) {
				HBRUSH hBrush = ::CreateSolidBrush(FenixTheme_DarkHeaderBack());
				if (hBrush != NULL) {
					::FillRect(pNMCD->hdc, &rcHeader, hBrush);
					::DeleteObject(hBrush);
				}
			}
			return CDRF_DODEFAULT;
		}
	}

	if (pNMHDR->code == NM_CUSTOMDRAW && FenixTheme_IsClass(pNMHDR->hwndFrom, _T("SysTabControl32"))) {
		LPNMCUSTOMDRAW pNMCD = reinterpret_cast<LPNMCUSTOMDRAW>(lParam);
		if (pNMCD->dwDrawStage == CDDS_PREPAINT)
			return CDRF_NOTIFYITEMDRAW;
		if (pNMCD->dwDrawStage == CDDS_ITEMPREPAINT) {
			TCHAR szText[256] = {};
			TCITEM tci = {};
			tci.mask = TCIF_TEXT;
			tci.pszText = szText;
			tci.cchTextMax = _countof(szText);
			TabCtrl_GetItem(pNMHDR->hwndFrom, (int)pNMCD->dwItemSpec, &tci);

			RECT rcItem = pNMCD->rc;
			const int iCurSel = TabCtrl_GetCurSel(pNMHDR->hwndFrom);
			HBRUSH hBrush = ::CreateSolidBrush((int)pNMCD->dwItemSpec == iCurSel ? FenixTheme_DarkHeaderBack() : FenixTheme_DarkBack());
			if (hBrush != NULL) {
				::FillRect(pNMCD->hdc, &rcItem, hBrush);
				::DeleteObject(hBrush);
			}
			::SetBkMode(pNMCD->hdc, TRANSPARENT);
			::SetTextColor(pNMCD->hdc, FenixTheme_DarkText());
			const int iPad = thePrefs.GetFenixMorphCompactTabs() ? 3 : 6;
			rcItem.left += iPad;
			rcItem.right -= iPad;
			HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(pNMHDR->hwndFrom, WM_GETFONT, 0, 0));
			HGDIOBJ hOldFont = hFont != NULL ? ::SelectObject(pNMCD->hdc, hFont) : NULL;
			::DrawText(pNMCD->hdc, szText, -1, &rcItem, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
			if (hOldFont != NULL)
				::SelectObject(pNMCD->hdc, hOldFont);
			return CDRF_SKIPDEFAULT;
		}
	}

	return 0;
}

static bool FenixTheme_PaintStatusBar(HWND hWnd)
{
	PAINTSTRUCT ps = {};
	HDC hDC = ::BeginPaint(hWnd, &ps);
	if (hDC == NULL)
		return false;

	RECT rcClient = {};
	::GetClientRect(hWnd, &rcClient);
	::FillRect(hDC, &rcClient, FenixTheme_GetDialogBrush());

	const int iParts = (int)::SendMessage(hWnd, SB_GETPARTS, 0, 0);
	::SetBkMode(hDC, TRANSPARENT);
	::SetTextColor(hDC, FenixTheme_DarkText());
	HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(hWnd, WM_GETFONT, 0, 0));
	if (hFont == NULL)
		hFont = static_cast<HFONT>(::GetStockObject(DEFAULT_GUI_FONT));
	HFONT hOldFont = hFont != NULL ? static_cast<HFONT>(::SelectObject(hDC, hFont)) : NULL;

	for (int i = 0; i < iParts; ++i) {
		RECT rcPart = {};
		if (!::SendMessage(hWnd, SB_GETRECT, i, reinterpret_cast<LPARAM>(&rcPart)))
			continue;

		HPEN hPen = ::CreatePen(PS_SOLID, 1, FenixTheme_DarkBorder());
		HPEN hOldPen = hPen != NULL ? static_cast<HPEN>(::SelectObject(hDC, hPen)) : NULL;
		::MoveToEx(hDC, rcPart.right - 1, rcPart.top + 2, NULL);
		::LineTo(hDC, rcPart.right - 1, rcPart.bottom - 2);
		if (hOldPen != NULL)
			::SelectObject(hDC, hOldPen);
		if (hPen != NULL)
			::DeleteObject(hPen);

		HICON hIcon = reinterpret_cast<HICON>(::SendMessage(hWnd, SB_GETICON, i, 0));
		int iTextLeft = rcPart.left + 4;
		if (hIcon != NULL) {
			const int iIconSize = 16;
			::DrawIconEx(hDC, rcPart.left + 3, rcPart.top + max(0, (rcPart.bottom - rcPart.top - iIconSize) / 2),
				hIcon, iIconSize, iIconSize, 0, NULL, DI_NORMAL);
			iTextLeft += iIconSize + 4;
		}

		const LRESULT lLenAndType = ::SendMessage(hWnd, SB_GETTEXTLENGTH, i, 0);
		const int iTextLen = LOWORD(lLenAndType);
		if (iTextLen > 0) {
			CString strText;
			LPTSTR pszText = strText.GetBuffer(iTextLen + 1);
			::SendMessage(hWnd, SB_GETTEXT, i, reinterpret_cast<LPARAM>(pszText));
			strText.ReleaseBuffer();

			RECT rcText = rcPart;
			rcText.left = iTextLeft;
			rcText.right -= 4;
			::DrawText(hDC, strText, -1, &rcText, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
		}
	}

	if (hOldFont != NULL)
		::SelectObject(hDC, hOldFont);
	::EndPaint(hWnd, &ps);
	return true;
}

static void FenixTheme_ApplyToHwnd(HWND hWnd, bool bDarkMode);
static BOOL CALLBACK FenixTheme_FitChildProc(HWND hWnd, LPARAM);
static void FenixTheme_FitLargeControl(HWND hWnd);
static void FenixTheme_FitTabContent(HWND hTab);

// Like FenixTheme_DrawHeaderItem, but also draws HDF_IMAGE, which is how
// CMuleListCtrl::SetSortArrow shows the sort direction.
static void FenixTheme_DrawHeaderItemEx(HWND hHeader, HDC hDC, int iItem, const RECT &rcItem)
{
	static CBrush s_brushDarkHeader;
	static COLORREF s_crDarkHeader = CLR_NONE;
	::FillRect(hDC, &rcItem, FenixTheme_GetCachedBrush(s_brushDarkHeader, s_crDarkHeader, FenixTheme_DarkHeaderBack()));

	HPEN hPen = ::CreatePen(PS_SOLID, 1, FenixTheme_DarkBorder());
	HPEN hOldPen = hPen != NULL ? static_cast<HPEN>(::SelectObject(hDC, hPen)) : NULL;
	::MoveToEx(hDC, rcItem.left, rcItem.bottom - 1, NULL);
	::LineTo(hDC, rcItem.right, rcItem.bottom - 1);
	::MoveToEx(hDC, rcItem.right - 1, rcItem.top, NULL);
	::LineTo(hDC, rcItem.right - 1, rcItem.bottom);
	if (hOldPen != NULL)
		::SelectObject(hDC, hOldPen);
	if (hPen != NULL)
		::DeleteObject(hPen);

	TCHAR szText[256] = {};
	HDITEM hdi = {};
	hdi.mask = HDI_TEXT | HDI_FORMAT | HDI_IMAGE;
	hdi.pszText = szText;
	hdi.cchTextMax = _countof(szText);
	if (!Header_GetItem(hHeader, iItem, &hdi))
		return;

	RECT rcText = rcItem;
	rcText.left += 6;
	rcText.right -= 6;

	HIMAGELIST himl = Header_GetImageList(hHeader);
	if (himl != NULL && (hdi.fmt & HDF_IMAGE) != 0 && hdi.iImage >= 0) {
		int cx = 0, cy = 0;
		::ImageList_GetIconSize(himl, &cx, &cy);
		const int iTop = rcItem.top + max(0, (rcItem.bottom - rcItem.top - cy) / 2);
		if ((hdi.fmt & HDF_BITMAP_ON_RIGHT) != 0 && rcText.right - cx > rcText.left) {
			::ImageList_Draw(himl, hdi.iImage, hDC, rcText.right - cx, iTop, ILD_TRANSPARENT);
			rcText.right -= cx + 2;
		} else if (rcText.left + cx < rcText.right) {
			::ImageList_Draw(himl, hdi.iImage, hDC, rcText.left, iTop, ILD_TRANSPARENT);
			rcText.left += cx + 2;
		}
	}

	UINT uFormat = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
	if ((hdi.fmt & HDF_CENTER) != 0)
		uFormat |= DT_CENTER;
	else if ((hdi.fmt & HDF_RIGHT) != 0)
		uFormat |= DT_RIGHT;
	else
		uFormat |= DT_LEFT;

	::SetBkMode(hDC, TRANSPARENT);
	::SetTextColor(hDC, FenixTheme_DarkText());
	HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(hHeader, WM_GETFONT, 0, 0));
	HGDIOBJ hOldFont = hFont != NULL ? ::SelectObject(hDC, hFont) : NULL;
	::DrawText(hDC, szText, -1, &rcText, uFormat);
	if (hOldFont != NULL)
		::SelectObject(hDC, hOldFont);
}

static void FenixTheme_PaintHeaderInto(HWND hHeader, HDC hDC)
{
	RECT rcClient = {};
	::GetClientRect(hHeader, &rcClient);

	static CBrush s_brushHdrBk;
	static COLORREF s_crHdrBk = CLR_NONE;
	::FillRect(hDC, &rcClient, FenixTheme_GetCachedBrush(s_brushHdrBk, s_crHdrBk, FenixTheme_DarkHeaderBack()));

	const int iItems = Header_GetItemCount(hHeader);
	for (int i = 0; i < iItems; ++i) {
		RECT rcItem = {};
		if (Header_GetItemRect(hHeader, i, &rcItem) && rcItem.right > rcItem.left)
			FenixTheme_DrawHeaderItemEx(hHeader, hDC, i, rcItem);
	}
}

// Painting the header from its own subclass removes every dependency on the
// parent list receiving (and forwarding) NM_CUSTOMDRAW, which silently failed
// for lists whose header is created after the window was themed.
static LRESULT CALLBACK FenixTheme_HeaderSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam,
	LPARAM lParam, UINT_PTR, DWORD_PTR dwRefData)
{
	if (uMsg == WM_NCDESTROY) {
		::RemoveWindowSubclass(hWnd, FenixTheme_HeaderSubclassProc, FENIX_HEADER_SUBCLASS_ID);
		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}
	if (dwRefData == 0)
		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);

	switch (uMsg) {
	case WM_ERASEBKGND:
		return TRUE; // everything is painted in WM_PAINT

	case WM_PRINTCLIENT:
		FenixTheme_PaintHeaderInto(hWnd, reinterpret_cast<HDC>(wParam));
		return 0;

	case WM_PAINT:
	{
		PAINTSTRUCT ps = {};
		HDC hDC = ::BeginPaint(hWnd, &ps);
		if (hDC != NULL) {
			RECT rc = {};
			::GetClientRect(hWnd, &rc);
			// double buffer: the whole header repaints while dragging dividers
			HDC hMem = ::CreateCompatibleDC(hDC);
			HBITMAP hBmp = (hMem != NULL) ? ::CreateCompatibleBitmap(hDC, rc.right, rc.bottom) : NULL;
			if (hBmp != NULL) {
				HGDIOBJ hOld = ::SelectObject(hMem, hBmp);
				FenixTheme_PaintHeaderInto(hWnd, hMem);
				::BitBlt(hDC, 0, 0, rc.right, rc.bottom, hMem, 0, 0, SRCCOPY);
				::SelectObject(hMem, hOld);
				::DeleteObject(hBmp);
			} else
				FenixTheme_PaintHeaderInto(hWnd, hDC);
			if (hMem != NULL)
				::DeleteDC(hMem);
			::EndPaint(hWnd, &ps);
		}
		return 0;
	}

	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case HDM_SETITEMA:
	case HDM_SETITEMW:
	case HDM_SETORDERARRAY:
	{
		// dragging dividers/columns leaves debris with a partial invalidate
		const LRESULT lResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
		::InvalidateRect(hWnd, NULL, FALSE);
		return lResult;
	}
	}
	return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

// A SysListView32 creates its SysHeader32 lazily (on the first
// LVM_INSERTCOLUMN), so windows themed before calling <list>.Init() never saw
// it through EnumChildWindows and the header kept the light theme.
static void FenixTheme_ApplyToListHeader(HWND hWndList, bool bDarkMode)
{
	HWND hHeader = reinterpret_cast<HWND>(::SendMessage(hWndList, LVM_GETHEADER, 0, 0));
	if (hHeader == NULL || hHeader == hWndList || !::IsWindow(hHeader))
		return;

	static HMODULE s_hUxTheme = ::LoadLibrary(_T("uxtheme.dll"));
	if (s_hUxTheme != NULL) {
		SetWindowThemeFn pSetWindowTheme = reinterpret_cast<SetWindowThemeFn>(
			::GetProcAddress(s_hUxTheme, "SetWindowTheme"));
		if (pSetWindowTheme != NULL)
			pSetWindowTheme(hHeader, bDarkMode ? L"" : NULL, bDarkMode ? L"" : NULL);
	}

	if (bDarkMode) {
		// SetWindowSubclass does not reorder the chain: remove first so our
		// proc ends up ahead of any subclass installed later.
		::RemoveWindowSubclass(hHeader, FenixTheme_HeaderSubclassProc, FENIX_HEADER_SUBCLASS_ID);
		::SetWindowSubclass(hHeader, FenixTheme_HeaderSubclassProc, FENIX_HEADER_SUBCLASS_ID, 1);
	} else
		::RemoveWindowSubclass(hHeader, FenixTheme_HeaderSubclassProc, FENIX_HEADER_SUBCLASS_ID);

	::InvalidateRect(hHeader, NULL, TRUE);
}

// Fenix: flechas de desplazamiento de las pestanas (msctls_updown32) en oscuro.
// El control las pinta siempre con el tema claro; se dibujan aqui a mano.
static const UINT_PTR FENIX_UPDOWN_SUBCLASS_ID = 0xF70D;

static void FenixTheme_PaintUpDownArrow(HDC hDC, const RECT &rc, bool bHorz, bool bFirst, COLORREF cr)
{
	const int cx = (rc.left + rc.right) / 2, cy = (rc.top + rc.bottom) / 2;
	const int s = max(2, min(rc.right - rc.left, rc.bottom - rc.top) / 4);
	POINT pt[3];
	if (bHorz) {
		const int d = bFirst ? -1 : 1;
		// base en el lado contrario y punta hacia d: la izquierda apunta a la izquierda
		pt[0] = { cx - d * s, cy - 2 * s }; pt[1] = { cx - d * s, cy + 2 * s }; pt[2] = { cx + d * s, cy };
	} else {
		const int d = bFirst ? -1 : 1;
		pt[0] = { cx - 2 * s, cy - d * s }; pt[1] = { cx + 2 * s, cy - d * s }; pt[2] = { cx, cy + d * s };
	}
	HBRUSH hBr = ::CreateSolidBrush(cr);
	HPEN hPen = ::CreatePen(PS_SOLID, 1, cr);
	HGDIOBJ hOldBr = ::SelectObject(hDC, hBr), hOldPen = ::SelectObject(hDC, hPen);
	::Polygon(hDC, pt, 3);
	::SelectObject(hDC, hOldBr); ::SelectObject(hDC, hOldPen);
	::DeleteObject(hBr); ::DeleteObject(hPen);
}

static LRESULT CALLBACK FenixTheme_UpDownSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
	switch (uMsg) {
	case WM_NCDESTROY:
		::RemoveWindowSubclass(hWnd, FenixTheme_UpDownSubclassProc, FENIX_UPDOWN_SUBCLASS_ID);
		break;
	case WM_ERASEBKGND:
		return TRUE;
	case WM_PAINT:
		if (thePrefs.GetFenixDarkMode()) {
			PAINTSTRUCT ps = {};
			HDC hDC = ::BeginPaint(hWnd, &ps);
			RECT rc;
			::GetClientRect(hWnd, &rc);
			const bool bHorz = (::GetWindowLongPtr(hWnd, GWL_STYLE) & UDS_HORZ) != 0;
			RECT r1 = rc, r2 = rc;
			if (bHorz)
				r1.right = r2.left = (rc.left + rc.right) / 2;
			else
				r1.bottom = r2.top = (rc.top + rc.bottom) / 2;
			HBRUSH hBack = ::CreateSolidBrush(FenixTheme_DarkBack());
			HBRUSH hFrame = ::CreateSolidBrush(FenixTheme_DarkBorder());
			::FillRect(hDC, &rc, hBack);
			::FrameRect(hDC, &r1, hFrame);
			::FrameRect(hDC, &r2, hFrame);
			::DeleteObject(hBack);
			::DeleteObject(hFrame);
			FenixTheme_PaintUpDownArrow(hDC, r1, bHorz, true, FenixTheme_DarkText());
			FenixTheme_PaintUpDownArrow(hDC, r2, bHorz, false, FenixTheme_DarkText());
			::EndPaint(hWnd, &ps);
			return 0;
		}
		break;
	}
	return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

static void FenixTheme_HookTabUpDown(HWND hTab)
{
	for (HWND hChild = ::GetWindow(hTab, GW_CHILD); hChild != NULL; hChild = ::GetWindow(hChild, GW_HWNDNEXT)) {
		if (FenixTheme_IsClass(hChild, _T("msctls_updown32"))) {
			::SetWindowSubclass(hChild, FenixTheme_UpDownSubclassProc, FENIX_UPDOWN_SUBCLASS_ID, 0);
			::InvalidateRect(hChild, NULL, TRUE);
		}
	}
}

// Las fichas normales (hojas de propiedades) no admiten NM_CUSTOMDRAW y sin tema
// visual se pintan en blanco: se dibujan enteras aqui. Las de eMule que ya se
// dibujan solas llevan TCS_OWNERDRAWFIXED.
static bool FenixTheme_PaintTabs(HWND hWnd)
{
	if (!FenixTheme_IsClass(hWnd, _T("SysTabControl32"))
		|| (::GetWindowLongPtr(hWnd, GWL_STYLE) & (TCS_OWNERDRAWFIXED | TCS_VERTICAL | TCS_BUTTONS)) != 0)
		return false;
	PAINTSTRUCT ps = {};
	HDC hDC = ::BeginPaint(hWnd, &ps);
	if (hDC == NULL)
		return false;
	RECT rcClient;
	::GetClientRect(hWnd, &rcClient);
	::FillRect(hDC, &rcClient, FenixTheme_GetDialogBrush());
	HBRUSH hBorder = ::CreateSolidBrush(FenixTheme_DarkBorder());
	const int iItems = TabCtrl_GetItemCount(hWnd);
	const int iCurSel = TabCtrl_GetCurSel(hWnd);
	RECT rcItem = {};
	if (iItems > 0 && TabCtrl_GetItemRect(hWnd, iItems - 1, &rcItem)) {
		RECT rcBody = rcClient;
		RECT rcFirst = {};
		TabCtrl_GetItemRect(hWnd, 0, &rcFirst);
		rcBody.top = max(rcItem.bottom, rcFirst.bottom);
		::FrameRect(hDC, &rcBody, hBorder);
	}
	HFONT hFont = reinterpret_cast<HFONT>(::SendMessage(hWnd, WM_GETFONT, 0, 0));
	HGDIOBJ hOldFont = hFont != NULL ? ::SelectObject(hDC, hFont) : NULL;
	::SetBkMode(hDC, TRANSPARENT);
	::SetTextColor(hDC, FenixTheme_DarkText());
	HIMAGELIST hImages = TabCtrl_GetImageList(hWnd);
	for (int i = 0; i < iItems; ++i) {
		TCHAR szText[256] = {};
		TCITEM tci = {};
		tci.mask = TCIF_TEXT | TCIF_IMAGE;
		tci.pszText = szText;
		tci.cchTextMax = _countof(szText);
		if (!TabCtrl_GetItem(hWnd, i, &tci) || !TabCtrl_GetItemRect(hWnd, i, &rcItem))
			continue;
		HBRUSH hBack = ::CreateSolidBrush(i == iCurSel ? FenixTheme_DarkAccent() : FenixTheme_DarkHeaderBack());
		::FillRect(hDC, &rcItem, hBack);
		::DeleteObject(hBack);
		::FrameRect(hDC, &rcItem, hBorder);
		rcItem.left += 6;
		rcItem.right -= 3;
		int cxImage = 0, cyImage = 0;
		if (hImages != NULL && tci.iImage >= 0 && ::ImageList_GetIconSize(hImages, &cxImage, &cyImage)) {
			::ImageList_Draw(hImages, tci.iImage, hDC, rcItem.left, (rcItem.top + rcItem.bottom - cyImage) / 2, ILD_TRANSPARENT);
			rcItem.left += cxImage + 4;
		}
		::DrawText(hDC, szText, -1, &rcItem, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX | (cxImage > 0 ? DT_LEFT : DT_CENTER));
	}
	if (hOldFont != NULL)
		::SelectObject(hDC, hOldFont);
	::DeleteObject(hBorder);
	::EndPaint(hWnd, &ps);
	return true;
}

// franja clara que la barra de herramientas deja bajo sus botones
static void FenixTheme_PaintToolbarRest(HWND hWnd)
{
	RECT rcClient;
	::GetClientRect(hWnd, &rcClient);
	LONG lBottom = 0;
	for (int i = (int)::SendMessage(hWnd, TB_BUTTONCOUNT, 0, 0); --i >= 0;) {
		RECT rcItem = {};
		if (::SendMessage(hWnd, TB_GETITEMRECT, i, reinterpret_cast<LPARAM>(&rcItem)))
			lBottom = max(lBottom, rcItem.bottom);
	}
	if (lBottom > 0 && lBottom < rcClient.bottom) {
		rcClient.top = lBottom;
		HDC hDC = ::GetDC(hWnd);
		if (hDC != NULL) {
			::FillRect(hDC, &rcClient, FenixTheme_GetDialogBrush());
			::ReleaseDC(hWnd, hDC);
		}
	}
}

static LRESULT CALLBACK FenixTheme_SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR dwRefData)
{
	if (uMsg == WM_NCDESTROY) {
		HFONT hThemeFont = reinterpret_cast<HFONT>(::RemoveProp(hWnd, FENIX_THEME_FONT_PROP));
		if (hThemeFont != NULL)
			::DeleteObject(hThemeFont);
		::RemoveProp(hWnd, FENIX_THEME_ORIGINAL_FONT_PROP);
		::RemoveWindowSubclass(hWnd, FenixTheme_SubclassProc, FENIX_THEME_SUBCLASS_ID);
		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}

	const bool bDarkMode = dwRefData != 0;
	if (!bDarkMode)
		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);

	switch (uMsg) {
	case WM_PARENTNOTIFY:
		// las pestanas crean sus flechas cuando no caben: tematizarlas al aparecer
		if (FenixTheme_IsClass(hWnd, _T("SysTabControl32"))) {
			const LRESULT lResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
			FenixTheme_HookTabUpDown(hWnd);
			return lResult;
		}
		break;

	case WM_ERASEBKGND:
		if (FenixTheme_IsSizeGrip(hWnd)
			|| FenixTheme_IsContainerWindow(hWnd) || FenixTheme_IsToolbarWindow(hWnd)) {
			CRect rcClient;
			::GetClientRect(hWnd, &rcClient);
			::FillRect(reinterpret_cast<HDC>(wParam), &rcClient, FenixTheme_GetDialogBrush());
			return TRUE;
		}
		break;

	case WM_NOTIFY:
	{
		const LRESULT lResult = FenixTheme_OnNotify(lParam);
		if (lResult != 0)
			return lResult;
		break;
	}

	case LVM_INSERTCOLUMNA:
	case LVM_INSERTCOLUMNW:
	{
		// the header control may have just been created with this column
		const LRESULT lResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
		FenixTheme_ApplyToListHeader(hWnd, thePrefs.GetFenixDarkMode());
		return lResult;
	}

	case WM_PAINT:
		if (FenixTheme_PaintSizeGrip(hWnd))
			return 0;
		if (FenixTheme_PaintButton(hWnd))
			return 0;
		if (FenixTheme_PaintTabs(hWnd))
			return 0;
		if (FenixTheme_IsClass(hWnd, _T("ToolbarWindow32"))) {
			const LRESULT lResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
			FenixTheme_PaintToolbarRest(hWnd);
			return lResult;
		}
		if (FenixTheme_IsClass(hWnd, _T("msctls_statusbar32")) && FenixTheme_PaintStatusBar(hWnd))
			return 0;
		if (FenixTheme_IsClass(hWnd, _T("ComboBox"))) {
			const LRESULT lResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
			FenixTheme_DrawComboBoxOverlay(hWnd);
			return lResult;
		}
		break;

	case WM_SIZE:
	case WM_SETTEXT:
	case WM_ENABLE:
	case BM_SETCHECK:
	case BM_SETSTATE:
	{
		const LRESULT lResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
		// un texto que cambia (p. ej. "Lista de servidores (N)") puede necesitar mas sitio
		if (uMsg == WM_SETTEXT && thePrefs.GetFenixLargeDownloadRows())
			FenixTheme_FitLargeControl(hWnd);
		if (FenixTheme_IsTextLikeControl(hWnd))
			::RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
		if (uMsg == WM_SIZE && FenixTheme_IsClass(hWnd, _T("SysTabControl32")))
			FenixTheme_HookTabUpDown(hWnd); // las flechas aparecen al no caber las pestanas
		// la ventana recoloca sus controles al cambiar de tamano: volver a dar
		// a los textos grandes el sitio que necesitan
		if (uMsg == WM_SIZE && thePrefs.GetFenixLargeDownloadRows() && FenixTheme_IsContainerWindow(hWnd))
			::EnumChildWindows(hWnd, FenixTheme_FitChildProc, 0);
		return lResult;
	}

	case WM_CTLCOLORDLG:
		FenixTheme_PrepareCtlColor(reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam), false);
		return reinterpret_cast<LRESULT>(FenixTheme_GetDialogBrush());

	case WM_CTLCOLOREDIT:
		FenixTheme_PrepareCtlColor(reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam), true);
		return reinterpret_cast<LRESULT>(FenixTheme_GetEditBrush());

	case WM_CTLCOLORSTATIC:
	case WM_CTLCOLORBTN:
	case WM_CTLCOLORLISTBOX:
	case WM_CTLCOLORMSGBOX:
		FenixTheme_PrepareCtlColor(reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam), false);
		return reinterpret_cast<LRESULT>(FenixTheme_GetDialogBrush());

	}

	return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

static void FenixTheme_ApplyCommonControlColors(HWND hWnd, bool bDarkMode)
{
	TCHAR szClassName[64] = {};
	if (!::GetClassName(hWnd, szClassName, _countof(szClassName)))
		return;

	const COLORREF crBack = FenixTheme_GetListBackColor(bDarkMode);
	const COLORREF crText = FenixTheme_GetTextColor(bDarkMode);

	if (_tcsicmp(szClassName, _T("SysListView32")) == 0) {
		LVBKIMAGE lvimg = {};
		lvimg.ulFlags = 0;
		::SendMessage(hWnd, LVM_SETBKIMAGE, 0, reinterpret_cast<LPARAM>(&lvimg));
		::SendMessage(hWnd, LVM_SETBKCOLOR, 0, crBack);
		::SendMessage(hWnd, LVM_SETTEXTBKCOLOR, 0, crBack);
		::SendMessage(hWnd, LVM_SETTEXTCOLOR, 0, crText);
	} else if (_tcsicmp(szClassName, _T("SysTreeView32")) == 0) {
		::SendMessage(hWnd, TVM_SETBKCOLOR, 0, crBack);
		::SendMessage(hWnd, TVM_SETTEXTCOLOR, 0, crText);
	} else if (_tcsicmp(szClassName, _T("SysHeader32")) == 0) {
		// There is no message to set a header background color; the dark look
		// comes from FenixTheme_HeaderSubclassProc.
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsstr(szClassName, _T("RichEdit")) != NULL) {
		::SendMessage(hWnd, EM_SETBKGNDCOLOR, FALSE, bDarkMode ? FenixTheme_DarkListBack() : ::GetSysColor(COLOR_WINDOW));
		CHARFORMAT2 cf = {};
		cf.cbSize = sizeof cf;
		cf.dwMask = CFM_COLOR;
		cf.crTextColor = crText;
		if (thePrefs.GetFenixMorphDesignColors()
			&& (::GetWindowLongPtr(hWnd, GWL_STYLE) & ES_READONLY) != 0) {
			cf.dwMask |= CFM_FACE | CFM_WEIGHT;
			_tcsncpy_s(cf.szFaceName, _countof(cf.szFaceName), _T("Segoe UI"), _TRUNCATE);
			cf.wWeight = 600;
		}
		CHARRANGE crSelection = {};
		::SendMessage(hWnd, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&crSelection));
		::SendMessage(hWnd, EM_SETCHARFORMAT, SCF_DEFAULT, reinterpret_cast<LPARAM>(&cf));
		::SendMessage(hWnd, EM_SETCHARFORMAT, SCF_ALL, reinterpret_cast<LPARAM>(&cf));
		::SendMessage(hWnd, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&crSelection));
	} else if (_tcsicmp(szClassName, _T("Edit")) == 0) {
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsicmp(szClassName, _T("ComboBox")) == 0) {
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsicmp(szClassName, _T("SysTabControl32")) == 0) {
		::SendMessage(hWnd, TCM_SETMINTABWIDTH, 0, bDarkMode && thePrefs.GetFenixMorphCompactTabs() ? 72 : -1);
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsicmp(szClassName, _T("Button")) == 0 || _tcsicmp(szClassName, _T("Static")) == 0) {
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsicmp(szClassName, _T("ToolbarWindow32")) == 0) {
		LONG_PTR lStyle = ::GetWindowLongPtr(hWnd, GWL_STYLE);
		// The compact toolbars used by Tráfico are drawn over their
		// parent. Keeping them transparent is required so the dark parent
		// surface remains visible behind their icons and labels.
		// Stock eMule removes TBSTYLE_TRANSPARENT on comctl32 >= 6.16 (Vista+)
		// because it paints a black/garbage background in the light theme.
		// Only add it in dark mode and undo our own change in light mode.
		static const LPCTSTR s_pszFenixTbTransparent = _T("FenixTbTransparent");
		if (bDarkMode) {
			if ((lStyle & TBSTYLE_TRANSPARENT) == 0) {
				lStyle |= TBSTYLE_TRANSPARENT;
				::SetProp(hWnd, s_pszFenixTbTransparent, reinterpret_cast<HANDLE>(1));
				::SetWindowLongPtr(hWnd, GWL_STYLE, lStyle);
				::SendMessage(hWnd, TB_SETSTYLE, 0, lStyle);
			}
		} else if (::GetProp(hWnd, s_pszFenixTbTransparent) != NULL) {
			::RemoveProp(hWnd, s_pszFenixTbTransparent);
			lStyle &= ~static_cast<LONG_PTR>(TBSTYLE_TRANSPARENT);
			::SetWindowLongPtr(hWnd, GWL_STYLE, lStyle);
			::SendMessage(hWnd, TB_SETSTYLE, 0, lStyle);
		}
		::SendMessage(hWnd, CCM_SETBKCOLOR, 0, bDarkMode ? FenixTheme_DarkBack() : ::GetSysColor(COLOR_BTNFACE));
#ifdef TB_SETCOLORSCHEME
		COLORSCHEME cs = {};
		cs.dwSize = sizeof cs;
		cs.clrBtnHighlight = bDarkMode ? FenixTheme_DarkBorder() : ::GetSysColor(COLOR_BTNHIGHLIGHT);
		cs.clrBtnShadow = bDarkMode ? FenixTheme_DarkBack() : ::GetSysColor(COLOR_BTNSHADOW);
		::SendMessage(hWnd, TB_SETCOLORSCHEME, 0, reinterpret_cast<LPARAM>(&cs));
#endif
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsicmp(szClassName, _T("ReBarWindow32")) == 0) {
		::SendMessage(hWnd, RB_SETBKCOLOR, 0, bDarkMode ? FenixTheme_DarkBack() : ::GetSysColor(COLOR_BTNFACE));
		::SendMessage(hWnd, RB_SETTEXTCOLOR, 0, bDarkMode ? FenixTheme_DarkText() : ::GetSysColor(COLOR_BTNTEXT));
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsicmp(szClassName, _T("msctls_progress32")) == 0) {
		// de-themed in dark mode: the classic progress bar would paint a white
		// track (e.g. below the search results list)
		::SendMessage(hWnd, PBM_SETBKCOLOR, 0, bDarkMode ? FenixTheme_DarkListBack() : CLR_DEFAULT);
		::SendMessage(hWnd, PBM_SETBARCOLOR, 0, bDarkMode ? FenixTheme_GetAccentColor(true) : CLR_DEFAULT);
		::InvalidateRect(hWnd, NULL, TRUE);
	} else if (_tcsicmp(szClassName, _T("msctls_statusbar32")) == 0) {
		::SendMessage(hWnd, SB_SETBKCOLOR, 0, bDarkMode ? FenixTheme_DarkBack() : ::GetSysColor(COLOR_BTNFACE));
		::InvalidateRect(hWnd, NULL, TRUE);
	}
}

static bool FenixTheme_IsContentEditor(HWND hWnd)
{
	TCHAR szClassName[64] = {};
	if (!::GetClassName(hWnd, szClassName, _countof(szClassName)))
		return false;
	const bool bIsEditor = _tcsicmp(szClassName, _T("Edit")) == 0
		|| _tcsstr(szClassName, _T("RichEdit")) != NULL;
	return bIsEditor && (::GetWindowLongPtr(hWnd, GWL_STYLE) & ES_READONLY) == 0;
}

// "Large texts and rows for high resolution": every list and tree (main
// window, Preferences option trees, dialogs) uses a 130% font; owner-drawn
// lists also get taller rows (MeasureItem). Lists and trees scroll, so a
// larger font never clips them, unlike fixed-size labels and buttons.
static bool FenixTheme_IsUnderOwnZoom(HWND hWnd)
{
	// Preferencias amplia sus paginas ella misma (posicion, tamano y letra):
	// alli solo las listas y arboles reciben la letra grande desde aqui.
	for (HWND h = hWnd; h != NULL; h = ::GetParent(h)) {
		if (::GetProp(h, FENIX_THEME_OWN_ZOOM_PROP) != NULL)
			return true;
		if ((::GetWindowLongPtr(h, GWL_STYLE) & WS_CHILD) == 0)
			break;
	}
	return false;
}

static bool s_bFenixTemplateZoom = false;

DLGTEMPLATE* FenixTheme_CreateZoomedTemplate(const DLGTEMPLATE *pTemplate)
{
	CString strFace;
	WORD wSize = 0;
	if (!s_bFenixTemplateZoom || pTemplate == NULL
		|| !CDialogTemplate::GetFont(pTemplate, strFace, wSize) || wSize < 8 || wSize > 9)
		return NULL;
	CDialogTemplate dlgTemplate(pTemplate);
	if (!dlgTemplate.SetFont(strFace, (WORD)MulDiv(wSize, 125, 100)))
		return NULL;
	DLGTEMPLATE *pNew = static_cast<DLGTEMPLATE*>(::GlobalAlloc(GMEM_FIXED, dlgTemplate.m_dwTemplateSize));
	if (pNew == NULL)
		return NULL;
	const void *pSrc = ::GlobalLock(dlgTemplate.m_hTemplate);
	if (pSrc == NULL) {
		::GlobalFree(pNew);
		return NULL;
	}
	memcpy(pNew, pSrc, dlgTemplate.m_dwTemplateSize);
	::GlobalUnlock(dlgTemplate.m_hTemplate);
	return pNew;
}

class CFenixOccManager : public COccManager
{
public:
	virtual const DLGTEMPLATE* PreCreateDialog(_AFX_OCC_DIALOG_INFO *pInfo, const DLGTEMPLATE *pOrigTemplate)
	{
		const DLGTEMPLATE *pTemplate = COccManager::PreCreateDialog(pInfo, pOrigTemplate);
		if (!s_bFenixTemplateZoom || pTemplate == NULL || pInfo == NULL)
			return pTemplate;
		// PostCreateDialog() libera m_pNewTemplate con GlobalFree()
		DLGTEMPLATE *pNew = FenixTheme_CreateZoomedTemplate(pTemplate);
		if (pNew == NULL)
			return pTemplate;
		if (pInfo->m_pNewTemplate != NULL)
			::GlobalFree(pInfo->m_pNewTemplate);
		pInfo->m_pNewTemplate = pNew;
		return pNew;
	}
};

void FenixTheme_EnableTemplateZoom()
{
	static CFenixOccManager s_occManager;
	AfxEnableControlContainer(&s_occManager);
}

void FenixTheme_StartTemplateZoom()
{
	s_bFenixTemplateZoom = thePrefs.GetFenixLargeDownloadRows();
}

bool FenixTheme_IsFontAlreadyLarge(HFONT hFont)
{
	LOGFONT lf = {};
	if (!s_bFenixTemplateZoom || hFont == NULL || ::GetObject(hFont, sizeof lf, &lf) == 0)
		return false;
	HDC hDC = ::GetDC(NULL);
	const int iDpi = hDC != NULL ? ::GetDeviceCaps(hDC, LOGPIXELSY) : 96;
	if (hDC != NULL)
		::ReleaseDC(NULL, hDC);
	return abs(lf.lfHeight) > MulDiv(9, iDpi, 72);
}

int FenixTheme_GetTextHeight(HWND hWnd)
{
	HDC hDC = ::GetDC(hWnd);
	if (hDC == NULL)
		return 16;
	HGDIOBJ hFont = reinterpret_cast<HGDIOBJ>(::SendMessage(hWnd, WM_GETFONT, 0, 0));
	HGDIOBJ hOld = ::SelectObject(hDC, hFont != NULL ? hFont : ::GetStockObject(DEFAULT_GUI_FONT));
	TEXTMETRIC tm = {};
	::GetTextMetrics(hDC, &tm);
	::SelectObject(hDC, hOld);
	::ReleaseDC(hWnd, hDC);
	return tm.tmHeight;
}

static bool FenixTheme_IsLargeTextTarget(HWND hWnd)
{
	if (!thePrefs.GetFenixLargeDownloadRows())
		return false;
	TCHAR szClassName[64] = {};
	if (!::GetClassName(hWnd, szClassName, _countof(szClassName)))
		return false;
	if (_tcsicmp(szClassName, _T("SysListView32")) == 0 || _tcsicmp(szClassName, _T("SysTreeView32")) == 0)
		return true;
	// "en todos sitios igual de grande": tambien textos, botones, casillas,
	// cuadros de texto, desplegables, pestanas, registros y barra de estado
	const bool bOther = _tcsicmp(szClassName, _T("Static")) == 0
		|| _tcsicmp(szClassName, _T("Button")) == 0
		|| _tcsicmp(szClassName, _T("Edit")) == 0
		|| _tcsicmp(szClassName, _T("ComboBox")) == 0
		|| _tcsicmp(szClassName, _T("ListBox")) == 0
		|| _tcsicmp(szClassName, _T("SysTabControl32")) == 0
		|| _tcsicmp(szClassName, _T("msctls_statusbar32")) == 0
		|| _tcsstr(szClassName, _T("RichEdit")) != NULL;
	return bOther && !FenixTheme_IsUnderOwnZoom(hWnd);
}

// Con la letra grande, un texto, casilla, boton o cuadro de texto pensado para
// la letra normal se cortaria: se agranda lo justo (nunca se encoge), sin
// salirse de la ventana que lo contiene.
static void FenixTheme_FitLargeControl(HWND hWnd)
{
	if (::GetProp(hWnd, FENIX_THEME_FONT_PROP) == NULL)
		return;
	TCHAR szClassName[64] = {};
	if (!::GetClassName(hWnd, szClassName, _countof(szClassName)))
		return;
	const bool bStatic = _tcsicmp(szClassName, _T("Static")) == 0;
	const bool bButton = _tcsicmp(szClassName, _T("Button")) == 0;
	const bool bEdit = _tcsicmp(szClassName, _T("Edit")) == 0;
	if (!bStatic && !bButton && !bEdit)
		return;
	const LONG_PTR lStyle = ::GetWindowLongPtr(hWnd, GWL_STYLE);
	const UINT uType = (UINT)(lStyle & BS_TYPEMASK);
	if (bButton && uType == BS_GROUPBOX)
		return;
	if (bStatic && ((lStyle & SS_TYPEMASK) == SS_ICON || (lStyle & SS_TYPEMASK) == SS_BITMAP
		|| (lStyle & SS_TYPEMASK) == SS_OWNERDRAW || (lStyle & SS_TYPEMASK) >= SS_BLACKRECT && (lStyle & SS_TYPEMASK) <= SS_WHITEFRAME
		|| (lStyle & SS_TYPEMASK) >= SS_ETCHEDHORZ))
		return;
	if (bEdit && (lStyle & ES_MULTILINE))
		return;
	HWND hParent = ::GetParent(hWnd);
	if (hParent == NULL)
		return;

	RECT rc = {};
	::GetWindowRect(hWnd, &rc);
	::MapWindowPoints(NULL, hParent, reinterpret_cast<LPPOINT>(&rc), 2);
	RECT rcParent = {};
	::GetClientRect(hParent, &rcParent);

	HDC hDC = ::GetDC(hWnd);
	if (hDC == NULL)
		return;
	HGDIOBJ hOld = ::SelectObject(hDC, reinterpret_cast<HFONT>(::SendMessage(hWnd, WM_GETFONT, 0, 0)));
	TEXTMETRIC tm = {};
	::GetTextMetrics(hDC, &tm);
	TCHAR szText[512] = {};
	::GetWindowText(hWnd, szText, _countof(szText));
	SIZE szText1 = {};
	::GetTextExtentPoint32(hDC, szText, (int)_tcslen(szText), &szText1);
	::SelectObject(hDC, hOld);
	::ReleaseDC(hWnd, hDC);
	// las barras separadoras son "Static" sin texto: no son etiquetas
	if (bStatic && szText[0] == _T('\0'))
		return;

	int cyNeed = tm.tmHeight + (bEdit ? 6 : 2);
	int cxNeed = rc.right - rc.left;
	const bool bCheckLike = bButton && (uType == BS_CHECKBOX || uType == BS_AUTOCHECKBOX || uType == BS_3STATE
		|| uType == BS_AUTO3STATE || uType == BS_RADIOBUTTON || uType == BS_AUTORADIOBUTTON);
	const bool bPush = bButton && (uType == BS_PUSHBUTTON || uType == BS_DEFPUSHBUTTON);
	const bool bSingleLineStatic = bStatic && (szText1.cx <= 0 || (rc.bottom - rc.top) < 2 * tm.tmHeight);
	if (bCheckLike)
		cxNeed = max(cxNeed, (int)szText1.cx + tm.tmHeight + 10);
	else if (bPush)
		cxNeed = max(cxNeed, (int)szText1.cx + 16);
	else if (bSingleLineStatic && (lStyle & SS_TYPEMASK) == SS_LEFT)
		cxNeed = max(cxNeed, (int)szText1.cx + 2);
	if (bPush)
		cyNeed += 6;
	if (bStatic && !bSingleLineStatic)
		cyNeed = rc.bottom - rc.top;	// texto de varias lineas: lo ajusta el propio control
	cxNeed = min(cxNeed, max((int)(rc.right - rc.left), (int)(rcParent.right - rc.left - 2)));
	const int cxNew = max((int)(rc.right - rc.left), cxNeed);
	const int cyNew = max((int)(rc.bottom - rc.top), cyNeed);
	if (cxNew == rc.right - rc.left && cyNew == rc.bottom - rc.top)
		return;
	// crecer hacia arriba y abajo por igual, para no pisar la fila siguiente;
	// un texto fijo (etiqueta encima de su campo) crece solo hacia arriba
	const int iGrow = cyNew - (rc.bottom - rc.top);
	const int iTop = bStatic ? rc.top - iGrow : rc.top - iGrow / 2;
	::SetWindowPos(hWnd, NULL, rc.left, max(0, iTop), cxNew, cyNew, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

// Pestanas con letra grande: las fichas son mas altas y el contenido de debajo
// (registro, informacion de servidores...) las tapaba. Se baja ese contenido
// hasta el borde inferior de las fichas.
struct SFenixTabFix
{
	HWND hTab;
	RECT rcTab;
	int iItemsBottom;
};

static BOOL CALLBACK FenixTheme_TabSiblingProc(HWND hWnd, LPARAM lParam)
{
	SFenixTabFix &fix = *reinterpret_cast<SFenixTabFix*>(lParam);
	// tambien los paneles ocultos (otra ficha): se veran al cambiar de ficha
	if (hWnd == fix.hTab || ::GetParent(hWnd) != ::GetParent(fix.hTab))
		return TRUE;
	RECT rc = {};
	::GetWindowRect(hWnd, &rc);
	::MapWindowPoints(NULL, ::GetParent(hWnd), reinterpret_cast<LPPOINT>(&rc), 2);
	// solo lo que esta dentro de la pestana y empieza a la altura de las fichas
	if (rc.left < fix.rcTab.left - 2 || rc.right > fix.rcTab.right + 2
		|| rc.top < fix.rcTab.top || rc.top >= fix.iItemsBottom || rc.bottom <= fix.iItemsBottom + 8)
		return TRUE;
	::SetWindowPos(hWnd, NULL, rc.left, fix.iItemsBottom, rc.right - rc.left, rc.bottom - fix.iItemsBottom,
		SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
	return TRUE;
}

static void FenixTheme_FitTabContent(HWND hTab)
{
	if (::GetProp(hTab, FENIX_THEME_FONT_PROP) == NULL || ::GetParent(hTab) == NULL)
		return;
	SFenixTabFix fix = {};
	fix.hTab = hTab;
	::GetWindowRect(hTab, &fix.rcTab);
	::MapWindowPoints(NULL, ::GetParent(hTab), reinterpret_cast<LPPOINT>(&fix.rcTab), 2);
	// fichas lo bastante altas para la letra grande
	int iTextHeight = 0;
	{
		HDC hDC = ::GetDC(hTab);
		if (hDC != NULL) {
			HGDIOBJ hOld = ::SelectObject(hDC, reinterpret_cast<HFONT>(::SendMessage(hTab, WM_GETFONT, 0, 0)));
			TEXTMETRIC tm = {};
			if (::GetTextMetrics(hDC, &tm))
				iTextHeight = tm.tmHeight;
			::SelectObject(hDC, hOld);
			::ReleaseDC(hTab, hDC);
		}
	}
	RECT rcItem = {};
	if (!TabCtrl_GetItemRect(hTab, 0, &rcItem))
		return;
	if (iTextHeight > 0 && rcItem.bottom - rcItem.top < iTextHeight + 8) {
		TabCtrl_SetPadding(hTab, 6, max(3, (iTextHeight + 8 - (int)(rcItem.bottom - rcItem.top)) / 2 + 3));
		TabCtrl_GetItemRect(hTab, 0, &rcItem);
	}
	const int iItemHeight = max((int)(rcItem.bottom - rcItem.top), iTextHeight + 8);
	int iRows = TabCtrl_GetRowCount(hTab);
	fix.iItemsBottom = fix.rcTab.top + max(1, iRows) * iItemHeight + 3;
	::EnumChildWindows(::GetParent(hTab), FenixTheme_TabSiblingProc, reinterpret_cast<LPARAM>(&fix));
}

static BOOL CALLBACK FenixTheme_FitChildProc(HWND hWnd, LPARAM)
{
	FenixTheme_FitLargeControl(hWnd);
	if (FenixTheme_IsClass(hWnd, _T("SysTabControl32")) && (::GetWindowLongPtr(hWnd, GWL_STYLE) & TCS_BOTTOM) == 0)
		FenixTheme_FitTabContent(hWnd);
	return TRUE;
}

// Owner-drawn list views only ask for their row height (WM_MEASUREITEM) when
// they are created or resized: nudge the size so a new font takes effect.
static void FenixTheme_RemeasureRows(HWND hWnd)
{
	TCHAR szClassName[64] = {};
	if (!::GetClassName(hWnd, szClassName, _countof(szClassName)))
		return;
	if (_tcsicmp(szClassName, _T("SysTreeView32")) == 0) {
		// a fixed item height (e.g. the Tweaks options tree) would keep the
		// rows at the old height: back to the font/image based default
		::SendMessage(hWnd, TVM_SETITEMHEIGHT, (WPARAM)-1, 0);
		::InvalidateRect(hWnd, NULL, TRUE);
		return;
	}
	if (_tcsicmp(szClassName, _T("SysListView32")) != 0)
		return;
	if ((::GetWindowLongPtr(hWnd, GWL_STYLE) & LVS_OWNERDRAWFIXED) == 0)
		return;
	RECT rc = {};
	::GetWindowRect(hWnd, &rc);
	const UINT uFlags = SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER;
	::SetWindowPos(hWnd, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top + 1, uFlags);
	::SetWindowPos(hWnd, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top, uFlags | SWP_FRAMECHANGED);
}

static void FenixTheme_ApplyMorphFont(HWND hWnd)
{
	const bool bLargeDownloadFont = FenixTheme_IsLargeTextTarget(hWnd);
	// Never substitute the UI font: every dialog template, status bar pane,
	// toolbar button and tree column in eMule is sized for the resource font,
	// so any other face/weight clips text all over the UI. The Morph option
	// only changes colors.
	const bool bUseMorphFont = false;
	const bool bUseThemeFont = bUseMorphFont || bLargeDownloadFont;
	HFONT hThemeFont = reinterpret_cast<HFONT>(::GetProp(hWnd, FENIX_THEME_FONT_PROP));
	if (!bUseThemeFont) {
		if (hThemeFont != NULL) {
			HFONT hOriginalFont = reinterpret_cast<HFONT>(::GetProp(hWnd, FENIX_THEME_ORIGINAL_FONT_PROP));
			if (hOriginalFont != NULL)
				::SendMessage(hWnd, WM_SETFONT, reinterpret_cast<WPARAM>(hOriginalFont), TRUE);
			::RemoveProp(hWnd, FENIX_THEME_ORIGINAL_FONT_PROP);
			::RemoveProp(hWnd, FENIX_THEME_FONT_PROP);
			::DeleteObject(hThemeFont);
			FenixTheme_RemeasureRows(hWnd);
		}
		return;
	}

	HFONT hOriginalFont = reinterpret_cast<HFONT>(::GetProp(hWnd, FENIX_THEME_ORIGINAL_FONT_PROP));
	if (hOriginalFont == NULL)
		hOriginalFont = reinterpret_cast<HFONT>(::SendMessage(hWnd, WM_GETFONT, 0, 0));
	if (hOriginalFont == NULL)
		hOriginalFont = static_cast<HFONT>(::GetStockObject(DEFAULT_GUI_FONT));
	LOGFONT lf = {};
	if (hOriginalFont == NULL || ::GetObject(hOriginalFont, sizeof lf, &lf) == 0)
		return;
	if (bLargeDownloadFont && hThemeFont == NULL && FenixTheme_IsFontAlreadyLarge(hOriginalFont)) {
		FenixTheme_RemeasureRows(hWnd);
		return;
	}
	if (bUseMorphFont) {
		NONCLIENTMETRICS ncm = {};
		ncm.cbSize = sizeof ncm;
		if (::SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0)) {
			_tcsncpy_s(lf.lfFaceName, _countof(lf.lfFaceName), ncm.lfMessageFont.lfFaceName, _TRUNCATE);
			lf.lfCharSet = ncm.lfMessageFont.lfCharSet;
			lf.lfPitchAndFamily = ncm.lfMessageFont.lfPitchAndFamily;
			lf.lfQuality = ncm.lfMessageFont.lfQuality;
		} else
			_tcsncpy_s(lf.lfFaceName, _countof(lf.lfFaceName), _T("Segoe UI"), _TRUNCATE);
		// Never bump the weight: semibold text is wider than the dialog
		// templates allow and clips labels, tabs and toolbar captions.
	}
	if (bLargeDownloadFont)
		lf.lfHeight = MulDiv(lf.lfHeight, 130, 100);
	HFONT hNewThemeFont = ::CreateFontIndirect(&lf);
	if (hNewThemeFont == NULL)
		return;

	::SetProp(hWnd, FENIX_THEME_ORIGINAL_FONT_PROP, hOriginalFont);
	::SetProp(hWnd, FENIX_THEME_FONT_PROP, hNewThemeFont);
	::SendMessage(hWnd, WM_SETFONT, reinterpret_cast<WPARAM>(hNewThemeFont), TRUE);
	if (hThemeFont != NULL)
		::DeleteObject(hThemeFont);
	FenixTheme_RemeasureRows(hWnd);
	FenixTheme_FitLargeControl(hWnd);
	if (FenixTheme_IsClass(hWnd, _T("SysTabControl32")))
		FenixTheme_FitTabContent(hWnd);
}

static void FenixTheme_ApplyMenuMode(bool bDarkMode)
{
	static int s_iLastMode = -1;
	const int iMode = bDarkMode ? 2 /* ForceDark */ : 0 /* Default */;
	if (s_iLastMode == iMode)
		return;

	static HMODULE s_hUxTheme = ::LoadLibrary(_T("uxtheme.dll"));
	if (s_hUxTheme == NULL)
		return;
	SetPreferredAppModeFn pSetPreferredAppMode = reinterpret_cast<SetPreferredAppModeFn>(
		::GetProcAddress(s_hUxTheme, "SetPreferredAppMode"));
	FlushMenuThemesFn pFlushMenuThemes = reinterpret_cast<FlushMenuThemesFn>(
		::GetProcAddress(s_hUxTheme, "FlushMenuThemes"));
	if (pSetPreferredAppMode == NULL)
		pSetPreferredAppMode = reinterpret_cast<SetPreferredAppModeFn>(
			::GetProcAddress(s_hUxTheme, reinterpret_cast<LPCSTR>(135)));
	if (pFlushMenuThemes == NULL)
		pFlushMenuThemes = reinterpret_cast<FlushMenuThemesFn>(
			::GetProcAddress(s_hUxTheme, reinterpret_cast<LPCSTR>(136)));
	if (pSetPreferredAppMode != NULL) {
		pSetPreferredAppMode(iMode);
		if (pFlushMenuThemes != NULL)
			pFlushMenuThemes();
		s_iLastMode = iMode;
	}
}

static void FenixTheme_ApplyToHwnd(HWND hWnd, bool bDarkMode)
{
	if (hWnd == NULL)
		return;

	FenixTheme_ApplyMorphFont(hWnd);

	if (bDarkMode || thePrefs.GetFenixMorphDesignColors())
		::SetWindowSubclass(hWnd, FenixTheme_SubclassProc, FENIX_THEME_SUBCLASS_ID, bDarkMode ? 1 : 0);
	else
		::RemoveWindowSubclass(hWnd, FenixTheme_SubclassProc, FENIX_THEME_SUBCLASS_ID);

	const BOOL bUseDark = bDarkMode ? TRUE : FALSE;
	static HMODULE s_hDwmApi = ::LoadLibrary(_T("dwmapi.dll"));
	if (s_hDwmApi != NULL) {
		DwmSetWindowAttributeFn pDwmSetWindowAttribute = reinterpret_cast<DwmSetWindowAttributeFn>(::GetProcAddress(s_hDwmApi, "DwmSetWindowAttribute"));
		if (pDwmSetWindowAttribute != NULL) {
			pDwmSetWindowAttribute(hWnd, 20, &bUseDark, sizeof bUseDark);
			pDwmSetWindowAttribute(hWnd, 19, &bUseDark, sizeof bUseDark);
		}
	}

	static HMODULE s_hUxTheme = ::LoadLibrary(_T("uxtheme.dll"));
	if (s_hUxTheme != NULL) {
		SetWindowThemeFn pSetWindowTheme = reinterpret_cast<SetWindowThemeFn>(::GetProcAddress(s_hUxTheme, "SetWindowTheme"));
		if (pSetWindowTheme != NULL) {
			TCHAR szClassName[64] = {};
			::GetClassName(hWnd, szClassName, _countof(szClassName));
			if (_tcsicmp(szClassName, _T("Button")) == 0)
				pSetWindowTheme(hWnd, bDarkMode ? L"" : NULL, NULL);
			if (bDarkMode && (_tcsicmp(szClassName, _T("ComboBox")) == 0
				|| _tcsicmp(szClassName, _T("Edit")) == 0))
				pSetWindowTheme(hWnd, L"DarkMode_CFD", NULL);
			if (bDarkMode && (_tcsicmp(szClassName, _T("SysListView32")) == 0
				|| _tcsicmp(szClassName, _T("SysTreeView32")) == 0
				|| _tcsstr(szClassName, _T("RichEdit")) != NULL
				|| (::GetWindowLongPtr(hWnd, GWL_STYLE) & WS_VSCROLL) != 0))
				pSetWindowTheme(hWnd, L"DarkMode_Explorer", NULL);
			else if (bDarkMode && (_tcsicmp(szClassName, _T("ToolbarWindow32")) == 0
				// "DarkMode_Explorer" does not exist for tab controls: uxtheme
				// falls back to the light "Tab" theme, which repaints the tab
				// body/pane white over our dark erase. De-theme it instead.
				|| _tcsicmp(szClassName, _T("SysTabControl32")) == 0
				|| _tcsicmp(szClassName, _T("ReBarWindow32")) == 0
				|| _tcsicmp(szClassName, _T("SysHeader32")) == 0
				// comctl32 v6 keeps painting (and animating) msctls_progress32
				// on PBM_SETRANGE32/PBM_SETPOS, covering what CProgressCtrlX
				// draws with the light theme parts.
				|| _tcsicmp(szClassName, _T("msctls_progress32")) == 0
				|| _tcsicmp(szClassName, _T("msctls_statusbar32")) == 0))
				// both parameters must be "" to actually remove the visual
				// style; pszSubIdList=NULL keeps the default class list active
				pSetWindowTheme(hWnd, L"", L"");
			else if (!bDarkMode)
				pSetWindowTheme(hWnd, NULL, NULL);
		}
	}

	FenixTheme_ApplyCommonControlColors(hWnd, bDarkMode);
	if (FenixTheme_IsClass(hWnd, _T("SysTabControl32")))
		FenixTheme_HookTabUpDown(hWnd);
	if (FenixTheme_IsClass(hWnd, _T("SysListView32")))
		FenixTheme_ApplyToListHeader(hWnd, bDarkMode);
	::RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

static BOOL CALLBACK FenixTheme_EnumChildProc(HWND hWnd, LPARAM lParam)
{
	FenixTheme_ApplyToHwnd(hWnd, lParam != 0);
	return TRUE;
}

static void FenixTheme_InstallAutoSuggestHook();
void FenixTheme_ApplyToWindow(CWnd *pWnd, bool bDarkMode)
{
	if (pWnd == NULL || pWnd->GetSafeHwnd() == NULL)
		return;

	FenixTheme_ApplyMenuMode(bDarkMode);
	FenixTheme_InstallAutoSuggestHook();
	FenixTheme_ApplyToHwnd(pWnd->GetSafeHwnd(), bDarkMode);
	::EnumChildWindows(pWnd->GetSafeHwnd(), FenixTheme_EnumChildProc, bDarkMode ? 1 : 0);
}

void FenixTheme_ApplyToHwndOnly(HWND hWnd, bool bDarkMode)
{
	FenixTheme_ApplyToHwnd(hWnd, bDarkMode);
}

void FenixTheme_ApplyToWindowOnly(CWnd *pWnd, bool bDarkMode)
{
	if (pWnd == NULL || pWnd->GetSafeHwnd() == NULL)
		return;

	FenixTheme_ApplyToHwnd(pWnd->GetSafeHwnd(), bDarkMode);
}

static BOOL CALLBACK FenixTheme_EnumThreadWndProc(HWND hWnd, LPARAM lParam)
{
	CWnd *pWnd = CWnd::FromHandle(hWnd);
	FenixTheme_ApplyToWindow(pWnd, lParam != 0);
	return TRUE;
}

// La lista de sugerencias de los cuadros de texto (autocompletar de Buscar,
// etc.) la crea Windows: se tematiza al aparecer, con fondo oscuro y letra clara.
static BOOL CALLBACK FenixTheme_ApplyChildProc(HWND hWnd, LPARAM lParam)
{
	FenixTheme_ApplyToHwnd(hWnd, lParam != 0);
	return TRUE;
}

static LRESULT CALLBACK FenixTheme_AutoSuggestSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
	if (uMsg == WM_NCDESTROY)
		::RemoveWindowSubclass(hWnd, FenixTheme_AutoSuggestSubclassProc, 0xFE01);
	const LRESULT lResult = ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	if (uMsg == WM_NOTIFY && thePrefs.GetFenixDarkMode()) {
		NMHDR *pHdr = reinterpret_cast<NMHDR*>(lParam);
		if (pHdr != NULL && pHdr->code == NM_CUSTOMDRAW && FenixTheme_IsClass(pHdr->hwndFrom, _T("SysListView32"))) {
			NMLVCUSTOMDRAW *pCD = reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
			if (pCD->nmcd.dwDrawStage == CDDS_PREPAINT)
				return lResult | CDRF_NOTIFYITEMDRAW;
			if (pCD->nmcd.dwDrawStage == CDDS_ITEMPREPAINT || pCD->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) {
				const bool bSelected = ListView_GetItemState(pHdr->hwndFrom, (int)pCD->nmcd.dwItemSpec, LVIS_SELECTED) != 0;
				pCD->clrText = bSelected ? RGB(255, 255, 255) : FenixTheme_DarkText();
				pCD->clrTextBk = bSelected ? FenixTheme_DarkAccent() : FenixTheme_DarkListBack();
				pCD->nmcd.uItemState &= ~CDIS_SELECTED;
				return CDRF_NEWFONT;
			}
		}
	}
	return lResult;
}

static void CALLBACK FenixTheme_WinEventProc(HWINEVENTHOOK, DWORD dwEvent, HWND hWnd, LONG idObject, LONG, DWORD, DWORD)
{
	if (hWnd == NULL || idObject != OBJID_WINDOW || dwEvent == EVENT_OBJECT_DESTROY || !::IsWindow(hWnd))
		return;
	TCHAR szClassName[64] = {};
	if (!::GetClassName(hWnd, szClassName, _countof(szClassName)) || _tcsicmp(szClassName, _T("Auto-Suggest Dropdown")) != 0)
		return;
	const bool bDark = thePrefs.GetFenixDarkMode();
	::SetWindowSubclass(hWnd, FenixTheme_AutoSuggestSubclassProc, 0xFE01, 0);
	FenixTheme_ApplyToHwnd(hWnd, bDark);
	::EnumChildWindows(hWnd, FenixTheme_ApplyChildProc, bDark ? 1 : 0);
	for (HWND hChild = ::FindWindowEx(hWnd, NULL, _T("SysListView32"), NULL); hChild != NULL;
		hChild = ::FindWindowEx(hWnd, hChild, _T("SysListView32"), NULL)) {
		const COLORREF crBack = bDark ? FenixTheme_DarkListBack() : ::GetSysColor(COLOR_WINDOW);
		const COLORREF crText = bDark ? FenixTheme_DarkText() : ::GetSysColor(COLOR_WINDOWTEXT);
		::SendMessage(hChild, LVM_SETBKCOLOR, 0, crBack);
		::SendMessage(hChild, LVM_SETTEXTBKCOLOR, 0, crBack);
		::SendMessage(hChild, LVM_SETTEXTCOLOR, 0, crText);
		::InvalidateRect(hChild, NULL, TRUE);
	}
}

static void FenixTheme_InstallAutoSuggestHook()
{
	static HWINEVENTHOOK s_hHook = NULL;
	if (s_hHook == NULL)
		s_hHook = ::SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_SHOW, NULL, FenixTheme_WinEventProc,
			::GetCurrentProcessId(), 0, WINEVENT_OUTOFCONTEXT);
}

void FenixTheme_ApplyToAllThreadWindows(bool bDarkMode)
{
	FenixTheme_ApplyMenuMode(bDarkMode);
	FenixTheme_InstallAutoSuggestHook();
	::EnumThreadWindows(::GetCurrentThreadId(), FenixTheme_EnumThreadWndProc, bDarkMode ? 1 : 0);
}

HBRUSH FenixTheme_GetCtlColor(CDC *pDC, UINT nCtlColor, bool bDarkMode)
{
	if (!bDarkMode || pDC == NULL)
		return NULL;

	pDC->SetTextColor(FenixTheme_DarkText());
	switch (nCtlColor) {
	case CTLCOLOR_DLG:
	case CTLCOLOR_STATIC:
	case CTLCOLOR_BTN:
	case CTLCOLOR_LISTBOX:
	case CTLCOLOR_MSGBOX:
		pDC->SetBkColor(FenixTheme_DarkBack());
		pDC->SetBkMode(TRANSPARENT);
		return FenixTheme_GetDialogBrush();
	case CTLCOLOR_EDIT:
		pDC->SetBkColor(FenixTheme_DarkListBack());
		return FenixTheme_GetEditBrush();
	}
	return NULL;
}

int FenixTheme_GetCheckGlyphSize(HDC hDC)
{
	int iDpi = 96;
	if (hDC != NULL)
		iDpi = ::GetDeviceCaps(hDC, LOGPIXELSY);
	else {
		HDC hScreen = ::GetDC(NULL);
		if (hScreen != NULL) {
			iDpi = ::GetDeviceCaps(hScreen, LOGPIXELSY);
			::ReleaseDC(NULL, hScreen);
		}
	}
	int iImg = MulDiv(16, max(96, iDpi), 96);
	if (thePrefs.GetFenixLargeDownloadRows())
		iImg = MulDiv(iImg, 130, 100);
	return iImg - max(3, MulDiv(3, iImg, 16));
}

COLORREF FenixTheme_GetDialogBackColor(bool bDarkMode)
{
	return bDarkMode ? FenixTheme_DarkBack() : ::GetSysColor(COLOR_3DFACE);
}

COLORREF FenixTheme_GetListBackColor(bool bDarkMode)
{
	return bDarkMode ? FenixTheme_DarkListBack() : ::GetSysColor(COLOR_WINDOW);
}

COLORREF FenixTheme_GetControlBackColor(bool bDarkMode)
{
	return bDarkMode ? FenixTheme_DarkControlBack() : ::GetSysColor(COLOR_BTNFACE);
}

COLORREF FenixTheme_GetHeaderBackColor(bool bDarkMode)
{
	return bDarkMode ? FenixTheme_DarkHeaderBack() : ::GetSysColor(COLOR_BTNFACE);
}

COLORREF FenixTheme_GetBorderColor(bool bDarkMode)
{
	return bDarkMode ? FenixTheme_DarkBorder() : ::GetSysColor(COLOR_BTNSHADOW);
}

COLORREF FenixTheme_GetDisabledTextColor(bool bDarkMode)
{
	return bDarkMode ? FENIX_DARK_DISABLED_TEXT : ::GetSysColor(COLOR_GRAYTEXT);
}

COLORREF FenixTheme_GetAccentColor(bool bDarkMode)
{
	return bDarkMode ? FenixTheme_DarkAccent() : ::GetSysColor(COLOR_HIGHLIGHT);
}

COLORREF FenixTheme_GetTextColor(bool bDarkMode)
{
	return bDarkMode ? FenixTheme_DarkText() : ::GetSysColor(COLOR_WINDOWTEXT);
}
