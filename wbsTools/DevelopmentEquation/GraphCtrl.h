#pragma once
#include <afxwin.h>
#include <string>
#include <vector>



class CGraphCtrl : public CStatic
{
public:
	CGraphCtrl()
	{
		//m_scaleX = 35.0; // 35 pixels = 1 unit on X
		//m_scaleY = 50.0; // 50 pixels = 1 unit on Y
	}

	virtual ~CGraphCtrl() = default;

	void SetParameter(size_t index, double nValue);
	void SetEquation(size_t eq);
	
	double Evaluate(double x) const;
	CString GetEquationTitle() const;

	// Set axis limits in equation units (similar to R's xlim and ylim)
	void SetXRange(double xMin, double xMax)
	{
		if (xMax > xMin) { m_xMin = xMin; m_xMax = xMax; Invalidate(); }
	}

	void SetYRange(double yMin, double yMax)
	{
		if (yMax > yMin) { m_yMin = yMin; m_yMax = yMax; Invalidate(); }
	}

	void SetAxisExtent(double xMin, double xMax, double yMin, double yMax)
	{
		if (xMax > xMin && yMax > yMin)
		{
			m_xMin = xMin; m_xMax = xMax;
			m_yMin = yMin; m_yMax = yMax;
			Invalidate();
		}
	}

	double GetXMin() const { return m_xMin; }
	double GetXMax() const { return m_xMax; }
	double GetYMin() const { return m_yMin; }
	double GetYMax() const { return m_yMax; }


protected:
	
	virtual void PreSubclassWindow() override;

	afx_msg void OnPaint();
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	DECLARE_MESSAGE_MAP()

	// Default extent in equation units
	double m_xMin = -1;
	double m_xMax = 40;
	double m_yMin = -0.025;
	double m_yMax = 0.5;

	size_t m_eq = 0;
	std::vector<double> m_P;
};

