#include "pch.h"
#include "TetrisController.h"

/*
TetrisController — слой между логикой (TetrisGame) и представлением (DrawFild).
Принимает ввод, управляет таймерами, вызывает Update() у игры и инициирует
перерисовку. Через коллбеки уведомляет UI о счёте, паузе и завершении игры.
*/


TetrisController::TetrisController()
{
	m_pGame = nullptr;
	m_pRenderer = nullptr;
	m_pParentWindow = nullptr;

	m_first_game = true;
	m_initialized = false;
	m_timerRunning = false;

	m_showNextPiece = true;
	m_showGhost = false;
	m_customSpeed = 0; // Автоматическая скорость

	m_gameStartTime = 0;
	m_pausedTime = 0;
	m_lastPauseStart = 0;

	m_scoreCallback = nullptr;
	m_stateCallback = nullptr;
	m_linesCallback = nullptr;

	memset(m_keyStates, 0, sizeof(m_keyStates));
	memset(m_lastKeyTime, 0, sizeof(m_lastKeyTime));
	m_keyRepeatDelay = 70; // 150 мс между повторами

	m_lastScore = 0;
	m_lastLevel = 0;
	m_lastLines = 0;
	m_wasGameOver = false;
	m_wasPaused = false;
}

TetrisController::~TetrisController()
{
	Shutdown();
}

void TetrisController::SetGameLogic(TetrisGame* pGame)
{
	m_pGame = pGame;
}

void TetrisController::SetRenderer(DrawFild* pRenderer)
{
	m_pRenderer = pRenderer;
	if (m_pRenderer && m_pGame)
	{
		m_pRenderer->SetGame(m_pGame);
	}
}

void TetrisController::SetParentWindow(CWnd* pParent)
{
	m_pParentWindow = pParent;
}

bool TetrisController::Initialize()
{
	if (!m_pGame || !m_pRenderer || !m_pParentWindow)
	{
		return false; // Не все компоненты привязаны
	}

	// Инициализация завершена
	m_initialized = true;
	return true;
}

void TetrisController::Shutdown()
{
	StopGameTimer();
	m_initialized = false;
}

void TetrisController::StartNewGame()
{
	if (!m_initialized || !m_pGame)
		return;

	m_pGame->StartNewGame();
	m_gameStartTime = GetTickCount();
	m_pausedTime = 0;

	StartGameTimer();
	ForceRedraw();

	if (m_stateCallback)
	{
		m_stateCallback(false, false); // Игра не окончена, не на паузе
	}
}

void TetrisController::PauseGame()
{
	if (!m_initialized || !m_pGame)
		return;

	if (!m_pGame->IsGameOver() && !m_pGame->IsGamePaused())
	{
		m_pGame->PauseGame();
		m_lastPauseStart = GetTickCount();
		StopGameTimer();

		if (m_stateCallback)
		{
			m_stateCallback(false, true); // Игра на паузе
		}
	}
}

void TetrisController::ResumeGame()
{
	if (!m_initialized || !m_pGame)
		return;

	if (m_pGame->IsGamePaused())
	{
		m_pGame->ResumeGame();

		if (m_lastPauseStart > 0)
		{
			m_pausedTime += GetTickCount() - m_lastPauseStart;
			m_lastPauseStart = 0;
		}

		StartGameTimer();
		ForceRedraw();

		if (m_stateCallback)
		{
			m_stateCallback(false, false); // Игра возобновлена
		}
	}
}

void TetrisController::EndGame()
{
	if (!m_initialized || !m_pGame)
		return;

	m_pGame->EndGame();
	StopGameTimer();

	if (m_stateCallback)
	{
		m_stateCallback(true, false); // Игра окончена
	}
}

void TetrisController::RestartGame()
{
	EndGame();
	StartNewGame();
}

bool TetrisController::IsGameRunning() const
{
	bool tmp = m_initialized && m_pGame && !m_pGame->IsGameOver();
	return tmp;
}

bool TetrisController::IsGamePaused() const
{
	bool tmp = m_initialized && m_pGame && m_pGame->IsGamePaused();
	return tmp;
}

bool TetrisController::IsGameOver() const
{
	bool  tmp = m_initialized && m_pGame && m_pGame->IsGameOver();
	return tmp;
}

void TetrisController::OnKeyDown(UINT nChar)
{
	if (!m_initialized || !m_pGame)
		return;

	m_keyStates[nChar] = true;
	m_lastKeyTime[nChar] = GetTickCount();

	// Немедленная обработка некоторых клавиш
	switch (nChar)
	{
	case VK_RETURN:
		if (!IsGameRunning() || IsGameOver() || m_first_game)
		{
			if (m_first_game) m_first_game = false;
			StartNewGame();
		}
		break;
	case KEY_PAUSE:
		if (IsGamePaused())
			ResumeGame();
		else
			PauseGame();
		break;

	case KEY_ESC:
		EndGame();
		break;

	case KEY_SPACE:
		if (IsGameRunning() && !IsGamePaused())
		{
			m_pGame->DropPiece();
			ForceRedraw();
		}
		break;

	case KEY_UP:
		if (IsGameRunning() && !IsGamePaused())
		{
			if (m_pGame->RotatePiece())
			{
				ForceRedraw();
			}
		}
		break;

	case KEY_LEFT:
		if (IsGameRunning() && !IsGamePaused())
		{
			if (m_pGame->MovePiece(-1, 0))
			{
				ForceRedraw();
			}
		}
		break;

	case KEY_RIGHT:
		if (IsGameRunning() && !IsGamePaused())
		{
			if (m_pGame->MovePiece(1, 0))
			{
				ForceRedraw();
			}
		}
		break;

	case KEY_DOWN:
		if (IsGameRunning() && !IsGamePaused())
		{
			if (m_pGame->MovePiece(0, 1))
			{
				ForceRedraw();
			}
		}
		break;

	}
}

void TetrisController::OnKeyUp(UINT nChar)
{
	m_keyStates[nChar] = false;
}

void TetrisController::Update()
{
	if (!m_initialized || !m_pGame)
		return;

	ProcessInput();        // Обработка накопленного ввода
	UpdateGameState();     // Обновление состояния игры
	CheckGameEvents();     // Проверка игровых событий
	Render();
}

void TetrisController::Render()
{
	if (m_pRenderer)
	{
		m_pRenderer->Invalidate(FALSE);
		m_pRenderer->UpdateWindow();
	}
}



void TetrisController::ForceRedraw()
{
	if (m_pRenderer)
	{
		m_pRenderer->Invalidate(FALSE);
		m_pRenderer->UpdateWindow();
	}
}

void TetrisController::StartGameTimer()
{
	if (m_pParentWindow && !m_timerRunning)
	{
		int interval = CalculateTimerInterval();
		m_pParentWindow->SetTimer(GAME_TIMER_ID, interval, nullptr);
		m_timerRunning = true;
	}
}

void TetrisController::StopGameTimer()
{
	if (m_pParentWindow && m_timerRunning)
	{
		m_pParentWindow->KillTimer(GAME_TIMER_ID);
		m_timerRunning = false;
	}
}

void TetrisController::OnTimer(UINT_PTR nIDEvent)
{
	switch (nIDEvent)
	{
	case GAME_TIMER_ID:
		Update();
		break;

	default:
		break;
	}
}

void TetrisController::SetGameSpeed(int level) { m_customSpeed = level; }
void TetrisController::SetShowNextPiece(bool show) { m_showNextPiece = show; }
void TetrisController::SetShowGhost(bool show) { m_showGhost = show; }

int TetrisController::GetGameSpeed() const { return m_customSpeed; }
bool TetrisController::IsNextPieceVisible() const { return m_showNextPiece; }
bool TetrisController::IsGhostVisible() const { return m_showGhost; }

int TetrisController::GetCurrentScore() const
{
	return m_pGame ? m_pGame->GetScore() : 0;
}

int TetrisController::GetCurrentLevel() const
{
	return m_pGame ? m_pGame->GetLevel() : 1;
}

int TetrisController::GetLinesCleared() const
{
	return m_pGame ? m_pGame->GetLinesCleared() : 0;
}

int TetrisController::GetTotalPieces() const
{
	// TODO: Добавить подсчет общего количества фигур в TetrisGame
	return 0; // Заглушка
}

DWORD TetrisController::GetGameTime() const
{
	if (m_gameStartTime == 0)
		return 0;

	DWORD currentTime = GetTickCount();
	DWORD totalTime = currentTime - m_gameStartTime - m_pausedTime;

	// Если игра на паузе, вычесть текущее время паузы
	if (m_lastPauseStart > 0)
	{
		totalTime -= (currentTime - m_lastPauseStart);
	}

	return totalTime;
}

CString TetrisController::GetFormattedGameTime() const
{
	// TODO: Отформатировать время в виде MM:SS
	DWORD totalMs = GetGameTime();
	int totalSeconds = totalMs / 1000;
	int minutes = totalSeconds / 60;
	int seconds = totalSeconds % 60;

	CString result;
	result.Format(_T("%02d:%02d"), minutes, seconds);
	return result;
}

void TetrisController::SetScoreChangedCallback(ScoreChangedCallback callback)
{
	m_scoreCallback = callback;
}

void TetrisController::SetGameStateChangedCallback(GameStateChangedCallback callback)
{
	m_stateCallback = callback;
}

void TetrisController::SetLinesClearedCallback(LinesClearedCallback callback)
{
	m_linesCallback = callback;
}

void TetrisController::ProcessInput()
{
	if (!IsGameRunning() || IsGamePaused())
		return;

	DWORD currentTime = GetTickCount();

}

void TetrisController::UpdateGameState()
{
	if (m_pGame)
	{
		m_pGame->Update();
	}
}

void TetrisController::CheckGameEvents()
{
	if (!m_pGame)
		return;

	int currentScore = m_pGame->GetScore();
	int currentLevel = m_pGame->GetLevel();
	int currentLines = m_pGame->GetLinesCleared();

	if (currentScore != m_lastScore || currentLevel != m_lastLevel || currentLines != m_lastLines)
	{
		if (m_scoreCallback)
		{
			m_scoreCallback(currentScore, currentLevel, currentLines);
		}

		m_lastScore = currentScore;
		m_lastLevel = currentLevel;
		m_lastLines = currentLines;
	}

	bool gameOver = m_pGame->IsGameOver();
	bool paused = m_pGame->IsGamePaused();

	if (gameOver != m_wasGameOver || paused != m_wasPaused)
	{
		if (m_stateCallback)
		{
			m_stateCallback(gameOver, paused);
		}

		if (gameOver && !m_wasGameOver)
		{
			HandleGameOver();
		}

		m_wasGameOver = gameOver;
		m_wasPaused = paused;
	}
}

void TetrisController::HandleGameOver()
{
	StopGameTimer();
}

void TetrisController::HandleLinesCleared(int count)
{
	if (count > 0)
	{

		if (m_linesCallback)
		{
			m_linesCallback(count);
		}
	}
}

void TetrisController::SetTimerInterval(int milliseconds)
{
	if (m_timerRunning)
	{
		StopGameTimer();
		m_pParentWindow->SetTimer(GAME_TIMER_ID, milliseconds, nullptr);
		m_timerRunning = true;
	}
}

int TetrisController::CalculateTimerInterval() const
{
	if (m_customSpeed > 0)
		return m_customSpeed;

	if (m_pGame)
		return m_pGame->GetDropDelay();

	return DEFAULT_TIMER_INTERVAL;
}
