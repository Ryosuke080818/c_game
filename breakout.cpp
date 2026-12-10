// breakout.cpp  ブロック崩しゲーム (C言語スタイル + OpenCV 2.4 C API)
//
//  ・使用するのは C標準ライブラリ (stdio / stdlib / math / time) と、
//    授業資料の環境で使える OpenCV(highgui) の描画・ウインドウ機能のみ。
//  ・プロジェクトの設定は資料「OpenCV 環境のセットアップ」のとおり。
//
//  操作方法
//    マウス移動      : パドル移動
//    左クリック/SPACE: ボール発射 / ゲームオーバー後のリトライ
//    ← → / A D キー : パドル移動 (キーボード)
//    P               : 一時停止
//    ESC / Q         : 終了

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <opencv/highgui.h>

// ---------------------------------------------------------------- 定数
#define WIN_NAME     "Breakout"
#define SCREEN_W     390
#define SCREEN_H     520
#define FRAME_MS     16            // 1フレームの目標時間 (約60fps)

#define COLS         14            // ブロックの列数
#define ROWS         10            // ブロックの行数
#define BRICK_W      22            // ブロックの幅
#define BRICK_H      13            // ブロックの高さ
#define BRICK_PX     25            // 横方向の配置間隔
#define BRICK_PY     16            // 縦方向の配置間隔
#define BRICK_X0     22            // 左上ブロックの x
#define BRICK_Y0     47            // 左上ブロックの y

#define PAD_W        60            // パドルの幅
#define PAD_H        12            // パドルの高さ
#define PAD_Y        (SCREEN_H - 35)

#define BALL_R       4             // ボール半径
#define SPEED_BASE   300.0         // ボール初速 [pixel/sec]
#define SPEED_UP     2.5           // ブロック1個ごとの加速量
#define SPEED_MAX    480.0
#define MAX_LIVES    3
#define POINT_PER_BRICK 10

#define PI           3.14159265358979323846

// ゲームの状態
#define ST_READY     0             // ボールをパドルに載せて発射待ち
#define ST_PLAY      1             // プレイ中
#define ST_OVER      2             // ゲームオーバー
#define ST_CLEAR     3             // 全ブロック破壊

// キーコード (Windows版 OpenCV 2.4 の cvWaitKey の戻り値)
#define KEY_LEFT     2424832
#define KEY_RIGHT    2555904

// ---------------------------------------------------------------- グローバル変数
static IplImage* canvas;
static CvFont fontSmall, fontScore, fontBig;

static int    bricks[ROWS][COLS];  // 1:ブロックあり 0:なし
static int    bricksLeft;
static int    destroyed;           // 壊したブロック数 (加速に使用)
static int    score, lives, state;
static int    running = 1, paused = 0;
static int    clickRequest = 0;    // 左クリックされたか

static double padX;                // パドル左端の x
static double ballX, ballY, ballVX, ballVY;

// ---------------------------------------------------------------- 関数プロトタイプ
static void   mouseCallback(int event, int x, int y, int flags, void* param);
static void   newGame(void);
static void   initBricks(void);
static void   resetBall(void);
static void   launchBall(void);
static void   movePaddle(double x);
static double currentSpeed(void);
static void   normalizeBall(void);
static int    hitBrick(double cx, double cy);
static void   breakBrick(int idx);
static void   stepBall(double dt);
static void   update(double dt);
static void   draw(void);
static void   putCentered(const char* s, int y, CvFont* f, CvScalar col);
static void   handleAction(void);

// ---------------------------------------------------------------- ゲームの初期化
static void initBricks(void) {
    int r, c;
    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++)
            bricks[r][c] = 1;
    bricksLeft = ROWS * COLS;
}

// ボールをパドルの上に載せて発射待ちにする
static void resetBall(void) {
    state  = ST_READY;
    ballX  = padX + PAD_W / 2.0;
    ballY  = PAD_Y - BALL_R;
    ballVX = ballVY = 0.0;
}

static void newGame(void) {
    initBricks();
    score = 0;
    destroyed = 0;
    lives = MAX_LIVES;
    padX = (SCREEN_W - PAD_W) / 2.0;
    resetBall();
}

static void launchBall(void) {
    // 真上から左右30度の範囲でランダムに発射
    double ang = ((rand() % 61) - 30) * PI / 180.0;
    double sp  = currentSpeed();
    ballVX = sp * sin(ang);
    ballVY = -sp * cos(ang);
    state  = ST_PLAY;
}

static void movePaddle(double x) {
    padX = x;
    if (padX < 0) padX = 0;
    if (padX > SCREEN_W - PAD_W) padX = SCREEN_W - PAD_W;
}

// ---------------------------------------------------------------- ボールの物理
static double currentSpeed(void) {
    double sp = SPEED_BASE + SPEED_UP * destroyed;
    return (sp > SPEED_MAX) ? SPEED_MAX : sp;
}

// 速度ベクトルの大きさを現在の速さに揃える。
// 水平に近すぎる角度になって延々と往復しないよう、縦成分の下限も設ける。
static void normalizeBall(void) {
    double sp  = currentSpeed();
    double len = sqrt(ballVX * ballVX + ballVY * ballVY);
    double minVY;

    if (len < 1e-6) { ballVX = 0; ballVY = -sp; len = sp; }
    ballVX *= sp / len;
    ballVY *= sp / len;

    minVY = sp * 0.25;
    if (fabs(ballVY) < minVY) {
        ballVY = (ballVY < 0) ? -minVY : minVY;
        ballVX = ((ballVX < 0) ? -1.0 : 1.0) * sqrt(sp * sp - minVY * minVY);
    }
}

// 円(cx,cy,BALL_R)と重なっているブロックの番号(row*COLS+col)を返す。なければ -1
static int hitBrick(double cx, double cy) {
    int c0 = (int)floor((cx - BALL_R - BRICK_X0) / BRICK_PX);
    int c1 = (int)floor((cx + BALL_R - BRICK_X0) / BRICK_PX);
    int r0 = (int)floor((cy - BALL_R - BRICK_Y0) / BRICK_PY);
    int r1 = (int)floor((cy + BALL_R - BRICK_Y0) / BRICK_PY);
    int r, c;

    if (c0 < 0) c0 = 0;
    if (r0 < 0) r0 = 0;
    if (c1 > COLS - 1) c1 = COLS - 1;
    if (r1 > ROWS - 1) r1 = ROWS - 1;

    for (r = r0; r <= r1; r++) {
        for (c = c0; c <= c1; c++) {
            double bx, by, nx, ny, dx, dy;
            if (!bricks[r][c]) continue;
            bx = BRICK_X0 + c * BRICK_PX;
            by = BRICK_Y0 + r * BRICK_PY;
            // 矩形上で円の中心にいちばん近い点
            nx = (cx < bx) ? bx : ((cx > bx + BRICK_W) ? bx + BRICK_W : cx);
            ny = (cy < by) ? by : ((cy > by + BRICK_H) ? by + BRICK_H : cy);
            dx = cx - nx;
            dy = cy - ny;
            if (dx * dx + dy * dy < (double)BALL_R * BALL_R)
                return r * COLS + c;
        }
    }
    return -1;
}

static void breakBrick(int idx) {
    bricks[idx / COLS][idx % COLS] = 0;
    bricksLeft--;
    destroyed++;
    score += POINT_PER_BRICK;
    normalizeBall();               // 少し加速
    if (bricksLeft == 0) state = ST_CLEAR;
}

// ボールを微小時間 dt だけ進める (x方向 → y方向の順に衝突判定)
static void stepBall(double dt) {
    double nx, ny;
    int idx;

    // --- x方向
    nx = ballX + ballVX * dt;
    if (nx < BALL_R)                { nx = BALL_R;            ballVX =  fabs(ballVX); }
    else if (nx > SCREEN_W - BALL_R){ nx = SCREEN_W - BALL_R; ballVX = -fabs(ballVX); }
    idx = hitBrick(nx, ballY);
    if (idx >= 0) { ballVX = -ballVX; breakBrick(idx); }
    else          { ballX = nx; }

    // --- y方向
    ny = ballY + ballVY * dt;
    if (ny < BALL_R) { ny = BALL_R; ballVY = fabs(ballVY); }
    idx = hitBrick(ballX, ny);
    if (idx >= 0) { ballVY = -ballVY; breakBrick(idx); }
    else          { ballY = ny; }

    if (state != ST_PLAY) return;  // クリアした

    // --- パドルとの衝突 (当たった位置で反射角が変わる)
    if (ballVY > 0 &&
        ballY + BALL_R >= PAD_Y && ballY + BALL_R <= PAD_Y + PAD_H &&
        ballX >= padX - BALL_R && ballX <= padX + PAD_W + BALL_R) {
        double rel = (ballX - (padX + PAD_W / 2.0)) / (PAD_W / 2.0);   // -1 ～ +1
        double ang, sp = currentSpeed();
        if (rel < -1) rel = -1;
        if (rel >  1) rel =  1;
        ang = rel * 60.0 * PI / 180.0;
        ballVX =  sp * sin(ang);
        ballVY = -sp * cos(ang);
        ballY  = PAD_Y - BALL_R;
    }

    // --- 画面下に落ちた
    if (ballY - BALL_R > SCREEN_H) {
        lives--;
        if (lives <= 0) state = ST_OVER;
        else            resetBall();
    }
}

static void update(double dt) {
    if (state == ST_READY) {       // ボールはパドルに追従
        ballX = padX + PAD_W / 2.0;
        ballY = PAD_Y - BALL_R;
    }
    else if (state == ST_PLAY) {
        // 高速でもすり抜けないよう、1ステップが約2ピクセル以下になるよう分割
        int i, steps = (int)(currentSpeed() * dt / 2.0) + 1;
        for (i = 0; i < steps && state == ST_PLAY; i++)
            stepBall(dt / steps);
    }
}

// ---------------------------------------------------------------- 描画
static void putCentered(const char* s, int y, CvFont* f, CvScalar col) {
    CvSize sz;
    int base;
    cvGetTextSize(s, f, &sz, &base);
    cvPutText(canvas, s, cvPoint((SCREEN_W - sz.width) / 2, y), f, col);
}

static void draw(void) {
    int r, c;
    char buf[64];

    // 背景 (かなり暗い緑)
    cvSet(canvas, CV_RGB(0, 16, 0), NULL);

    // ブロック (濃い緑の縁 + 明るい緑)
    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            int x, y;
            if (!bricks[r][c]) continue;
            x = BRICK_X0 + c * BRICK_PX;
            y = BRICK_Y0 + r * BRICK_PY;
            cvRectangle(canvas, cvPoint(x, y), cvPoint(x + BRICK_W - 1, y + BRICK_H - 1),
                        CV_RGB(8, 90, 40), -1, 8, 0);
            cvRectangle(canvas, cvPoint(x + 1, y + 1), cvPoint(x + BRICK_W - 2, y + BRICK_H - 2),
                        CV_RGB(34, 177, 76), -1, 8, 0);
        }
    }

    // パドル (赤)
    cvRectangle(canvas, cvPoint((int)padX, PAD_Y),
                cvPoint((int)padX + PAD_W - 1, PAD_Y + PAD_H - 1),
                CV_RGB(237, 28, 36), -1, 8, 0);

    // ボール (紫)
    cvCircle(canvas, cvPoint((int)(ballX + 0.5), (int)(ballY + 0.5)), BALL_R,
             CV_RGB(163, 73, 164), -1, CV_AA, 0);

    // スコアとライフ
    snprintf(buf, sizeof(buf), "SCORE:%d", score);
    cvPutText(canvas, buf, cvPoint(10, 28), &fontScore, CV_RGB(255, 255, 255));
    snprintf(buf, sizeof(buf), "LIVES:%d", lives);
    cvPutText(canvas, buf, cvPoint(SCREEN_W - 90, 28), &fontSmall, CV_RGB(200, 200, 200));

    // 状態ごとのメッセージ
    if (paused) {
        putCentered("PAUSED", 330, &fontBig, CV_RGB(255, 255, 255));
    }
    else if (state == ST_READY) {
        putCentered("CLICK / SPACE : LAUNCH", 380, &fontSmall, CV_RGB(200, 200, 200));
    }
    else if (state == ST_OVER) {
        putCentered("GAME OVER", 330, &fontBig, CV_RGB(237, 28, 36));
        snprintf(buf, sizeof(buf), "FINAL SCORE: %d", score);
        putCentered(buf, 365, &fontSmall, CV_RGB(255, 255, 255));
        putCentered("CLICK / SPACE : RETRY    Q : QUIT", 400, &fontSmall, CV_RGB(200, 200, 200));
    }
    else if (state == ST_CLEAR) {
        putCentered("STAGE CLEAR!", 330, &fontBig, CV_RGB(255, 242, 0));
        snprintf(buf, sizeof(buf), "FINAL SCORE: %d", score);
        putCentered(buf, 365, &fontSmall, CV_RGB(255, 255, 255));
        putCentered("CLICK / SPACE : PLAY AGAIN    Q : QUIT", 400, &fontSmall, CV_RGB(200, 200, 200));
    }
}

// ---------------------------------------------------------------- 入力
// マウスイベント: 移動でパドルを動かし、左クリックで発射/リトライ
static void mouseCallback(int event, int x, int y, int flags, void* param) {
    (void)y; (void)flags; (void)param;
    if (event == CV_EVENT_MOUSEMOVE)
        movePaddle(x - PAD_W / 2.0);
    else if (event == CV_EVENT_LBUTTONDOWN)
        clickRequest = 1;
}

// SPACE / クリック時の動作
static void handleAction(void) {
    if (paused) return;
    if (state == ST_READY)                        launchBall();
    else if (state == ST_OVER || state == ST_CLEAR) newGame();
}

// ---------------------------------------------------------------- main
int main(void) {
    clock_t last;

    srand((unsigned int)time(NULL));

    canvas = cvCreateImage(cvSize(SCREEN_W, SCREEN_H), IPL_DEPTH_8U, 3);
    cvInitFont(&fontSmall, CV_FONT_HERSHEY_SIMPLEX, 0.45, 0.45, 0, 1, CV_AA);
    cvInitFont(&fontScore, CV_FONT_HERSHEY_DUPLEX,  0.60, 0.60, 0, 2, CV_AA);
    cvInitFont(&fontBig,   CV_FONT_HERSHEY_DUPLEX,  1.00, 1.00, 0, 2, CV_AA);

    cvNamedWindow(WIN_NAME, CV_WINDOW_AUTOSIZE);
    cvSetMouseCallback(WIN_NAME, mouseCallback, NULL);

    newGame();
    last = clock();

    while (running) {
        clock_t now = clock();
        double  dt  = (double)(now - last) / CLOCKS_PER_SEC;
        int     key, wait;
        last = now;
        if (dt > 0.05) dt = 0.05;               // ウインドウ移動中などの大きな飛びを防ぐ

        // ×ボタンでウインドウが閉じられたら終了
        if (cvGetWindowHandle(WIN_NAME) == NULL) break;

        if (clickRequest) { clickRequest = 0; handleAction(); }
        if (!paused) update(dt);

        draw();
        cvShowImage(WIN_NAME, canvas);

        // 残り時間だけキー入力を待つ (これでフレームレートを約60fpsに保つ)
        wait = FRAME_MS - (int)((clock() - now) * 1000 / CLOCKS_PER_SEC);
        if (wait < 1) wait = 1;
        key = cvWaitKey(wait);

        if (key == 27 || key == 'q' || key == 'Q')      running = 0;
        else if (key == ' ')                            handleAction();
        else if (key == 'p' || key == 'P')              { if (state == ST_PLAY) paused = !paused; }
        else if (key == 'a' || key == 'A' || key == KEY_LEFT)  movePaddle(padX - 28);
        else if (key == 'd' || key == 'D' || key == KEY_RIGHT) movePaddle(padX + 28);
    }

    cvDestroyAllWindows();
    cvReleaseImage(&canvas);
    return 0;
}
