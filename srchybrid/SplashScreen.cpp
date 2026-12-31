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
#include "SplashScreen.h"
#include "OtherFunctions.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


IMPLEMENT_DYNAMIC(CSplashScreen, CDialog)

BEGIN_MESSAGE_MAP(CSplashScreen, CDialog)
	ON_WM_PAINT()
END_MESSAGE_MAP()

CSplashScreen::CSplashScreen(CWnd *pParent /*=NULL*/)
	: CDialog(CSplashScreen::IDD, pParent)
	, m_sizeSplash(0, 0)
{
}

CSplashScreen::~CSplashScreen()
{
	m_imgSplash.Destroy();
}

BOOL CSplashScreen::OnInitDialog()
{
	CDialog::OnInitDialog();
	InitWindowStyles(this);
	ModifyStyleEx(0, WS_EX_LAYERED);

	if (LoadSplashResource() && !m_imgSplash.IsNull()) {
		const int iMaxWidth = min(::GetSystemMetrics(SM_CXSCREEN) - 80, 900);
		const int iMaxHeight = min(::GetSystemMetrics(SM_CYSCREEN) - 120, 520);
		int iWidth = m_imgSplash.GetWidth();
		int iHeight = m_imgSplash.GetHeight();
		if (iWidth > iMaxWidth) {
			iHeight = MulDiv(iHeight, iMaxWidth, iWidth);
			iWidth = iMaxWidth;
		}
		if (iHeight > iMaxHeight) {
			iWidth = MulDiv(iWidth, iMaxHeight, iHeight);
			iHeight = iMaxHeight;
		}
		m_sizeSplash = CSize(iWidth, iHeight);

		SetWindowPos(NULL, 0, 0, m_sizeSplash.cx, m_sizeSplash.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
		CenterWindow();
		UpdateLayeredSplash();
	}

	return TRUE;
}

BOOL CSplashScreen::PreTranslateMessage(MSG *pMsg)
{
	switch (pMsg->message) {
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
	case WM_LBUTTONDOWN:
	case WM_RBUTTONDOWN:
	case WM_MBUTTONDOWN:
	case WM_NCLBUTTONDOWN:
	case WM_NCRBUTTONDOWN:
	case WM_NCMBUTTONDOWN:
		EndDialog(IDOK);
	}
	return CDialog::PreTranslateMessage(pMsg);
}

void CSplashScreen::OnPaint()
{
	CPaintDC dc(this); // device context for painting
	CRect rcClient;
	GetClientRect(&rcClient);
	dc.FillSolidRect(&rcClient, RGB(255, 255, 255));

	if (!m_imgSplash.IsNull()) {
		const int iWidth = m_sizeSplash.cx > 0 ? m_sizeSplash.cx : m_imgSplash.GetWidth();
		const int iHeight = m_sizeSplash.cy > 0 ? m_sizeSplash.cy : m_imgSplash.GetHeight();
		dc.SetStretchBltMode(HALFTONE);
		m_imgSplash.Draw(dc.GetSafeHdc(), 0, 0, iWidth, iHeight);
	}
}

bool CSplashScreen::LoadSplashResource()
{
	HRSRC hResInfo = ::FindResource(NULL, _T("ABOUT"), _T("PNG"));
	if (hResInfo == NULL)
		return false;

	HGLOBAL hRes = ::LoadResource(NULL, hResInfo);
	if (hRes == NULL)
		return false;

	const DWORD dwSize = ::SizeofResource(NULL, hResInfo);
	const void *pResData = ::LockResource(hRes);
	if (pResData == NULL || dwSize == 0)
		return false;

	HGLOBAL hGlobal = ::GlobalAlloc(GMEM_MOVEABLE, dwSize);
	if (hGlobal == NULL)
		return false;

	void *pData = ::GlobalLock(hGlobal);
	if (pData == NULL) {
		::GlobalFree(hGlobal);
		return false;
	}
	memcpy(pData, pResData, dwSize);
	::GlobalUnlock(hGlobal);

	IStream *pStream = NULL;
	if (::CreateStreamOnHGlobal(hGlobal, TRUE, &pStream) != S_OK) {
		::GlobalFree(hGlobal);
		return false;
	}

	const HRESULT hr = m_imgSplash.Load(pStream);
	pStream->Release();
	return SUCCEEDED(hr);
}

bool CSplashScreen::UpdateLayeredSplash()
{
	if (m_imgSplash.IsNull() || GetSafeHwnd() == NULL)
		return false;

	CClientDC dcScreen(CWnd::GetDesktopWindow());
	CDC dcMem;
	if (!dcMem.CreateCompatibleDC(&dcScreen))
		return false;

	HBITMAP hOldBitmap = static_cast<HBITMAP>(::SelectObject(dcMem.GetSafeHdc(), m_imgSplash));
	CRect rcWindow;
	GetWindowRect(&rcWindow);
	POINT ptDst = { rcWindow.left, rcWindow.top };
	POINT ptSrc = { 0, 0 };
	SIZE sizeWnd = { m_imgSplash.GetWidth(), m_imgSplash.GetHeight() };
	BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
	const BOOL bUpdated = ::UpdateLayeredWindow(GetSafeHwnd(), dcScreen.GetSafeHdc(), &ptDst, &sizeWnd, dcMem.GetSafeHdc(), &ptSrc, 0, &blend, ULW_ALPHA);
	if (hOldBitmap != NULL)
		::SelectObject(dcMem.GetSafeHdc(), hOldBitmap);
	return bUpdated != FALSE;
}
