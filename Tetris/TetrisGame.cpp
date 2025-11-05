#include "pch.h"
#include "TetrisGame.h"

/*
TetrisGame — чистая игровая логика Тетриса: состояние поля, текущая и следующая
фигуры, счёт, уровень и количество линий. Не зависит от UI. Метод Update()
обновляет игру по таймеру, скорость падения определяется уровнем, фигуры
генерируются псевдослучайно. Взаимодействие с отрисовкой и вводом выполняется
через контроллер.
*/

const int TetrisGame::BASE_POINTS[] = { 0, 100, 300, 500, 800 };

TetrisGame::TetrisGame()
{
	m_gameOver = false;
	m_gamePaused = false;
	m_gameStarted = false;

	m_score = 0;
	m_level = 1;
	m_linesCleared = 0;
	m_piecesPlaced = 0;

	m_lastDropTime = 0;
	m_dropDelay = GetDropDelay();

	ClearField();

	InitRandomGenerator();
}

TetrisGame::~TetrisGame()
{
}

void TetrisGame::StartNewGame()
{
	ClearField();
	m_score = 0;
	m_level = 1;
	m_linesCleared = 0;
	m_piecesPlaced = 0;
	m_gameOver = false;
	m_gamePaused = false;
	m_gameStarted = true;

    GenerateNewPiece();
    GenerateNewPiece();
}

void TetrisGame::PauseGame()
{
	if (m_gameStarted && !m_gameOver)
	{
		m_gamePaused = true;
	}
}

void TetrisGame::ResumeGame()
{
	if (m_gameStarted && !m_gameOver)
	{
		m_gamePaused = false;
        m_lastDropTime = GetTickCount();
	}
}

void TetrisGame::EndGame()
{
	m_gameOver = true;
	m_gameStarted = false;
}

void TetrisGame::Update()
{
	if (!m_gameStarted || m_gameOver || m_gamePaused)
		return;

	DWORD currentTime = GetTickCount();
	if (currentTime - m_lastDropTime >= (DWORD)m_dropDelay)
	{
		if (!MovePiece(0, 1))
		{
			PlacePiece(m_currentPiece);

			int clearedLines = ClearFullLines();
			if (clearedLines > 0)
			{
				UpdateScore(clearedLines);
				UpdateLevel();
			}

			GenerateNewPiece();

			if (!CanPlacePiece(m_currentPiece))
			{
				EndGame(); 
			}
		}

		m_lastDropTime = currentTime;
	}
}

bool TetrisGame::MovePiece(int dx, int dy)
{
	if (!m_gameStarted || m_gameOver || m_gamePaused)
		return false;

	if (CanPlacePiece(m_currentPiece, dx, dy))
	{
		m_currentPiece.x += dx;
		m_currentPiece.y += dy;
		return true;
	}

	return false;
}

bool TetrisGame::RotatePiece()
{
	if (!m_gameStarted || m_gameOver || m_gamePaused)
		return false;

	int newRotation = (m_currentPiece.rotation + 1) % 4;

	if (CanPlacePiece(m_currentPiece, 0, 0, newRotation))
	{
		m_currentPiece.rotation = newRotation;
		return true;
	}

	return false;
}

void TetrisGame::DropPiece()
{
	if (!m_gameStarted || m_gameOver || m_gamePaused)
		return;

	while (MovePiece(0, 1))
	{
        m_score += 1;
	}
}

const int(*TetrisGame::GetField())[FIELD_WIDTH]
{
	return m_field;
}

const Tetromino& TetrisGame::GetCurrentPiece() const
{
	return m_currentPiece;
}

const Tetromino& TetrisGame::GetNextPiece() const
{
	return m_nextPiece;
}

int TetrisGame::GetScore() const
{
	return m_score;
}

int TetrisGame::GetLevel() const
{
	return m_level;
}

int TetrisGame::GetLinesCleared() const
{
	return m_linesCleared;
}

bool TetrisGame::IsGameOver() const
{
	return m_gameOver;
}

bool TetrisGame::IsGamePaused() const
{
	return m_gamePaused;
}


void TetrisGame::GenerateNewPiece()
{
	m_currentPiece = m_nextPiece;
	m_currentPiece.x = FIELD_WIDTH / 2 - 2;
	m_currentPiece.y = 0;

	m_nextPiece.type = GetRandomTetrominoType();
	m_nextPiece.rotation = 0;
	m_nextPiece.color = GetTetrominoColor(m_nextPiece.type);
	m_nextPiece.x = FIELD_WIDTH / 2 - 1;
	m_nextPiece.y = 0;
}

bool TetrisGame::CanPlacePiece(const Tetromino& piece, int dx, int dy, int newRotation)
{
	int newX = piece.x + dx;
	int newY = piece.y + dy;
	int rotation = (newRotation == -1) ? piece.rotation : newRotation;

	const int(*offsets)[4][2] = nullptr;

	switch (piece.type)
	{
	case TETROMINO_I: offsets = &I_OFFSETS[rotation]; break;
	case TETROMINO_O: offsets = &O_OFFSETS[rotation]; break;
	case TETROMINO_T: offsets = &T_OFFSETS[rotation]; break;
	case TETROMINO_S: offsets = &S_OFFSETS[rotation]; break;
	case TETROMINO_Z: offsets = &Z_OFFSETS[rotation]; break;
	case TETROMINO_J: offsets = &J_OFFSETS[rotation]; break;
	case TETROMINO_L: offsets = &L_OFFSETS[rotation]; break;
	default:
		return false; 
	}

	for (int i = 0; i < 4; i++)
	{
		int blockX = newX + (*offsets)[i][1]; 
		int blockY = newY + (*offsets)[i][0]; 

		if (blockX < 0 || blockX >= FIELD_WIDTH || blockY < 0 || blockY >= FIELD_HEIGHT)
		{
			return false;
		}
		if (m_field[blockY][blockX] != 0)
		{
			return false;
		}
	}

	return true;
}

void TetrisGame::PlacePiece(const Tetromino& piece)
{
	const int(*offsets)[4][2] = nullptr;
	int rotation = piece.rotation % 4;
	switch (piece.type)
	{
	case TETROMINO_I: offsets = &I_OFFSETS[rotation]; break;
	case TETROMINO_O: offsets = &O_OFFSETS[rotation]; break;
	case TETROMINO_T: offsets = &T_OFFSETS[rotation]; break;
	case TETROMINO_S: offsets = &S_OFFSETS[rotation]; break;
	case TETROMINO_Z: offsets = &Z_OFFSETS[rotation]; break;
	case TETROMINO_J: offsets = &J_OFFSETS[rotation]; break;
	case TETROMINO_L: offsets = &L_OFFSETS[rotation]; break;
	default: return; 
	}

	for (int i = 0; i < 4; ++i)
	{
		int blockX = piece.x + (*offsets)[i][1]; 
		int blockY = piece.y + (*offsets)[i][0]; 
		if (blockX >= 0 && blockX < FIELD_WIDTH && blockY >= 0 && blockY < FIELD_HEIGHT)
		{
			m_field[blockY][blockX] = (int)piece.type;
		}
	}

	m_piecesPlaced++;
}


void TetrisGame::ClearField()
{
	memset(m_field, 0, sizeof(m_field));
}

int TetrisGame::ClearFullLines()
{
	int clearedCount = 0;

	for (int row = FIELD_HEIGHT - 1; row >= 0; row--)
	{
		if (IsLineFull(row))
		{
			DropLinesAbove(row);
			clearedCount++;
			row++; 
		}
	}

	m_linesCleared += clearedCount;
	return clearedCount;
}

bool TetrisGame::IsLineFull(int line)
{
	for (int col = 0; col < FIELD_WIDTH; col++)
	{
		if (m_field[line][col] == 0)
			return false;
	}
	return true;
}

void TetrisGame::DropLinesAbove(int line)
{
	for (int row = line; row > 0; row--)
	{
		for (int col = 0; col < FIELD_WIDTH; col++)
		{
			m_field[row][col] = m_field[row - 1][col];
		}
	}

	for (int col = 0; col < FIELD_WIDTH; col++)
	{
		m_field[0][col] = 0;
	}
}

void TetrisGame::UpdateScore(int linesCleared)
{
	if (linesCleared > 0 && linesCleared <= 4)
	{
		m_score += BASE_POINTS[linesCleared] * m_level;
	}
}

void TetrisGame::UpdateLevel()
{
	int newLevel = (m_linesCleared / LVL_UP_LINES) + 1;
	if (newLevel != m_level)
	{
		m_level = newLevel;
		m_dropDelay = GetDropDelay();
	}
}

int TetrisGame::GetDropDelay() const
{
    int baseDelay = BASE_DELAY;
	return max(50, baseDelay - (m_level - 1) * 50); 
}

COLORREF TetrisGame::GetTetrominoColor(TetrominoType type)
{
	switch (type)
	{
    case TETROMINO_I: return RGB(0, 255, 255);
    case TETROMINO_O: return RGB(255, 255, 0);
    case TETROMINO_T: return RGB(255, 0, 255);
    case TETROMINO_S: return RGB(0, 255, 0);
    case TETROMINO_Z: return RGB(255, 0, 0);
    case TETROMINO_J: return RGB(0, 0, 255);
    case TETROMINO_L: return RGB(255, 165, 0);
    default: return RGB(128, 128, 128);
	}
}

void TetrisGame::InitRandomGenerator()
{
	srand((unsigned int)time(nullptr));
}

TetrominoType TetrisGame::GetRandomTetrominoType()
{
    int randomValue = rand() % 7 + 1;
	return (TetrominoType)randomValue;
}
