/*
 * score.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#include <curses.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utf8.h"
#include "wcwidth.h"

#include "display.h"
#include "hit.h"
#include "init.h"
#include "invent.h"
#include "level.h"
#include "machdep.h"
#include "message.h"
#include "pack.h"
#include "ring.h"
#include "rogue.h"
#include "score.h"

char *score_file = ".rogue.scores";

extern char login_name[];
extern char *m_names[];
extern short cur_level, max_level;
extern bool score_only, show_skull, msg_cleared;
extern char msg_line[];
extern char *byebye_string, *nick_name;

/*
 * killed_by
 * プレイヤーの死亡処理を行い結果を表示する
 */
#if !defined(ORIGINAL)
void
killed_by(object *monster, short other)
{
	int i;
	char *p, *q;
	char buf[MAX_MESG_BUFFER_SIZE];
	char buf2[MAX_MESG_BUFFER_SIZE];
	rogue_time rt;
	static char xpos[] = {ROGUE_COLUMNS / 2 - 5, ROGUE_COLUMNS / 2 - 6,
		ROGUE_COLUMNS / 2 - 7, ROGUE_COLUMNS / 2 - 8,
		ROGUE_COLUMNS / 2 - 9, ROGUE_COLUMNS / 2 - 10,
		ROGUE_COLUMNS / 2 - 10, ROGUE_COLUMNS / 2 - 10,
		ROGUE_COLUMNS / 2 - 10, ROGUE_COLUMNS / 2 - 10,
		ROGUE_COLUMNS / 2 - 10, ROGUE_COLUMNS / 2 - 10,
		ROGUE_COLUMNS / 2 - 11, ROGUE_COLUMNS / 2 - 19}; /* by Yasha */
	/*	static char xpos[] =
	 * {35,34,33,32,31,30,30,30,30,30,30,30,29,21};*/
	static char *str[] = {"----------", "/          \\", "/            \\",
		"/              \\", "/                \\",
		"/                  \\", "|                  |",
		"|                  |", "|                  |",
		"|                  |", "|                  |",
		"|                  |", "*|     *  *  *      | *",
		"________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______"};
	static char *os1[] = {"", mesg[168], mesg[169], mesg[170], mesg[171]};
	static char *os2[] = {"", mesg[172], mesg[173], mesg[174], mesg[175]};

	md_ignore_signals();

	if (other != QUIT) {
		rogue.gold = ((rogue.gold * 9) / 10);
	}

	if (other) {
		p = os1[other];
		q = os2[other];
	} else {
		p = m_names[mon_index(monster->m_char)];
		q = mesg[176];
	}
	(void)snprintf(buf, sizeof(buf), "%s", p);
	(void)snprintf(buf2, sizeof(buf2), "%s", q);

	if (show_skull && other != QUIT) {
		md_gct(&rt);
		clear();
		for (i = 0; i < 14; i++) {
			mvaddstr_rogue(i + 3, xpos[i], str[i]);
		}
# if defined(COLOR)
		mvaddch_rogue(15, ROGUE_COLUMNS / 2 - 11, '*'); /* by Yasha */
		mvaddch_rogue(15, ROGUE_COLUMNS / 2 - 4, '*');  /* by Yasha */
		mvaddch_rogue(15, ROGUE_COLUMNS / 2 - 1, '*');  /* by Yasha */
		mvaddch_rogue(15, ROGUE_COLUMNS / 2 + 2, '*');  /* by Yasha */
		mvaddch_rogue(15, ROGUE_COLUMNS / 2 + 11, '*'); /* by Yasha */
# endif                                                         /* COLOR */
		center(6, mesg[177]);
		center(7, mesg[178]);
# if defined(COLOR)
		standend();
# endif /* COLOR */
		center(9, nick_name);
		center(12, buf);
		center(13, buf2);
		strcpy(buf, mesg[180]);
		znum(buf + 2, rogue.gold, 0);
		center(10, buf);
		*buf = 0;
		znum(buf, rt.year + 1900, 0);
		center(14, buf);
		check_message();
		message("", 0);
	} else {
		int off = snprintf(buf, sizeof(buf), "%s%s%s", p, q, mesg[181]);
		if (off > 0 && (size_t)off < sizeof(buf))
			znum(buf + strlen(buf), rogue.gold, 0);
		snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "。");
		message(buf, 0);
	}
	message("", 0);
	put_scores(monster, other);
}
#else  /* ORIGINAL */
void
killed_by(object *monster, short other)
{
	char *p;
	char buf[256];

	md_ignore_signals();

	if (other != QUIT) {
		rogue.gold = ((rogue.gold * 9) / 10);
	}

	if (other) {
		switch (other) {
		case HYPOTHERMIA:
			p = "died of hypothermia";
			break;
		case STARVATION:
			p = "died of starvation";
			break;
		case POISON_DART:
			p = "killed by a dart";
			break;
		case QUIT:
			p = "quit";
			break;
		}
		(void)snprintf(buf, sizeof(buf), "%s", p);
	} else {
		int idx = mon_index(monster->m_char);
		(void)snprintf(buf, sizeof(buf), "killed by %s%s",
		    is_vowel(m_names[idx][0]) ? "an " : "a ", m_names[idx]);
	}
	snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), " with %ld gold",
	    rogue.gold);
	if ((!other) && show_skull) {
		clear();
		mvaddstr_rogue(4, 32, "__---------__");
		mvaddstr_rogue(5, 30, "_~             ~_");
		mvaddstr_rogue(6, 29, "/                 \\");
		mvaddstr_rogue(7, 28, "~                   ~");
		mvaddstr_rogue(8, 27, "/                     \\");
		mvaddstr_rogue(9, 27, "|    XXXX     XXXX    |");
		mvaddstr_rogue(10, 27, "|    XXXX     XXXX    |");
		mvaddstr_rogue(11, 27, "|    XXX       XXX    |");
		mvaddstr_rogue(12, 28, "\\         @         /");
		mvaddstr_rogue(13, 29, "--\\     @@@     /--");
		mvaddstr_rogue(14, 30, "| |    @@@    | |");
		mvaddstr_rogue(15, 30, "| |           | |");
		mvaddstr_rogue(16, 30, "| vvVvvvvvvvVvv |");
		mvaddstr_rogue(17, 30, "|  ^^^^^^^^^^^  |");
		mvaddstr_rogue(18, 31, "\\_           _/");
		mvaddstr_rogue(19, 33, "~---------~");
		center(21, nick_name);
		center(22, buf);
	} else {
		message(buf, 0);
	}
	message("", 0);
	put_scores(monster, other);
}
#endif /* ORIGINAL */

/*
 * win
 * ゲームクリア時の処理を行う
 */
void
win(void)
{
#if !defined(ORIGINAL)
	int i;
# define ________ 0x00
# define _______O 0x01
# define ____O___ 0x08
# define ____O_O_ 0x0a
# define ____OO_O 0x0d
# define __O_____ 0x20
# define __O_O___ 0x28
# define __O_O__O 0x29
# define _OOO___O 0x71
# define _OOOO__O 0x79
# define _OOOO_O_ 0x7a
# define O_______ 0x80
# define O_____O_ 0x82
# define O___O___ 0x88
# define O___O__O 0x89
# define O___O_O_ 0x8a
# define O___O_OO 0x8b
# define O__OOO__ 0x9c
# define O__OOOO_ 0x9e
# define O_O___O_ 0xa2
# define OO______ 0xc0
# define OO_____O 0xc1
# define OO___OO_ 0xc6
# define OO__O___ 0xc8
# define OOO_____ 0xe0
	static int ban[7][8] = {
		{O___O___, ________, ____O___, O_______, ____O___, _______O,
                 OO__O___, __O_____},
		{O___O___, ________, ____OO_O, O_______, ____O___, ________,
                 O___O___, __O_____},
		{O___O__O, OO__O___, O___O_O_, O__OOO__, _OOOO__O, OO______,
                 O__OOO__, __O_____},
		{_OOOO_O_, __O_O___, O___O___, O_____O_, O___O_O_, __O_____,
                 O___O___, __O_____},
		{____O_O_, __O_O___, O___O___, O__OOOO_, O___O_OO, OOO_____,
                 O___O___, __O_____},
		{O___O_O_, __O_O__O, O___O___, O_O___O_, O___O_O_, ________,
                 O___O__O, ________},
		{_OOO___O, OO___OO_, O___O___, O__OOOO_, _OOOO__O, OO_____O,
                 OO___OO_, __O_____}
        };
#endif /* not ORIGINAL */

	unwield(rogue.weapon); /* disarm and relax */
	unwear(rogue.armor);
	un_put_on(rogue.left_ring);
	un_put_on(rogue.right_ring);

	clear();
#if !defined(ORIGINAL)
	for (i = 0; i < 7; i++) {
		mvaddbanner(i + 6, ROGUE_COLUMNS / 2 - 30, ban[i]);
	}
	/*		mvaddbanner(i+6, 10, ban[i]);*/
	center(15, mesg[182]);
	center(16, mesg[183]);
	center(17, mesg[184]);
	center(18, mesg[185]);
# if defined(COLOR)
	standend();
# endif /* COLOR */
#else   /* ORIGINAL */
	mvaddstr_rogue(10, 11,
	    "@   @  @@@   @   @      @  @  @   @@@   @   @   @");
	mvaddstr_rogue(11, 11,
	    " @ @  @   @  @   @      @  @  @  @   @  @@  @   @");
	mvaddstr_rogue(12, 11,
	    "  @   @   @  @   @      @  @  @  @   @  @ @ @   @");
	mvaddstr_rogue(13, 11, "  @   @   @  @   @      @  @  @  @   @  @  @@");
	mvaddstr_rogue(14, 11,
	    "  @    @@@    @@@        @@ @@    @@@   @   @   @");
	mvaddstr_rogue(17, 11,
	    "Congratulations,  you have  been admitted  to  the");
	mvaddstr_rogue(18, 11,
	    "Fighters' Guild.   You return home,  sell all your");
	mvaddstr_rogue(19, 11,
	    "treasures at great profit and retire into comfort.");
#endif  /* ORIGINAL */
	message("", 0);
	message("", 0);
	id_all();
	sell_pack();
	put_scores((object *)0, WIN);
}

/*
 * mvaddbanner
 * 勝利バナーの1行を描画する
 */
#if !defined(ORIGINAL)
void
mvaddbanner(int row, int col, int *ban)
{
	int i;
# if defined(COLOR)
	int rev = ' ' | (GREEN_REVERSE << 8);
# endif /* COLOR */

	move(row, col);
	for (i = 0; i < 59; i++) {
		if (ban[i >> 3] & (0x80 >> (i & 7))) {
# if defined(COLOR)
			addch_rogue(rev);
# else  /* not COLOR */
			addch_rogue('@');
# endif /* not COLOR */
		} else {
			addch_rogue(' ');
		}
	}
}
#endif /* not ORIGINAL */

/*
 * quit
 * ゲームの終了確認を行う
 */
void
quit(bool from_intrpt)
{
	/* メッセージ行は日本語を含むので、画面の文字ではなく
	 * 表示中のメッセージの文字列を退避する */
	char saved_msg[MAX_MESG_BUFFER_SIZE];
	short orow = 0,
	      ocol = 0; /* 初期化されず使われている変数のため 0 を代入 */
	bool mc = false;

	md_ignore_signals();

	if (from_intrpt) {

		orow = rogue.row;
		ocol = rogue.col;
		mc = msg_cleared;
		(void)snprintf(saved_msg, sizeof(saved_msg), "%s", msg_line);
	}
	check_message();
	message("ゲームを終了してよいのですか？", 1);
	if (rgetchar() != 'y') {
		md_heed_signals();
		check_message();
		if (from_intrpt) {
			redraw_message(saved_msg, mc);
			move(orow, ocol);
			refresh();
		}
		return;
	}
	if (from_intrpt) {
		clean_up(mesg[12]); /* byebye_string */
	}
	check_message();
	killed_by((object *)0, QUIT);
}

/*
 * put_scores
 * スコアファイルの読み書きとランキング表示を行う
 */
void
put_scores(object *monster, short other)
{
	short i, n, ne, rank;
#if !defined(TOPSCO)
	short found_pos;
#endif /* not TOPSCO */
	char scores[10][SCORE_ENTRY_SIZE], n_names[10][30];
	char *p, buf[ROGUE_PATH_MAX], file[ROGUE_PATH_MAX];
	FILE *fp;

	fp = NULL;
	if ((!game_dir || !*game_dir) && (p = md_ghome()) != NULL) {
		size_t hlen = strlen(p);
		const char *slash = (hlen > 0 && p[hlen - 1] != '/') ? "/" : "";
		snprintf(file, sizeof(file), "%s%s%s", p, slash, score_file);
		if ((fp = fopen(file, "rb+")) == NULL) {
			fp = fopen(file, "wb+");
		}
	}
	if (fp == NULL) {
		snprintf(file, sizeof(file), "%s", score_file);
		if ((fp = fopen(file, "rb+")) == NULL) {
			fp = fopen(file, "wb+");
		}
	}
	if (fp == NULL) {
		message(mesg[186], 0);
		sf_error();
	}
	(void)xxx(1);
	for (i = 0; i < 10; i++) {
		if ((n = fread(scores[i], sizeof(char), SCORE_ENTRY_SIZE - 2,
			 fp)) == 0) {
			break;
		}
		if (n < SCORE_ENTRY_SIZE - 2) {
			sf_error();
		}
		xxxx(scores[i], SCORE_ENTRY_SIZE - 2);
		/* 壊れたファイルでも以降の文字列処理が終端を越えないようにする
		 */
		scores[i][SCORE_ENTRY_SIZE - 2] = '\0';
		scores[i][SCORE_ENTRY_SIZE - 1] = '\0';
		if ((n = fread(n_names[i], sizeof(char), 30, fp)) < 30) {
			sf_error();
		}
		xxxx(n_names[i], 30);
		n_names[i][29] = '\0';
	}
	fclose(fp);
	ne = i;

#if !defined(TOPSCO)
	found_pos = -1;
	for (i = 0; i < ne && !score_only; i++) {
		if (name_cmp(scores[i] + 15, login_name)) {
			continue;
		}
		for (p = scores[i] + 5; *p == ' '; p++)
			continue;
		if (rogue.gold > lget_number(p)) {
			found_pos = i;
		} else {
			score_only = true;
		}
	}
	if (found_pos != -1) {
		ne--;
		for (i = found_pos; i < ne; i++) {
			(void)strcpy(scores[i], scores[i + 1]);
			(void)strcpy(n_names[i], n_names[i + 1]);
		}
	}
#endif /* not TOPSCO */
	rank = 10;
	if (!score_only) {
		for (i = 0; i < ne; i++) {
			for (p = scores[i] + 5; *p == ' '; p++)
				continue;
			if (rogue.gold <= lget_number(p)) {
				continue;
			}
			rank = i;
			break;
		}
		if (ne == 0) {
			rank = 0;
		} else if (ne < 10 && rank == 10) {
			rank = ne;
		}
		if (rank < 10) {
			insert_score(scores, n_names, nick_name, rank, ne,
			    monster, other);
			if (ne < 10) {
				ne++;
			}
		}
	}

	md_ignore_signals();
	clear();
	mvaddstr_rogue(3, 20, mesg[187]);
	mvaddstr_rogue(6, 0, mesg[188]);
#if defined(COLOR)
	standend();
#endif /* COLOR */
	for (i = 0; i < ne; i++) {
		scores[i][1] = (i == 9) ? '1' : ' ';
		scores[i][2] = (i == 9) ? '0' : '1' + i;
		nickize(buf, scores[i], n_names[i]);
		if (i == rank) {
			attron(A_REVERSE);
			mvaddstr_rogue(i + 8, 0, buf);
			attroff(A_REVERSE);
		} else {
			mvaddstr_rogue(i + 8, 0, buf);
		}
	}
	refresh();
	if (rank < 10) {
		if ((fp = fopen(file, "wb")) == NULL) {
			message(mesg[186], 0);
			sf_error();
		}
		bool write_failed = false;

		(void)xxx(1);
		for (i = 0; i < ne; i++) {
			xxxx(scores[i], SCORE_ENTRY_SIZE - 2);
			if (fwrite(scores[i], sizeof(char),
				SCORE_ENTRY_SIZE - 2,
				fp) != SCORE_ENTRY_SIZE - 2) {
				write_failed = true;
			}
			xxxx(n_names[i], 30);
			if (fwrite(n_names[i], sizeof(char), 30, fp) != 30) {
				write_failed = true;
			}
		}
		if (fclose(fp) == EOF) {
			write_failed = true;
		}
		if (write_failed) {
			sf_error();
		}
	}
	message("", 0);
	clean_up("");
}

/*
 * trim_broken_utf8_tail
 * バイト数で切り詰めた文字列の末尾に残った途中までの UTF-8 文字を取り除く
 */
static void
trim_broken_utf8_tail(char *s)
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

/*
 * insert_score
 * スコアをランキングの指定位置に挿入する
 */
void
insert_score(char scores[][SCORE_ENTRY_SIZE], char n_names[][30], char *n_name,
    short rank, short n, object *monster, int other)
{
	short i;
	char *p = NULL; /* 初期化されず使用される自動変数を初期化します。 */
	char buf[MAX_MESG_BUFFER_SIZE];

	if (n > 0) {
		for (i = n; i > rank; i--) {
			if ((i < 10) && (i > 0)) {
				(void)strcpy(scores[i], scores[i - 1]);
				(void)strcpy(n_names[i], n_names[i - 1]);
			}
		}
	}
	snprintf(buf, sizeof(buf), " %2d   %6ld   %s: ", rank + 1, rogue.gold,
	    login_name);

	if (other != WIN) {
		if (has_amulet()) {
			snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf),
			    "%s", mesg[189]);
		}
		snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%s",
		    mesg[190]);
		znum(buf + strlen(buf), cur_level, 0);
		snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%s",
		    mesg[191]);
	}
	if (other) {
		switch (other) {
		case HYPOTHERMIA:
			p = mesg[192];
			break;
		case STARVATION:
			p = mesg[193];
			break;
		case POISON_DART:
			p = mesg[194];
			break;
		case QUIT:
			p = mesg[195];
			break;
		case WIN:
			p = mesg[196];
			break;
		}
		snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%s", p);
	} else {
		snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%s%s",
		    m_names[mon_index(monster->m_char)], mesg[197]);
	}
	snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "。");
	/* 表示幅79カラムに切り詰め、残りをスペースで埋める */
	{
		int dw = utf8_display_width(buf);
		if (dw > 79) {
			/* 表示幅79に収まる位置でUTF-8を壊さず切り詰める */
			int w = 0;
			size_t pos = 0;
			size_t len = strlen(buf);
			while (pos < len) {
				utf8_int32_t cp;
				utf8_int8_t *next = utf8codepoint(
				    (utf8_int8_t *)buf + pos, &cp);
				int cw = wcwidth(cp);
				if (cw < 0)
					cw = 0;
				if (w + cw > 79)
					break;
				w += cw;
				pos = next - (utf8_int8_t *)buf;
			}
			buf[pos] = 0;
			dw = w;
		}
		for (i = strlen(buf); dw < 79; i++, dw++) {
			buf[i] = ' ';
		}
		buf[i] = 0;
	}
	(void)snprintf(scores[rank], SCORE_ENTRY_SIZE, "%s", buf);
	(void)strncpy(n_names[rank], n_name, 29);
	n_names[rank][29] = '\0';
	trim_broken_utf8_tail(n_names[rank]);
}

/*
 * is_vowel
 * 文字が母音かどうか判定する
 */
int
is_vowel(short ch)
{
	return ((ch == 'a') || (ch == 'e') || (ch == 'i') || (ch == 'o') ||
		(ch == 'u'));
}

/*
 * sell_pack
 * 所持品を売却しゴールドに換算する
 */
void
sell_pack(void)
{
	object *obj;
	short row = 2, val;
	char buf[256];

	obj = rogue.pack.next_object;

	clear();
	mvaddstr_rogue(1, 0, mesg[198]);

	while (obj) {
		if (obj->what_is != FOOD) {
			obj->identified = 1;
			val = get_value(obj);
			rogue.gold += val;

			if (row < ROGUE_LINES) {
				snprintf(buf, sizeof(buf), "%5d      ", val);
				get_desc(obj, buf + 11, sizeof(buf) - 11, 1);
				mvaddstr_rogue(row++, 0, buf);
			}
		}
		obj = obj->next_object;
	}
	refresh();
	if (rogue.gold > MAX_GOLD) {
		rogue.gold = MAX_GOLD;
	}
	message("", 0);
}

/*
 * get_value
 * アイテムの売却価格を算出する
 */
int
get_value(object *obj)
{
	short wc;
	int val;

	wc = obj->which_kind;

	switch (obj->what_is) {
	case WEAPON:
		val = id_weapons[wc].value;
		if ((wc == ARROW) || (wc == DAGGER) || (wc == SHURIKEN) ||
		    (wc == DART)) {
			val *= obj->quantity;
		}
		val += (obj->d_enchant * 85) + (obj->hit_enchant * 85);
		break;
	case ARMOR:
		val = id_armors[wc].value + (obj->d_enchant * 75);
		if (obj->is_protected) {
			val += 200;
		}
		break;
	case WAND:
		val = id_wands[wc].value * (obj->class + 1);
		break;
	case SCROL:
		val = id_scrolls[wc].value * obj->quantity;
		break;
	case POTION:
		val = id_potions[wc].value * obj->quantity;
		break;
	case AMULET:
		val = 5000;
		break;
	case RING:
		val = id_rings[wc].value * (obj->class + 1);
		break;
	default:
		val = 10;
	}
	if (val <= 0) {
		val = 10;
	}
	return val;
}

/*
 * id_all
 * 全アイテムを識別済みにする
 */
void
id_all(void)
{
	short i;

	for (i = 0; i < SCROLS; i++) {
		id_scrolls[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < WEAPONS; i++) {
		id_weapons[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < ARMORS; i++) {
		id_armors[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < WANDS; i++) {
		id_wands[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < POTIONS; i++) {
		id_potions[i].id_status = IDENTIFIED;
	}
}

/*
 * name_cmp
 * スコアエントリのログイン名を比較する
 */
#if !defined(TOPSCO)
int
name_cmp(char *s1, char *s2)
{
	char *p;
	int r;

	/* ':' は ASCII なので UTF-8 の多バイト文字の途中には現れない */
	if (!(p = strchr(s1, ':'))) {
		return strcmp(s1, s2);
	}
	*p = 0;
	r = strcmp(s1, s2);
	*p = ':';
	return r;
}
#endif /* TOPSCO */

/*
 * xxxx
 * バッファを擬似乱数で暗号化・復号する
 */
void
xxxx(char *buf, short n)
{
	short i;
	char c; /* char is already defined to be unsigned */

	for (i = 0; i < n; i++) {

		/* It does not matter if accuracy is lost during this assignment
		 */
		c = (char)xxx(0);

		buf[i] ^= c;
	}
}

/*
 * xxx
 * スコア暗号化用の擬似乱数を生成する
 */
long
xxx(bool st)
{
	static long f, s;
	long r;

	if (st) {
		f = 37;
		s = 7;
		return (0L);
	}
	r = ((f * s) + 9337) % 8887;
	f = s;
	s = r;
	return r;
}

/*
 * nickize
 * スコア行のログイン名をニックネームに置換する
 */
void
nickize(char *buf, char *score, char *n_name)
{
	short i = 15, j;

	if (!n_name[0]) {
		(void)snprintf(buf, SCORE_ENTRY_SIZE, "%s", score);
		return;
	}
	(void)strncpy(buf, score, 16);

	while (score[i] && score[i] != ':') {
		i++;
	}

	j = 15;
	j += snprintf(buf + j, SCORE_ENTRY_SIZE - j, "%s", n_name);
	while (score[i] && j < SCORE_ENTRY_SIZE - 1) {
		buf[j++] = score[i++];
	}
	buf[j] = 0;
}

/*
 * center
 * 文字列を画面中央に表示する
 */
void
center(short row, char *buf)
{
	short margin;

	margin = ((ROGUE_COLUMNS - utf8_display_width(buf)) / 2);
	mvaddstr_rogue(row, margin, buf);
}

/*
 * sf_error
 * スコアファイルのエラーを処理し終了する
 */
void
sf_error(void)
{
	message("", 1);
	clean_up(mesg[199]);
}
