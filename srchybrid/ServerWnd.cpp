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
#include "ServerWnd.h"
#include "HttpDownloadDlg.h"
#include "HTRichEditCtrl.h"
#include "ED2KLink.h"
#include "kademlia/kademlia/kademlia.h"
#include "kademlia/kademlia/prefs.h"
#include "kademlia/utils/MiscUtils.h"
#include "emuledlg.h"
#include "WebServer.h"
#include "CustomAutoComplete.h"
#include "Server.h"
#include "ServerList.h"
#include "ServerConnect.h"
#include "MuleStatusBarCtrl.h"
#include "HelpIDs.h"
#include "NetworkInfoDlg.h"
#include "Log.h"
#include "UserMsgs.h"
#include "FenixTheme.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define	SVWND_SPLITTER_YOFF		6
#define	SVWND_SPLITTER_HEIGHT	4
#define SVWND_MIN_SERVERLIST_HEIGHT	120
#define SVWND_MIN_LOGPANE_HEIGHT	260
#define SVWND_RIGHT_PANEL_WIDTH		280

#define	SERVERMET_STRINGS_PROFILE	_T("AC_ServerMetURLs.dat")
#define SZ_DEBUG_LOG_TITLE			_T("Verbose")

static LONG ClampServerWndSplitterPos(const CRect& rcWnd, LONG splitpos)
{
	const LONG minSplit = rcWnd.top + SVWND_MIN_SERVERLIST_HEIGHT;
	LONG maxSplit = rcWnd.bottom - SVWND_MIN_LOGPANE_HEIGHT;
	if (maxSplit < minSplit)
		maxSplit = rcWnd.bottom - 50;
	if (splitpos < minSplit)
		splitpos = minSplit;
	if (splitpos > maxSplit)
		splitpos = maxSplit;
	return splitpos;
}

// CServerWnd dialog

IMPLEMENT_DYNAMIC(CServerWnd, CDialog)

BEGIN_MESSAGE_MAP(CServerWnd, CResizableDialog)
	ON_BN_CLICKED(IDC_ADDSERVER, OnBnClickedAddserver)
	ON_BN_CLICKED(IDC_UPDATESERVERMETFROMURL, OnBnClickedUpdateServerMetFromUrl)
	ON_BN_CLICKED(IDC_LOGRESET, OnBnClickedResetLog)
	ON_NOTIFY(TCN_SELCHANGE, IDC_TAB3, OnTcnSelchangeTab3)
	ON_NOTIFY(EN_LINK, IDC_SERVMSG, OnEnLinkServerBox)
	ON_BN_CLICKED(IDC_ED2KCONNECT, OnBnConnect)
	ON_WM_SYSCOLORCHANGE()
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(IDC_DD, OnDDClicked)
	ON_WM_HELPINFO()
	ON_EN_CHANGE(IDC_IPADDRESS, OnSvrTextChange)
	ON_EN_CHANGE(IDC_SPORT, OnSvrTextChange)
	ON_EN_CHANGE(IDC_SNAME, OnSvrTextChange)
	ON_EN_CHANGE(IDC_SERVERMETURL, OnSvrTextChange)
	ON_STN_DBLCLK(IDC_SERVLST_ICO, OnStnDblclickServlstIco)
	ON_NOTIFY(UM_SPN_SIZED, IDC_SPLITTER_SERVER, OnSplitterMoved)
END_MESSAGE_MAP()

CServerWnd::CServerWnd(CWnd *pParent /*=NULL*/)
	: CResizableDialog(CServerWnd::IDD, pParent)
	, icon_srvlist()
	, m_cfDef()
	, m_cfBold()
	, m_pacServerMetURL()
	, debug()
{
	servermsgbox = new CHTRichEditCtrl;
	logbox = new CHTRichEditCtrl;
	debuglog = new CHTRichEditCtrl;
	m_cfDef.cbSize = (UINT)sizeof m_cfDef;
	m_cfBold.cbSize = (UINT)sizeof m_cfBold;
	StatusSelector.m_bClosable = false;
}

CServerWnd::~CServerWnd()
{
	if (icon_srvlist)
		VERIFY(::DestroyIcon(icon_srvlist));
	if (m_pacServerMetURL) {
		m_pacServerMetURL->Unbind();
		m_pacServerMetURL->Release();
	}
	delete debuglog;
	delete logbox;
	delete servermsgbox;
}

BOOL CServerWnd::OnInitDialog()
{
	if (theApp.m_fontLog.m_hObject == NULL) {
		CFont *pFont = GetDlgItem(IDC_SSTATIC)->GetFont();
		LOGFONT lf;
		pFont->GetObject(sizeof lf, &lf);
		theApp.m_fontLog.CreateFontIndirect(&lf);
	}

	ReplaceRichEditCtrl(GetDlgItem(IDC_MYINFOLIST), this, GetDlgItem(IDC_SSTATIC)->GetFont());
	CResizableDialog::OnInitDialog();

	// using ES_NOHIDESEL is actually not needed, but it helps to get around a tricky window update problem!
	// If that style is not specified there are troubles with right clicking into the control for the very first time!?
#define	LOG_PANE_RICHEDIT_STYLES WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_NOHIDESEL

	RECT rect;
	GetDlgItem(IDC_SERVMSG)->GetWindowRect(&rect);
	GetDlgItem(IDC_SERVMSG)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	if (servermsgbox->Create(LOG_PANE_RICHEDIT_STYLES, rect, this, IDC_SERVMSG)) {
		servermsgbox->SetProfileSkinKey(_T("ServerInfoLog"));
		servermsgbox->ModifyStyleEx(0, WS_EX_STATICEDGE, SWP_FRAMECHANGED);
		servermsgbox->SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELONG(3, 3));
		servermsgbox->SetEventMask(servermsgbox->GetEventMask() | ENM_LINK);
		servermsgbox->SetFont(&theApp.m_fontHyperText);
		servermsgbox->ApplySkin();
		servermsgbox->SetTitle(GetResString(IDS_SV_SERVERINFO));

		servermsgbox->AppendText(theApp.m_strModLongVersion);
		servermsgbox->AppendText(_T("\n"));
		// MOD Note: Do not remove this part - Merkur
		m_strClickNewVersion.Format(_T("%s %s %s"), (LPCTSTR)GetResString(IDS_EMULEW), (LPCTSTR)GetResString(IDS_EMULEW3), (LPCTSTR)GetResString(IDS_EMULEW2));
		servermsgbox->AppendHyperLink(NULL, NULL, m_strClickNewVersion, NULL);
		// MOD Note: end
		servermsgbox->AppendText(_T("\n\n"));
	}

	GetDlgItem(IDC_LOGBOX)->GetWindowRect(&rect);
	GetDlgItem(IDC_LOGBOX)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	if (logbox->Create(LOG_PANE_RICHEDIT_STYLES, rect, this, IDC_LOGBOX)) {
		logbox->SetProfileSkinKey(_T("Log"));
		logbox->ModifyStyleEx(0, WS_EX_STATICEDGE, SWP_FRAMECHANGED);
		logbox->SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELONG(3, 3));
		if (theApp.m_fontLog.m_hObject)
			logbox->SetFont(&theApp.m_fontLog);
		logbox->ApplySkin();
		logbox->SetTitle(GetResString(IDS_SV_LOG));
		logbox->SetAutoURLDetect(FALSE);
	}

	GetDlgItem(IDC_DEBUG_LOG)->GetWindowRect(&rect);
	GetDlgItem(IDC_DEBUG_LOG)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	if (debuglog->Create(LOG_PANE_RICHEDIT_STYLES, rect, this, IDC_DEBUG_LOG)) {
		debuglog->SetProfileSkinKey(_T("VerboseLog"));
		debuglog->ModifyStyleEx(0, WS_EX_STATICEDGE, SWP_FRAMECHANGED);
		debuglog->SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELONG(3, 3));
		if (theApp.m_fontLog.m_hObject)
			debuglog->SetFont(&theApp.m_fontLog);
		debuglog->ApplySkin();
		debuglog->SetTitle(SZ_DEBUG_LOG_TITLE);
		debuglog->SetAutoURLDetect(FALSE);
	}

	SetAllIcons();
	Localize();
	serverlistctrl.Init();

	static_cast<CEdit*>(GetDlgItem(IDC_SPORT))->SetLimitText(5);
	SetDlgItemText(IDC_SPORT, _T("4661"));

	TCITEM ti;
	CString name(GetResString(IDS_SV_SERVERINFO));
	DupAmpersand(name);
	ti.mask = TCIF_TEXT | TCIF_IMAGE;
	ti.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	ti.iImage = 1;
	VERIFY(StatusSelector.InsertItem(StatusSelector.GetItemCount(), &ti) == PaneServerInfo);

	name = GetResString(IDS_SV_LOG);
	DupAmpersand(name);
	ti.mask = TCIF_TEXT | TCIF_IMAGE;
	ti.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	ti.iImage = 0;
	VERIFY(StatusSelector.InsertItem(StatusSelector.GetItemCount(), &ti) == PaneLog);

	name = SZ_DEBUG_LOG_TITLE;
	DupAmpersand(name);
	ti.mask = TCIF_TEXT | TCIF_IMAGE;
	ti.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	ti.iImage = 0;
	VERIFY(StatusSelector.InsertItem(StatusSelector.GetItemCount(), &ti) == PaneVerboseLog);

	AddAnchor(IDC_SERVLST_ICO, TOP_LEFT);
	AddAnchor(IDC_SERVLIST_TEXT, TOP_LEFT);
	AddAnchor(serverlistctrl, TOP_LEFT, MIDDLE_RIGHT);
	AddAnchor(m_ctrlMyInfoFrm, TOP_RIGHT, BOTTOM_RIGHT);
	AddAnchor(m_MyInfo, TOP_RIGHT, BOTTOM_RIGHT);
	AddAnchor(IDC_UPDATESERVERMETFROMURL, TOP_RIGHT);
	AddAnchor(StatusSelector, MIDDLE_LEFT, BOTTOM_RIGHT);
	AddAnchor(IDC_LOGRESET, MIDDLE_RIGHT); // avoid resizing GUI glitches with the tab control by adding this control as the last one (Z-order)
	// The resizing of those log controls (rich edit controls) works 'better' when added as last anchors (?)
	AddAnchor(*servermsgbox, MIDDLE_LEFT, BOTTOM_RIGHT);
	AddAnchor(*logbox, MIDDLE_LEFT, BOTTOM_RIGHT);
	AddAnchor(*debuglog, MIDDLE_LEFT, BOTTOM_RIGHT);

	AddAllOtherAnchors(TOP_RIGHT);

	// Set the tab control to the bottom of the z-order. This solves a lot of strange repainting problems with
	// the rich edit controls (the log panes).
	::SetWindowPos(StatusSelector, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOCOPYBITS | SWP_NOMOVE | SWP_NOSIZE);

	debug = true;
	ToggleDebugWindow();

	debuglog->ShowWindow(SW_HIDE);
	logbox->ShowWindow(SW_HIDE);
	servermsgbox->ShowWindow(SW_SHOW);

	// optional: restore last used log pane
	if (thePrefs.GetRestoreLastLogPane()) {
		if (thePrefs.GetLastLogPaneID() >= 0 && thePrefs.GetLastLogPaneID() < StatusSelector.GetItemCount()) {
			int iCurSel = StatusSelector.GetCurSel();
			StatusSelector.SetCurSel(thePrefs.GetLastLogPaneID());
			if (thePrefs.GetLastLogPaneID() == StatusSelector.GetCurSel())
				UpdateLogTabSelection();
			else
				StatusSelector.SetCurSel(iCurSel);
		}
	}

	m_MyInfo.SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELONG(3, 3));
	m_MyInfo.SetAutoURLDetect();
	m_MyInfo.SetEventMask(m_MyInfo.GetEventMask() | ENM_LINK);

	PARAFORMAT pf = {};
	pf.cbSize = (UINT)sizeof pf;
	if (m_MyInfo.GetParaFormat(pf)) {
		pf.dwMask |= PFM_TABSTOPS;
		pf.cTabCount = 4;
		pf.rgxTabs[0] = 900;
		pf.rgxTabs[1] = 1000;
		pf.rgxTabs[2] = 1100;
		pf.rgxTabs[3] = 1200;
		m_MyInfo.SetParaFormat(pf);
	}

	m_cfDef.cbSize = (UINT)sizeof m_cfDef;
	if (m_MyInfo.GetSelectionCharFormat(m_cfDef)) {
		m_cfBold = m_cfDef;
		m_cfBold.dwMask |= CFM_BOLD;
		m_cfBold.dwEffects |= CFE_BOLD;
	}

	if (thePrefs.GetUseAutocompletion()) {
		m_pacServerMetURL = new CCustomAutoComplete();
		m_pacServerMetURL->AddRef();
		if (m_pacServerMetURL->Bind(::GetDlgItem(m_hWnd, IDC_SERVERMETURL), ACO_UPDOWNKEYDROPSLIST | ACO_AUTOSUGGEST | ACO_FILTERPREFIXES))
			m_pacServerMetURL->LoadList(thePrefs.GetMuleDirectory(EMULE_CONFIGDIR) + SERVERMET_STRINGS_PROFILE);
		if (theApp.m_fontSymbol.m_hObject) {
			GetDlgItem(IDC_DD)->SetFont(&theApp.m_fontSymbol);
			SetDlgItemText(IDC_DD, _T("6")); // show a down-arrow
		}
	} else
		GetDlgItem(IDC_DD)->ShowWindow(SW_HIDE);

	InitWindowStyles(this);

	// splitter
	CRect rcSpl(55, 55, 300, 55 + SVWND_SPLITTER_HEIGHT);
	m_wndSplitter.CreateWnd(WS_CHILD | WS_VISIBLE, rcSpl, this, IDC_SPLITTER_SERVER);
	m_wndSplitter.SetDrawBorder(true);
	InitSplitter();
	GetDlgItem(IDC_ED2KCONNECT)->EnableWindow(false);
	ApplyFenixTheme();

	return TRUE;
}

void CServerWnd::DoDataExchange(CDataExchange *pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_SERVLIST, serverlistctrl);
	DDX_Control(pDX, IDC_SSTATIC, m_ctrlNewServerFrm);
	DDX_Control(pDX, IDC_SSTATIC6, m_ctrlUpdateServerFrm);
	DDX_Control(pDX, IDC_MYINFO, m_ctrlMyInfoFrm);
	DDX_Control(pDX, IDC_TAB3, StatusSelector);
	DDX_Control(pDX, IDC_MYINFOLIST, m_MyInfo);
}

bool CServerWnd::UpdateServerMetFromURL(const CString &strURL)
{
	if (strURL.IsEmpty() || strURL.Find(_T("://")) < 0) {
		// not a valid URL
		LogError(LOG_STATUSBAR, GetResString(IDS_INVALIDURL));
		return false;
	}

	// add entered URL to LRU list even if it's not yet known whether we can download from this URL (it's just more convenient this way)
	if (m_pacServerMetURL && m_pacServerMetURL->IsBound())
		m_pacServerMetURL->AddItem(strURL, 0);

	CString strTempFilename(thePrefs.GetMuleDirectory(EMULE_CONFIGDIR));
	strTempFilename.AppendFormat(_T("temp-%u-server.met"), ::GetTickCount());

	// try to download server.met
	Log(GetResString(IDS_DOWNLOADING_SERVERMET_FROM), (LPCTSTR)strURL);
	CHttpDownloadDlg dlgDownload;
	dlgDownload.m_strTitle = GetResString(IDS_DOWNLOADING_SERVERMET);
	dlgDownload.m_sURLToDownload = strURL;
	dlgDownload.m_sFileToDownloadInto = strTempFilename;
	if (dlgDownload.DoModal() != IDOK) {
		LogError(LOG_STATUSBAR, GetResString(IDS_ERR_FAILEDDOWNLOADMET), (LPCTSTR)strURL);
		return false;
	}

	// add content of server.met to serverlist
	serverlistctrl.Hide();
	serverlistctrl.AddServerMetToList(strTempFilename);
	serverlistctrl.Visible();
	(void)_tremove(strTempFilename);
	return true;
}

void CServerWnd::OnSysColorChange()
{
	CResizableDialog::OnSysColorChange();
	SetAllIcons();
	ApplyFenixTheme();
}

void CServerWnd::ApplyFenixTheme()
{
	const bool bDarkMode = thePrefs.GetFenixDarkMode();
	FenixTheme_ApplyToWindow(this, bDarkMode);
	const DWORD dwDarkBorderRemove = WS_EX_STATICEDGE | WS_EX_CLIENTEDGE;
	serverlistctrl.SetBkColor(FenixTheme_GetListBackColor(bDarkMode));
	serverlistctrl.SetTextBkColor(FenixTheme_GetListBackColor(bDarkMode));
	serverlistctrl.SetTextColor(FenixTheme_GetTextColor(bDarkMode));
	serverlistctrl.ModifyStyleEx(bDarkMode ? dwDarkBorderRemove : 0, bDarkMode ? 0 : WS_EX_STATICEDGE, SWP_FRAMECHANGED);
	if (servermsgbox != NULL && servermsgbox->GetSafeHwnd() != NULL) {
		servermsgbox->ModifyStyleEx(bDarkMode ? dwDarkBorderRemove : 0, bDarkMode ? 0 : WS_EX_STATICEDGE, SWP_FRAMECHANGED);
		servermsgbox->ApplyFenixColors(bDarkMode);
	}
	if (logbox != NULL && logbox->GetSafeHwnd() != NULL) {
		logbox->ModifyStyleEx(bDarkMode ? dwDarkBorderRemove : 0, bDarkMode ? 0 : WS_EX_STATICEDGE, SWP_FRAMECHANGED);
		logbox->ApplyFenixColors(bDarkMode);
	}
	if (debuglog != NULL && debuglog->GetSafeHwnd() != NULL) {
		debuglog->ModifyStyleEx(bDarkMode ? dwDarkBorderRemove : 0, bDarkMode ? 0 : WS_EX_STATICEDGE, SWP_FRAMECHANGED);
		debuglog->ApplyFenixColors(bDarkMode);
	}
	if (m_MyInfo.GetSafeHwnd() != NULL) {
		m_MyInfo.ModifyStyleEx(bDarkMode ? dwDarkBorderRemove : 0, bDarkMode ? 0 : WS_EX_STATICEDGE, SWP_FRAMECHANGED);
		m_MyInfo.SendMessage(EM_SETBKGNDCOLOR, FALSE, FenixTheme_GetListBackColor(bDarkMode));
		CHARFORMAT cf = {};
		cf.cbSize = (UINT)sizeof cf;
		cf.dwMask = CFM_COLOR;
		cf.crTextColor = FenixTheme_GetTextColor(bDarkMode);
		m_cfDef.dwMask |= CFM_COLOR;
		m_cfDef.crTextColor = cf.crTextColor;
		m_cfBold.dwMask |= CFM_COLOR;
		m_cfBold.crTextColor = cf.crTextColor;
		m_MyInfo.SetDefaultCharFormat(cf);
		long nStart = 0;
		long nEnd = 0;
		m_MyInfo.GetSel(nStart, nEnd);
		m_MyInfo.SetSel(0, -1);
		m_MyInfo.SetSelectionCharFormat(cf);
		m_MyInfo.SetSel(nStart, nEnd);
		UpdateMyInfo();
		m_MyInfo.Invalidate(TRUE);
	}
	m_ctrlNewServerFrm.SetIcon(_T("AddServer"));
	m_ctrlUpdateServerFrm.SetIcon(_T("ServerUpdateMET"));
	m_ctrlMyInfoFrm.SetIcon(_T("Info"));
	Invalidate(TRUE);
}

void CServerWnd::SetAllIcons()
{
	m_ctrlNewServerFrm.SetIcon(_T("AddServer"));
	m_ctrlUpdateServerFrm.SetIcon(_T("ServerUpdateMET"));
	m_ctrlMyInfoFrm.SetIcon(_T("Info"));

	CImageList iml;
	iml.Create(16, 16, theApp.m_iDfltImageListColorFlags | ILC_MASK, 0, 1);
	iml.Add(CTempIconLoader(_T("Log")));
	iml.Add(CTempIconLoader(_T("ServerInfo")));
	StatusSelector.SetImageList(&iml);
	m_imlLogPanes.DeleteImageList();
	m_imlLogPanes.Attach(iml.Detach());

	if (icon_srvlist)
		VERIFY(::DestroyIcon(icon_srvlist));
	icon_srvlist = theApp.LoadIcon(_T("ServerList"), 16, 16);
	static_cast<CStatic*>(GetDlgItem(IDC_SERVLST_ICO))->SetIcon(icon_srvlist);
}

void CServerWnd::Localize()
{
	serverlistctrl.Localize();

	serverlistctrl.ShowServerCount();
	m_ctrlNewServerFrm.SetWindowText(GetResString(IDS_SV_NEWSERVER));
	SetDlgItemText(IDC_SSTATIC4, GetResString(IDS_SV_ADDRESS));
	SetDlgItemText(IDC_SSTATIC7, GetResString(IDS_PORT));
	SetDlgItemText(IDC_SSTATIC3, GetResString(IDS_SW_NAME));
	SetDlgItemText(IDC_ADDSERVER, GetResString(IDS_SV_ADD));
	m_ctrlUpdateServerFrm.SetWindowText(GetResString(IDS_SV_MET));
	SetDlgItemText(IDC_UPDATESERVERMETFROMURL, GetResString(IDS_SV_UPDATE));
	SetDlgItemText(IDC_LOGRESET, GetResString(IDS_PW_RESET));
	m_ctrlMyInfoFrm.SetWindowText(GetResString(IDS_MYINFO));

	TCITEM ti;
	CString name(GetResString(IDS_SV_SERVERINFO));
	DupAmpersand(name);
	ti.mask = TCIF_TEXT;
	ti.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	StatusSelector.SetItem(PaneServerInfo, &ti);

	name = GetResString(IDS_SV_LOG);
	DupAmpersand(name);
	ti.mask = TCIF_TEXT;
	ti.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	StatusSelector.SetItem(PaneLog, &ti);

	name = SZ_DEBUG_LOG_TITLE;
	DupAmpersand(name);
	ti.mask = TCIF_TEXT;
	ti.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	StatusSelector.SetItem(PaneVerboseLog, &ti);

	UpdateLogTabSelection();
	UpdateControlsState();
}

void CServerWnd::OnBnClickedAddserver()
{
	CString serveraddr;
	GetDlgItemText(IDC_IPADDRESS, serveraddr);
	if (serveraddr.Trim().IsEmpty()) {
		LocMessageBox(IDS_SRV_ADDR, MB_OK, 0);
		return;
	}

	uint16 uPort = 0;
	if (_tcsnicmp(serveraddr, _T("ed2k://"), 7) == 0) {
		CED2KLink *pLink = NULL;
		try {
			pLink = CED2KLink::CreateLinkFromUrl(serveraddr);
			serveraddr.Empty();
			if (pLink && pLink->GetKind() == CED2KLink::kServer) {
				CED2KServerLink *pServerLink = pLink->GetServerLink();
				if (pServerLink) {
					serveraddr = pServerLink->GetAddress();
					uPort = pServerLink->GetPort();
					SetDlgItemText(IDC_IPADDRESS, serveraddr);
					SetDlgItemInt(IDC_SPORT, uPort, FALSE);
				}
			}
		} catch (const CString &strError) {
			AfxMessageBox(strError);
			serveraddr.Empty();
		}
		delete pLink;
	} else {
		if (!GetDlgItem(IDC_SPORT)->GetWindowTextLength()) {
			LocMessageBox(IDS_SRV_PORT, MB_OK, 0);
			return;
		}

		BOOL bTranslated;
		uPort = (uint16)GetDlgItemInt(IDC_SPORT, &bTranslated, FALSE);
		if (!bTranslated) {
			LocMessageBox(IDS_SRV_PORT, MB_OK, 0);
			return;
		}
	}

	if (serveraddr.IsEmpty() || uPort == 0) {
		LocMessageBox(IDS_SRV_ADDR, MB_OK, 0);
		return;
	}

	CString strServerName;
	GetDlgItemText(IDC_SNAME, strServerName);

	AddServer(uPort, serveraddr, strServerName);
}

void CServerWnd::PasteServerFromClipboard()
{
	CString strServer(theApp.CopyTextFromClipboard());
	if (strServer.Trim().IsEmpty())
		return;

	bool bAdd = true;
	for (int nPos = 0; bAdd && nPos >= 0;) {
		const CString &sToken(strServer.Tokenize(_T(" \t\r\n"), nPos));
		if (sToken.IsEmpty())
			break;
		CED2KLink *pLink = NULL;
		try {
			pLink = CED2KLink::CreateLinkFromUrl(sToken);
			if (pLink && pLink->GetKind() == CED2KLink::kServer) {
				const CED2KServerLink *pServerLink = pLink->GetServerLink();
				if (pServerLink) {
					const CString &strAddress(pServerLink->GetAddress());
					uint16 nPort = pServerLink->GetPort();
					if (!strAddress.IsEmpty() && nPort)
						(void)AddServer(nPort, strAddress, CString(), false);
					else
						bAdd = false;
				}
			}
		} catch (const CString &strError) {
			AfxMessageBox(strError);
		}
		delete pLink;
	}
}

bool CServerWnd::AddServer(uint16 nPort, const CString &strAddress, const CString &strName, bool bShowErrorMB)
{
	CServer *toadd = new CServer(nPort, strAddress);

	// Barry - Default all manually added servers to high priority
	if (thePrefs.GetManualAddedServersHighPriority())
		toadd->SetPreference(SRV_PR_HIGH);

	toadd->SetListName(strName.IsEmpty() ? strAddress : strName);

	if (!serverlistctrl.AddServer(toadd, true)) {
		CServer *pFoundServer = theApp.serverlist->GetServerByAddress(toadd->GetAddress(), toadd->GetPort());
		if (pFoundServer == NULL && toadd->GetIP() != 0)
			pFoundServer = theApp.serverlist->GetServerByIPTCP(toadd->GetIP(), toadd->GetPort());
		if (pFoundServer) {
			static TCHAR const _aszServerPrefix[] = _T("Server");
			if (_tcsnicmp(toadd->GetListName(), _aszServerPrefix, _countof(_aszServerPrefix) - 1) != 0) {
				pFoundServer->SetListName(toadd->GetListName());
				serverlistctrl.RefreshServer(pFoundServer);
			}
		} else if (bShowErrorMB)
			LocMessageBox(IDS_SRV_NOTADDED, MB_OK, 0);

		delete toadd;
		return false;
	}

	AddLogLine(true, GetResString(IDS_SERVERADDED), (LPCTSTR)toadd->GetListName());
	return true;
}

void CServerWnd::OnBnClickedUpdateServerMetFromUrl()
{
	CString strURL;
	GetDlgItemText(IDC_SERVERMETURL, strURL);

	if (strURL.Trim().IsEmpty()) {
		if (thePrefs.addresses_list.IsEmpty())
			AddLogLine(true, GetResString(IDS_SRV_NOURLAV));
		else
			for (POSITION pos = thePrefs.addresses_list.GetHeadPosition(); pos != NULL;)
				if (UpdateServerMetFromURL(thePrefs.addresses_list.GetNext(pos)))
					break;
	} else
		UpdateServerMetFromURL(strURL);
}

void CServerWnd::OnBnClickedResetLog()
{
	int cur_sel = StatusSelector.GetCurSel();
	if (cur_sel == -1)
		return;
	if (cur_sel == PaneVerboseLog) {
		theApp.emuledlg->ResetDebugLog();
		theApp.emuledlg->statusbar->SetText(_T(""), SBarLog, 0);
	}
	if (cur_sel == PaneLog) {
		theApp.emuledlg->ResetLog();
		theApp.emuledlg->statusbar->SetText(_T(""), SBarLog, 0);
	}
	if (cur_sel == PaneServerInfo) {
		servermsgbox->Reset();
		// the statusbar does not contain any server log related messages, so it's not cleared.
	}
}

void CServerWnd::OnTcnSelchangeTab3(LPNMHDR, LRESULT *pResult)
{
	UpdateLogTabSelection();
	*pResult = 0;
}

void CServerWnd::UpdateLogTabSelection()
{
	int cur_sel = StatusSelector.GetCurSel();
	if (cur_sel == -1)
		return;
	if (cur_sel == PaneVerboseLog) {
		servermsgbox->ShowWindow(SW_HIDE);
		logbox->ShowWindow(SW_HIDE);
		debuglog->ShowWindow(SW_SHOW);
		if (debuglog->IsAutoScroll() && (StatusSelector.GetItemState(cur_sel, TCIS_HIGHLIGHTED) & TCIS_HIGHLIGHTED))
			debuglog->ScrollToLastLine(true);
		debuglog->Invalidate();
		StatusSelector.HighlightItem(cur_sel, FALSE);
	}
	if (cur_sel == PaneLog) {
		debuglog->ShowWindow(SW_HIDE);
		servermsgbox->ShowWindow(SW_HIDE);
		logbox->ShowWindow(SW_SHOW);
		if (logbox->IsAutoScroll() && (StatusSelector.GetItemState(cur_sel, TCIS_HIGHLIGHTED) & TCIS_HIGHLIGHTED))
			logbox->ScrollToLastLine(true);
		logbox->Invalidate();
		StatusSelector.HighlightItem(cur_sel, FALSE);
	}
	if (cur_sel == PaneServerInfo) {
		debuglog->ShowWindow(SW_HIDE);
		logbox->ShowWindow(SW_HIDE);
		servermsgbox->ShowWindow(SW_SHOW);
		if (servermsgbox->IsAutoScroll() && (StatusSelector.GetItemState(cur_sel, TCIS_HIGHLIGHTED) & TCIS_HIGHLIGHTED))
			servermsgbox->ScrollToLastLine(true);
		servermsgbox->Invalidate();
		StatusSelector.HighlightItem(cur_sel, FALSE);
	}
}

void CServerWnd::ToggleDebugWindow()
{
	if (thePrefs.GetVerbose() && !debug) {
		TCITEM ti;
		CString name(SZ_DEBUG_LOG_TITLE);
		DupAmpersand(name);
		ti.mask = TCIF_TEXT | TCIF_IMAGE;
		ti.pszText = const_cast<LPTSTR>((LPCTSTR)name);
		ti.iImage = 0;
		StatusSelector.InsertItem(StatusSelector.GetItemCount(), &ti);
		debug = true;
	} else if (!thePrefs.GetVerbose() && debug) {
		if (StatusSelector.GetCurSel() == PaneVerboseLog) {
			StatusSelector.SetCurSel(PaneLog);
			StatusSelector.SetFocus();
		}
		debuglog->ShowWindow(SW_HIDE);
		servermsgbox->ShowWindow(SW_HIDE);
		logbox->ShowWindow(SW_SHOW);
		StatusSelector.DeleteItem(PaneVerboseLog);
		debug = false;
	}
}

void CServerWnd::UpdateMyInfo()
{
	m_MyInfo.SetRedraw(FALSE);
	m_MyInfo.SetWindowText(_T(""));
	CreateNetworkInfo(m_MyInfo, m_cfDef, m_cfBold);
	if (thePrefs.GetFenixDarkMode()) {
		CHARFORMAT cf = {};
		cf.cbSize = sizeof cf;
		cf.dwMask = CFM_COLOR;
		cf.crTextColor = FenixTheme_GetTextColor(true);
		m_MyInfo.SetDefaultCharFormat(cf);
		long nStart = 0;
		long nEnd = 0;
		m_MyInfo.GetSel(nStart, nEnd);
		m_MyInfo.SetSel(0, -1);
		m_MyInfo.SetSelectionCharFormat(cf);
		m_MyInfo.SetSel(nStart, nEnd);
	}
	m_MyInfo.SetRedraw(TRUE);
	m_MyInfo.Invalidate();
}

CString CServerWnd::GetMyInfoString()
{
	CString buffer;
	m_MyInfo.GetWindowText(buffer);
	return buffer;
}

BOOL CServerWnd::PreTranslateMessage(MSG *pMsg)
{
	if (theApp.emuledlg->m_pSplashWnd) //splash or about dialogs are active
		return FALSE;
	if (pMsg->message == WM_KEYDOWN) {
		// Don't handle Ctrl+Tab in this window. It will be handled by the main window.
		if (pMsg->wParam == VK_TAB && GetKeyState(VK_CONTROL) < 0)
			return FALSE;
		switch (pMsg->wParam) {
		case VK_ESCAPE:
			return FALSE;
		case VK_DELETE:
			if (m_pacServerMetURL && m_pacServerMetURL->IsBound() && pMsg->hwnd == GetDlgItem(IDC_SERVERMETURL)->m_hWnd)
				if (GetKeyState(VK_MENU) < 0 || GetKeyState(VK_CONTROL) < 0)
					m_pacServerMetURL->Clear();
				else
					m_pacServerMetURL->RemoveSelectedItem();
			break;
		case VK_RETURN:
			if (pMsg->hwnd == GetDlgItem(IDC_IPADDRESS)->m_hWnd
				|| pMsg->hwnd == GetDlgItem(IDC_SPORT)->m_hWnd
				|| pMsg->hwnd == GetDlgItem(IDC_SNAME)->m_hWnd)
			{
				OnBnClickedAddserver();
				return TRUE;
			}
			if (pMsg->hwnd == GetDlgItem(IDC_SERVERMETURL)->m_hWnd) {
				if (m_pacServerMetURL && m_pacServerMetURL->IsBound()) {
					CString strText;
					GetDlgItemText(IDC_SERVERMETURL, strText);
					if (!strText.IsEmpty()) {
						SetDlgItemText(IDC_SERVERMETURL, _T("")); // this seems to be the only chance to let the drop-down list to disappear
						SetDlgItemText(IDC_SERVERMETURL, strText);
						static_cast<CEdit*>(GetDlgItem(IDC_SERVERMETURL))->SetSel(strText.GetLength(), strText.GetLength());
					}
				}
				OnBnClickedUpdateServerMetFromUrl();
				return TRUE;
			}
		}
	}

	return CResizableDialog::PreTranslateMessage(pMsg);
}

bool CServerWnd::SaveServerMetStrings()
{
	if (m_pacServerMetURL == NULL)
		return false;
	return m_pacServerMetURL->SaveList(thePrefs.GetMuleDirectory(EMULE_CONFIGDIR) + SERVERMET_STRINGS_PROFILE);
}

void CServerWnd::ShowNetworkInfo()
{
	CNetworkInfoDlg dlg;
	dlg.DoModal();
}

void CServerWnd::OnEnLinkServerBox(LPNMHDR pNMHDR, LRESULT *pResult)
{
	ENLINK *pEnLink = reinterpret_cast<ENLINK*>(pNMHDR);
	if (pEnLink && pEnLink->msg == WM_LBUTTONDOWN) {
		CString strUrl;
		servermsgbox->GetTextRange(pEnLink->chrg.cpMin, pEnLink->chrg.cpMax, strUrl);
		if (strUrl == m_strClickNewVersion) {
			// MOD Note: Do not remove this part - Merkur
			strUrl = thePrefs.GetVersionCheckURL();
			// MOD Note: end
		}
		BrowserOpen(strUrl, NULL);
		*pResult = 1;
	} else
		*pResult = 0;
}

void CServerWnd::UpdateControlsState()
{
	UINT uid;
	if (theApp.serverconnect->IsConnected())
		uid = IDS_MAIN_BTN_DISCONNECT;
	else if (theApp.serverconnect->IsConnecting())
		uid = IDS_MAIN_BTN_CANCEL;
	else
		uid = IDS_MAIN_BTN_CONNECT;
	SetDlgItemText(IDC_ED2KCONNECT, GetResNoAmp(uid));
}

void CServerWnd::OnBnConnect()
{
	if (theApp.serverconnect->IsConnected())
		theApp.serverconnect->Disconnect();
	else if (theApp.serverconnect->IsConnecting())
		theApp.serverconnect->StopConnectionTry();
	else
		theApp.serverconnect->ConnectToAnyServer();
}

void CServerWnd::SaveAllSettings()
{
	thePrefs.SetLastLogPaneID(StatusSelector.GetCurSel());
	SaveServerMetStrings();
}

void CServerWnd::OnDDClicked()
{
	CWnd *box = GetDlgItem(IDC_SERVERMETURL);
	box->SetFocus();
	box->SetWindowText(_T(""));
	box->SendMessage(WM_KEYDOWN, VK_DOWN, 0x00510001);
}

void CServerWnd::ResetHistory()
{
	if (m_pacServerMetURL != NULL) {
		GetDlgItem(IDC_SERVERMETURL)->SendMessage(WM_KEYDOWN, VK_ESCAPE, 0x00510001);
		m_pacServerMetURL->Clear();
	}
}

BOOL CServerWnd::OnHelpInfo(HELPINFO*)
{
	theApp.ShowHelp(eMule_FAQ_GUI_Server);
	return TRUE;
}

void CServerWnd::OnSvrTextChange()
{
	GetDlgItem(IDC_ADDSERVER)->EnableWindow(GetDlgItem(IDC_IPADDRESS)->GetWindowTextLength());
	GetDlgItem(IDC_UPDATESERVERMETFROMURL)->EnableWindow(GetDlgItem(IDC_SERVERMETURL)->GetWindowTextLength() > 0);
}

void CServerWnd::OnStnDblclickServlstIco()
{
	theApp.emuledlg->ShowPreferences(IDD_PPG_SERVER);
}

void CServerWnd::DoResize(int delta)
{
	CRect rcWnd;
	GetWindowRect(rcWnd);
	ScreenToClient(rcWnd);

	CRect rcList;
	serverlistctrl.GetWindowRect(rcList);
	ScreenToClient(rcList);
	const LONG wantedBottom = ClampServerWndSplitterPos(rcWnd, rcList.bottom + delta);
	ApplyServerWndLayout(wantedBottom, true);
}

void CServerWnd::InitSplitter()
{
	CRect rcWnd;
	GetWindowRect(rcWnd);
	ScreenToClient(rcWnd);

	m_wndSplitter.SetRange(rcWnd.top + 100, rcWnd.bottom - 50);
	LONG splitpos = ClampServerWndSplitterPos(rcWnd, 5 + (thePrefs.GetSplitterbarPositionServer() * rcWnd.Height()) / 100);
	ApplyServerWndLayout(splitpos, false);
}

void CServerWnd::ApplyServerWndLayout(LONG splitpos, bool bSaveSplitter)
{
	CRect rcWnd;
	GetWindowRect(rcWnd);
	ScreenToClient(rcWnd);
	splitpos = ClampServerWndSplitterPos(rcWnd, splitpos);

	CRect rcList;
	serverlistctrl.GetWindowRect(rcList);
	ScreenToClient(rcList);

	// The right column (new server / server.met / my info) is anchored to the
	// right edge by CResizableDialog and its real width depends on DPI and
	// font; a fixed width made the list and log panes overlap it.
	LONG rightPanelLeft = rcWnd.right;
	static const UINT s_auRightColumnIDs[] = { IDC_SSTATIC, IDC_SSTATIC6, IDC_MYINFO, IDC_ED2KCONNECT };
	for (int i = 0; i < _countof(s_auRightColumnIDs); ++i) {
		CWnd *pCtrl = GetDlgItem(s_auRightColumnIDs[i]);
		if (pCtrl != NULL && pCtrl->GetSafeHwnd() != NULL && (pCtrl->GetStyle() & WS_VISIBLE) != 0) {
			CRect rcCtrl;
			pCtrl->GetWindowRect(rcCtrl);
			ScreenToClient(rcCtrl);
			if (rcCtrl.left > rcList.left && rcCtrl.left < rightPanelLeft)
				rightPanelLeft = rcCtrl.left;
		}
	}
	if (m_MyInfo.GetSafeHwnd() != NULL) {
		CRect rcInfo;
		m_MyInfo.GetWindowRect(rcInfo);
		ScreenToClient(rcInfo);
		if (rcInfo.left > rcList.left && rcInfo.left < rightPanelLeft)
			rightPanelLeft = rcInfo.left;
	}
	if (rightPanelLeft >= rcWnd.right)	// right column not found: old fixed width
		rightPanelLeft = rcWnd.right - SVWND_RIGHT_PANEL_WIDTH;
	rightPanelLeft = max(rcList.left + 300, rightPanelLeft);
	const LONG rightContent = max(rcList.left + 300, rightPanelLeft - 6);
	const LONG bottomContent = max(splitpos + 90, rcWnd.bottom - 12);

	rcList.right = rightContent;
	rcList.bottom = splitpos - SVWND_SPLITTER_YOFF;
	serverlistctrl.MoveWindow(rcList, TRUE);

	CRect rcSplitter(rcList.left, splitpos, rightContent, splitpos + SVWND_SPLITTER_HEIGHT);
	m_wndSplitter.MoveWindow(rcSplitter, TRUE);
	m_wndSplitter.SetRange(rcWnd.top + SVWND_MIN_SERVERLIST_HEIGHT, rcWnd.bottom - SVWND_MIN_LOGPANE_HEIGHT);

	CRect rcReset;
	GetDlgItem(IDC_LOGRESET)->GetWindowRect(rcReset);
	ScreenToClient(rcReset);
	const LONG resetWidth = rcReset.Width();
	rcReset.left = rightContent - resetWidth;
	rcReset.right = rightContent;
	const LONG resetHeight = max(21L, FenixTheme_GetTextHeight(::GetDlgItem(m_hWnd, IDC_LOGRESET)) + 8L);
	rcReset.top = splitpos + 8;
	rcReset.bottom = rcReset.top + resetHeight;
	GetDlgItem(IDC_LOGRESET)->MoveWindow(rcReset, TRUE);

	CRect rcTabs(rcList.left, splitpos + 10, rightContent, rcWnd.bottom - 5);
	StatusSelector.MoveWindow(rcTabs, TRUE);

	// el registro empieza debajo de las fichas y del boton, sea cual sea la letra
	CRect rcTabItem;
	LONG logTop = max(splitpos + 35, rcReset.bottom + 3);
	if (StatusSelector.GetItemRect(0, &rcTabItem))
		logTop = max(logTop, rcTabs.top + rcTabItem.bottom + 3);
	CRect rcLog(rcList.left + 5, logTop, max(rcList.left + 60, rightContent - 5), bottomContent);
	servermsgbox->MoveWindow(rcLog, TRUE);
	logbox->MoveWindow(rcLog, TRUE);
	debuglog->MoveWindow(rcLog, TRUE);

	if (bSaveSplitter && rcWnd.Height() > 0)
		thePrefs.SetSplitterbarPositionServer((splitpos * 100) / rcWnd.Height());

	UpdateLogTabSelection();
	m_wndSplitter.Invalidate();
	StatusSelector.Invalidate();
}

void CServerWnd::ReattachAnchors()
{
	RemoveAnchor(serverlistctrl);
	RemoveAnchor(StatusSelector);
	RemoveAnchor(IDC_LOGRESET);
	RemoveAnchor(*servermsgbox);
	RemoveAnchor(*logbox);
	RemoveAnchor(*debuglog);

	AddAnchor(serverlistctrl, TOP_LEFT, ANCHOR(100, thePrefs.GetSplitterbarPositionServer()));
	AddAnchor(StatusSelector, ANCHOR(0, thePrefs.GetSplitterbarPositionServer()), BOTTOM_RIGHT);
	AddAnchor(IDC_LOGRESET, MIDDLE_RIGHT);
	AddAnchor(*servermsgbox, ANCHOR(0, thePrefs.GetSplitterbarPositionServer()), BOTTOM_RIGHT);
	AddAnchor(*logbox, ANCHOR(0, thePrefs.GetSplitterbarPositionServer()), BOTTOM_RIGHT);
	AddAnchor(*debuglog, ANCHOR(0, thePrefs.GetSplitterbarPositionServer()), BOTTOM_RIGHT);

	GetDlgItem(IDC_LOGRESET)->Invalidate();

	if (servermsgbox->IsWindowVisible())
		servermsgbox->Invalidate();
	if (logbox->IsWindowVisible())
		logbox->Invalidate();
	if (debuglog->IsWindowVisible())
		debuglog->Invalidate();
}

void CServerWnd::UpdateSplitterRange()
{
	CRect rcWnd;
	GetWindowRect(rcWnd);
	ScreenToClient(rcWnd);

	const LONG splitpos = ClampServerWndSplitterPos(rcWnd, 5 + (thePrefs.GetSplitterbarPositionServer() * rcWnd.Height()) / 100);
	m_wndSplitter.SetRange(rcWnd.top + SVWND_MIN_SERVERLIST_HEIGHT, rcWnd.bottom - SVWND_MIN_LOGPANE_HEIGHT);
	ApplyServerWndLayout(splitpos, false);
}

LRESULT CServerWnd::DefWindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_WINDOWPOSCHANGED) {
		LRESULT lResult = CResizableDialog::DefWindowProc(message, wParam, lParam);
		if (m_wndSplitter) {
			UpdateSplitterRange();
			m_wndSplitter.Invalidate();
		}
		return lResult;
	}

	return CResizableDialog::DefWindowProc(message, wParam, lParam);
}

void CServerWnd::OnSplitterMoved(LPNMHDR pNMHDR, LRESULT*)
{
	SPC_NMHDR *pHdr = reinterpret_cast<SPC_NMHDR*>(pNMHDR);
	DoResize(pHdr->delta);
}

HBRUSH CServerWnd::OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor)
{
	HBRUSH hbrFenix = FenixTheme_GetCtlColor(pDC, nCtlColor, thePrefs.GetFenixDarkMode());
	if (hbrFenix != NULL)
		return hbrFenix;
	HBRUSH hbr = theApp.emuledlg->GetCtlColor(pDC, pWnd, nCtlColor);
	return hbr ? hbr : __super::OnCtlColor(pDC, pWnd, nCtlColor);
}
