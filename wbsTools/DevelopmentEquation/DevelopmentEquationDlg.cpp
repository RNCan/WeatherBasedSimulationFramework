
// DevelopmentEquationDlg.cpp : implementation file
//

#include "pch.h"
#include "framework.h"
#include "afxdialogex.h"
#include "AboutDlg.h"

#include "DevelopmentEquation.h"
#include "DevelopmentEquationDlg.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <atlconv.h>
#include "nlohmann/json.hpp" // Or #include "json.hpp"



#include "ModelBase/DevRateEquation.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif


using json = nlohmann::json;


std::string LPCTSTRToStdString(LPCTSTR str)
{
	if (!str) return "";

#ifdef UNICODE
	int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, str, -1, nullptr, 0, nullptr, nullptr);
	if (sizeNeeded <= 1) return "";

	std::string result(sizeNeeded - 1, '\0');
	WideCharToMultiByte(CP_UTF8, 0, str, -1, &result[0], sizeNeeded, nullptr, nullptr);
	return result;
#else
	return std::string(str);
#endif
}


static std::string CStringToUtf8(const CString& cstr)
{
#ifdef _UNICODE
	CW2A utf8(cstr, CP_UTF8);
	return std::string(utf8);
#else
	return std::string(cstr.GetString());
#endif
}

static std::string stringToUtf8(const std::string& cstr)
{
	return CStringToUtf8(CString(cstr.c_str()));
}

static CString Utf8ToCString(const std::string& str)
{
#ifdef _UNICODE
	CA2W wide(str.c_str(), CP_UTF8);
	return CString(wide);
#else
	return CString(str.c_str());
#endif
}

static std::string Utf8ToStdString(const std::string& str)
{
	CString Cstr = Utf8ToCString(str);
	return LPCTSTRToStdString(Cstr);
}



bool SelectPropertyOptionByName(CMFCPropertyGridCtrl& grid, CMFCPropertyGridProperty* pProp, const CString& strOptionName, bool bNotify = true)
{
	if (pProp == nullptr) return false;

	int nCount = pProp->GetOptionCount();
	for (int i = 0; i < nCount; ++i)
	{
		if (strOptionName.CompareNoCase(pProp->GetOption(i)) == 0)
		{
			// Use the exact canonical casing stored in the option list
			pProp->SetValue(COleVariant(pProp->GetOption(i)));
			pProp->Redraw();

			if (bNotify && grid.GetSafeHwnd() != nullptr)
			{
				grid.OnPropertyChanged(pProp);
			}
			return true;
		}
	}
	return false; // Option name not found
}

int GetPropertyOptionByName(CMFCPropertyGridProperty* pProp, const CString& strOptionName)
{
	if (pProp == nullptr) return false;

	int nCount = pProp->GetOptionCount();
	for (int i = 0; i < nCount; ++i)
	{
		if (strOptionName.CompareNoCase(pProp->GetOption(i)) == 0)
		{
			return i;
		}
	}

	return -1; // Option name not found
}

// CDevelopmentEquationDlg dialog



CDevelopmentEquationDlg::CDevelopmentEquationDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_DEVLOPMENTEQUATION_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CDevelopmentEquationDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_GRAPH_CONTROL, m_graphCtrl); // Add this line
	DDX_Control(pDX, IDC_PARAMETERS, m_propGrid);
}

BEGIN_MESSAGE_MAP(CDevelopmentEquationDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_SIZE()
	ON_WM_SETCURSOR()
	ON_WM_LBUTTONDOWN()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONUP()
	ON_WM_DESTROY()
	// ... existing message map entries ...
	ON_REGISTERED_MESSAGE(AFX_WM_PROPERTY_CHANGED, &CDevelopmentEquationDlg::OnPropertyChanged)
END_MESSAGE_MAP()




// CDevelopmentEquationDlg message handlers

BOOL CDevelopmentEquationDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	ModifyStyle(0, WS_CLIPCHILDREN);
	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// Configure PropertyGrid appearance
	m_propGrid.EnableHeaderCtrl(TRUE, _T("Parameter"), _T("Value"));
	m_propGrid.SetVSDotNetLook(TRUE);


	// Create a category group
	CMFCPropertyGridProperty* pMainProp = new CMFCPropertyGridProperty(_T("Equation Settings"));

	m_propGrid.EnableHeaderCtrl(TRUE, _T("Parameter"), _T("Value"));
	m_propGrid.SetVSDotNetLook(TRUE);

	CString eqName(m_strCurrentEquation.c_str());

	// 1. Create Combobox Property for Equation Type
	m_pEqProp = new CMFCPropertyGridProperty(
		_T("Equation"),
		eqName,
		_T("Select the mathematical function to plot")
	);


	for (size_t e = 0; e < WBSF::CDevRateEquation::NB_EQUATIONS; e++)
	{
		std::string name = WBSF::CDevRateEquation::GetEquationName(WBSF::CDevRateEquation::eq(e));
		m_pEqProp->AddOption(CA2W(name.c_str(), CP_UTF8));
	}

	

	m_pEqProp->AllowEdit(FALSE); // Restricts input to dropdown choices only
	pMainProp->AddSubItem(m_pEqProp);

	m_pParamSubGroup = new CMFCPropertyGridProperty(_T("Parameters"));
	pMainProp->AddSubItem(m_pParamSubGroup);
	
	m_propGrid.AddProperty(pMainProp);

	// Set the left (Parameter Name) column to 110 pixels wide
	// This leaves the remaining width for your numeric readout + slider bar
	m_propGrid.SetLeftColumnWidth(110);
	m_propGrid.OnPropertyChanged(m_pEqProp);

	// Force initial layout of m_propGrid and m_graphCtrl
	CRect rectClient;
	GetClientRect(&rectClient);
	SendMessage(WM_SIZE, SIZE_RESTORED, MAKELPARAM(rectClient.Width(), rectClient.Height()));

	//Init all equations with default parameters
	InitDefaultEquationConfigs();

	// 3. Try loading saved config.json silently; if not found, apply default "Regniere_2012"
	CString strConfigPath = GetDefaultConfigPath();
	if (!LoadParametersFromJson(strConfigPath, /*bSilent=*/true))
	{
		ApplyEquationToGrid(eqName);
	}

	return TRUE;
}

void CDevelopmentEquationDlg::OnDestroy()
{
	// Save BEFORE CDialogEx::OnDestroy() destroys child controls (m_propGrid / m_graphCtrl)
	SaveParametersToJson(GetDefaultConfigPath(), /*bSilent=*/true);

	CDialogEx::OnDestroy();
}
void CDevelopmentEquationDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CDevelopmentEquationDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CDevelopmentEquationDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

int CDevelopmentEquationDlg::GetSelectedOptionIndex(CMFCPropertyGridProperty* pProp)
{
	if (pProp == nullptr) return -1;

	CString strSelected = pProp->GetValue().bstrVal;
	int nCount = pProp->GetOptionCount();

	for (int i = 0; i < nCount; ++i)
	{
		if (strSelected == pProp->GetOption(i))
		{
			return i; // Returns 0-based position (0, 1, 2, ...)
		}
	}
	return -1; // Not found
}


int CDevelopmentEquationDlg::GetParameterIndex(CMFCPropertyGridProperty* pProp) const
{
	if (m_pParamSubGroup == nullptr || pProp == nullptr)
		return -1;

	int nCount = m_pParamSubGroup->GetSubItemsCount();
	for (int i = 0; i < nCount; ++i)
	{
		if (m_pParamSubGroup->GetSubItem(i) == pProp)
		{
			return i; // Returns 0 for 1st parameter, 1 for 2nd parameter, etc.
		}
	}
	return -1; // Not a parameter inside m_pParamSubGroup
}


LRESULT CDevelopmentEquationDlg::OnPropertyChanged(WPARAM wParam, LPARAM lParam)
{
	CMFCPropertyGridProperty* pProp = reinterpret_cast<CMFCPropertyGridProperty*>(lParam);
	if (pProp != nullptr)
	{
		CString strName = pProp->GetName();

		if (strName == _T("Equation"))
		{
			CString strEq = pProp->GetValue().bstrVal;
			m_strCurrentEquation = LPCTSTRToStdString(strEq);

			size_t eq = static_cast<size_t>(GetSelectedOptionIndex(pProp));
			assert(eq < WBSF::CDevRateEquation::NB_EQUATIONS);
			
			UpdateEquationParameters(eq);
			m_graphCtrl.SetEquation(eq);
			
			
		}
		else //if (strName == _T("Parameters"))
		{
			size_t index = static_cast<size_t>(GetParameterIndex(pProp));
			double nValue = pProp->GetValue().dblVal;

			m_graphCtrl.SetParameter(index, nValue);
			m_graphCtrl.Invalidate();
		}

	}
	return 0;
}


void CDevelopmentEquationDlg::UpdateCtrl()
{
	m_graphCtrl.Invalidate();
}




void CDevelopmentEquationDlg::UpdateEquationParameters(size_t eq)
{
	if (m_pParamSubGroup == nullptr) return;

	// 1. Close any active in-place slider editor before deleting items
	m_propGrid.EndEditItem();

	// 2. Remove and delete all existing sub-items (iterate backwards)
	int nCount = m_pParamSubGroup->GetSubItemsCount();
	for (int i = nCount - 1; i >= 0; --i)
	{
		CMFCPropertyGridProperty* pSubItem = m_pParamSubGroup->GetSubItem(i);
		m_pParamSubGroup->RemoveSubItem(pSubItem, TRUE); // TRUE = delete pointer memory
	}


	WBSF::CSAParameterVector P = WBSF::CDevRateEquation::GetParameters(WBSF::CDevRateEquation::eq(eq));
	for (size_t p = 0; p < P.size(); p++)
	{
		CString name(P[p].m_name.c_str());
		m_pParamSubGroup->AddSubItem(new CSliderProp(name, P[p].m_initialValue, P[p].m_bounds.m_lowerBound, P[p].m_bounds.m_upperBound, 10000, _T("%.4f"), name));
	}


	// 4. Ensure the sub-group stays expanded and force layout recalculation
	m_pParamSubGroup->Expand(TRUE);
	m_propGrid.AdjustLayout();
	m_propGrid.Invalidate();
}

CRect CDevelopmentEquationDlg::GetSplitterRect() const
{
	CRect rectClient;
	GetClientRect(&rectClient);

	const int margin = 10;
	int left = margin + m_nPropGridWidth;
	int right = left + SPLITTER_GAP;
	return CRect(left, margin, right, rectClient.Height() - margin);
}

void CDevelopmentEquationDlg::UpdateLayout(int cx, int cy)
{
	if (m_graphCtrl.GetSafeHwnd() == nullptr || m_propGrid.GetSafeHwnd() == nullptr)
		return;

	const int margin = 10;
	const int minPanelWidth = 120;

	int maxPropWidth = std::max(minPanelWidth, cx - 2 * margin - SPLITTER_GAP - minPanelWidth);
	m_nPropGridWidth = std::clamp(m_nPropGridWidth, minPanelWidth, maxPropWidth);

	m_propGrid.MoveWindow(margin, margin, m_nPropGridWidth, cy - 2 * margin);

	int graphX = margin + m_nPropGridWidth + SPLITTER_GAP;
	int graphWidth = cx - graphX - margin;
	int graphHeight = cy - 2 * margin;

	if (graphWidth > 0 && graphHeight > 0)
	{
		m_graphCtrl.MoveWindow(graphX, margin, graphWidth, graphHeight);
		m_graphCtrl.Invalidate();
	}
}

void CDevelopmentEquationDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

	if (nType != SIZE_MINIMIZED)
	{
		UpdateLayout(cx, cy); // Only lays out controls—never calls OnInitDialog()
	}
}

BOOL CDevelopmentEquationDlg::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	CPoint ptCursor;
	GetCursorPos(&ptCursor);
	ScreenToClient(&ptCursor);

	// Show horizontal resize arrows when hovering over the splitter gap
	if (m_bDraggingSplitter || GetSplitterRect().PtInRect(ptCursor))
	{
		::SetCursor(::LoadCursor(nullptr, IDC_SIZEWE));
		return TRUE;
	}

	return CDialogEx::OnSetCursor(pWnd, nHitTest, message);
}

void CDevelopmentEquationDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
	if (GetSplitterRect().PtInRect(point))
	{
		m_bDraggingSplitter = true;
		SetCapture(); // Capture mouse even if cursor moves fast over child controls
		::SetCursor(::LoadCursor(nullptr, IDC_SIZEWE));
		return;
	}

	CDialogEx::OnLButtonDown(nFlags, point);
}

void CDevelopmentEquationDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	if (m_bDraggingSplitter)
	{
		CRect rectClient;
		GetClientRect(&rectClient);

		// 1. Capture old splitter area BEFORE changing m_nPropGridWidth
		CRect rectOldSplitter = GetSplitterRect();

		const int margin = 10;
		const int minPanelWidth = 120;
		int maxPropWidth = std::max(minPanelWidth, rectClient.Width() - 2 * margin - SPLITTER_GAP - minPanelWidth);

		// 2. Update width and reposition m_propGrid and m_graphCtrl
		m_nPropGridWidth = std::clamp(int(point.x - margin - (SPLITTER_GAP / 2)), minPanelWidth, maxPropWidth);
		UpdateLayout(rectClient.Width(), rectClient.Height());

		// 3. Erase old grip position and draw new grip position cleanly
		CRect rectNewSplitter = GetSplitterRect();
		InvalidateRect(rectOldSplitter, TRUE);
		InvalidateRect(rectNewSplitter, TRUE);

		// 4. Force synchronous redraw so dragging feels crisp with zero lag
		UpdateWindow();
		m_propGrid.UpdateWindow();
		m_graphCtrl.UpdateWindow();
		return;
	}

	CDialogEx::OnMouseMove(nFlags, point);
}


void CDevelopmentEquationDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_bDraggingSplitter)
	{
		m_bDraggingSplitter = false;
		ReleaseCapture();
		return;
	}

	CDialogEx::OnLButtonUp(nFlags, point);
}



void CDevelopmentEquationDlg::InitDefaultEquationConfigs()
{
	m_allEquationConfigs.clear();

	for (size_t e = 0; e < WBSF::CDevRateEquation::NB_EQUATIONS; e++)
	{
		std::string eqName = WBSF::CDevRateEquation::GetEquationName(WBSF::CDevRateEquation::eq(e));
		WBSF::CSAParameterVector P = WBSF::CDevRateEquation::GetParameters(WBSF::CDevRateEquation::eq(e));
		
		
		for (size_t p = 0; p < P.size(); p++)
		{
			m_allEquationConfigs[eqName.c_str()].push_back({ P[p].m_name, P[p].m_initialValue, P[p].m_bounds.m_lowerBound, P[p].m_bounds.m_upperBound, 10000 });
		}



		
		
	}
}

void CDevelopmentEquationDlg::ApplyEquationToGrid(const CString& strEqName)
{
	if (m_pParamSubGroup == nullptr) return;

	m_propGrid.EndEditItem();

	// Clear existing sub-items
	for (int i = m_pParamSubGroup->GetSubItemsCount() - 1; i >= 0; --i)
	{
		CMFCPropertyGridProperty* pSubItem = m_pParamSubGroup->GetSubItem(i);
		m_pParamSubGroup->RemoveSubItem(pSubItem, TRUE);
	}

	// Build sliders from cached config for strEqName
	const auto& params = m_allEquationConfigs[LPCTSTRToStdString(strEqName)];
	for (size_t i = 0; i < params.size(); ++i)
	{
		const auto& p = params[i];
		CSliderProp* pSlider = new CSliderProp(CString(p.name.c_str()), p.value, p.minV, p.maxV, p.steps);
		pSlider->SetData(static_cast<DWORD_PTR>(i));
		m_pParamSubGroup->AddSubItem(pSlider);
	}

	m_strCurrentEquation = LPCTSTRToStdString(strEqName);
	m_pParamSubGroup->Expand(TRUE);
	m_propGrid.AdjustLayout();
	m_propGrid.Invalidate();

	// Update GraphCtrl with the selected equation and all its restored parameters
	int nEqIndex = GetPropertyOptionByName(m_pEqProp, strEqName);
	m_graphCtrl.SetEquation(static_cast<size_t>(nEqIndex));
	
	for (size_t i = 0; i < params.size(); ++i)
	{
		m_graphCtrl.SetParameter(static_cast<int>(i), params[i].value);
	}
	m_graphCtrl.Invalidate();
}


bool CDevelopmentEquationDlg::SaveParametersToJson(const CString& strFilePath, bool bSilent)
{
	SaveCurrentGridToCache();

	json j;
	j["activeEquation"] = stringToUtf8(m_strCurrentEquation);
	j["splitterWidth"] = m_nPropGridWidth;
	j["axisExtent"] = {
		{ "xMin", m_graphCtrl.GetXMin() },
		{ "xMax", m_graphCtrl.GetXMax() },
		{ "yMin", m_graphCtrl.GetYMin() },
		{ "yMax", m_graphCtrl.GetYMax() }
	};

	j["equations"] = json::object();
	for (const auto& [eqName, paramList] : m_allEquationConfigs)
	{
		json arr = json::array();
		for (const auto& p : paramList)
		{
			arr.push_back({
				{ "name",  stringToUtf8(p.name) },
				{ "value", p.value },
				{ "min",   p.minV },
				{ "max",   p.maxV },
				{ "steps", p.steps }
				});
		}
		j["equations"][stringToUtf8(eqName)] = std::move(arr);
	}

	std::ofstream outFile(strFilePath.GetString());
	if (!outFile.is_open())
	{
		if (!bSilent)
			AfxMessageBox(_T("Failed to open JSON file for writing."), MB_ICONERROR);
		return false;
	}

	outFile << j.dump(4) << std::endl;
	return true;
}

bool CDevelopmentEquationDlg::LoadParametersFromJson(const CString& strFilePath, bool bSilent)
{
	std::ifstream inFile(strFilePath.GetString());
	if (!inFile.is_open())
	{
		if (!bSilent)
			AfxMessageBox(_T("Failed to open JSON file for reading."), MB_ICONERROR);
		return false;
	}

	json j;
	try
	{
		inFile >> j;
	}
	catch (const json::parse_error& e)
	{
		if (!bSilent)
		{
			CString strErr;
			strErr.Format(_T("Invalid JSON file:\n%s"), Utf8ToCString(e.what()).GetString());
			AfxMessageBox(strErr, MB_ICONERROR);
		}
		return false;
	}

	

	if (j.contains("equations") && j["equations"].is_object())
	{
		for (const auto& [eqKey, paramArr] : j["equations"].items())
		{
			if (!paramArr.is_array()) continue;

			CString strEqName = Utf8ToCString(eqKey);
			std::vector<ParamConfig> loadedList;

			for (const auto& item : paramArr)
			{
				if (!item.is_object()) continue;
				ParamConfig pc;
				pc.name = Utf8ToStdString(item.value("name", "Param"));
				pc.value = item.value("value", 0.0);
				pc.minV = item.value("min", 0.0);
				pc.maxV = item.value("max", 1.0);
				pc.steps = item.value("steps", 100);
				loadedList.push_back(std::move(pc));
			}

			if (!loadedList.empty())
			{
				m_allEquationConfigs[LPCTSTRToStdString(strEqName)] = std::move(loadedList);
			}
		}
	}

	CString strActiveEq = Utf8ToCString(j.value("activeEquation", "Regniere_2012"));
	if (m_pEqProp != nullptr)
	{
		m_pEqProp->SetValue(COleVariant(strActiveEq));
	}
	ApplyEquationToGrid(strActiveEq);

	if (j.contains("axisExtent") && j["axisExtent"].is_object())
	{
		const auto& ext = j["axisExtent"];
		m_graphCtrl.SetAxisExtent(
			ext.value("xMin", -6.28),
			ext.value("xMax", 6.28),
			ext.value("yMin", -2.0),
			ext.value("yMax", 2.0)
		);
	}

	if (j.contains("splitterWidth") && j["splitterWidth"].is_number_integer())
	{
		m_nPropGridWidth = j["splitterWidth"].get<int>();
		CRect rectClient;
		GetClientRect(&rectClient);
		UpdateLayout(rectClient.Width(), rectClient.Height()); // Only lays out controls—never calls OnInitDialog()
	}

	return true;
}



void CDevelopmentEquationDlg::SaveCurrentGridToCache()
{
	if (m_pParamSubGroup == nullptr || m_strCurrentEquation.empty())
		return;

	std::vector<ParamConfig> currentParams;
	int nCount = m_pParamSubGroup->GetSubItemsCount();

	for (int i = 0; i < nCount; ++i)
	{
		CSliderProp* pSlider = dynamic_cast<CSliderProp*>(m_pParamSubGroup->GetSubItem(i));
		if (pSlider != nullptr)
		{
			currentParams.push_back({
				LPCTSTRToStdString(pSlider->GetName()),
				pSlider->GetDoubleValue(),
				pSlider->GetMin(),
				pSlider->GetMax(),
				pSlider->GetSteps()
				});
		}
	}

	m_allEquationConfigs[m_strCurrentEquation] = std::move(currentParams);
}




CString CDevelopmentEquationDlg::GetDefaultConfigPath() const
{
	TCHAR szExePath[MAX_PATH] = { 0 };
	::GetModuleFileName(nullptr, szExePath, MAX_PATH);

	std::filesystem::path exeDir = std::filesystem::path(szExePath).parent_path();
	std::filesystem::path cfgPath = exeDir / L"config.json";

	return CString(cfgPath.c_str());
}
