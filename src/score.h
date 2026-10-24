#ifndef SCORE_H
#define SCORE_H

typedef struct obj object;

extern void killed_by(object *monster, short other);
extern void win(void);
extern void mvaddbanner(int row, int col, int *ban);
extern void quit(bool from_intrpt);
extern void put_scores(object *monster, short other);
extern void insert_score(char scores[][SCORE_ENTRY_SIZE], char n_names[][30],
    char *n_name, short rank, short n, object *monster, int other);
extern int is_vowel(short ch);
extern void sell_pack(void);
extern int get_value(object *obj);
extern void id_all(void);
extern void xxxx(char *buf, short n);
extern long xxx(bool st);
extern void nickize(char *buf, char *score, char *n_name);
extern int name_cmp(char *s1, char *s2);
extern void center(short row, char *buf);
extern void sf_error(void);

#endif /* not SCORE_H */
