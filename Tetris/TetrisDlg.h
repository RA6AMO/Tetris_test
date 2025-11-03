#pragma once

#include "framework.h"
#include "Tetris.h"
#include "TetrisDlg.h"
#include "afxdialogex.h"
#include "DrawFild.h"
#include "TetrisController.h"
#include "DatabaseManager.h"
#include "ResultsTableManager.h"


class DrawFild;
class TetrisGame;
class TetrisController;

class CTetrisDlg : public CDialogEx
{
public:
	CTetrisDlg(CWnd* pParent = nullptr);	
	virtual ~CTetrisDlg(); 

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_TETRIS_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	bool m_game_started{ false };
	bool m_main_page{ false };
	bool m_showingResults{ false }; 

protected:
	HICON m_hIcon;

	DrawFild* m_pGameField;          // Рендерер игрового поля
	TetrisGame* m_pGame;             // Игровая логика
	TetrisController* m_pController; // Контроллер игры
	DatabaseManager* m_pDatabase;    // Управление БД результатов
	ResultsTableManager* m_pResultsTable; // Управление таблицей результатов

	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnSize(UINT nType, int cx, int cy); 
	afx_msg void OnDestroy(); 
	afx_msg BOOL OnHelpInfo(HELPINFO* pHelpInfo);

	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnTimer(UINT_PTR nIDEvent);

	virtual BOOL PreTranslateMessage(MSG* pMsg);

	void CreateGameComponents();     
	void InitializeGame();          
	void CleanupGame();             

	static void OnScoreChanged(int newScore, int level, int lines);
	static void OnGameStateChanged(bool gameOver, bool paused);
	static void OnLinesCleared(int linesCount);

	void UpdateGameInfo();          
	void UpdateButtons();           
	void UpdateGameTimeDisplay();   

	static CTetrisDlg* s_instance;
	static const UINT WM_APP_SCORE_CHANGED;
	static const UINT_PTR TIME_UPDATE_TIMER_ID = 2; 
	afx_msg LRESULT OnScoreMsg(WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()

public:
	afx_msg void OnBnClickedResultsandgame();  
	void StartNewGame();            
	void PauseResumeGame();         
	void EndCurrentGame();          
};
