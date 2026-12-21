#pragma once
#include <afxwin.h>

class CAxisExtentDlg : public CDialogEx
{
public:
    double m_xMin = -6.28;
    double m_xMax = 6.28;
    double m_yMin = -2.0;
    double m_yMax = 2.0;

    CAxisExtentDlg(double xMin, double xMax, double yMin, double yMax, CWnd* pParent = nullptr)
        : m_xMin(xMin), m_xMax(xMax), m_yMin(yMin), m_yMax(yMax)
    {
        m_templateBuffer.header.style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
        m_templateBuffer.header.dwExtendedStyle = 0;
        m_templateBuffer.header.cdit = 0;
        m_templateBuffer.header.x = 0;
        m_templateBuffer.header.y = 0;
        m_templateBuffer.header.cx = 175;
        m_templateBuffer.header.cy = 115;
        m_templateBuffer.menu = 0;
        m_templateBuffer.windowClass = 0;
        m_templateBuffer.title = 0;

        CWnd* pSafeParent = (pParent != nullptr) ? pParent : AfxGetMainWnd();
        InitModalIndirect(&m_templateBuffer.header, pSafeParent);
    }

    virtual ~CAxisExtentDlg()
    {
        for (INT_PTR i = 0; i < m_ownedControls.GetCount(); ++i)
            delete static_cast<CWnd*>(m_ownedControls[i]);
    }

protected:
    virtual BOOL OnInitDialog() override
    {
        CDialogEx::OnInitDialog();
        SetWindowText(_T("Graphic Axis Extent"));

        CFont* pFont = GetParent() ? GetParent()->GetFont() : CFont::FromHandle((HFONT)GetStockObject(DEFAULT_GUI_FONT));
        if (pFont != nullptr)
            SetFont(pFont);

        auto CreateRow = [&](int id, LPCTSTR label, int y, double dVal)
            {
                CStatic* pStatic = new CStatic();
                pStatic->Create(label, WS_CHILD | WS_VISIBLE | SS_LEFT, CRect(14, y + 3, 95, y + 21), this);
                if (pFont) pStatic->SetFont(pFont);

                CString strVal;
                strVal.Format(_T("%.6g"), dVal);

                CEdit* pEdit = new CEdit();
                pEdit->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, CRect(100, y, 240, y + 22), this, id);
                if (pFont) pEdit->SetFont(pFont);
                pEdit->SetWindowText(strVal);

                m_ownedControls.Add(pStatic);
                m_ownedControls.Add(pEdit);
            };

        CreateRow(2001, _T("X Min:"), 12, m_xMin);
        CreateRow(2002, _T("X Max:"), 40, m_xMax);
        CreateRow(2003, _T("Y Min:"), 68, m_yMin);
        CreateRow(2004, _T("Y Max:"), 96, m_yMax);

        CButton* pOk = new CButton();
        pOk->Create(_T("OK"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, CRect(75, 132, 150, 156), this, IDOK);
        if (pFont) pOk->SetFont(pFont);

        CButton* pCancel = new CButton();
        pCancel->Create(_T("Cancel"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, CRect(165, 132, 240, 156), this, IDCANCEL);
        if (pFont) pCancel->SetFont(pFont);

        m_ownedControls.Add(pOk);
        m_ownedControls.Add(pCancel);

        GetDlgItem(2001)->SetFocus();
        return FALSE;
    }

    virtual void OnOK() override
    {
        CString sXMin, sXMax, sYMin, sYMax;
        GetDlgItemText(2001, sXMin);
        GetDlgItemText(2002, sXMax);
        GetDlgItemText(2003, sYMin);
        GetDlgItemText(2004, sYMax);

        double newXMin = _tstof(sXMin);
        double newXMax = _tstof(sXMax);
        double newYMin = _tstof(sYMin);
        double newYMax = _tstof(sYMax);

        if (newXMax <= newXMin)
        {
            AfxMessageBox(_T("X Max must be greater than X Min."), MB_ICONWARNING);
            return;
        }
        if (newYMax <= newYMin)
        {
            AfxMessageBox(_T("Y Max must be greater than Y Min."), MB_ICONWARNING);
            return;
        }

        m_xMin = newXMin;
        m_xMax = newXMax;
        m_yMin = newYMin;
        m_yMax = newYMax;

        CDialogEx::OnOK();
    }

private:
#pragma pack(push, 2)
    struct EmptyDialogTemplate
    {
        DLGTEMPLATE header{};
        WORD menu = 0;
        WORD windowClass = 0;
        WORD title = 0;
    };
#pragma pack(pop)

    EmptyDialogTemplate m_templateBuffer;
    CPtrArray m_ownedControls;
};
