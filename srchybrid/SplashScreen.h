#pragma once
#include <atlimage.h>

class CSplashScreen : public CDialog
{
	DECLARE_DYNAMIC(CSplashScreen)

	enum
	{
		IDD = IDD_SPLASH
	};

public:
	explicit CSplashScreen(CWnd *pParent = NULL);   // standard constructor
	virtual	~CSplashScreen();

protected:
	CImage m_imgSplash;
	CSize m_sizeSplash;

	BOOL OnInitDialog();
	void OnPaint();
	BOOL PreTranslateMessage(MSG *pMsg);
	bool LoadSplashResource();
	bool UpdateLayeredSplash();

	DECLARE_MESSAGE_MAP()
};
