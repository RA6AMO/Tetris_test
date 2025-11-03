#pragma once
#include "TetrisGame.h"

class TetrisGame;

class DrawFild : public CWnd
{
public:
	DrawFild();

public:
	static const int FIELD_WIDTH = 10;
	static const int FIELD_HEIGHT = 20;
	static const int BLOCK_SIZE = 25;

protected:
	TetrisGame* m_pGame;

public:
	void DrawField(CDC* pDC, const int field[FIELD_HEIGHT][FIELD_WIDTH]);
	void DrawBlock(CDC* pDC, int x, int y, COLORREF color);
	void DrawTetromino(CDC* pDC, Tetromino tetromino);

	void GetFieldCoordinates(int row, int col, int& x, int& y);
	void SetGame(TetrisGame* pGame);

protected:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

public:
	virtual ~DrawFild();

protected:
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	DECLARE_MESSAGE_MAP()

private:
	void DrawGrid(CDC* pDC, int startX, int startY);
	void DrawBorder(CDC* pDC, int startX, int startY);

private:
	CBitmap m_backBmp;
	CSize   m_backSize;
};

