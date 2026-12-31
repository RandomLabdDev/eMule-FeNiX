#pragma once
#include <map>
#include "PPgGeneral.h"
#include "PPgConnection.h"
#include "PPgServer.h"
#include "PPgDirectories.h"
#include "PPgFiles.h"
#include "PPgStats.h"
#include "PPgNotify.h"
#include "PPgIRC.h"
#include "PPgTweaks.h"
#include "PPgFenixMod.h"
#include "PPgDisplay.h"
#include "PPgSecurity.h"
#include "PPgWebServer.h"
#include "PPgScheduler.h"
#include "PPgProxy.h"
#include "PPgMessages.h"
#if defined(_DEBUG) || defined(USE_DEBUG_DEVICE)
#include "PPgDebug.h"
#endif
#include "otherfunctions.h"
#include "TreePropSheet.h"

#define UM_PREFERENCES_RELAYOUT (WM_APP + 0x347)

class CPreferencesDlg : public CTreePropSheet
{
	DECLARE_DYNAMIC(CPreferencesDlg)

	void LocalizeItemText(int i, UINT strid);
public:
	CPreferencesDlg();
	virtual BOOL OnInitDialog();

	CPPgGeneral		m_wndGeneral;
	CPPgConnection	m_wndConnection;
	CPPgServer		m_wndServer;
	CPPgDirectories	m_wndDirectories;
	CPPgFiles		m_wndFiles;
	CPPgStats		m_wndStats;
	CPPgNotify		m_wndNotify;
	CPPgIRC			m_wndIRC;
	CPPgTweaks		m_wndTweaks;
	CPPgFenixMod	m_awndFenixMod[FMP_COUNT];
	CPPgDisplay		m_wndDisplay;
	CPPgSecurity	m_wndSecurity;
	CPPgWebServer	m_wndWebServer;
	CPPgScheduler	m_wndScheduler;
	CPPgProxy		m_wndProxy;
	CPPgMessages	m_wndMessages;
#if defined(_DEBUG) || defined(USE_DEBUG_DEVICE)
	CPPgDebug		m_wndDebug;
#endif

	void Localize();
	void SetStartPage(UINT uStartPageID)	{ m_pPshStartPage = MAKEINTRESOURCE(uStartPageID); };
	void RefreshLayoutAfterThemeChange();

protected:
	struct PageLayout
	{
		std::map<HWND, CRect> controls;
		// Client size the rects below were captured at. Pages created lazily
		// are captured with the sheet already stretched, so scaling them by
		// the first page's base size would apply the factor twice.
		CSize szBaseClient;
	};

	LPCTSTR m_pPshStartPage;
	bool m_bSaveIniFile;
	bool m_bPageScalingReady;
	bool m_bRelayoutPending;
	CSize m_szBasePageClient;
	std::map<HWND, PageLayout> m_pageLayouts;
	CFont m_fontFenixPageLarge;	// 130% page font for "large texts and rows"
	CSize m_szBaseSheetClient;
	CSize m_szMinimumTrack;
	CRect m_rcBaseTree;
	CRect m_rcBaseTab;
	CRect m_rcBaseFrame;
	CRect m_rcBasePage;
	HWND m_hPageFrame;
	std::map<UINT, CRect> m_sheetButtons;

	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	void FitPageTreeWidth();
	void CaptureSheetLayout();
	void ArrangeSheetLayout(int cx, int cy);
	void CapturePageLayout(CPropertyPage *pPage);
	void AdaptActivePageLayout();
	void QueueRelayout();

	DECLARE_MESSAGE_MAP()
	afx_msg HBRUSH OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor);
	afx_msg BOOL OnEraseBkgnd(CDC *pDC);
	afx_msg void OnPageTreeSelChangedThemed(LPNMHDR pNotifyStruct, LRESULT *plResult);
	afx_msg LRESULT OnDeferredRelayout(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnThemeChanged(WPARAM wParam, LPARAM lParam);
	afx_msg void OnDestroy();
	afx_msg void OnSize(UINT nType, int cx, int cy);

	afx_msg void OnHelp();
	afx_msg BOOL OnHelpInfo(HELPINFO*);
};
