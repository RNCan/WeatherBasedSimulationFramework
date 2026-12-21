#pragma once
#include <afxwin.h>
#include <algorithm>

class CSliderRangeDlg : public CDialogEx
{
public:
    double m_dValue = 0.0;
    double m_dMin = 0.0;
    double m_dMax = 1.0;
    int    m_nSteps = 100;

    CSliderRangeDlg(const CString& strParamName, double dVal, double dMin, double dMax, int nSteps, CWnd* pParent = nullptr)
        : m_strTitle(_T("Edit Range: ") + strParamName),
        m_dValue(dVal),
        m_dMin(dMin),
        m_dMax(dMax),
        m_nSteps(nSteps)
    {
        // Windows requires 3 trailing WORDs (Menu, Class, Title = 0) right after DLGTEMPLATE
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

    virtual ~CSliderRangeDlg()
    {
        for (INT_PTR i = 0; i < m_ownedControls.GetCount(); ++i)
            delete static_cast<CWnd*>(m_ownedControls[i]);
    }

protected:
    virtual BOOL OnInitDialog() override
    {
        CDialogEx::OnInitDialog();
        SetWindowText(m_strTitle);

        CFont* pFont = GetParent() ? GetParent()->GetFont() : CFont::FromHandle((HFONT)GetStockObject(DEFAULT_GUI_FONT));
        if (pFont != nullptr)
            SetFont(pFont);

        auto CreateRow = [&](int id, LPCTSTR label, int y, const CString& initialText)
            {
                CStatic* pStatic = new CStatic();
                pStatic->Create(label, WS_CHILD | WS_VISIBLE | SS_LEFT, CRect(14, y + 3, 95, y + 21), this);
                if (pFont) pStatic->SetFont(pFont);

                CEdit* pEdit = new CEdit();
                pEdit->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, CRect(100, y, 240, y + 22), this, id);
                if (pFont) pEdit->SetFont(pFont);
                pEdit->SetWindowText(initialText);

                m_ownedControls.Add(pStatic);
                m_ownedControls.Add(pEdit);
            };

        CString sVal, sMin, sMax, sSteps;
        sVal.Format(_T("%.6g"), m_dValue);
        sMin.Format(_T("%.6g"), m_dMin);
        sMax.Format(_T("%.6g"), m_dMax);
        sSteps.Format(_T("%d"), m_nSteps);

        CreateRow(1001, _T("Value:"), 12, sVal);
        CreateRow(1002, _T("Min:"), 40, sMin);
        CreateRow(1003, _T("Max:"), 68, sMax);
        CreateRow(1004, _T("Steps:"), 96, sSteps);

        CButton* pOk = new CButton();
        pOk->Create(_T("OK"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, CRect(75, 132, 150, 156), this, IDOK);
        if (pFont) pOk->SetFont(pFont);

        CButton* pCancel = new CButton();
        pCancel->Create(_T("Cancel"), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, CRect(165, 132, 240, 156), this, IDCANCEL);
        if (pFont) pCancel->SetFont(pFont);

        m_ownedControls.Add(pOk);
        m_ownedControls.Add(pCancel);

        GetDlgItem(1001)->SetFocus();
        return FALSE;
    }

    virtual void OnOK() override
    {
        CString sVal, sMin, sMax, sSteps;
        GetDlgItemText(1001, sVal);
        GetDlgItemText(1002, sMin);
        GetDlgItemText(1003, sMax);
        GetDlgItemText(1004, sSteps);

        double newMin = _tstof(sMin);
        double newMax = _tstof(sMax);
        if (newMax <= newMin)
        {
            AfxMessageBox(_T("Max must be greater than Min."), MB_ICONWARNING);
            return;
        }

        int newSteps = _ttoi(sSteps);
        if (newSteps < 1)
        {
            AfxMessageBox(_T("Steps must be at least 1."), MB_ICONWARNING);
            return;
        }

        m_dMin = newMin;
        m_dMax = newMax;
        m_nSteps = newSteps;
        m_dValue = std::clamp(_tstof(sVal), m_dMin, m_dMax);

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
    CString m_strTitle;
    CPtrArray m_ownedControls;
};
