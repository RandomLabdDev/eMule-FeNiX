#pragma once

class CPPgMorphXT : public CPropertyPage
{
	DECLARE_DYNAMIC(CPPgMorphXT)

	enum
	{
		IDD = IDD_PPG_MORPHXT
	};

	void ApplyFenixThemeNow() const;

public:
	CPPgMorphXT();
	void Localize();

protected:
	BOOL m_bMorphDesignColors;
	BOOL m_bMorphCompactTabs;

	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual BOOL OnApply();

	DECLARE_MESSAGE_MAP()
	afx_msg void OnSettingsChange();
	afx_msg BOOL OnHelpInfo(HELPINFO*);
};
