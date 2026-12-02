/*
 * display.c
 * 表示系ラッパー関数を定義する
 */

#include <curses.h>
#include <stdbool.h>
#include <string.h>

#include "utf8.h"
#include "wcwidth.h"

#include "display.h"
#include "machdep.h"
#include "message.h"
#include "rogue.h"

static int ch_attr[256];
#define DEFAULT_COLOR_STR "cbmyg"
utf8_int8_t *color_str = DEFAULT_COLOR_STR;
extern bool use_color;

/*
 * color_pair_of
 * map オプションの 1 文字をカラーペア番号に変換する
 * 対応しない文字なら -1 を返す
 */
static int
color_pair_of(int ch)
{
	switch (ch) {
	case 'w':
		return WHITE;
	case 'r':
		return RED;
	case 'g':
		return GREEN;
	case 'y':
		return YELLOW;
	case 'b':
		return BLUE;
	case 'm':
		return MAGENTA;
	case 'c':
		return CYAN;
	case 'W':
		return WHITE_REVERSE;
	case 'R':
		return RED_REVERSE;
	case 'G':
		return GREEN_REVERSE;
	case 'Y':
		return YELLOW_REVERSE;
	case 'B':
		return BLUE_REVERSE;
	case 'M':
		return MAGENTA_REVERSE;
	case 'C':
		return CYAN_REVERSE;
	default:
		return -1;
	}
}

/*
 * init_color_attr
 * カラー属性配列の初期化
 */
void
init_color_attr(void)
{
	char *chx, chy, *chz;
	int i, j, k;
	int colormap_list[5];

#if defined(COLOR)
	static bool first_init = true;

	/* 最初の一回のみ実行する命令 */
	if (first_init) {
		start_color();

		/* 背景色の定義 */
		assume_default_colors(COLOR_WHITE, COLOR_BLACK);

		/* 表示色の定義 */
		init_pair(WHITE, COLOR_WHITE, COLOR_BLACK);
		init_pair(RED, COLOR_RED, COLOR_BLACK);
		init_pair(GREEN, COLOR_GREEN, COLOR_BLACK);
		init_pair(YELLOW, COLOR_YELLOW, COLOR_BLACK);
		init_pair(BLUE, COLOR_BLUE, COLOR_BLACK);
		init_pair(MAGENTA, COLOR_MAGENTA, COLOR_BLACK);
		init_pair(CYAN, COLOR_CYAN, COLOR_BLACK);
		init_pair(WHITE_REVERSE, COLOR_BLACK, COLOR_WHITE);
		init_pair(RED_REVERSE, COLOR_BLACK, COLOR_RED);
		init_pair(GREEN_REVERSE, COLOR_BLACK, COLOR_GREEN);
		init_pair(YELLOW_REVERSE, COLOR_BLACK, COLOR_YELLOW);
		init_pair(BLUE_REVERSE, COLOR_BLACK, COLOR_BLUE);
		init_pair(MAGENTA_REVERSE, COLOR_BLACK, COLOR_MAGENTA);
		init_pair(CYAN_REVERSE, COLOR_BLACK, COLOR_CYAN);

		/* フラグを OFF にする */
		first_init = false;
	}
#endif /* COLOR */

	/* 表示設定解析。指定が短い分や対応しない文字は既定の設定を使う */
	for (i = 0; i < 5; i++) {
		colormap_list[i] = color_pair_of(DEFAULT_COLOR_STR[i]);
	}
	for (i = 0; i < 5 && color_str[i]; i++) {
		j = color_pair_of(color_str[i]);
		if (j >= 0) {
			colormap_list[i] = j;
		}
	}

	/* 文字のカラーマップの作成 */
	for (chx = "-|#+"; *chx; chx++) {
		set_colorpair_number((signed)*chx, colormap_list[0]);
	}
	set_colorpair_number((signed)'.', colormap_list[1]);
	for (chy = 'A'; chy <= 'Z'; chy++) {
		set_colorpair_number((signed)chy, colormap_list[2]);
	}
	for (chz = "%!?/=)]^*:,"; *chz; chz++) {
		set_colorpair_number((signed)*chz, colormap_list[3]);
	}
	set_colorpair_number(rogue.fchar, colormap_list[4]);

	if (!use_color) {
		for (k = 0; k < 256; k++) {
			set_colorpair_number(k, 0);
		}
	}
}

/*
 * get_colorpair_number
 * 指定の文字のカラーペア番号を出力する
 */
int
get_colorpair_number(utf8_int8_t ch)
{
	/* char が符号付きでも負の添字にならないようにする */
	return ch_attr[(unsigned char)ch];
}

/*
 * set_colorpair_number
 * 指定の文字列のカラーペア番号を入力する
 */
void
set_colorpair_number(utf8_int8_t ch, int num)
{
	ch_attr[(unsigned char)ch] = num;
}

/*
 * addch_rogue
 * addch のラッパー関数
 * 文字毎のカラー表示も一括して請け負う
 */
int
addch_rogue(const chtype ch)
{
#if defined(COLOR)
	attrset(COLOR_PAIR(get_colorpair_number(ch)));
#endif /* COLOR */
	return addch(ch);
}

/*
 * mvaddch_rogue
 * mvaddch のラッパー関数
 * 文字毎のカラー表示も一括して請け負う
 */
int
mvaddch_rogue(int y, int x, const chtype ch)
{
#if defined(COLOR)
	attrset(COLOR_PAIR(get_colorpair_number(ch)));
#endif /* COLOR */
	return mvaddch(y, x, ch);
}

/*
 * addstr_rogue
 * addstr のラッパー関数
 * 文字列のカラー表示も一括して請け負う
 */
int
addstr_rogue(const char *str)
{
#if defined(COLOR)
	attrset(COLOR_PAIR(0));
#endif /* COLOR */
	return addstr(str);
}

/*
 * mvaddstr_rogue
 * mvaddstr のラッパー関数
 * 文字列のカラー表示も一括して請け負う
 */
int
mvaddstr_rogue(int y, int x, const char *str)
{
#if defined(COLOR)
	attr_t attr_stats;
	short color_stats;

	attr_get(&attr_stats, &color_stats, NULL);
	if (attr_stats & A_REVERSE) {
		attrset(COLOR_PAIR(CYAN));
		attron(A_REVERSE);
	} else if (strcmp(str, mesg[187]) == 0) {
		attrset(COLOR_PAIR(YELLOW));
	} else if (strcmp(str, mesg[188]) == 0) {
		attrset(COLOR_PAIR(GREEN));
	} else {
		attrset(COLOR_PAIR(0));
	}
#endif /* COLOR */
	return mvaddstr(y, x, str);
}

/*
 * mvinch_rogue
 * mvinch のラッパー関数
 * 属性を除去して文字情報だけを抽出する
 */
chtype
mvinch_rogue(int y, int x)
{
#if defined(COLOR)
	return mvinch(y, x) & A_CHARTEXT;
#else  /* not COLOR */
	return mvinch(y, x);
#endif /* not COLOR */
}

/*
 * utf8_display_width
 * UTF-8 文字列の表示幅（カラム数）を計算する
 */
int
utf8_display_width(const char *str)
{
	int width = 0;
	utf8_int32_t cp;

	while (*str) {
		str = (const char *)utf8codepoint(str, &cp);
		if (cp == 0)
			break;
		int w = wcwidth((wchar_t)cp);
		if (w > 0)
			width += w;
	}
	return width;
}

/*
 * utf8_fit_width
 * UTF-8 文字列のうち表示幅 maxw に収まる先頭部分のバイト数を返す
 * width が NULL でなければ、その部分の表示幅を格納する
 * 途切れた多バイト文字の手前で止まる
 */
size_t
utf8_fit_width(const char *str, int maxw, int *width)
{
	size_t pos = 0;
	int w = 0;

	while (str[pos]) {
		size_t cpsize = utf8codepointcalcsize(&str[pos]);
		utf8_int32_t cp;
		size_t k;
		int cw;

		for (k = 1; k < cpsize; k++) {
			if (str[pos + k] == '\0') {
				goto done;
			}
		}
		utf8codepoint(&str[pos], &cp);
		cw = wcwidth((wchar_t)cp);
		if (cw < 0)
			cw = 0;
		if (w + cw > maxw) {
			break;
		}
		w += cw;
		pos += cpsize;
	}
done:
	if (width) {
		*width = w;
	}
	return pos;
}

/*
 * utf8_trim_broken_tail
 * バイト数で切り詰めた文字列の末尾に残った途中までの UTF-8 文字を取り除く
 */
void
utf8_trim_broken_tail(char *s)
{
	size_t len = strlen(s);
	size_t j = len;

	while (j > 0 && ((unsigned char)s[j - 1] & 0xC0) == 0x80) {
		j--;
	}
	if (j > 0 && ((unsigned char)s[j - 1] & 0x80) &&
	    (j - 1) + utf8codepointcalcsize(s + j - 1) > len) {
		s[j - 1] = '\0';
	}
}
