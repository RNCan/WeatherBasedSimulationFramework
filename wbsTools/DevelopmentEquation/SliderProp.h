// Custom PropertyGrid item containing a slider bar
#pragma once
#include <afxpropertygridctrl.h>

class CSliderProp;

class CPropSliderCtrl : public CSliderCtrl
{
public:
	CPropSliderCtrl(CSliderProp* pProp) : m_pProp(pProp) {}

protected:
	CSliderProp* m_pProp;
	afx_msg void HScroll(UINT nSBCode, UINT nPos);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point); // Handle double-click on slider bar

	DECLARE_MESSAGE_MAP()
};

class CSliderProp : public CMFCPropertyGridProperty
{
public:
	// nSteps determines slider resolution (e.g., 100 steps between dMin and dMax)
	CSliderProp(const CString& strName, double dValue, double dMin, double dMax,
		int nSteps = 100, LPCTSTR lpszFormat = _T("%.2f"), LPCTSTR lpszDescr = nullptr);
	virtual ~CSliderProp();

	void OnSliderPosChanged();
	void OpenRangeEditor(); // Opens modal dialog for Value, Min, Max, Steps


	double GetDoubleValue() const { return m_varValue.dblVal; }
	double GetMin() const { return m_dMin; }
	double GetMax() const { return m_dMax; }
	int    GetSteps() const { return m_nSteps; }

	void SetSliderState(double dVal, double dMin, double dMax, int nSteps)
	{
		m_dMin = dMin;
		m_dMax = dMax;
		m_nSteps = std::max(1, nSteps);
		m_varValue = COleVariant(std::clamp(dVal, m_dMin, m_dMax));

		if (m_pSlider != nullptr && ::IsWindow(m_pSlider->GetSafeHwnd()))
		{
			m_pSlider->SetRange(0, m_nSteps, TRUE);
			m_pSlider->SetPos(DoubleToSliderPos(m_varValue.dblVal));
		}
		Redraw();
	}

	// ... existing methods ...
	void SyncSliderWindow(); // Called directly by CCustomPropertyGridCtrl::AdjustLayout()



protected:
	virtual CWnd* CreateInPlaceEdit(CRect rectEdit, BOOL& bDefaultFormat) override;

	virtual BOOL OnEdit(LPPOINT lptClick) override { return FALSE; }
	virtual BOOL OnEndEdit() override { return TRUE; }     // Prevents base in-place cleanup crash

	virtual BOOL OnUpdateValue() override;
	virtual void OnDrawValue(CDC* pDC, CRect rect) override;
	virtual void OnPosSizeChanged(CRect rectOld) override;
	virtual void OnDestroyWindow() override;
	virtual BOOL OnDblClk(CPoint point) override; // Handle double-click on text readout


private:
	int DoubleToSliderPos(double dVal) const;
	double SliderPosToDouble(int nPos) const;
	void EnsureSliderCreated();
	void UpdateSliderLayout(CRect rectValue);

	CRect GetValueColumnRect() const;


	double m_dMin;
	double m_dMax;
	int m_nSteps;
	CString m_strFormat;
	CPropSliderCtrl* m_pSlider = nullptr;
};



class CCustomPropertyGridCtrl : public CMFCPropertyGridCtrl
{
public:
	void SetLeftColumnWidth(int nWidth)
	{
		m_nLeftColumnWidth = nWidth;
		AdjustLayout();
	}
	
	virtual void PreSubclassWindow() override
	{
		// Crucial: prevents CMFCPropertyGridCtrl from painting over child slider controls
		ModifyStyle(0, WS_CLIPCHILDREN);
		CMFCPropertyGridCtrl::PreSubclassWindow();
	}

	virtual void AdjustLayout() override
	{
		// 1. Let MFC recalculate all row rectangles and m_nLeftColumnWidth first
		CMFCPropertyGridCtrl::AdjustLayout();

		// 2. Smoothly move all CSliderProp sliders to their new column bounds without hiding them
		SyncAllSliders(nullptr);
	}

	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
	{
		CMFCPropertyGridCtrl::OnVScroll(nSBCode, nPos, pScrollBar);
		SyncAllSliders(nullptr);
	}
	

	DECLARE_MESSAGE_MAP()

private:
	void SyncAllSliders(CMFCPropertyGridProperty* pParent)
	{
		int nCount = (pParent == nullptr) ? GetPropertyCount() : pParent->GetSubItemsCount();
		for (int i = 0; i < nCount; ++i)
		{
			CMFCPropertyGridProperty* pItem = (pParent == nullptr) ? GetProperty(i) : pParent->GetSubItem(i);
			if (pItem == nullptr) continue;

			if (auto* pSliderProp = dynamic_cast<CSliderProp*>(pItem))
			{
				pSliderProp->SyncSliderWindow();
			}

			if (pItem->GetSubItemsCount() > 0)
			{
				SyncAllSliders(pItem);
			}
		}
	}
};


