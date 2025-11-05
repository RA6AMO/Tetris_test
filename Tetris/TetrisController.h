#pragma once
#include "TetrisGame.h"
#include "DrawFild.h"
#include "pch.h"

class TetrisGame;
class DrawFild;

class TetrisController
{
public:
	TetrisController();
	virtual ~TetrisController();

public:
	void SetGameLogic(TetrisGame* pGame);      
	void SetRenderer(DrawFild* pRenderer);     
	void SetParentWindow(CWnd* pParent);       

	bool Initialize();                         
	void Shutdown();                           

public:
	void StartNewGame();                       
	void PauseGame();                         
	void ResumeGame();                        
	void EndGame();                           
	void RestartGame();                       

	bool IsGameRunning() const;                
	bool IsGamePaused() const;                 
	bool IsGameOver() const;                   

public:
	void OnKeyDown(UINT nChar);                
	void OnKeyUp(UINT nChar);                  

public:
	void Update();                            
	void Render();                            
	void ForceRedraw();                       

	void StartGameTimer();                    
	void StopGameTimer();                     
	void OnTimer(UINT_PTR nIDEvent);         

public:
	void SetGameSpeed(int level);             
	void SetShowNextPiece(bool show);         
	void SetShowGhost(bool show);             

	int GetGameSpeed() const;                 
	bool IsNextPieceVisible() const;          
	bool IsGhostVisible() const;              

public:
	int GetCurrentScore() const;              
	int GetCurrentLevel() const;              
	int GetLinesCleared() const;              
	int GetTotalPieces() const;               

	DWORD GetGameTime() const;                
	CString GetFormattedGameTime() const;     

public:
	typedef void (*ScoreChangedCallback)(int newScore, int level, int lines);
	typedef void (*GameStateChangedCallback)(bool gameOver, bool paused);
	typedef void (*LinesClearedCallback)(int linesCount);

	void SetScoreChangedCallback(ScoreChangedCallback callback);    
	void SetGameStateChangedCallback(GameStateChangedCallback callback);
	void SetLinesClearedCallback(LinesClearedCallback callback);    

private:
	void ProcessInput();                      
	void UpdateGameState();                   
	void CheckGameEvents();                   
	void HandleGameOver();                    
	void HandleLinesCleared(int count);       

	void SetTimerInterval(int milliseconds);  
	int CalculateTimerInterval() const;       

private:
	static const UINT_PTR GAME_TIMER_ID = 1;
	static const UINT_PTR INPUT_TIMER_ID = 2;

	static const int DEFAULT_TIMER_INTERVAL = 500; 
	static const int FAST_TIMER_INTERVAL = 50;     

	static const UINT KEY_LEFT = VK_LEFT;
	static const UINT KEY_RIGHT = VK_RIGHT;
	static const UINT KEY_DOWN = VK_DOWN;
	static const UINT KEY_UP = VK_UP;           
	static const UINT KEY_SPACE = VK_SPACE;     
	static const UINT KEY_PAUSE = VK_PAUSE;     
	static const UINT KEY_ESC = VK_ESCAPE;      

private:
	TetrisGame* m_pGame;                      
	DrawFild* m_pRenderer;                    
	CWnd* m_pParentWindow;                    


	bool m_first_game;
	bool m_initialized;                       
	bool m_timerRunning;                      

	bool m_showNextPiece;                     
	bool m_showGhost;                         
	int m_customSpeed;                        

	DWORD m_gameStartTime;                    
	DWORD m_pausedTime;                       
	DWORD m_lastPauseStart;                   

	ScoreChangedCallback m_scoreCallback;     
	GameStateChangedCallback m_stateCallback; 
	LinesClearedCallback m_linesCallback;     

	bool m_keyStates[256];                    
	DWORD m_lastKeyTime[256];                 
	DWORD m_keyRepeatDelay;                   

	// Кэшированные значения для оптимизации
	int m_lastScore;                           // Последний известный счет
	int m_lastLevel;                           // Последний известный уровень
	int m_lastLines;                           // Последнее количество линий
	bool m_wasGameOver;                        // Предыдущее состояние окончания игры
	bool m_wasPaused;                          // Предыдущее состояние паузы
};


