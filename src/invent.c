/*
 * invent.c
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
#include <string.h>

#include "utf8.h"

#include "display.h"
#include "invent.h"
#include "message.h"
#include "object.h"
#include "pack.h"
#include "random.h"
#include "rogue.h"

#define swap_string(x, y) \
	{                 \
		t = x;    \
		x = y;    \
		y = t;    \
	}

bool is_wood[WANDS];

utf8_int8_t *wand_materials[WAND_MATERIALS] = {mesg[410], mesg[411], mesg[412],
	mesg[413], mesg[414], mesg[415], mesg[416], mesg[417], mesg[418],
	mesg[419], mesg[420], mesg[421], mesg[422], mesg[423], mesg[424],
	mesg[425], mesg[426], mesg[427], mesg[428], mesg[429], mesg[430],
	mesg[431], mesg[432], mesg[433], mesg[434], mesg[435], mesg[436],
	mesg[437], mesg[438], mesg[439]};

utf8_int8_t *gems[GEMS] = {mesg[440], mesg[441], mesg[442], mesg[443],
	mesg[444], mesg[445], mesg[446], mesg[447], mesg[448], mesg[449],
	mesg[450], mesg[451], mesg[452], mesg[453]};

char *syllables[MAXSYLLABLES] = {mesg[454], mesg[455], mesg[456], mesg[457],
	mesg[458], mesg[459], mesg[460], mesg[461], mesg[462], mesg[463],
	mesg[464], mesg[465], mesg[466], mesg[467], mesg[468], mesg[469],
	mesg[470], mesg[471], mesg[472], mesg[473], mesg[474], mesg[475],
	mesg[476], mesg[477], mesg[478], mesg[479], mesg[480], mesg[481],
	mesg[482], mesg[483], mesg[484], mesg[485], mesg[486], mesg[487],
	mesg[488], mesg[489], mesg[490], mesg[491], mesg[492], mesg[493]};

extern bool wizard;

char descs[ROGUE_LINES][MAX_MESG_BUFFER_SIZE]; /* multi-purpose screen saver */

/*
 * inventory
 * 持ち物一覧を表示する
 */
void
inventory(object *pack, unsigned short mask)
{
	object *obj;
	short i, j, maxlen, n;
	short row, col;
	char *p;
	char *msg = "  ＝スペースを押してください＝";
	short len = 30;

	if (!(obj = pack->next_object)) {
		message(mesg[26], 0);
		return;
	}
#define Protected(obj) ((obj->what_is & ARMOR) && obj->is_protected)
nextpage:
	i = 0;
	maxlen = len;
	while (obj && i < ROGUE_LINES - 2) {
		if (obj->what_is & mask) {
			p = descs[i];
			*p++ = ' ';
			*p++ = obj->ichar;
			*p++ = Protected(obj) ? '}' : ')';
			*p++ = ' ';
			get_desc(obj, p, sizeof(descs[i]) - 4, 0);
			if ((n = utf8_display_width(descs[i])) > maxlen) {
				maxlen = n;
			}
			i++;
		}
		obj = obj->next_object;
	}
	(void)utf8cpy(descs[i++], msg);

	if (i == 0) {
		return;
	}

	col = ROGUE_COLUMNS - (maxlen + 2);
	for (row = 0; row < i; row++) {
		if (row > 0) {
			for (j = col; j < ROGUE_COLUMNS; j++) {
				descs[row - 1][j - col] = mvinch_rogue(row, j);
			}
			descs[row - 1][j - col] = 0;
		}
		mvaddstr_rogue(row, col, descs[row]);
		clrtoeol();
	}
	refresh();
	wait_for_ack();

	move(0, 0);
	clrtoeol();
#if defined(COLOR)
	for (j = 1; j < i; j++) {
		move(j, col);
		for (p = descs[j - 1]; *p; p++) {
			addch_rogue(*p);
		}
	}
#else  /* not COLOR */
	for (j = 1; j < i; j++) {           /* by Yasha */
		move(j, col);               /* by Yasha */
		clrtoeol();                 /* by Yasha */
		addstr_rogue(descs[j - 1]); /* by Yasha */
	} /* by Yasha */
	move(ROGUE_LINES - 1, 0); /* by Yasha */
	clrtoeol();               /* by Yasha */
	print_stats(STAT_ALL);    /* by Yasha */
#endif /* not COLOR */

	if (obj) {
		goto nextpage;
	}
}

/*
 * mix_colors
 * 水薬の色をランダムに入れ替える
 */
void
mix_colors(void)
{
	utf8_int8_t *p;
	bool used[POTIONS];
	extern char *po_color[];

	for (int i = 0; i < POTIONS; i++) {
		used[i] = false;
	}
	for (int i = 0; i < POTIONS; i++) {
		int j;
		do {
			j = get_rand(0, POTIONS - 1);
		} while (used[j]);
		used[j] = true;
		p = id_potions[i].title;
		strncpy(id_potions[i].title, po_color[j], MAX_TITLE_LENGTH - 1);
		id_potions[i].title[MAX_TITLE_LENGTH - 1] = '\0';
	}
}

/*
 * make_scroll_titles
 * 巻き物の不確定名を作成する
 */
void
make_scroll_titles(void)
{
	utf8_int8_t char_left_bracket[] = u8"「";
	int char_left_bracket_size = utf8size(char_left_bracket);
	utf8_int8_t char_right_bracket[] = u8"」";

	for (int i = 0; i < SCROLS; i++) {
		int scroll_name_length = MAX_SCROLL_NAME_LENGTH;
		int sylls = get_rand(2, 5);
		utf8ncpy(id_scrolls[i].title, char_left_bracket,
		    char_left_bracket_size);
		scroll_name_length -= (char_left_bracket_size - 1);
		for (int j = 0; j < sylls; j++) {
			int s = get_rand(0, (MAXSYLLABLES - 1));
			int n = utf8size(syllables[s]);
			int len = utf8size(id_scrolls[i].title);
			if ((len - 1) + (n - 1) >= scroll_name_length - 1) {
				break;
			}
			utf8ncat(id_scrolls[i].title, syllables[s],
			    scroll_name_length);
			scroll_name_length -= (n - 1);
		}
		utf8ncat(id_scrolls[i].title, char_right_bracket,
		    scroll_name_length);
	}
}

/*
 * get_desc
 * アイテムの説明文を生成する
 */
void
get_desc(object *obj, char *desc, size_t desc_size, bool capitalized)
{
	char *item_name, *p;
	id *id_table;
	char more_info[32];
	short i;

	if (desc_size == 0)
		return;
	*desc = 0;
	if (obj->what_is == AMULET) {
		(void)snprintf(desc, desc_size, "%s", mesg[27]);
		return;
	}
	item_name = name_of(obj);
	if (obj->what_is == GOLD) {
		znum(desc, obj->quantity, 0);
		snprintf(desc + strlen(desc), desc_size - strlen(desc), "%s",
		    mesg[28]);
		return;
	}
	if (obj->what_is == WEAPON && obj->quantity > 1) {
		znum(desc, obj->quantity, 0);
		snprintf(desc + strlen(desc), desc_size - strlen(desc), "%s",
		    mesg[29]);
	} else if (obj->what_is == FOOD) {
		znum(desc, obj->quantity, 0);
		snprintf(desc + strlen(desc), desc_size - strlen(desc), "%s%s",
		    (obj->which_kind == RATION) ? mesg[30] : mesg[31],
		    item_name);
		goto ANA;
	} else if (obj->what_is != ARMOR && obj->quantity > 1) {
		znum(desc, obj->quantity, 0);
		snprintf(desc + strlen(desc), desc_size - strlen(desc), "%s",
		    mesg[32]);
	}
	id_table = get_id_table(obj);

	if (wizard) {
		goto ID;
	}
	if (obj->what_is & (WEAPON | ARMOR | WAND | RING)) {
		goto CHECK;
	}

	switch (id_table[obj->which_kind].id_status) {
	case UNIDENTIFIED:
	CHECK:
		switch (obj->what_is) {
		case SCROL:
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s%s%s", id_table[obj->which_kind].title, mesg[33],
			    item_name);
			break;
		case POTION:
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s%s", id_table[obj->which_kind].title, item_name);
			break;
		case WAND:
		case RING:
			if (obj->identified ||
			    (id_table[obj->which_kind].id_status ==
				IDENTIFIED)) {
				goto ID;
			}
			if (id_table[obj->which_kind].id_status == CALLED) {
				goto CALL;
			}
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s%s", id_table[obj->which_kind].title, item_name);
			break;
		case ARMOR:
			if (obj->identified) {
				goto ID;
			}
			(void)snprintf(desc, desc_size, "%s",
			    id_table[obj->which_kind].title);
			break;
		case WEAPON:
			if (obj->identified) {
				goto ID;
			}
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s", name_of(obj));
			break;
		}
		break;
	case CALLED:
	CALL:
		switch (obj->what_is) {
		case SCROL:
		case POTION:
		case WAND:
		case RING:
			p = id_table[obj->which_kind].title;
			/* ASCII文字で始まる場合はスペースを挿入する */
			if (*desc && *p >= ' ' && !((unsigned char)*p & 0x80)) {
				snprintf(desc + strlen(desc),
				    desc_size - strlen(desc), " ");
			}
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s%s%s", p, mesg[34], item_name);
			break;
		}
		break;
	case IDENTIFIED:
	ID:
		switch (obj->what_is) {
		case SCROL:
		case POTION:
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s%s", id_table[obj->which_kind].real, item_name);
			break;
		case RING:
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s", id_table[obj->which_kind].real);
			if (wizard || obj->identified) {
				if ((obj->which_kind == DEXTERITY) ||
				    (obj->which_kind == ADD_STRENGTH)) {
					strcpy(more_info, "（");
					znum(more_info, obj->class, 1);
					strcat(more_info, "）");
					snprintf(desc + strlen(desc),
					    desc_size - strlen(desc), "%s",
					    more_info);
				}
			}
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s", item_name);
			break;
		case WAND:
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s%s", id_table[obj->which_kind].real, item_name);
			if (wizard || obj->identified) {
				strcpy(more_info, "［");
				znum(more_info, obj->class, 0);
				strcat(more_info, "］");
				snprintf(desc + strlen(desc),
				    desc_size - strlen(desc), "%s", more_info);
			}
			break;
		case ARMOR:
			snprintf(desc, desc_size, "（");
			znum(desc + strlen(desc), obj->d_enchant, 1);
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "）%s", id_table[obj->which_kind].title);
			strcpy(more_info, "［");
			znum(more_info, get_armor_class(obj), 0);
			strcat(more_info, "］");
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "%s", more_info);
			break;
		case WEAPON:
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "（");
			znum(desc + strlen(desc), obj->hit_enchant, 1);
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "，");
			znum(desc + strlen(desc), obj->d_enchant, 1);
			snprintf(desc + strlen(desc), desc_size - strlen(desc),
			    "）%s", name_of(obj));
			break;
		}
		break;
	}
ANA:
	i = obj->in_use_flags;
	if (i & BEING_WIELDED) {
		p = mesg[35];
	} else if (i & BEING_WORN) {
		p = mesg[36];
	} else if (i & ON_LEFT_HAND) {
		p = mesg[37];
	} else if (i & ON_RIGHT_HAND) {
		p = mesg[38];
	} else {
		p = "";
	}
	snprintf(desc + strlen(desc), desc_size - strlen(desc), "%s", p);
}

/*
 * get_wand_and_ring_materials
 * 杖と指輪の不確定名を作成する
 */
void
get_wand_and_ring_materials(void)
{
	utf8_int8_t *p;
	bool used[WAND_MATERIALS];

	for (int i = 0; i < WAND_MATERIALS; i++) {
		used[i] = false;
	}
	for (int i = 0; i < WANDS; i++) {
		int j;
		do {
			j = get_rand(0, WAND_MATERIALS - 1);
		} while (used[j]);
		used[j] = true;
		p = id_wands[i].title;
		utf8cpy(p, wand_materials[j]);
		utf8cat(p, mesg[39]);
		is_wood[i] = (j > MAX_METAL);
	}
	for (int i = 0; i < GEMS; i++) {
		used[i] = false;
	}
	for (int i = 0; i < RINGS; i++) {
		int j;
		do {
			j = get_rand(0, GEMS - 1);
		} while (used[j]);
		used[j] = true;
		p = id_rings[i].title;
		utf8cpy(p, gems[j]);
		utf8cat(p, mesg[40]);
	}
}

/*
 * single_inv
 * 指定した持ち物の説明を表示する
 */
void
single_inv(short ichar)
{
	short ch;
	char *p;
	object *obj;
	char desc[MAX_MESG_BUFFER_SIZE];

	ch = ichar ? ichar : pack_letter(mesg[41], ALL_OBJECTS);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(mesg[42], 0);
		return;
	}
	p = desc;
	*p++ = ch;
	*p++ = ((obj->what_is & ARMOR) && obj->is_protected) ? '}' : ')';
	*p++ = ' ';
	get_desc(obj, p, sizeof(desc) - 3, 1);
	message(desc, 0);
}

/*
 * get_id_table
 * アイテム種別に対応する識別テーブルを返す
 */
id *
get_id_table(object *obj)
{
	switch (obj->what_is) {
	case SCROL:
		return id_scrolls;
	case POTION:
		return id_potions;
	case WAND:
		return id_wands;
	case RING:
		return id_rings;
	case WEAPON:
		return id_weapons;
	case ARMOR:
		return id_armors;
	}
	return ((id *)0);
}

/*
 * inv_armor_weapon
 * 装備中の武器または防具の情報を表示する
 */
void
inv_armor_weapon(bool is_weapon)
{
	if (is_weapon) {
		if (rogue.weapon) {
			single_inv(rogue.weapon->ichar);
		} else {
			message(mesg[43], 0);
		}
	} else {
		if (rogue.armor) {
			single_inv(rogue.armor->ichar);
		} else {
			message(mesg[44], 0);
		}
	}
}

struct dlist {
	short type, no;
	char *name, *real;
	char *sub;
} dlist[SCROLS + POTIONS + WANDS + RINGS + 4];

struct dobj {
	short type;
	char ch, max;
	char *name;
	id *id;
} dobj[] = {
	{SCROL, '?', SCROLS, mesg[3], id_scrolls},
	{POTION, '!', POTIONS, mesg[4], id_potions},
	{WAND, '/', WANDS, mesg[5], id_wands},
	{RING, '=', RINGS, mesg[8], id_rings},
        {0}
};

/*
 * discovered
 * 識別済みアイテムの一覧を表示する
 */
void
discovered(void)
{
	short i, j, n;
	short ch, maxlen, found;
	short row, col;
	struct dlist *dp, *enddp;
	struct dobj *op;
	char *p;
	char *msg = "  ＝スペースを押してください＝";
	short len = 30;

	message(mesg[45], 0);
	while (r_index("?!/=*\033", (ch = rgetchar()), 0) == -1) {
		sound_bell();
	}
	check_message();
	if (ch == '\033') {
		return;
	}

	found = 0;
	dp = dlist;
	for (op = dobj; op->type; op++) {
		if (ch != op->ch && ch != '*') {
			continue;
		}
		for (i = 0; i < op->max; i++) {
			j = op->id[i].id_status;
			if (j == IDENTIFIED || j == CALLED) {
				dp->type = op->type;
				dp->no = i;
				dp->name = op->name;
				if (wizard || j == IDENTIFIED) {
					dp->real = op->id[i].real;
					dp->sub = "";
				} else {
					dp->real = op->id[i].title;
					dp->sub = mesg[34];
				}
				found |= op->type;
				dp++;
			}
		}
		if ((found & op->type) == 0) {
			dp->type = op->type;
			dp->no = -1;
			dp->name = op->name;
			dp++;
		}
		dp->type = 0;
		dp++;
	}
	enddp = dp;

	if (found == 0) {
		message(mesg[46], 0);
		return;
	}

	dp = dlist;

nextpage:
	i = 0;
	maxlen = len;
	while (dp < enddp && i < ROGUE_LINES - 2) {
		p = descs[i];
		if (dp->type == 0) {
			p[0] = '\0';
		} else if (dp->no < 0) {
			(void)snprintf(p, sizeof(descs[i]), mesg[47], dp->name);
		} else {
			(void)snprintf(p, sizeof(descs[i]), "  %s%s%s",
			    dp->real, dp->sub, dp->name);
		}
		if ((n = utf8_display_width(p)) > maxlen) {
			maxlen = n;
		}
		i++;
		dp++;
	}

	if (i == 0 || (i == 1 && !descs[0][0])) {
		/*
		 * can be here only in 2nd pass (exactly one page)
		 */
		return;
	}

	snprintf(descs[i], sizeof(descs[i]), "%s", msg);
	i++;
	col = ROGUE_COLUMNS - (maxlen + 2);
	for (row = 0; row < i; row++) {
		if (row > 0) {
			for (j = col; j < ROGUE_COLUMNS; j++) {
				descs[row - 1][j - col] = mvinch_rogue(row, j);
			}
			descs[row - 1][j - col] = 0;
		}
		mvaddstr_rogue(row, col, descs[row]);
		clrtoeol();
	}
	refresh();
	wait_for_ack();

	move(0, 0);
	clrtoeol();
#if defined(COLOR)
	for (j = 1; j < i; j++) {
		move(j, col);
		for (p = descs[j - 1]; *p; p++) {
			addch_rogue(*p);
		}
	}
#else  /* not COLOR */
	for (j = 1; j < i; j++) {           /* by Yasha */
		move(j, col);               /* by Yasha */
		clrtoeol();                 /* by Yasha */
		addstr_rogue(descs[j - 1]); /* by Yasha */
	} /* by Yasha */
	move(ROGUE_LINES - 1, 0); /* by Yasha */
	clrtoeol();               /* by Yasha */
	print_stats(STAT_ALL);    /* by Yasha */
#endif /* not COLOR */

	if (dp < enddp) {
		goto nextpage;
	}
}

static const utf8_int8_t *_num[10] = {"０", "１", "２", "３", "４", "５", "６",
	"７", "８", "９"};

/*
 * znum
 * 数値から日本語の数字の文字列を生成する
 */
void
znum(char *buf, int n, int plus)
{
	char s[10], *p;

	while (*buf) {
		buf++;
	}
	if (plus && n >= 0) {
		utf8_int8_t char_plus[] = u8"＋";
		int char_size = utf8size(char_plus);
		utf8ncpy(buf, char_plus, char_size);
		buf += (char_size - 1);
	}
	sprintf(s, "%d", n);
	utf8_int8_t char_minus[] = u8"－";
	for (p = s; *p; p++) {
		if (*p == '-') {
			int char_size = utf8size(char_minus);
			utf8ncpy(buf, char_minus, char_size);
			buf += (char_size - 1);
		} else {
			int char_size = utf8size(_num[*p - '0']);
			utf8ncpy(buf, _num[*p - '0'], char_size);
			buf += (char_size - 1);
		}
	}
}
