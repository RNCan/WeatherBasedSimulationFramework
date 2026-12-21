
// DevelopmentEquationDlg.h : header file
//

#pragma once

#include <vector>
#include <map>

#include "GraphCtrl.h"
#include "SliderProp.h"


struct ParamConfig
{
	std::string name;
	double  value = 0.0;
	double  minV = 0.0;
	double  maxV = 1.0;
	int     steps = 100;
};



// CDevelopmentEquationDlg dialog
class CDevelopmentEquationDlg : public CDialogEx
{
// Construction
public:
	CDevelopmentEquationDlg(CWnd* pParent = nullptr);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DEVLOPMENTEQUATION_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	void UpdateCtrl();
	
	void UpdateEquationParameters(size_t eqType);
	int GetParameterIndex(CMFCPropertyGridProperty* pProp) const;
	afx_msg void OnDestroy();
	



// Implementation
protected:
	

	
	// Generated message map functions
	virtual BOOL OnInitDialog();
	
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg LRESULT OnPropertyChanged(WPARAM wParam, LPARAM lParam);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	DECLARE_MESSAGE_MAP()


	CString GetDefaultConfigPath() const;
	CRect GetSplitterRect() const;
	static int GetSelectedOptionIndex(CMFCPropertyGridProperty* pProp);
	void InitDefaultEquationConfigs();
	void SaveCurrentGridToCache();
	void ApplyEquationToGrid(const CString& strEqName);
	bool SaveParametersToJson(const CString& strFilePath, bool bSilent);
	bool LoadParametersFromJson(const CString& strFilePath, bool bSilent);

	HICON m_hIcon;
	CGraphCtrl m_graphCtrl; // Add this member variable
	CCustomPropertyGridCtrl m_propGrid;
	
	CMFCPropertyGridProperty* m_pEqProp = nullptr;
	CMFCPropertyGridProperty* m_pParamSubGroup = nullptr;

	void UpdateLayout(int cx, int cy);

	// Splitter layout state
	
	int  m_nPropGridWidth = 260; // Default width of PropertyGrid
	bool m_bDraggingSplitter = false;
	static constexpr int SPLITTER_GAP = 8; // Clickable gap width between controls

	std::map<std::string, std::vector<ParamConfig>> m_allEquationConfigs;
	std::string m_strCurrentEquation = "Regniere_2012";

	
	
};
