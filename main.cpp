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

//ボール描画関数
void drawBalls(IplImage* img) {
    Ball ball = {195, 480, 2, 2, 7}; //Ball型の構造体ballを定義
    //円を描画するOpenCVの関数。中心の位置，半径，塗りつぶしとその色などを引数として渡している
    cvCircle(img, cvPoint(ball.x, ball.y), ball.radius, CV_RGB(255, 255, 255), CV_FILLED, 8, 0);
}

//ブロック配置を初期化（消えた分も全て配置）
void initBlocks(void) {
    //for文は外側が行、内側が列についての繰り返し処理
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            block[row][col].active = 1; //全ブロックのactiveを1に（→全ブロックを描画）
        }
    }
    //特定のブロックのactiveの値を0にして消してみることができる。この場合11行14列のブロックが消えている
    block[10][13].active = 0;
}

//ブロック描画関数
void drawBlocks(IplImage* img) {
    //for文は外側が行、内側が列についての繰り返し処理
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            //ブロックのactiveが1なら描画する
            if (block[row][col].active == 1) {
                Block b = {}; //構造体Blockを定義
                //長方形を描画するOpenCVの関数。位置，サイズ，塗りつぶしとその色などを引数として渡している
                cvRectangle(img,
                    cvPoint(block_X0 + (col * (b.width + block_PX)), block_Y0 + (row * (b.height + block_PY))),
                    cvPoint(block_X0 + (col * (b.width + block_PX)) + b.width, block_Y0 + (row * (b.height + block_PY)) + b.height),
                    CV_RGB(255, 0, 0), CV_FILLED, 8, 0);
            }
        }
    }
}
//文字描画関数
void drawText(IplImage* img) {
    CvFont font;

    //フォントの設定関数（フォント情報の保存、フォントの種類、文字の大きさ、横方向の倍率、文字の傾き、文字の太さ、線の種類）
    cvInitFont(&font, CV_FONT_HERSHEY_SIMPLEX, 0.5, 1.0, 0, 1, 8);

    //文字を描画
    cvPutText(img, "SCORE: 0",      //描画する画像、表示する文字
        cvPoint(10, 500),           //文字の左下の座標
        &font,                      //フォント情報
        CV_RGB(255, 255, 255));     //文字の色
}


int main(void) {
    //画像を作製する関数。既に定義したサイズに合わせる，１チャンネルあたり８ビット，3チャンネルのカラー画像
    IplImage* image = cvCreateImage(cvSize(SCREEN_W, SCREEN_H), IPL_DEPTH_8U, 3);
    //ブロックの配置初期化関数呼び出し
    initBlocks();
    //背景を塗りつぶす。RGB(0, 60, 0)は暗い緑。背景が塗りつぶされていることが分かり易いように
    cvSet(image, CV_RGB(0, 60, 0), NULL);
    //既に定義したウィンドウの名前，後ろは画面サイズに合わせてウィンドウを表示する設定
    cvNamedWindow(WIN_NAME, CV_WINDOW_AUTOSIZE);
    //ブロック描画関数
    drawBlocks(image);
    //ボール描画関数
    drawBalls(image);
    //文字描画関数
    drawText(image);
    //背景やブロックを描画してから画面を表示。先に表示すると描画が反映されない
    cvShowImage(WIN_NAME, image);
    
    cvWaitKey(0); //キー入力を待つ
    cvReleaseImage(&image); //メモリの領域を開放
    cvDestroyWindow(WIN_NAME); //ウィンドウを閉じる
    return 0;
}
