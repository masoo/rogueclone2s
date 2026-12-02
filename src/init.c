/*
 * init.c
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
#include <getopt.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "utf8.h"

#include "display.h"
#include "init.h"
#include "invent.h"
#include "machdep.h"
#include "main.h"
#include "message.h"
#include "object.h"
#include "pack.h"
#include "random.h"
#include "ring.h"
#include "rogue.h"
#include "save.h"
#include "score.h"

utf8_int8_t login_name[MAX_USER_NAME_LENGTH];
utf8_int8_t *nick_name = "";
char *rest_file = 0;
bool cant_int = false, did_int = false, score_only = false, init_curses = false;
bool save_is_interactive = true;
bool show_skull = true;
bool ask_quit = true;
bool pass_go = true;
bool do_restore = false;
char org_dir[ROGUE_PATH_MAX], *game_dir = "";
bool use_color = true;
char *error_file = "rogue.esave";
volatile sig_atomic_t error_save_requested = 0;

extern char *fruit;
extern char *save_file;
extern short party_room, party_counter;
extern bool jump;

/*
 * init
 * ゲームの初期化処理を行う
 */
int
init(int argc, char *argv[])
{
	utf8_int8_t *pn;
	int seed;
	WINDOW *main_window;

	if (getcwd(org_dir, sizeof(org_dir)) == NULL) {
		org_dir[0] = '\0';
	}
	do_args(argc, argv);
	do_opts();

	/* save_file が未設定ならデフォルトを設定 */
	if (!save_file || !*save_file) {
		char *home = md_ghome();
		if (home) {
			static char default_save[ROGUE_PATH_MAX];
			size_t hlen = strlen(home);
			const char *slash =
			    (hlen > 0 && home[hlen - 1] != '/') ? "/" : "";
			snprintf(default_save, sizeof(default_save),
			    "%s%s.rogue.save", home, slash);
			save_file = default_save;
		}
	}

	pn = md_gln();
	if ((!pn) || (strlen(pn) >= 30)) {
		clean_up(mesg[13]);
	}
	(void)strcpy(login_name, pn);
	if (!nick_name[0]) {
		nick_name = login_name;
	}

	/* init curses */
	md_setup_console();
	main_window = initscr();
	if (main_window == NULL) {
		return 1;
	}
	init_color_attr();

	if ((LINES < ROGUE_LINES) || (COLS < ROGUE_COLUMNS)) {
		clean_up(mesg[14]);
	}

	start_window();
	init_curses = true;
	md_heed_signals();

	if (score_only) {
		message("", 0); /* by Yasha */
		put_scores((object *)0, 0);
	}
	seed = md_gseed();
	(void)srrandom(seed);
	if (do_restore && save_file && *save_file) {
		rest_file = save_file;
	}
	if (rest_file) {
		restore(rest_file);
		return (1);
	}
	mix_colors();
	get_wand_and_ring_materials();
	make_scroll_titles();

	level_objects.next_object = 0;
	level_monsters.next_monster = 0;
	player_init();
	party_counter = get_rand(1, PARTY_TIME);
	ring_stats(0);
	return 0;
}

/*
 * player_init
 * プレイヤーの初期装備を設定する
 */
void
player_init(void)
{
	object *obj;

	rogue.pack.next_object = 0;

	obj = alloc_object();
	get_food(obj, 1);
	(void)add_to_pack(obj, &rogue.pack, 1);

	obj = alloc_object(); /* initial armor */
	obj->what_is = ARMOR;
	obj->which_kind = RINGMAIL;
	obj->class = RINGMAIL + 2;
	obj->is_protected = 0;
	obj->d_enchant = 1;
	(void)add_to_pack(obj, &rogue.pack, 1);
	do_wear(obj);

	obj = alloc_object(); /* initial weapons */
	obj->what_is = WEAPON;
	obj->which_kind = MACE;
	obj->damage = "2d3";
	obj->hit_enchant = obj->d_enchant = 1;
	obj->identified = 1;
	(void)add_to_pack(obj, &rogue.pack, 1);
	do_wield(obj);

	obj = alloc_object();
	obj->what_is = WEAPON;
	obj->which_kind = BOW;
	obj->damage = "1d2";
	obj->hit_enchant = 1;
	obj->d_enchant = 0;
	obj->identified = 1;
	(void)add_to_pack(obj, &rogue.pack, 1);

	obj = alloc_object();
	obj->what_is = WEAPON;
	obj->which_kind = ARROW;
	obj->quantity = get_rand(25, 35);
	obj->damage = "1d2";
	obj->hit_enchant = 0;
	obj->d_enchant = 0;
	obj->identified = 1;
	(void)add_to_pack(obj, &rogue.pack, 1);
}

/*
 * clean_up
 * 画面を復元しゲームを終了する
 */
void
clean_up(char *estr)
{
	if (save_is_interactive) {
		if (init_curses) {
			move(ROGUE_LINES - 1, 0);
			clrtoeol();
			refresh();
			stop_window();
		}
		endwin();
		printf("\r\n");
		printf("%s", estr);
		printf("\r\n");
	}
	md_exit(0);
}

/*
 * start_window
 * curses のウィンドウ設定を行う
 */
void
start_window(void)
{
	raw();
	crmode();
	noecho();
#if !defined(BAD_NONL)
	nonl();
#endif               /* Not BAD_NONL */
	curs_set(0); /* カーソルを非表示にする */
}

/*
 * stop_window
 * curses のウィンドウを終了する
 */
void
stop_window(void)
{
	endwin();
}

/*
 * byebye
 * SIGHUP シグナルのハンドラ
 */
void
byebye(int sig)
{
	md_ignore_signals();
	if (ask_quit) {
		quit(1);
	} else {
		clean_up(mesg[12]); /* byebye_string */
	}
	md_heed_signals();
}

/*
 * onintr
 * SIGINT シグナルのハンドラ
 */
void
onintr(int sig)
{
	md_ignore_signals();
	if (cant_int) {
		did_int = true;
	} else {
		check_message();
		message(mesg[15], 1);
	}
	md_heed_signals();
}

/*
 * error_save
 * SIGQUIT/SIGILL 等のシグナルで緊急セーブを要求する
 */
void
error_save(int sig)
{
	error_save_requested = 1;
}

/*
 * do_args
 * コマンドライン引数を解析する
 */
void
do_args(int argc, char *argv[])
{
	int ch;
	char *option_strings;
	extern int optind;

	option_strings = "sr";

	while ((ch = getopt(argc, argv, option_strings)) != EOF) {
		switch (ch) {
		case 's':
			score_only = true;
			break;
		case 'r':
			do_restore = true;
			break;
		case '?':
		default:
			usage();
			break;
		}
	}

	argc -= optind;
	argv += optind;
	if (argc >= 3 || argc == 0) {
		usage();
		return;
	}

	if (read_mesg(argv[0])) {
		exit(1);
	}
	if (argc == 2) {
		rest_file = argv[1];
	}
}

opt envopt[] = {
	{  "askquit",   &ask_quit,       NULL, 0, 0},
        {     "jump",       &jump,       NULL, 0, 0},
	{   "passgo",    &pass_go,       NULL, 0, 0},
#if !defined(ORIGINAL)
	{"tombstone", &show_skull,       NULL, 0, 0},
#else  /* Not ORIGINAL */
	{"skull", &show_skull, NULL, 0, 0},
#endif  /* ORIGINAL */
#if defined(COLOR)
	{    "color",  &use_color,       NULL, 0, 0},
#endif  /* COLOR */
	{    "fruit",        NULL,     &fruit, 0, 0},
        {     "file",        NULL, &save_file, 0, 0},
	{     "name",        NULL, &nick_name, 0, 1},
        {"directory",        NULL,  &game_dir, 0, 0},
#if defined(COLOR)
	{      "map",        NULL, &color_str, 0, 0},
#endif  /* COLOR */
	{       NULL,        NULL,       NULL, 0, 0}
};

char *optdesc[] = {"終了するかどうか確認をとる", "移動中の表示を行わない",
	"通路の角で止まらずに進む",
#if !defined(ORIGINAL)
	"ゲーム終了時に墓標を表示する",
#else  /* Not ORIGINAL */
	"ゲーム終了時に骸骨を表示する",
#endif /* ORIGINAL */
#if defined(COLOR)
	"キャラクターをカラーで表示する",
#endif /* COLOR */
	mesg[16], "セーブファイル名", "ニックネーム", "ゲームディレクトリー名",
#if defined(COLOR)
	"キャラクターの表示色マッピング",
#endif /* COLOR */
	NULL};

/*
 * do_opts
 * 対象となる環境変数を取得し解析にまわす
 */
void
do_opts(void)
{
	char *ep, *p;
	char envname[10];
	char envbuf[BUFSIZ];

	strcpy(envname, "ROGUEOPT?");
	int envoff = 0;
	envbuf[0] = 0;
	for (p = "S123456789"; *p; p++) {
		envname[8] = *p;
		if ((ep = getenv(envname))) {
			envoff += snprintf(envbuf + envoff,
			    sizeof(envbuf) - envoff, ",%s", ep);
			if (envoff >= (int)sizeof(envbuf) - 1)
				break;
		}
	}
	set_opts(envbuf);
}

/*
 * set_opts
 * 対象となる環境変数の字句解析・値の格納を行う
 */
void
set_opts(char *env)
{
	short not;
	char *ep, *p;
	opt *op;
	char optname[20];
	char *old_dir = game_dir;

	if (*env == 0) {
		return;
	}
	ep = env;
	for (;;) {
		while (*ep == ' ' || *ep == ',') {
			ep++;
		}

		if (*ep == 0) {
			break;
		}

		not = 0;
		if (!strncmp("no", ep, 2) || !strncmp("NO", ep, 2)) {
			not = 1;
			ep += 2;
		}
		p = optname;
		while (*ep && *ep != ',' && *ep != '=' && *ep != ':') {
			char c =
			    (*ep >= 'A' && *ep <= 'Z') ? *ep - 'A' + 'a' : *ep;
			/* 収まらない分は読み飛ばす */
			if (p < optname + sizeof(optname) - 1) {
				*p++ = c;
			}
			ep++;
		}
		*p = 0;
		/* 名前が空だと前方一致で全オプションに一致するので読み飛ばす */
		if (optname[0] == 0) {
			while (*ep && *ep != ',') {
				ep++;
			}
			continue;
		}
		for (op = envopt; op->name; op++) {
			if (strncmp(op->name, optname, strlen(optname))) {
				continue;
			}
			if (op->bp) {
				*(op->bp) = !not;
			}
			if (op->cp && (*ep == '=' || *ep == ':')) {
				env_get_value(op->cp, ep + 1, op->ab, op->nc);
			}
		}

		while (*ep && *ep != ',') {
			ep++;
		}
	}

	/* ゲームディレクトリーが設定されたときだけ移動する。相対パスは
	 * 起動時のディレクトリーからたどるので、ゲーム中に options() から
	 * 呼ばれたときのためにいったん起動時のディレクトリーへ戻る */
	if (game_dir != old_dir) {
		if (*org_dir) {
			if (chdir(org_dir) == -1)
				clean_up("ディレクトリを変更できません。");
		}
		if (game_dir && *game_dir) {
			if (chdir(game_dir) == -1)
				clean_up("ディレクトリを変更できません。");
		}
	}
}

/*
 * env_get_value
 * 取得した環境変数の値を変数に格納する
 */
void
env_get_value(char **s, char *e, bool add_blank, bool no_colon)
{
	int i = 0;
	char *t;

	t = e;

	while ((*e) && (*e != ',')) {
		/* UTF-8 のマルチバイト文字は読み飛ばす。途切れた文字で
		 * 終端や区切りを越えないよう 1 バイトずつ確かめる */
		if ((unsigned char)*e & 0x80) {
			size_t cpsize = utf8codepointcalcsize(e);
			/* ASCII と同じく 30 バイトで打ち切る。文字の途中では
			 * 切らない */
			if (i + cpsize > 30) {
				break;
			}
			while (cpsize-- > 0 && *e && *e != ',') {
				e++;
				i++;
			}
			continue;
		}
		if (*e == ':' && no_colon) {
			*e = ';'; /* ':' reserved for score file purposes */
		}
		e++;
		if (++i >= 30) {
			break;
		}
	}

	/* 値入力 */
	if (!(*s = md_malloc(i + (add_blank ? 2 : 1)))) {
		clean_up(mesg[17]);
	}
	(void)strncpy(*s, t, i);
	if (add_blank) {
		(*s)[i++] = ' ';
	}
	(*s)[i] = '\0';
}
