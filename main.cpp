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
typedef struct {
    float x; //位置
    float y;
    float vx; //速度
    float vy;
    int radius; //半径
} Ball;

//ブロック
typedef struct {
    int x; //位置
    int y;
    int type;
    int hp; //耐久値
    int active; //未破壊か
    int width; //幅
    int hight; //高さ
} Block;

//ブロック数
#define ROWS 10 //行数
#define COLS 15 //列数
#define block_PX 5 // ブロック同士の横間隔
#define block_PY 16 // 縦間隔
#define block_X0 //左上端のブロックの位置
#define block_Y0 

int main(void) {
    IplImage* image = cvCreateImage(cvSize(SCREEN_W, SCREEN_H), IPL_DEPTH_8U, 3);
	//画像を作製する関数。既に定義したサイズに合わせる、１チャンネルあたり８ビット、3チャンネルのカラー画像
	
	//背景
	cvSet(image, CV_RGB(0, 20, 0), NULL);  //背景を塗りつぶすCV＿RBGは色

	cvNamedWindow("Breakout", CV_WINDOW_AUTOSIZE);		//"Breakout"←ウィンドウの名前、うしろは画面のサイズに合わせてウィンドウを表示する設定
	cvWaitKey(0);	//キー入力を待つ

	cvDestroyWindow("Breakout");	//ウィンドウを閉じる

	return 0;
}

