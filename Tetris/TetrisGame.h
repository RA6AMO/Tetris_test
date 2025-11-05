#pragma once
#include <cstdlib>
#include <ctime>
#include "pch.h"
// Типы тетромино
enum TetrominoType
{
	TETROMINO_NONE = 0,
	TETROMINO_I = 1,    // Линия
	TETROMINO_O = 2,    // Квадрат
	TETROMINO_T = 3,    // Т-образная
	TETROMINO_S = 4,    // S-образная
	TETROMINO_Z = 5,    // Z-образная
	TETROMINO_J = 6,    // J-образная
	TETROMINO_L = 7     // L-образная
};

static const int I_OFFSETS[4][4][2] = {
	{{0,0}, {1,0}, {2,0}, {3,0}},  
	{{0,0}, {0,1}, {0,2}, {0,3}},  
	{{0,0}, {1,0}, {2,0}, {3,0}},  
	{{0,0}, {0,1}, {0,2}, {0,3}}   
};

static const int O_OFFSETS[4][4][2] = {
	{{0,0}, {0,1}, {1,0}, {1,1}},  
	{{0,0}, {0,1}, {1,0}, {1,1}},
	{{0,0}, {0,1}, {1,0}, {1,1}},
	{{0,0}, {0,1}, {1,0}, {1,1}}
};

static const int T_OFFSETS[4][4][2] = {
	{{0,0}, {1,0}, {2,0}, {1,1}},  
	{{1,0}, {1,1}, {1,2}, {2,1}},  
	{{1,0}, {0,1}, {1,1}, {2,1}},  
	{{0,1}, {1,0}, {1,1}, {1,2}}   
};

static const int S_OFFSETS[4][4][2] = {
	{{0,1}, {0,2}, {1,0}, {1,1}},  
	{{0,0}, {1,0}, {1,1}, {2,1}},  
	{{0,1}, {0,2}, {1,0}, {1,1}},  
	{{0,0}, {1,0}, {1,1}, {2,1}}
};

static const int Z_OFFSETS[4][4][2] = {
	{{0,0}, {0,1}, {1,1}, {1,2}},
	{{0,1}, {1,0}, {1,1}, {2,0}},
	{{0,0}, {0,1}, {1,1}, {1,2}},
	{{0,1}, {1,0}, {1,1}, {2,0}}
  
};

static const int J_OFFSETS[4][4][2] = {
	{{0,0}, {0,1}, {0,2}, {1,2}},  
	{{0,0}, {0,1}, {1,0}, {2,0}},  
	{{0,0}, {1,0}, {1,1}, {1,2}},  
	{{0,0}, {1,0}, {2,0}, {2,-1}}  
};


static const int L_OFFSETS[4][4][2] = {
	{{0,0}, {0,1}, {0,2}, {1,0}},  
	{{0,0}, {0,1}, {1,1}, {2,1}},  
	{{0,2}, {1,0}, {1,1}, {1,2}},  
	{{0,0}, {1,0}, {2,0}, {2,1}}  
};

struct Tetromino
{
	TetrominoType type;
	int x, y;                
	int rotation;            
	COLORREF color;          

	Tetromino() : type(TETROMINO_NONE), x(0), y(0), rotation(0), color(RGB(255, 255, 255)) {}
};

class TetrisGame
{


public:
	static const int FIELD_WIDTH = 10;
	static const int FIELD_HEIGHT = 20;
	static const int TETROMINO_SIZE = 4;    // Максимальный размер фигуры 4x4
	static const int BASE_DELAY = 500;
	static const int LVL_UP_LINES = 5;
	static const int BASE_POINTS[];


	TetrisGame();
	virtual ~TetrisGame();


	void StartNewGame();                    
	void PauseGame();                       
	void ResumeGame();                      
	void EndGame();                         

	void Update();                          
	bool MovePiece(int dx, int dy);         
	bool RotatePiece();                     
	void DropPiece();                       

	const int(*GetField())[FIELD_WIDTH];  
	const Tetromino& GetCurrentPiece() const; 
	const Tetromino& GetNextPiece() const;    

	int GetScore() const;                   
	int GetLevel() const;
	int GetDropDelay() const;
	int GetLinesCleared() const;            
	bool IsGameOver() const;                
	bool IsGamePaused() const;              

	COLORREF GetTetrominoColor(TetrominoType type); 
private:
	void GenerateNewPiece();                
	bool CanPlacePiece(const Tetromino& piece, int dx = 0, int dy = 0, int newRotation = -1); 
	void PlacePiece(const Tetromino& piece); 

	void ClearField();                      
	int ClearFullLines();                   
	bool IsLineFull(int line);              
	void DropLinesAbove(int line);          

	void UpdateScore(int linesCleared);     
	void UpdateLevel();                     
	             


	// Данные игры

	int m_field[FIELD_HEIGHT][FIELD_WIDTH];

	Tetromino m_currentPiece;               
	Tetromino m_nextPiece;                 

	bool m_gameOver;                        
	bool m_gamePaused;                      
	bool m_gameStarted;                    

	int m_score;                           
	int m_level;                           
	int m_linesCleared;                     
	int m_piecesPlaced;                     

	DWORD m_lastDropTime;                  
	int m_dropDelay;                       

	void InitRandomGenerator();            
	TetrominoType GetRandomTetrominoType(); 
};
