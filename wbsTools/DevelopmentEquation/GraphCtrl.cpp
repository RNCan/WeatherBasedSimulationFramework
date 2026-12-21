#include "pch.h"
#include <cmath>

#include "GraphCtrl.h"
#include "AxisExtentDlg.h"
#include "ModelBase/DevRateEquation.h"


BEGIN_MESSAGE_MAP(CGraphCtrl, CStatic)
    ON_WM_PAINT()
    ON_WM_LBUTTONDBLCLK()
END_MESSAGE_MAP()


void CGraphCtrl::PreSubclassWindow()
{
    // CStatic controls ignore mouse clicks/double-clicks unless SS_NOTIFY is set
    ModifyStyle(0, SS_NOTIFY);
    CStatic::PreSubclassWindow();
}

void CGraphCtrl::OnLButtonDblClk(UINT nFlags, CPoint point)
{
    CStatic::OnLButtonDblClk(nFlags, point);

    CAxisExtentDlg dlg(m_xMin, m_xMax, m_yMin, m_yMax, this);
    if (dlg.DoModal() == IDOK)
    {
        SetAxisExtent(dlg.m_xMin, dlg.m_xMax, dlg.m_yMin, dlg.m_yMax);
    }
}


void CGraphCtrl::SetEquation(size_t eq)
{
    m_eq = eq;
    m_P = WBSF::CDevRateEquation::GetDefaultParameters(WBSF::CDevRateEquation::eq(eq));
    Invalidate();
}

void CGraphCtrl::SetParameter(size_t index, double nValue)
{
    assert(index < m_P.size());
    if(index< m_P.size())
        m_P[index]= nValue;
}

double CGraphCtrl::Evaluate(double x) const
{
    double y = 0;

    if( !m_P.empty())
        y = WBSF::CDevRateEquation::GetRate(WBSF::CDevRateEquation::eq(m_eq), m_P, x);

    return y;
}

CString CGraphCtrl::GetEquationTitle() const
{
    CString strTitle;
    
    return strTitle;
}

// Helper to pick clean tick intervals(e.g., 0.5, 1, 2, 5, 10) for any extent
static double CalcNiceStep(double range, int targetTicks = 8)
{
    double roughStep = range / targetTicks;
    double mag = std::pow(10.0, std::floor(std::log10(roughStep)));
    double norm = roughStep / mag;

    if (norm < 1.5) return 1.0 * mag;
    if (norm < 3.5) return 2.0 * mag;
    if (norm < 7.5) return 5.0 * mag;
    return 10.0 * mag;
}


void CGraphCtrl::OnPaint()
{
    CPaintDC dc(this);

    CRect rect;
    GetClientRect(&rect);
    int width = rect.Width();
    int height = rect.Height();

    // 1. Fill background (White) and draw sunken border
    dc.FillSolidRect(&rect, RGB(255, 255, 255));
    dc.DrawEdge(&rect, EDGE_SUNKEN, BF_RECT);

    const int margin = 6;
    double plotWidth = static_cast<double>(width - 2 * margin);
    double plotHeight = static_cast<double>(height - 2 * margin);
    if (plotWidth <= 0 || plotHeight <= 0) return;

    // 2. Compute scale (pixels per unit) and origin from [m_xMin, m_xMax] & [m_yMin, m_yMax]
    double spanX = m_xMax - m_xMin;
    double spanY = m_yMax - m_yMin;
    double scaleX = plotWidth / spanX;
    double scaleY = plotHeight / spanY;

    // Pixel location of math origin (0, 0)
    int originX = margin + static_cast<int>((0.0 - m_xMin) * scaleX);
    int originY = margin + static_cast<int>((m_yMax - 0.0) * scaleY);

    // Clamp axis line positions to stay visible even if 0 is outside [min, max]
    int axisY = std::clamp(originY, margin, height - margin);
    int axisX = std::clamp(originX, margin, width - margin);

    double stepX = CalcNiceStep(spanX);
    double stepY = CalcNiceStep(spanY);


    // 2. Define origin at center and set scale (pixels per unit)
    //int originX = width / 2;
    //int originY = height / 2;
    //double scaleX = 35; // 35 pixels = 1 unit on X
    //double scaleY = 500; // 500 pixels = 1 unit on Y
    //
    //
    //
    //int maxUnitsX = static_cast<int>((width / 2) / scaleX);
    //int maxUnitsY = static_cast<int>((height / 2) / scaleY);

    // 3. Draw R-style Background Gridlines (Light Gray, Dotted)
    // Drawn first so axes and curve render cleanly on top
    CPen gridPen(PS_DOT, 1, RGB(211, 211, 211)); // Similar to R's "lightgray"
    CPen* pOldPen = dc.SelectObject(&gridPen);
    dc.SetBkMode(TRANSPARENT); // Keeps gaps between dots white

    // Vertical gridlines
    //for (int i = -maxUnitsX; i <= maxUnitsX; ++i)
    //{
    //    if (i == 0) continue; // Main Y-axis will draw here
    //    int px = originX + static_cast<int>(i * scaleX);
    //    if (px <= 4 || px >= width - 4) continue;
    //
    //    dc.MoveTo(px, 4);
    //    dc.LineTo(px, height - 4);
    //}
    //
    //// Horizontal gridlines
    //for (int i = -maxUnitsY; i <= maxUnitsY; ++i)
    //{
    //    if (i == 0) continue; // Main X-axis will draw here
    //    int py = originY - static_cast<int>(i * scaleY);
    //    if (py <= 4 || py >= height - 4) continue;
    //
    //    dc.MoveTo(4, py);
    //    dc.LineTo(width - 4, py);
    //}

    // 3. Draw R-Style Dotted Gridlines
    //CPen gridPen(PS_DOT, 1, RGB(211, 211, 211));
    //CPen* pOldPen = dc.SelectObject(&gridPen);
    //dc.SetBkMode(TRANSPARENT);

    double firstTickX = std::ceil(m_xMin / stepX) * stepX;
    for (double x = firstTickX; x <= m_xMax + 1e-9; x += stepX)
    {
        if (std::fabs(x) < stepX * 0.01) continue; // Skip main Y-axis
        int px = margin + static_cast<int>((x - m_xMin) * scaleX);
        dc.MoveTo(px, margin);
        dc.LineTo(px, height - margin);
    }

    double firstTickY = std::ceil(m_yMin / stepY) * stepY;
    for (double y = firstTickY; y <= m_yMax + 1e-9; y += stepY)
    {
        if (std::fabs(y) < stepY * 0.01) continue; // Skip main X-axis
        int py = margin + static_cast<int>((m_yMax - y) * scaleY);
        dc.MoveTo(margin, py);
        dc.LineTo(width - margin, py);
    }

    // 4. Setup Font for Labels
    CFont labelFont;
    labelFont.CreatePointFont(80, _T("Segoe UI"));
    CFont* pOldFont = dc.SelectObject(&labelFont);
    dc.SetTextColor(RGB(80, 80, 80));

    // 5. Draw Main X and Y Axes
    CPen axisPen(PS_SOLID, 1, RGB(60, 60, 60));
    dc.SelectObject(&axisPen);

    dc.MoveTo(margin, axisY);
    dc.LineTo(width - margin, axisY); // X-axis
    dc.MoveTo(axisX, margin);
    dc.LineTo(axisX, height - margin); // Y-axis

    // 6. Draw Axis Arrows & Titles ("X" and "Y")
    dc.MoveTo(width - margin - 6, axisY - 4);
    dc.LineTo(width - margin, axisY);
    dc.LineTo(width - margin - 6, axisY + 4);
    dc.TextOutW(width - margin - 14, axisY - 18, _T("X"));

    dc.MoveTo(axisX - 4, margin + 6);
    dc.LineTo(axisX, margin);
    dc.LineTo(axisX + 4, margin + 6);
    dc.TextOutW(axisX + 8, margin, _T("Y"));

    // 7. Draw X-Axis Ticks & Unit Labels
    for (double x = firstTickX; x <= m_xMax + 1e-9; x += stepX)
    {
        if (std::fabs(x) < stepX * 0.01) continue;
        int px = margin + static_cast<int>((x - m_xMin) * scaleX);
        if (px < margin + 12 || px > width - margin - 18) continue;

        dc.MoveTo(px, axisY - 4);
        dc.LineTo(px, axisY + 4);

        CString strVal;
        strVal.Format(stepX < 1.0 ? _T("%.1f") : _T("%.0f"), x);
        dc.TextOutW(px - 8, axisY + 6, strVal);
    }

    // 8. Draw Y-Axis Ticks & Unit Labels
    for (double y = firstTickY; y <= m_yMax + 1e-9; y += stepY)
    {
        if (std::fabs(y) < stepY * 0.01) continue;
        int py = margin + static_cast<int>((m_yMax - y) * scaleY);
        if (py < margin + 12 || py > height - margin - 12) continue;

        dc.MoveTo(axisX - 4, py);
        dc.LineTo(axisX + 4, py);

        CString strVal;
        strVal.Format(stepY < 1.0 ? _T("%.1f") : _T("%.0f"), y);
        dc.TextOutW(axisX + 8, py - 7, strVal);
    }



    // 4. Setup small font for axis labels
    //CFont labelFont;
    //labelFont.CreatePointFont(80, _T("Segoe UI"));
    //CFont* pOldFont = dc.SelectObject(&labelFont);
    //dc.SetTextColor(RGB(80, 80, 80));
    //
    //// 5. Draw Main X and Y Axes (Solid Dark Gray)
    //CPen axisPen(PS_SOLID, 1, RGB(60, 60, 60));
    //dc.SelectObject(&axisPen);
    //
    //dc.MoveTo(4, originY);
    //dc.LineTo(width - 4, originY); // X-axis
    //dc.MoveTo(originX, 4);
    //dc.LineTo(originX, height - 4); // Y-axis
    //
    //// 6. Draw Axis Arrows & Titles ("X" and "Y")
    //dc.MoveTo(width - 10, originY - 4);
    //dc.LineTo(width - 4, originY);
    //dc.LineTo(width - 10, originY + 4);
    //dc.TextOutW(width - 18, originY - 20, _T("X"));
    //
    //dc.MoveTo(originX - 4, 10);
    //dc.LineTo(originX, 4);
    //dc.LineTo(originX + 4, 10);
    //dc.TextOutW(originX + 8, 4, _T("Y"));
    //
    //// 7. Draw X-Axis Tick Marks & Numbers
    //for (int i = -maxUnitsX; i <= maxUnitsX; ++i)
    //{
    //    if (i == 0) continue;
    //    int px = originX + static_cast<int>(i * scaleX);
    //    if (px < 15 || px > width - 20) continue;
    //
    //    dc.MoveTo(px, originY - 4);
    //    dc.LineTo(px, originY + 4);
    //
    //    CString strVal;
    //    strVal.Format(_T("%d"), i);
    //    dc.TextOutW(px - 6, originY + 6, strVal);
    //}
    //
    //// 8. Draw Y-Axis Tick Marks & Numbers
    //for (int i = -maxUnitsY; i <= maxUnitsY; ++i)
    //{
    //    if (i == 0) continue;
    //    int py = originY - static_cast<int>(i * scaleY);
    //    if (py < 15 || py > height - 15) continue;
    //
    //    dc.MoveTo(originX - 4, py);
    //    dc.LineTo(originX + 4, py);
    //
    //    CString strVal;
    //    strVal.Format(_T("%d"), i);
    //    dc.TextOutW(originX + 8, py - 7, strVal);
    //}

    // Origin "0" label
    dc.TextOutW(originX - 12, originY + 4, _T("0"));

    // 9. Plot the Equation: y = sin(x) (Blue)
    CPen graphPen(PS_SOLID, 2, RGB(0, 102, 204));
    dc.SelectObject(&graphPen);

    bool isFirstPoint = true;
    for (int pixelX = 4; pixelX < width - 4; ++pixelX)
    {
        double x = (pixelX - originX) / scaleX;
        double y = Evaluate(x);
        

        int pixelY = originY - static_cast<int>(y * scaleY);

        if (pixelY < 4) pixelY = 4;
        if (pixelY > height - 5) pixelY = height - 5;

        if (isFirstPoint)
        {
            dc.MoveTo(pixelX, pixelY);
            isFirstPoint = false;
        }
        else
        {
            dc.LineTo(pixelX, pixelY);
        }
    }

    // 10. Draw Equation Title in Top-Left
    dc.SetTextColor(RGB(0, 102, 204));
    dc.TextOutW(12, 10, GetEquationTitle());

        
    // 11. Cleanup GDI objects
    dc.SelectObject(pOldPen);
    dc.SelectObject(pOldFont);
}


//void CGraphCtrl::OnPaint()
//{
//    CPaintDC dc(this);
//
//    CRect rect;
//    GetClientRect(&rect);
//    int width = rect.Width();
//    int height = rect.Height();
//
//    // 1. Fill background (White) and draw sunken border
//    dc.FillSolidRect(&rect, RGB(255, 255, 255));
//    dc.DrawEdge(&rect, EDGE_SUNKEN, BF_RECT);
//
//    // 2. Define origin at center and set scale (pixels per unit)
//    int originX = width / 2;
//    int originY = height / 2;
//    double scaleX = 35.0; // 35 pixels = 1 unit on X
//    double scaleY = 50.0; // 50 pixels = 1 unit on Y
//
//    // 3. Setup small font for axis labels
//    CFont labelFont;
//    labelFont.CreatePointFont(80, _T("Segoe UI")); // 8pt font
//    CFont* pOldFont = dc.SelectObject(&labelFont);
//    dc.SetBkMode(TRANSPARENT);
//    dc.SetTextColor(RGB(80, 80, 80));
//
//    // 4. Draw Main X and Y Axes (Dark Gray)
//    CPen axisPen(PS_SOLID, 1, RGB(60, 60, 60));
//    CPen* pOldPen = dc.SelectObject(&axisPen);
//
//    dc.MoveTo(4, originY);
//    dc.LineTo(width - 4, originY); // X-axis
//    dc.MoveTo(originX, 4);
//    dc.LineTo(originX, height - 4); // Y-axis
//
//    // 5. Draw Axis Arrows & Titles ("X" and "Y")
//    // X-axis arrow & label
//    dc.MoveTo(width - 10, originY - 4);
//    dc.LineTo(width - 4, originY);
//    dc.LineTo(width - 10, originY + 4);
//    dc.TextOutW(width - 18, originY - 20, _T("X"));
//
//    // Y-axis arrow & label
//    dc.MoveTo(originX - 4, 10);
//    dc.LineTo(originX, 4);
//    dc.LineTo(originX + 4, 10);
//    dc.TextOutW(originX + 8, 4, _T("Y"));
//
//    // 6. Draw X-Axis Tick Marks & Numbers
//    int maxUnitsX = static_cast<int>((width / 2) / scaleX);
//    for (int i = -maxUnitsX; i <= maxUnitsX; ++i)
//    {
//        if (i == 0) continue; // Skip origin to avoid clutter
//
//        int px = originX + static_cast<int>(i * scaleX);
//        if (px < 15 || px > width - 20) continue; // Keep inside margins
//
//        // Tick line
//        dc.MoveTo(px, originY - 4);
//        dc.LineTo(px, originY + 4);
//
//        // Number label
//        CString strVal;
//        strVal.Format(_T("%d"), i);
//        dc.TextOutW(px - 6, originY + 6, strVal);
//    }
//
//    // 7. Draw Y-Axis Tick Marks & Numbers
//    int maxUnitsY = static_cast<int>((height / 2) / scaleY);
//    for (int i = -maxUnitsY; i <= maxUnitsY; ++i)
//    {
//        if (i == 0) continue;
//
//        int py = originY - static_cast<int>(i * scaleY);
//        if (py < 15 || py > height - 15) continue;
//
//        // Tick line
//        dc.MoveTo(originX - 4, py);
//        dc.LineTo(originX + 4, py);
//
//        // Number label
//        CString strVal;
//        strVal.Format(_T("%d"), i);
//        dc.TextOutW(originX + 8, py - 7, strVal);
//    }
//
//    // Origin "0" label
//    dc.TextOutW(originX - 12, originY + 4, _T("0"));
//
//    // 8. Plot the Equation: y = sin(x) (Blue)
//    CPen graphPen(PS_SOLID, 2, RGB(0, 102, 204));
//    dc.SelectObject(&graphPen);
//
//    bool isFirstPoint = true;
//    for (int pixelX = 4; pixelX < width - 4; ++pixelX)
//    {
//        double x = (pixelX - originX) / scaleX;
//
//        // --- YOUR EQUATION HERE ---
//        double y = std::sin(x);
//        // --------------------------
//
//        int pixelY = originY - static_cast<int>(y * scaleY);
//
//        // Clamp Y to stay inside the control borders
//        if (pixelY < 4) pixelY = 4;
//        if (pixelY > height - 5) pixelY = height - 5;
//
//        if (isFirstPoint)
//        {
//            dc.MoveTo(pixelX, pixelY);
//            isFirstPoint = false;
//        }
//        else
//        {
//            dc.LineTo(pixelX, pixelY);
//        }
//    }
//
//    // 9. Draw Equation Title in Top-Left
//    dc.SetTextColor(RGB(0, 102, 204));
//    dc.TextOutW(12, 10, _T("y = sin(x)"));
//
//    // 10. Cleanup GDI objects
//    dc.SelectObject(pOldPen);
//    dc.SelectObject(pOldFont);
//}

//
//void CGraphCtrl::OnPaint()
//{
//    CPaintDC dc(this); // Device context specifically for this control
//
//    CRect rect;
//    GetClientRect(&rect);
//    int width = rect.Width();
//    int height = rect.Height();
//
//    // 1. Fill background (White) and draw a border
//    dc.FillSolidRect(&rect, RGB(255, 255, 255));
//    dc.DrawEdge(&rect, EDGE_SUNKEN, BF_RECT);
//
//    // 2. Define the center of the control as origin (0,0)
//    int originX = width / 2;
//    int originY = height / 2;
//
//    // 3. Draw X and Y Axes (Light Gray)
//    CPen axisPen(PS_SOLID, 1, RGB(180, 180, 180));
//    CPen* pOldPen = dc.SelectObject(&axisPen);
//
//    dc.MoveTo(0, originY);
//    dc.LineTo(width, originY);
//    dc.MoveTo(originX, 0);
//    dc.LineTo(originX, height);
//
//    // 4. Plot the Equation: y = sin(x) (Blue)
//    CPen graphPen(PS_SOLID, 2, RGB(0, 102, 204));
//    dc.SelectObject(&graphPen);
//
//    double scaleX = 30.0; // Adjusted slightly for smaller control size
//    double scaleY = 50.0;
//    bool isFirstPoint = true;
//
//    for (int pixelX = 1; pixelX < width - 1; ++pixelX)
//    {
//        double x = (pixelX - originX) / scaleX;
//
//        // --- YOUR EQUATION HERE ---
//        double y = std::sin(x);
//        // --------------------------
//
//        int pixelY = originY - static_cast<int>(y * scaleY);
//
//        // Clamp Y to stay inside the control borders
//        if (pixelY < 1) pixelY = 1;
//        if (pixelY > height - 2) pixelY = height - 2;
//
//        if (isFirstPoint)
//        {
//            dc.MoveTo(pixelX, pixelY);
//            isFirstPoint = false;
//        }
//        else
//        {
//            dc.LineTo(pixelX, pixelY);
//        }
//    }
//
//    // 5. Draw Equation Label
//    dc.SetBkMode(TRANSPARENT);
//    dc.SetTextColor(RGB(0, 0, 0));
//    dc.TextOutW(10, 10, _T("y = sin(x)"));
//
//    dc.SelectObject(pOldPen);
//}
//
