#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <opencv/highgui.h>

#define WIN_NAME "BlockBreak"
//画面サイズ
#define SCREEN_W 390
#define SCREEN_H 520

//ボールの座標・速度など
struct Ball {
    float x; //位置
    float y;
    float vx; //速度
    float vy;
    int radius; //半径
};

//ブロック
struct Block{
    int type = 1;
    int hp = 1; //耐久値
    int active = 1; //ブロックが存在しているか（破壊されたか）
    int width = 20; //幅
    int height = 10; //高さ
};

//ブロック数
#define ROWS 20 //行数
#define COLS 15 //列数
#define block_PX 5 // ブロック同士の横間隔
#define block_PY 5 // 縦間隔
#define block_X0 10//左上端のブロックの位置
#define block_Y0 10

Block block[ROWS][COLS];

//ブロック配置を初期化（消えた分も全て配置）
void initBlocks(void) {
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            block[row][col].active = 1;
        }
    }
    //特定のブロックのactiveの値を0にして消してみることができる。この場合11行14列のブロックが消えている
    block[10][13].active = 0;
}

//ブロック描画関数
void drawBlocks(IplImage* img) {
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            if (block[row][col].active == 1) {
                Block b = {};
                cvRectangle(img,
                    cvPoint(block_X0 + (col * (b.width + block_PX)), block_Y0 + (row * (b.height + block_PY))),
                    cvPoint(block_X0 + (col * (b.width + block_PX)) + b.width, block_Y0 + (row * (b.height + block_PY)) + b.height),
                    CV_RGB(255, 0, 0), CV_FILLED, 8, 0);
            }
        }
    }
}

int main(void) {
    IplImage* image = cvCreateImage(cvSize(SCREEN_W, SCREEN_H), IPL_DEPTH_8U, 3);
    //画像を作製する関数。既に定義したサイズに合わせる、１チャンネルあたり８ビット、3チャンネルのカラー画像
    initBlocks(); //ブロックの配置初期化関数呼び出し
    //背景を塗りつぶす。RGB(0, 60, 0)は暗い緑。背景が塗りつぶされていることが分かり易いように
    cvSet(image, CV_RGB(0, 60, 0), NULL);
    //既に定義したウィンドウの名前，後ろは画面サイズに合わせてウィンドウを表示する設定
    cvNamedWindow(WIN_NAME, CV_WINDOW_AUTOSIZE);
    
    drawBlocks(image); //ブロック描画関数呼び出し

    cvShowImage(WIN_NAME, image);

    cvWaitKey(0);	//キー入力を待つ

    cvReleaseImage(&image);
    cvDestroyWindow(WIN_NAME);	//ウィンドウを閉じる

    return 0;
}
