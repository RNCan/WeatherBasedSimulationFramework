

#include "pch.h" // Or "stdafx.h"
#include "SliderProp.h"
#include "SliderRangeDlg.h"
#include <cmath>
#include <algorithm>

// --- CPropSliderCtrl Implementation ---
BEGIN_MESSAGE_MAP(CPropSliderCtrl, CSliderCtrl)
    ON_WM_HSCROLL_REFLECT()
    ON_WM_LBUTTONDBLCLK()
END_MESSAGE_MAP()

void CPropSliderCtrl::HScroll(UINT nSBCode, UINT nPos)
{
    if (m_pProp != nullptr)
    {
        m_pProp->OnSliderPosChanged();
    }
}



void CPropSliderCtrl::OnLButtonDblClk(UINT nFlags, CPoint point)
{
    CSliderCtrl::OnLButtonDblClk(nFlags, point);
    if (m_pProp != nullptr)
    {
        m_pProp->OpenRangeEditor();
    }
}





// --- CSliderProp Implementation ---
CSliderProp::CSliderProp(const CString& strName, double dValue, double dMin, double dMax,
    int nSteps, LPCTSTR lpszFormat, LPCTSTR lpszDescr)
    : CMFCPropertyGridProperty(strName, COleVariant(dValue), lpszDescr),
    m_dMin(dMin),
    m_dMax(dMax),
    m_nSteps(std::max(1, nSteps)),
    m_strFormat(lpszFormat)
{
}

CSliderProp::~CSliderProp()
{
    if (m_pSlider != nullptr)
    {
        if (::IsWindow(m_pSlider->GetSafeHwnd()))
        {
            m_pSlider->DestroyWindow();
        }
        delete m_pSlider;
        m_pSlider = nullptr;
    }
}

void CSliderProp::OnDestroyWindow()
{
    if (m_pSlider != nullptr && ::IsWindow(m_pSlider->GetSafeHwnd()))
    {
        m_pSlider->ShowWindow(SW_HIDE);
    }
    CMFCPropertyGridProperty::OnDestroyWindow();
}


void CSliderProp::EnsureSliderCreated()
{
    if (m_pSlider == nullptr && m_pWndList != nullptr && ::IsWindow(m_pWndList->GetSafeHwnd()))
    {
        m_pSlider = new CPropSliderCtrl(this);
        m_pSlider->Create(WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
            CRect(0, 0, 0, 0), m_pWndList, 0);
        m_pSlider->SetRange(0, m_nSteps);
        m_pSlider->SetPos(DoubleToSliderPos(m_varValue.dblVal));
    }
}


int CSliderProp::DoubleToSliderPos(double dVal) const
{
    if (m_dMax <= m_dMin) return 0;
    double dRatio = (dVal - m_dMin) / (m_dMax - m_dMin);
    int nPos = static_cast<int>(std::round(dRatio * m_nSteps));
    return std::clamp(nPos, 0, m_nSteps);
}

double CSliderProp::SliderPosToDouble(int nPos) const
{
    double dRatio = static_cast<double>(nPos) / static_cast<double>(m_nSteps);
    return m_dMin + dRatio * (m_dMax - m_dMin);
}

CWnd* CSliderProp::CreateInPlaceEdit(CRect rectEdit, BOOL& bDefaultFormat)
{
    m_pSlider = new CPropSliderCtrl(this);

    // Leave 45px on the left to fit decimal text (e.g., "-10.25")
    CRect rectSlider = rectEdit;
    rectSlider.left += 45;

    m_pSlider->Create(WS_VISIBLE | WS_CHILD | TBS_HORZ | TBS_NOTICKS, rectSlider, m_pWndList, AFX_PROPLIST_ID_INPLACE);
    m_pSlider->SetRange(0, m_nSteps);
    m_pSlider->SetPos(DoubleToSliderPos(m_varValue.dblVal));

    bDefaultFormat = FALSE;
    return m_pSlider;
}

void CSliderProp::UpdateSliderLayout(CRect rectValue)
{
    if (m_pSlider == nullptr || !::IsWindow(m_pSlider->GetSafeHwnd())) return;

    // Only hide if the row itself is collapsed/hidden or scrolled outside the list area
    CRect rectList;
    if (m_pWndList != nullptr)
        m_pWndList->GetClientRect(&rectList);

    bool bOutOfView = !IsVisible() || rectValue.IsRectEmpty() ||
        (m_pWndList != nullptr && (rectValue.bottom <= m_pWndList->GetHeaderHeight() || rectValue.top >= rectList.bottom));

    if (bOutOfView)
    {
        if (m_pSlider->IsWindowVisible())
            m_pSlider->ShowWindow(SW_HIDE);
        return;
    }

    // Leave 48px on the left for the numeric readout
    CRect rectSlider = rectValue;
    rectSlider.left += 48;
    rectSlider.DeflateRect(0, 1);

    if (rectSlider.Width() > 10)
    {
        // Reposition smoothly without triggering extra z-order or activation messages
        m_pSlider->SetWindowPos(nullptr, rectSlider.left, rectSlider.top,
            rectSlider.Width(), rectSlider.Height(),
            SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    else if (m_pSlider->IsWindowVisible())
    {
        m_pSlider->ShowWindow(SW_HIDE);
    }
}

//void CSliderProp::SyncSliderWindow()
//{
//    if (m_pWndList == nullptr) return;
//
//    // Compute exact value cell rect using the grid's updated left column width
//    CRect rectValue = m_Rect;
//    rectValue.left = m_pWndList->GetListRect().left + m_pWndList->GetLeftColumnWidth();
//    UpdateSliderLayout(rectValue);
//}

CRect CSliderProp::GetValueColumnRect() const
{
    if (m_pWndList == nullptr)
        return CRect(0, 0, 0, 0);

    CRect rectVal = m_Rect;
    // Start strictly at the vertical separator line (never m_Rect.left!)
    rectVal.left = m_pWndList->GetListRect().left + m_pWndList->GetLeftColumnWidth();
    return rectVal;
}

void CSliderProp::SyncSliderWindow()
{
    UpdateSliderLayout(GetValueColumnRect());
}

void CSliderProp::OnPosSizeChanged(CRect rectOld)
{
    CMFCPropertyGridProperty::OnPosSizeChanged(rectOld);
    // Use GetValueColumnRect() instead of m_Rect so it never jumps into the left column
    UpdateSliderLayout(GetValueColumnRect());
}

void CSliderProp::OnDrawValue(CDC* pDC, CRect rect)
{
    // 1. Draw the numeric readout on the left side of the Value column
    CString strVal;
    strVal.Format(m_strFormat, m_varValue.dblVal);

    CRect rectText = rect;
    rectText.left += 4;
    rectText.right = rect.left + 46;
    pDC->DrawText(strVal, rectText, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    // 2. Create (if needed) and position strictly inside 'rect' (the Value column)
    EnsureSliderCreated();
    UpdateSliderLayout(rect);
}


BOOL CSliderProp::OnUpdateValue()
{
    ASSERT_VALID(this);
    //ASSERT_VALID(m_pWndInPlace);
    ASSERT_VALID(m_pWndList);

    double dNewVal = SliderPosToDouble(m_pSlider->GetPos());

    // Only update if value actually changed beyond floating-point noise
    if (std::fabs(m_varValue.dblVal - dNewVal) > 1e-9)
    {
        m_varValue = COleVariant(dNewVal);
        m_pWndList->OnPropertyChanged(this);
    }

    
    return TRUE;
}

void CSliderProp::OnSliderPosChanged()
{
    if (m_pSlider != nullptr && ::IsWindow(m_pSlider->GetSafeHwnd()))
    {
        OnUpdateValue();
        Redraw();
    }
}

//void CSliderProp::OnDrawValue(CDC* pDC, CRect rect)
//{
//    CString strVal;
//    strVal.Format(m_strFormat, m_varValue.dblVal);
//
//    CRect rectText = rect;
//    rectText.left += 4;
//    pDC->DrawText(strVal, rectText, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
//    
//    // 2. Create (on first paint) and align the persistent slider bar
//    EnsureSliderCreated();
//    UpdateSliderLayout(rect);
//
//}



//void CSliderProp::OnPosSizeChanged(CRect rectOld)
//{
//    CMFCPropertyGridProperty::OnPosSizeChanged(rectOld);
//    UpdateSliderLayout(m_Rect);
//}

// --- CSliderProp Double-Click & Range Dialog ---
BOOL CSliderProp::OnDblClk(CPoint point)
{
    OpenRangeEditor();
    return TRUE;
}

void CSliderProp::OpenRangeEditor()
{
    CSliderRangeDlg dlg(GetName(), m_varValue.dblVal, m_dMin, m_dMax, m_nSteps, m_pWndList);
    if (dlg.DoModal() == IDOK)
    {
        m_dMin = dlg.m_dMin;
        m_dMax = dlg.m_dMax;
        m_nSteps = dlg.m_nSteps;
        m_varValue = COleVariant(dlg.m_dValue);

        // Update the physical slider range and thumb position
        if (m_pSlider != nullptr && ::IsWindow(m_pSlider->GetSafeHwnd()))
        {
            m_pSlider->SetRange(0, m_nSteps, TRUE);
            m_pSlider->SetPos(DoubleToSliderPos(m_varValue.dblVal));
        }

        // Redraw numeric text and notify parent dialog (which updates CGraphCtrl)
        if (m_pWndList != nullptr)
        {
            CRect rectText = m_Rect;
            rectText.right = rectText.left + 48;
            m_pWndList->InvalidateRect(rectText);
            m_pWndList->OnPropertyChanged(this);
        }
    }
}










BEGIN_MESSAGE_MAP(CCustomPropertyGridCtrl, CMFCPropertyGridCtrl)
    ON_WM_VSCROLL()
END_MESSAGE_MAP()

