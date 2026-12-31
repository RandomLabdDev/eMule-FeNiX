#pragma once

void FenixTheme_ApplyToWindow(CWnd *pWnd, bool bDarkMode);
void FenixTheme_ApplyToWindowOnly(CWnd *pWnd, bool bDarkMode);
void FenixTheme_ApplyToHwndOnly(HWND hWnd, bool bDarkMode);
void FenixTheme_ApplyToAllThreadWindows(bool bDarkMode);
HBRUSH FenixTheme_GetCtlColor(CDC *pDC, UINT nCtlColor, bool bDarkMode);
// "Textos grandes": las ventanas se crean ya con la letra grande, asi Windows
// coloca y dimensiona todos los controles en proporcion. EnableTemplateZoom()
// sustituye a AfxEnableControlContainer(); StartTemplateZoom() fija el modo para
// toda la sesion cuando las preferencias ya estan cargadas.
void FenixTheme_EnableTemplateZoom();
void FenixTheme_StartTemplateZoom();
// copia de la plantilla con la letra grande (liberar con GlobalFree) o NULL
DLGTEMPLATE* FenixTheme_CreateZoomedTemplate(const DLGTEMPLATE *pTemplate);
// true si esa letra ya nacio grande y no hay que volver a ampliarla
bool FenixTheme_IsFontAlreadyLarge(HFONT hFont);
// alto de una linea de texto de ese control
int FenixTheme_GetTextHeight(HWND hWnd);
#define FENIX_THEME_OWN_ZOOM_PROP_NAME _T("FenixThemeOwnZoom")
COLORREF FenixTheme_GetDialogBackColor(bool bDarkMode);
COLORREF FenixTheme_GetListBackColor(bool bDarkMode);
COLORREF FenixTheme_GetControlBackColor(bool bDarkMode);
COLORREF FenixTheme_GetHeaderBackColor(bool bDarkMode);
COLORREF FenixTheme_GetBorderColor(bool bDarkMode);
COLORREF FenixTheme_GetDisabledTextColor(bool bDarkMode);
COLORREF FenixTheme_GetAccentColor(bool bDarkMode);
// size of a check/radio box glyph: DPI-scaled, +30% with "large texts"
int FenixTheme_GetCheckGlyphSize(HDC hDC);
COLORREF FenixTheme_GetTextColor(bool bDarkMode);
