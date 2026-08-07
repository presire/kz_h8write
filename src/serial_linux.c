/**
 * @file serial_linux.c
 * @author Shinichiro Nakamura
 * @brief シリアルポートドライバの実装。(Linuxプラットフォーム用)
 */

/*
 * ===============================================================
 *  Serial interface library
 *  Version 0.0.4
 * ===============================================================
 * Copyright (c) 2010-2012 Shinichiro Nakamura
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 * ===============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <termios.h>
#include <limits.h>
#include <pthread.h>
#include "serial.h"

#define MUTEX_INIT()	pthread_mutex_init(&(s->mutex), NULL)
#define MUTEX_LOCK()	pthread_mutex_lock(&(s->mutex))
#define MUTEX_UNLOCK()	pthread_mutex_unlock(&(s->mutex))

struct serial {
    char devfile[BUFSIZ];
    int fd;
    struct termios termios_old;
    struct termios termios_new;
    pthread_mutex_t mutex;
};

/**
 * ボーレートに対応するBxxxxx定数を返す内部ヘルパー.
 */
static speed_t baud_to_speed(const enum SerialBaud baud)
{
    switch (baud) {
    case SerialBaud2400:  return B2400;
    case SerialBaud4800:  return B4800;
    case SerialBaud9600:  return B9600;
    case SerialBaud19200: return B19200;
    case SerialBaud38400: return B38400;
    default:              return B9600;
    }
}

/**
 * termios構造体にボーレートと基本設定を適用する内部ヘルパー.
 */
static void apply_termios_settings(struct termios *t, const enum SerialBaud baud)
{
    speed_t speed = baud_to_speed(baud);

    /*
     * Bxxxxx : ボーレートの設定
     * CS8    : 8n1 (8 ビット，ノンパリティ，ストップビット 1)
     * CLOCAL : ローカル接続，モデム制御なし
     * CREAD  : 受信文字(receiving characters)を有効にする
     */
    t->c_cflag = CS8 | CLOCAL | CREAD | speed;
    cfsetispeed(t, speed);
    cfsetospeed(t, speed);

    /*
     * IGNPAR : パリティエラーのデータは無視する
     */
    t->c_iflag = IGNPAR;

    /*
     * Raw モードでの出力
     */
    t->c_oflag = 0;

    /*
     * 入力モードをノンカノニカル、ノンエコーに設定する
     */
    t->c_lflag = 0;
}

/**
 * シリアルポートをオープンする.
 *
 * @param devfile シリアルポートのデバイスファイル名.
 * @param baud ボーレート.
 *
 * @retval !NULL ハンドラ。
 * @retval NULL 失敗。
 */
SERIAL *serial_open(const char *devfile, const enum SerialBaud baud)
{
    /*
     * シリアルデスクリプタの管理領域を確保する.
     */
    SERIAL *s = (SERIAL *) malloc(sizeof(SERIAL));
    if (s == NULL) {
        return NULL;
    }

    /*
     * ミューテックスを初期化する.
     */
    MUTEX_INIT();

    /*
     * ポートを開く.
     */
    if (devfile == NULL) {
        free(s);
        return NULL;
    }
    snprintf(s->devfile, sizeof(s->devfile), "%s", devfile);
    s->fd = open(devfile, O_RDWR | O_NOCTTY | O_NDELAY);
    if (s->fd < 0) {
        free(s);
        return NULL;
    }

    /*
     * O_NDELAYでオープンしたためブロッキングモードに戻す.
     */
    int flags = fcntl(s->fd, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(s->fd, F_SETFL, flags & ~O_NDELAY);
    }

    /*
     * ポート設定を退避する.
     */
    if (tcgetattr(s->fd, &(s->termios_old)) != 0) {
        close(s->fd);
        free(s);
        return NULL;
    }

    /*
     * ポート設定を初期化し、ボーレートと通信パラメータを適用する.
     */
    memset(&(s->termios_new), 0x00, sizeof(s->termios_new));
    apply_termios_settings(&(s->termios_new), baud);

    /*
     * モデムラインをクリアし，ポートの設定を有効にする
     */
    tcflush(s->fd, TCIFLUSH);
    tcsetattr(s->fd, TCSANOW, &(s->termios_new));

    return s;
}

/**
 * オープン済みシリアルポートのボーレートを変更する.
 *
 * @param s シリアルデスクリプタへのポインタ.
 * @param baud ボーレート.
 *
 * @return 成功したら0を返す.
 */
int serial_set_baud(SERIAL * s, const enum SerialBaud baud)
{
    if (s == NULL) {
        return -1;
    }

    MUTEX_LOCK();

    apply_termios_settings(&(s->termios_new), baud);
    tcflush(s->fd, TCIFLUSH);
    int ret = tcsetattr(s->fd, TCSANOW, &(s->termios_new));

    MUTEX_UNLOCK();

    return ret;
}

/**
 * シリアルポートをクローズする.
 *
 * @param s シリアルデスクリプタへのポインタ.
 *
 * @return 成功したら0を返す.
 */
int serial_close(SERIAL * s)
{
    if (s == NULL) {
        return 0;
    }

    /*
     * ポート設定を元に戻す.
     */
    tcsetattr(s->fd, TCSANOW, &(s->termios_old));

    /*
     * ポートを閉じる.
     */
    close(s->fd);

    /*
     * シリアルデスクリプタの管理領域を破棄する.
     */
    free(s);

    return 0;
}

/**
 * シリアルポートから指定バイト数の読み込みを実行する.
 *
 * @param s シリアルデスクリプタへのポインタ.
 * @param buf バッファへのポインタ.
 * @param size 読み込みバイト数.
 *
 * @return 成功したら0を返す.
 */
int serial_read(SERIAL * s, unsigned char *buf, const size_t size)
{
    int e = 0;
    int rcvcnt = 0;

    MUTEX_LOCK();

    /*
     * 読み込みを実行する.
     */
    while (rcvcnt < size) {
        int r = read(s->fd, buf + rcvcnt, size - rcvcnt);
        if (r <= 0) {
            /*
             * r < 0 : 読み込みエラー
             * r == 0: デバイス切断（EOF）
             */
            e = 1;
            break;
        }
        rcvcnt += r;
    }

    MUTEX_UNLOCK();

    return e;
}

/**
 * シリアルポートから指定バイト数の読み込みを実行する.
 *
 * @param s シリアルデスクリプタへのポインタ.
 * @param buf バッファへのポインタ.
 * @param size 読み込みバイト数.
 * @param ms ミリ秒単位のタイムアウト時間.
 *
 * @return 成功したら0を返す.
 */
int serial_read_with_timeout(SERIAL * s,
        unsigned char *buf, const size_t size, const int ms)
{
    int e = 0;
    int i;

    MUTEX_LOCK();

    /*
     * タイムアウトを設定して読み込みを実行する.
     */
    for (i = 0; i < (int) size; i++) {
        struct pollfd fds;
        int ret;
        fds.fd = s->fd;
        fds.events = POLLIN;
        do {
            ret = poll(&fds, 1, ms);
        } while (ret < 0 && errno == EINTR);
        if (fds.revents & POLLIN) {
            /*
             * 1バイトの読み込みを実行.
             */
            int r;
            do {
                r = read(s->fd, buf + i, 1);
            } while (r < 0 && errno == EINTR);
            if (r <= 0) {
                /*
                 * r < 0 : 読み込みエラー
                 * r == 0: デバイス切断（EOF）
                 */
                e = 1;
                break;
            }
        } else {
            /*
             * タイムアウトが発生した.
             */
            e = 2;
            break;
        }
    }

    MUTEX_UNLOCK();

    return e;
}

/**
 * シリアルポートへ指定バイト数の書き込みを実行する.
 *
 * @param s シリアルデスクリプタへのポインタ.
 * @param buf バッファへのポインタ.
 * @param size 書き込みバイト数.
 *
 * @return 成功したら0を返す.
 */
int serial_write(SERIAL * s,
        const unsigned char *buf, const size_t size)
{
    int e = 0;
    int sndcnt = 0;

    MUTEX_LOCK();

    while (sndcnt < size) {
        int r = write(s->fd, buf + sndcnt, size - sndcnt);
        if (r < 0) {
            e = 1;
            break;
        }
        sndcnt += r;
    }

    MUTEX_UNLOCK();

    return e;
}

