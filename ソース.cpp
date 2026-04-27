#include "DxLib.h"

#define STAGE_X	100	// ステージの左上頂点のＸ座標
#define STAGE_Y	70	// ステージの左上頂点のＹ座標

#define WAIT	500	// ブロックが落ちるまでの時間

// フィールドのサイズ
#define FIELD_WIDTH		10
#define FIELD_HEIGHT	20
#define BLOCK_SIZE		24	// ブロックのドットサイズ


// 各種ブロックの大きさや状態
#define BLOCK_TYPE		7
#define BLOCK_ROTATE	4
#define BLOCK_WIDTH		5
#define BLOCK_HEIGHT	5


// キックテーブル用
#define KICKTABLE_ROT	4	// キックテーブルの回転状態
#define KICKTABLE_TYPE	5	// ずらしの候補数
#define KICKTABLE_NUM	2	// ずらしの量

// ブロック生成のズレを修正するためのもの
#define INIT_TYPE		7	// ブロックの種類と同じ
#define INIT_ROT		4	// 回転状態（ズレ修正用）
#define INIT_POS		7	// 位置

// フィールドデータ
char Field[FIELD_HEIGHT][FIELD_WIDTH];

// カウンター
int WaitCounter;	// 下に落ちるまでの時間計測用
int NowTime;		// 現在のフレームで経過した時間
int OldTime;		// 前のフレームのときにGetNowCount関数で得たタイム

// ブロックの基準点
int ActiveX, ActiveY;

// ブロックの種類と回転状態を保持
int BlockType, BlockRot;

// 次のブロックの種類と回転状態を保持
int NextType, NextRot;

// 元の回転状態を記録するために一時的に保存しておく配列
char BufferBlock[BLOCK_HEIGHT][BLOCK_WIDTH];
// 次の回転状態を記録するために一時的に保存しておく配列
char NextBufferBlock[BLOCK_HEIGHT][BLOCK_WIDTH];

// 生成済みのブロック
char CreatedBlock[BLOCK_HEIGHT][BLOCK_WIDTH];

// 次のブロック
char NextBlock[BLOCK_HEIGHT][BLOCK_WIDTH];

// ブロックの色
unsigned char BlockColor[7][3] =
{
	{0, 255, 255},		// light blue
	{0, 0, 255},		// blue
	{255, 165, 0},		// orange
	{255, 255,0},		// yellow
	{0, 255, 0},		// green
	{255, 0, 0},		// red
	{255, 0, 255},		// magenta
};

/* 順番はテトリスのサイトを参照
 * テトリスのミノの種類と回転状態を表す
 * MinoBlocks[ミノの種類][回転状態][横][縦]
 * 回転状態は0 : 0°、1 : 90°、2 : 180°、3 : 270°を表す
 */ 

char MinoBlocks[BLOCK_TYPE][BLOCK_ROTATE][BLOCK_HEIGHT][BLOCK_WIDTH] =
{
	// I	light blue
	{
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 1, 2, 1, 1},
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 2, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 1, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{1, 1, 2, 1, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 1, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 2, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		}
	},
	// J	dark blue
	{
		{
			{0, 0, 0, 0, 0},
			{0, 1, 0, 0, 0},
			{0, 1, 2, 1, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 1, 0},
			{0, 0, 2, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 1, 2, 1, 0},
			{0, 0, 0, 1, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 2, 0, 0},
			{0, 1, 1, 0, 0},
			{0, 0, 0, 0, 0}
		}
	},
	// L	orange
	{
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 1, 0},
			{0, 1, 2, 1, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 2, 0, 0},
			{0, 0, 1, 1, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 1, 2, 1, 0},
			{0, 1, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 1, 1, 0, 0},
			{0, 0, 2, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		}
	},
	// O	yellow
	{
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 1, 1, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 1, 1, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 1, 1, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 1, 1, 0},
			{0, 0, 0, 0, 0}
		}
	},
	// S	green
	{
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 1, 0},
			{0, 1, 2, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 1, 0, 0, 0},
			{0, 1, 2, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 1, 1, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 0, 1, 0},
			{0, 0, 0, 0, 0}
		}
	},
	// Z	red
	{
		{
			{0, 0, 0, 0, 0},
			{0, 1, 1, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 1, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 1, 2, 0, 0},
			{0, 0, 1, 1, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 1, 2, 0, 0},
			{0, 1, 0, 0, 0},
			{0, 0, 0, 0, 0}
		}
	},
	// T	magenta
	{
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 1, 2, 1, 0},
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 2, 1, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		},	
		{
			{0, 0, 0, 0, 0},
			{0, 0, 0, 0, 0},
			{0, 1, 2, 1, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		},
		{
			{0, 0, 0, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 1, 2, 0, 0},
			{0, 0, 1, 0, 0},
			{0, 0, 0, 0, 0}
		},
	}
};

/* スーパーローテーションシステム実装のためのキックテーブル 
 * スーパーローテーションシステムとはブロックが壁やすでに固定されたブロックに当たって回転できない際に
 * 位置をずらして回転させるシステムのこと
 * J, L, S, Z, T ブロックの場合、汎用のキックテーブルを使う。
 * Iブロックの場合は専用のキックテーブルを利用する
 */

// 汎用キックテーブル
int KickTable[KICKTABLE_ROT][KICKTABLE_TYPE][KICKTABLE_NUM] =
{ 
	// 0 -> 90
	{
		{ 0,  0},
		{-1,  0},
		{-1,  1},
		{ 0,  2},
		{-1,  2},
	},
	// 90 -> 180
	{
		{ 0,  0},
		{ 1,  0},
		{ 1,  1},
		{ 0, -2},
		{ 1, -2},
	},
	// 180 -> 270
	{
		{ 0,  0},
		{ 1,  0},
		{ 1, -1},
		{ 0,  2},
		{ 1,  2},
	},
	// 270 -> 0
	{
		{ 0,  0},
		{-2,  0},
		{-2,  1},
		{ 0, -2},
		{-1, -2},
	},
};

// Iブロック用テーブル
int KickTableI[KICKTABLE_ROT][KICKTABLE_TYPE][KICKTABLE_NUM] =
{
	// 0 -> 90
	{
		{ 0,  0},
		{-2,  0},
		{ 1,  0},
		{-2,  1},
		{ 1, -2},
	},
	// 90 -> 180
	{
		{ 0,  0},
		{-1,  0},
		{ 2,  0},
		{-1, -2},
		{ 2,  1},
	},
	// 180 -> 270
	{
		{ 0,  0},
		{ 2,  0},
		{-1,  0},
		{ 2, -1},
		{-1,  2},
	},
	// 270 -> 0
	{
		{ 0,  0},
		{-2,  0},
		{ 1,  0},
		{ 1,  2},
		{-2, -1},
	},
};

/*	以下はブロック生成の際にブロックの形によって生じるズレを修正するための配列。
 *	これを使うことでしっかりと画面の中央から生成することができる
 *  ※位置がずれているのでしっかりと修正すること！！！！
 */	
int InitialPositionState[INIT_TYPE][INIT_ROT][INIT_POS] =
{
	// I
	{
		{-2, -2},
		{-2, -3},
		{-2, -2},
		{-2, -3}
	},
	// J
	{
		{-2, -1},
		{-2, -3},
		{-2, -3},
		{-2, -3}
	},
	// L
	{
		{-2, -1},
		{-2, -3},
		{-2, -3},
		{-2, -3}
	},
	// O
	{
		{-2, -2},
		{-2, -3},
		{-2, -3},
		{-2, -3}
	},
	// S 
	{
		{-2, -1},
		{-2, -3},
		{-2, -3},
		{-2, -2}
	},
	// Z
	{
		{-2, -1},
		{-2, -3},
		{-2, -3},
		{-2, -2}
	},
	// T
	{
		{-2, -1},
		{-2, -3},
		{-2, -3},
		{-2, -2}
	},
};


int	 DrawScreen();								// 背景描画
void InitGame();								// ゲーム初期化
int  TimeFunc(void);							// 時間関係処理
void InitBlockPosition(void);					// ブロックの生成の位置を計算
void CreateNewBlock(void);						// ブロックの生成
int  KeyInput(void);							// キー入力処理
int  MoveBlock(int MoveX, int MoveY);			// ブロックの移動
void RotateBlock(void);							// ブロックの回転

void CheckRotate(void);							// ブロックが回転できるかを判定する
int  CheckHitRotate(int x, int y);				// ブロックが回転した際の壁とブロックの判定
void CopyBufferToBlock(void);					// 仮のブロックを実際のブロックに反映

int  CheckHitBlock(int x, int y);				// ブロックの床の当たり判定を定義
int  LockActiveBlock(int x, int y);				// ブロックをフィールドに固定
int  CheckDeleteBlock(void);					// 消えるブロックがあるか調べる
void DeleteLine(int y);							// ブロックを削除
void MoveBlockDown(int y);						// 一行下に下げる


// プログラムは WinMain から始まります
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	ChangeWindowMode(TRUE);
	SetGraphMode(640, 640, 16);
	if (DxLib_Init() == -1)		// ＤＸライブラリ初期化処理
	{
		return -1	;			// エラーが起きたら直ちに終了
	}

	InitGame();

	// 描画先画面を裏画面にセット
	SetDrawScreen(DX_SCREEN_BACK);

	while (ProcessMessage() == 0)
	{
		KeyInput();
		TimeFunc();
		DrawScreen();
		ScreenFlip();
	}

	DxLib_End();				// ＤＸライブラリ使用の終了処理

	return 0;					// ソフトの終了 
}

// ゲームの初期化
void InitGame(void)
{
	int i, j;

	// 前回時間をセット
	OldTime = GetNowCount();
	
	// ブロックの種類を乱数で作成
	BlockType = GetRand(BLOCK_TYPE - 1);
	BlockRot = 0;

	// ブロックを生成
	CreateNewBlock();
	
	// ブロックの位置を決定
	InitBlockPosition();

	// ステージのブロックを初期化
	for (i = 0; i < FIELD_HEIGHT; i++)
	{
		for (j = 0; j < FIELD_WIDTH; j++)
		{
			Field[i][j] = 0;
		}
	}
}

// ブロックの生成の位置を計算し、設定
void InitBlockPosition(void)
{
	int x, y;
	x = InitialPositionState[BlockType][BlockRot][0];
	y = InitialPositionState[BlockType][BlockRot][1];

	ActiveX = (FIELD_WIDTH / 2 - 1) + x;
	ActiveY = y;
}

void CreateNewBlock(void)
{
	int i, j;

	// 次のブロックの乱数を作成
	int NextRandNum = GetRand(BLOCK_TYPE - 1);
	NextRot = 0;

	// ランダムで生成したブロックを返す
	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{ 
			CreatedBlock[i][j] = MinoBlocks[BlockType][BlockRot][i][j];
		}
	}

	// ランダムで生成した次のブロックを返す
	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{ 
			NextBlock[i][j] = MinoBlocks[NextRandNum][NextRot][i][j];
		}
	}
	// ブロックの状態を保持するためにNextTypeの値を記録
	NextType = NextRandNum;
}

// 時間関係処理
int TimeFunc(void)
{
	int Time;

	// 現在の時間を得る
	Time = GetNowCount();

	// 今フレームで経過した時間を得る
	NowTime = Time - OldTime;

	// 現在の時間を保存
	OldTime = Time;

	// ウエイトカウンタに経過時間を加算する
	WaitCounter += NowTime;

	// 一定時間が経過していたら勝手に下にブロックを落す
	if (WaitCounter > WAIT)
	{
		MoveBlock(0, 1);

		// カウンターを０に戻す
		WaitCounter = 0;
	}

	// 終了
	return 0;
}

// キー入力処理
int KeyInput(void)
{
	int Key;	// 入力されたキー
	static int OldKey;	// 前フレームで取得したキー情報

	// キー入力を得る
	Key = GetJoypadInputState(DX_INPUT_KEY_PAD1);

	// キー入力に応じて処理をする
	if (Key & PAD_INPUT_DOWN)				MoveBlock(0, 1);
	if ((Key & ~OldKey) & PAD_INPUT_3)
	{
		RotateBlock();		//Cボタンでミノを回転
	}
	if ((Key & ~OldKey) & PAD_INPUT_LEFT)	MoveBlock(-1, 0);
	if ((Key & ~OldKey) & PAD_INPUT_RIGHT)	MoveBlock(1, 0);

	OldKey = Key;

	// 終了
	return 0;
}

// アクティブブロックの移動
int MoveBlock(int MoveX, int MoveY)
{
	int i, j;
	int NewX, NewY;
	int bottom;		// ブロックの底辺

	// 移動後の座標をセットする
	NewX = MoveX + ActiveX;
	NewY = MoveY + ActiveY;

	int ScreenX = 0;	// 左右の壁の座標を取得
	int ScreenY = 0;	// 床の座標を取得
	int NextX = 0;		// 次の座標が壁か判定するための変数

	// 左右の壁のチェックを行いつつ移動の処理をする
	for (int i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (int j = 0; j < BLOCK_WIDTH; j++)
		{
			if (CreatedBlock[i][j] != 0)
			{
				ScreenY = ActiveY + i;
				ScreenX = ActiveX + j;
				NextX = ScreenX + MoveX;		// 左右の壁の判定を行う
				if (NextX >= FIELD_WIDTH  || NextX < 0 || Field[ScreenY][NextX] != 0)		// 左右の壁とブロックの判定を見る
				{
					MoveX = 0;
				}
			}
		}
	}
	
	// 上下移動の処理
	if (MoveY != 0)
	{
		// ブロックの床判定をチェックするために一番下のブロックを検索する
		for (i = 0; i < BLOCK_HEIGHT; i++)
		{
			for (j = 0; j < BLOCK_WIDTH; j++)
			{
				if (CreatedBlock[i][j] != 0)
				{
					bottom = i;
					break;
				}
			}
		}

		// 画面の一番下のブロック位置まで来ていたらブロックを固定させる
		if ((ActiveY + bottom) == FIELD_HEIGHT - 1)
		{
			LockActiveBlock(ActiveX, ActiveY);
			
			// 移動を無効にする
			MoveY = 0;
		}
		// ブロックが画面上のブロックに当たっていないか調べる
		else if (CheckHitBlock(NewX, NewY) == -1)
		{
			// あたっていたらブロックを固定する
			LockActiveBlock(ActiveX, ActiveY);
			
			// 移動を無効にする
			MoveY = 0;
		}
	}
	// 座標を移動する
	ActiveX += MoveX;
	ActiveY += MoveY;

	// 終了
	return 0;
}

// ブロックが他のブロックに当たっているか調べる
int CheckHitBlock(int x, int y)
{
	int i, j;

	int ScreenY = 0;	// Y座標を取得
	int ScreenX = 0;	// X座標を取得
	int NextY = 0;		// ブロックかどうかを確認するために一つ下の座標を取得

	// ブロックが画面上のブロックに当たっていないか調べる
	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{
			if (CreatedBlock[i][j] != 0)
			{
				ScreenX = x + j;
				ScreenY = y + i;
				NextY = ScreenY + 1;
				// 当たっていたらここで終了。一個下のyと左右の判定、フィールドの床を判定
				if (Field[ScreenY][ScreenX] != 0) return -1;
			}
		}
	}
	// 当たっていない場合だけ０を返す
	return 0;
}


// アクティブブロックを固定する
// 及び次のブロックを出す
// もし次のブロックを出すスペースがなかったらゲームオーバー
int LockActiveBlock(int x, int y)
{
	int i, j;
	
	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{
			// 画面上から外れている場合はセットしない
			//if (y - i < 0) continue;

			if (CreatedBlock[i][j] != 0)
			{
				// ブロックの固定
				Field[y + i][x + j] = CreatedBlock[i][j];
			}
		}
	}
	
	// 消せるブロックがある場合は消す
	CheckDeleteBlock();

	// ブロックの生成前に値を更新
	BlockType = NextType;
	BlockRot = NextRot;

	// 新しいブロックを生成
	CreateNewBlock();
		
	InitBlockPosition();
	/*
	// 次に出そうとしているスペースがなかったらゲームオーバー処理
	for (i = 0; i < 3; i++)
	{
		if (Block[ActiveX][ActiveY - i] != 0) GameOver();
	}
	}*/

	// カウンタリセット
	WaitCounter = 0;

	// 時間待ち
	WaitTimer(200);

	// 終了
	return 0;
}

// 消えるブロックがあるか調べてあったら消す処理をする
int CheckDeleteBlock(void)
{
	int i, j;		

	// ステージ全体で削除できる場所を確認する
	for (i = 0; i < FIELD_HEIGHT; i++)
	{
		for (j = 0; j < FIELD_WIDTH; j++)
		{
			// 途中で0を見つけたらbreak
			if (Field[i][j] == 0) break;
		}
		if (j == FIELD_WIDTH)
		{
			// 行を削除
			DeleteLine(i);
			// そのまま一行を下にずらす
			MoveBlockDown(i);
		}
	}
	
	// 終了
	return 0;
}

// 一行を削除
void DeleteLine(int y)
{
	int j;
	for (j = 0; j < FIELD_WIDTH; j++)
	{
		Field[y][j] = 0;
	}
}

// 一行下にずらす
void MoveBlockDown(int y)
{
	int i, j;
	for (i = y; i > 0; i--)
	{
		for (j = 0; j < FIELD_WIDTH; j++)
		{
			Field[i][j] = Field[i - 1][j];
		}
	}
}

// ブロックを回転
void RotateBlock(void)
{	
	CheckRotate();
	CopyBufferToBlock();
}

// ブロックが回転できるかを判定する
void  CheckRotate(void)
{	
	int i, j;
	int	x, y;				// テーブルごとのx, yの増分を記録する変数
	int RotFlag = 0;		// 回転できるか判断するフラグ
	int NextRot = BlockRot;	// 1つ先の回転状態を保持
	
		// 回転前のブロックを作成
	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{
			BufferBlock[i][j] = MinoBlocks[BlockType][BlockRot][i][j];
		}
	}

	// 回転状態を+1して次のブロックの形を準備
	NextRot++;
	if (NextRot > 3)
	{
		NextRot = 0;
	}

	// 回転後のブロックを作成
	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{
			NextBufferBlock[i][j] = MinoBlocks[BlockType][NextRot][i][j];
		}
	}

	// 一つ先の回転状態のブロックの検証
	// ブロックの種類に応じてテーブルを切り替える
	switch (BlockType)
	{
		// Iブロックの場合はI専用のテーブルを使用
		case 0:
			for (i = 0; i < KICKTABLE_TYPE; i++) 
			{
				// xとyに回転後のブロックの座標を記録
				x = KickTableI[BlockRot][i][0];
				y = KickTableI[BlockRot][i][1];
				if (CheckHitRotate(x, y) == 0)
				{
					// 回転可能ならばRotFlagを1にする
					RotFlag = 1;
					ActiveX += x;
					ActiveY += y;
					break;
				}
			}
			break;
		// Oブロックの場合は何もしない
		case 3:
			break;
		// それ以外は汎用のテーブルを使用
		default:
			for (i = 0; i < KICKTABLE_TYPE; i++) 
			{
				x = KickTable[BlockRot][i][0];
				y = KickTable[BlockRot][i][1];
				if (CheckHitRotate(x, y) == 0)
				{
					RotFlag = 1;
					ActiveX += x;
					ActiveY += y;
					break;
				}
			}
			break;
	}

	// 回転可能だった場合はBlockRotの値を更新
	if (RotFlag == 1)
	{
		// 1つ先の回転状態NextBufferの中身をBufferBlockにコピー
		for (i = 0; i < BLOCK_HEIGHT; i++)
		{
			for (j = 0; j < BLOCK_WIDTH; j++)
			{
				BufferBlock[i][j] = NextBufferBlock[i][j];
			}
		}
		BlockRot = NextRot;
	}
}

// ブロックが回転した際の壁とブロックの判定
int  CheckHitRotate(int x, int y)
{
	int i, j;
	int nx, ny;		// 新しい移動先

	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{
			if (NextBufferBlock[i][j] != 0)
			{
				nx = ActiveX + j + x;
				ny = ActiveY + i + y;
				// 新しい移動先が壁かチェック
				if (nx < 0 || nx >= FIELD_WIDTH)  return -1;
				if (ny < 0 || ny >= FIELD_HEIGHT) return -1;
				if (Field[ny][nx] != 0)			  return -1;
			}
		}
	}
	return 0;
}

// 仮のブロックを実際のブロックに反映
void CopyBufferToBlock(void)
{
	int i, j;
	// ブロックをコピー
	for (i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (j = 0; j < BLOCK_WIDTH; j++)
		{
			CreatedBlock[i][j] = BufferBlock[i][j];
		}
	}
}

// 画面描画
int DrawScreen()
{
	// 画面初期化
	ClearDrawScreen();

	// ステージの枠を描画
	DrawBox(STAGE_X - 24,
		STAGE_Y,
		STAGE_X,
		STAGE_Y + FIELD_HEIGHT * BLOCK_SIZE,
		GetColor(0, 255, 0), TRUE);

	DrawBox(STAGE_X + FIELD_WIDTH * BLOCK_SIZE,
		STAGE_Y,
		STAGE_X + 24 + FIELD_WIDTH * BLOCK_SIZE,
		STAGE_Y + FIELD_HEIGHT * BLOCK_SIZE,
		GetColor(0, 255, 0), TRUE);

	DrawBox(STAGE_X - 24,
		STAGE_Y + FIELD_HEIGHT * BLOCK_SIZE,
		STAGE_X + 24 + FIELD_WIDTH * BLOCK_SIZE,
		STAGE_Y + FIELD_HEIGHT * BLOCK_SIZE + 24,
		GetColor(0, 255, 0), TRUE);

	// 次のブロックを表示する枠を設定
	DrawBox((STAGE_X * 2) + FIELD_WIDTH * BLOCK_SIZE - BLOCK_SIZE,
		STAGE_Y,
		STAGE_X + FIELD_WIDTH * (BLOCK_SIZE * 2),
		STAGE_Y + (BLOCK_SIZE * 5),
		GetColor(0, 0, 255), FALSE);

	// テトリス文字を表示
	SetFontSize(52);
	SetFontThickness(10);
	unsigned int Cr = GetColor(255, 255, 255);
	DrawString((STAGE_X * 2) + FIELD_WIDTH * BLOCK_SIZE - BLOCK_SIZE, STAGE_Y + (BLOCK_SIZE * 6), "TETRIS", Cr);

	// ブロックの色を決定
	unsigned char ColorR = BlockColor[BlockType][0];
	unsigned char ColorG = BlockColor[BlockType][1];
	unsigned char ColorB = BlockColor[BlockType][2];

	// ステージの中の枠線を描画
	for (int i = 0; i < FIELD_HEIGHT; i++)
	{
		for (int j = 0; j < FIELD_WIDTH; j++)
		{
			DrawBox(STAGE_X + j * BLOCK_SIZE,
					STAGE_Y + BLOCK_SIZE * i,
					STAGE_X + j * BLOCK_SIZE + BLOCK_SIZE,
					STAGE_Y + i * BLOCK_SIZE + BLOCK_SIZE,
					GetColor(128, 128, 128), FALSE);
		}	
	}

	// 固定されたブロックを描画
	for (int i = 0; i < FIELD_HEIGHT; i++)
	{
		for (int j = 0; j < FIELD_WIDTH; j++)
		{
			if (Field[i][j] != 0)
			{
				DrawBox(STAGE_X + j * BLOCK_SIZE,
						STAGE_Y + BLOCK_SIZE * i,
						STAGE_X + j * BLOCK_SIZE + BLOCK_SIZE,
						STAGE_Y + i * BLOCK_SIZE + BLOCK_SIZE,
						GetColor(255, 255, 255), TRUE);
			}
		}
	}

	// 落ちてくるブロックを描画
	for (int BlockY = 0; BlockY < 5; BlockY++)
	{
		for (int BlockX = 0; BlockX < 5; BlockX++)
		{
			if (CreatedBlock[BlockY][BlockX] != 0)
			{
				DrawBox(STAGE_X + (ActiveX + BlockX) * BLOCK_SIZE,
						STAGE_Y + (ActiveY + BlockY) * BLOCK_SIZE,
						STAGE_X + (ActiveX + BlockX) * BLOCK_SIZE + BLOCK_SIZE,
						STAGE_Y + (ActiveY + BlockY) * BLOCK_SIZE + BLOCK_SIZE,
						GetColor(ColorR, ColorG, ColorB), TRUE);
			}
		}
	}

	// 落ちてくるブロックの枠を設定
	for (int BlockY = 0; BlockY < 5; BlockY++)
	{
		for (int BlockX = 0; BlockX < 5; BlockX++)
		{
			if (CreatedBlock[BlockY][BlockX] != 0)
			{
				DrawBox(STAGE_X + (ActiveX + BlockX) * BLOCK_SIZE,
						STAGE_Y + (ActiveY + BlockY) * BLOCK_SIZE,
						STAGE_X + (ActiveX + BlockX) * BLOCK_SIZE + BLOCK_SIZE,
						STAGE_Y + (ActiveY + BlockY) * BLOCK_SIZE + BLOCK_SIZE,
						GetColor(255, 255, 255), FALSE);
			}
		}
	}

	// 次のブロックを描画するために位置を計算
	int centerX = (STAGE_X + FIELD_WIDTH * BLOCK_SIZE - BLOCK_SIZE) + (STAGE_X + FIELD_WIDTH * BLOCK_SIZE) / 2;
	int centerY = ((STAGE_Y * 2) + (BLOCK_SIZE * 5) + BLOCK_SIZE / 2) / 2;

	// 次のブロックを描画
	for (int i = 0; i < BLOCK_HEIGHT; i++)
	{
		for (int j = 0; j < BLOCK_WIDTH; j++)
		{
			if (NextBlock[i][j] != 0)
			{
				DrawBox(centerX - (5 * BLOCK_SIZE) / 2 + j * BLOCK_SIZE,
						centerY - (5 * BLOCK_SIZE) / 2 + i * BLOCK_SIZE,
						centerX - (5 * BLOCK_SIZE) / 2 + j * BLOCK_SIZE + BLOCK_SIZE,
						centerY - (5 * BLOCK_SIZE) / 2 + i * BLOCK_SIZE + BLOCK_SIZE,
						GetColor(255, 255, 255), TRUE);
			}
		}
	}

	// 終了
	return 0;
}