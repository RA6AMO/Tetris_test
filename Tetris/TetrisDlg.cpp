#include "pch.h"
#include "TetrisDlg.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif



class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

	// Данные диалогового окна
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // поддержка DDX/DDV

	// Реализация
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// Диалоговое окно CTetrisDlg


CTetrisDlg* CTetrisDlg::s_instance = nullptr;
const UINT CTetrisDlg::WM_APP_SCORE_CHANGED = WM_APP + 1;

CTetrisDlg::CTetrisDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_TETRIS_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);


	m_pGameField = nullptr;
	m_pGame = nullptr;
	m_pController = nullptr;
	m_pDatabase = nullptr;
	m_pResultsTable = nullptr;
    m_showingResults = false;
}

CTetrisDlg::~CTetrisDlg()
{
	CleanupGame();
}

void CTetrisDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CTetrisDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_WM_HELPINFO()
	ON_WM_KEYDOWN()
	ON_WM_KEYUP()
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_RESULTSANDGAME, &CTetrisDlg::OnBnClickedResultsandgame)
	ON_MESSAGE(WM_APP_SCORE_CHANGED, &CTetrisDlg::OnScoreMsg)
END_MESSAGE_MAP()


// Обработчики сообщений CTetrisDlg

BOOL CTetrisDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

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

	// Задает значок для этого диалогового окна.  Среда делает это автоматически,
	//  если главное окно приложения не является диалоговым
	SetIcon(m_hIcon, TRUE);			// Крупный значок
	SetIcon(m_hIcon, FALSE);		// Мелкий значок

	s_instance = this;

	ModifyStyle(WS_THICKFRAME, 0, SWP_FRAMECHANGED);

	
	CreateGameComponents();
	InitializeGame();
	UpdateGameInfo();

	if (CWnd* pListWnd = GetDlgItem(IDC_LIST_TABLE))
	{
		pListWnd->ShowWindow(SW_HIDE);
	}

	// Создать и инициализировать менеджеры
	if (!m_pDatabase)
	{
		m_pDatabase = new DatabaseManager();
		m_pDatabase->Initialize();
	}
	if (!m_pResultsTable)
	{
		m_pResultsTable = new ResultsTableManager();
		CListCtrl* pList = static_cast<CListCtrl*>(GetDlgItem(IDC_LIST_TABLE));
		if (pList)
		{
			m_pResultsTable->Initialize(pList);
		}
	}

   
    SetDlgItemText(IDC_RESULTSANDGAME, L"Results");

	SetTimer(TIME_UPDATE_TIMER_ID, 1000, nullptr);
	EndCurrentGame();
    return TRUE;  
}

void CTetrisDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

    
}

void CTetrisDlg::OnDestroy()
{
	s_instance = nullptr;

	KillTimer(TIME_UPDATE_TIMER_ID);

	CleanupGame();

	if (m_pResultsTable)
	{
		delete m_pResultsTable;
		m_pResultsTable = nullptr;
	}
	if (m_pDatabase)
	{
		m_pDatabase->Close();
		delete m_pDatabase;
		m_pDatabase = nullptr;
	}
	CDialogEx::OnDestroy();
}

void CTetrisDlg::CreateGameComponents()
{
	if (m_pGameField != nullptr || m_pGame != nullptr || m_pController != nullptr)
		return;

	try
	{
		m_pGame = new TetrisGame();

		m_pGameField = new DrawFild();

		CRect rect;
		GetClientRect(&rect);

		int marginTopBot = 30;
		int marginLeftRight = 100;

		if (!m_pGameField->Create(nullptr, nullptr,
			WS_CHILD | WS_VISIBLE | WS_BORDER,
			CRect(10, 0, rect.Width() - marginLeftRight, rect.Height() - marginTopBot),
			this, 1000))
		{
			throw CString(_T("Не удалось создать игровое поле"));
		}

		m_pController = new TetrisController();

		m_pController->SetGameLogic(m_pGame);
		m_pController->SetRenderer(m_pGameField);
		m_pController->SetParentWindow(this);

		m_pController->SetScoreChangedCallback(OnScoreChanged);
		m_pController->SetGameStateChangedCallback(OnGameStateChanged);
		m_pController->SetLinesClearedCallback(OnLinesCleared);
	}
	catch (const CString& error)
	{
		AfxMessageBox(error);
		CleanupGame();
	}
	catch (...)
	{
		AfxMessageBox(_T("Ошибка при создании игровых компонентов"));
		CleanupGame();
	}
}

void CTetrisDlg::InitializeGame()
{
	if (m_pController != nullptr)
	{
		if (!m_pController->Initialize())
		{
			AfxMessageBox(_T("Ошибка инициализации контроллера игры"));
		}
	}
}

void CTetrisDlg::CleanupGame()
{
	if (m_pController != nullptr)
	{
		m_pController->Shutdown();
		delete m_pController;
		m_pController = nullptr;
	}

	if (m_pGameField != nullptr)
	{
		if (IsWindow(m_pGameField->GetSafeHwnd()))
			m_pGameField->DestroyWindow();
		delete m_pGameField;
		m_pGameField = nullptr;
	}

	if (m_pGame != nullptr)
	{
		delete m_pGame;
		m_pGame = nullptr;
	}

	if (m_pResultsTable)
	{
		delete m_pResultsTable;
		m_pResultsTable = nullptr;
	}
	if (m_pDatabase)
	{
		m_pDatabase->Close();
		delete m_pDatabase;
		m_pDatabase = nullptr;
	}
}

void CTetrisDlg::OnSysCommand(UINT nID, LPARAM lParam)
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

void CTetrisDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this);

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

HCURSOR CTetrisDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

BOOL CTetrisDlg::OnHelpInfo(HELPINFO* pHelpInfo)
{
	return TRUE;
}



 
void CTetrisDlg::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	if (m_pController != nullptr)
	{
		m_pController->OnKeyDown(nChar);
	}
	CDialogEx::OnKeyDown(nChar, nRepCnt, nFlags);
}

 
void CTetrisDlg::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	if (m_pController != nullptr)
	{
		m_pController->OnKeyUp(nChar);
	}
	CDialogEx::OnKeyUp(nChar, nRepCnt, nFlags);
}

 
void CTetrisDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == TIME_UPDATE_TIMER_ID)
	{
		UpdateGameTimeDisplay();
	}
	else if (m_pController != nullptr)
	{
		m_pController->OnTimer(nIDEvent);
	}
	CDialogEx::OnTimer(nIDEvent);
}

 
BOOL CTetrisDlg::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_KEYDOWN || pMsg->message == WM_KEYUP)
	{
		if (m_pController != nullptr)
		{
			if (pMsg->message == WM_KEYDOWN)
				m_pController->OnKeyDown((UINT)pMsg->wParam);
			else
				m_pController->OnKeyUp((UINT)pMsg->wParam);
		}
        return TRUE;
	}

	return CDialogEx::PreTranslateMessage(pMsg);
}

 
void CTetrisDlg::OnScoreChanged(int newScore, int level, int lines)
{
	if (s_instance && ::IsWindow(s_instance->m_hWnd))
	{
		s_instance->PostMessage(WM_APP_SCORE_CHANGED, (WPARAM)newScore, MAKELPARAM(level, lines));
	}
}

 
void CTetrisDlg::OnGameStateChanged(bool gameOver, bool paused)
{
	if (s_instance && ::IsWindow(s_instance->m_hWnd))
	{
		if (gameOver && s_instance->m_pController)
		{
			int score = s_instance->m_pController->GetCurrentScore();
			int level = s_instance->m_pController->GetCurrentLevel();
			int lines = s_instance->m_pController->GetLinesCleared();
			DWORD timeMs = s_instance->m_pController->GetGameTime();
			if (s_instance->m_pDatabase)
			{
				s_instance->m_pDatabase->SaveResult(score, level, lines, timeMs);
			}
		}
	}
}

 
void CTetrisDlg::OnLinesCleared(int linesCount)
{
}

 
void CTetrisDlg::StartNewGame()
{
	if (m_pController != nullptr)
	{
		m_pController->StartNewGame();
		m_game_started = true;
		UpdateButtons();
	}
}

 
void CTetrisDlg::PauseResumeGame()
{
	if (m_pController != nullptr)
	{
		if (m_pController->IsGamePaused())
		{
			m_pController->ResumeGame();
		}
		else if (m_pController->IsGameRunning())
		{
			m_pController->PauseGame();
		}
		UpdateButtons();
	}
}

 
void CTetrisDlg::EndCurrentGame()
{
	if (m_pController != nullptr)
	{
		m_pController->EndGame();
		m_game_started = false;
		UpdateButtons();
	}
}

 
void CTetrisDlg::UpdateGameInfo()
{
	if (m_pController != nullptr)
	{
		int score = m_pController->GetCurrentScore();
		int level = m_pController->GetCurrentLevel();
		int lines = m_pController->GetLinesCleared();
		CString gameTime = m_pController->GetFormattedGameTime();

		SetDlgItemInt(IDC_SCORE_LABLE, score, FALSE);
		SetDlgItemText(IDC_TIME_SKORE, gameTime);
	}
}

void CTetrisDlg::UpdateGameTimeDisplay()
{
	if (m_pController != nullptr)
	{
		if (m_pController->IsGameRunning() && !m_pController->IsGamePaused())
		{
			CString gameTime = m_pController->GetFormattedGameTime();
			SetDlgItemText(IDC_TIME_SKORE, gameTime);
		}
	}
}

 
void CTetrisDlg::UpdateButtons()
{
	if (m_pController != nullptr)
	{
		bool gameRunning = m_pController->IsGameRunning();
		bool gamePaused = m_pController->IsGamePaused();
		bool gameOver = m_pController->IsGameOver();
	}
}

 
void CTetrisDlg::OnBnClickedResultsandgame()
{
    
  //if (m_pController == nullptr) return;

    if (m_pController->IsGameRunning())
    {
        
        return;
    }

    if (m_showingResults)
    {
        
        if (m_pResultsTable)
        {
            m_pResultsTable->SetVisible(false);
        }
        if (m_pGameField && ::IsWindow(m_pGameField->GetSafeHwnd()))
        {
            m_pGameField->ShowWindow(SW_SHOW);
        }
        
        if (CWnd* pWnd = GetDlgItem(IDC_STATIC))
            pWnd->ShowWindow(SW_SHOW);
        if (CWnd* pWnd = GetDlgItem(IDC_SCORE_LABLE))
            pWnd->ShowWindow(SW_SHOW);
        if (CWnd* pWnd = GetDlgItem(IDC_TIME_SKORE))
            pWnd->ShowWindow(SW_SHOW);
        if (CWnd* pWnd = GetDlgItem(IDC_STATIC2))
            pWnd->ShowWindow(SW_SHOW);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_ENT))
			pWnd->ShowWindow(SW_SHOW);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_ST))
			pWnd->ShowWindow(SW_SHOW);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_UP))
			pWnd->ShowWindow(SW_SHOW);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_PAUZ))
			pWnd->ShowWindow(SW_SHOW);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_ESC))
			pWnd->ShowWindow(SW_SHOW);
        SetDlgItemText(IDC_RESULTSANDGAME, L"Results");
        m_showingResults = false;
    }
    else
    {
        
        if (m_pGameField && ::IsWindow(m_pGameField->GetSafeHwnd()))
        {
            m_pGameField->ShowWindow(SW_HIDE);
        }
        if (m_pResultsTable)
        {
            m_pResultsTable->SetVisible(true);
            if (m_pDatabase)
            {
                m_pResultsTable->UpdateTable(m_pDatabase);
            }
        }
        
        if (CWnd* pWnd = GetDlgItem(IDC_STATIC))
            pWnd->ShowWindow(SW_HIDE);
        if (CWnd* pWnd = GetDlgItem(IDC_SCORE_LABLE))
            pWnd->ShowWindow(SW_HIDE);
        if (CWnd* pWnd = GetDlgItem(IDC_TIME_SKORE))
            pWnd->ShowWindow(SW_HIDE);
        if (CWnd* pWnd = GetDlgItem(IDC_STATIC2))
            pWnd->ShowWindow(SW_HIDE);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_ENT))
			pWnd->ShowWindow(SW_HIDE);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_ST))
			pWnd->ShowWindow(SW_HIDE);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_UP))
			pWnd->ShowWindow(SW_HIDE);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_PAUZ))
			pWnd->ShowWindow(SW_HIDE);
		if (CWnd* pWnd = GetDlgItem(IDC_STATIC_ESC))
			pWnd->ShowWindow(SW_HIDE);
        SetDlgItemText(IDC_RESULTSANDGAME, L"Game");
        m_showingResults = true;
    }
}

 
LRESULT CTetrisDlg::OnScoreMsg(WPARAM wParam, LPARAM lParam)
{
	int newScore = static_cast<int>(wParam);
	int level = LOWORD(lParam);
	int lines = HIWORD(lParam);

	UNREFERENCED_PARAMETER(level);
	UNREFERENCED_PARAMETER(lines);

	SetDlgItemInt(IDC_SCORE_LABLE, newScore, FALSE);
	return 0;
}
