#include <stdint.h>

#include "random.h"

/* 状態は 32 ビットの符号なし整数で持つ。long が 64 ビットの環境では
 * 符号付きの乗算や加算があふれて未定義動作になるため。
 * 取り出すのは下位 32 ビットだけなので、乱数列は従来と変わらない */

static uint32_t rntb[32] = {3, 0x9a319039, 0x32d9c024, 0x9b663182, 0x5da1f342,
	0xde3b81e0, 0xdf0a6fb5, 0xf103bc02, 0x48f340fb, 0x7449e56b, 0xbeb1dbb0,
	0xab5c5918, 0x946554fd, 0x8c2e680f, 0xeb3d799f, 0xb11ee0b7, 0x2d436b86,
	0xda672e2a, 0x1588ca88, 0xe369735d, 0x904f35f7, 0xd7158fd6, 0x6fa6f051,
	0x616e6b96, 0xac94efdc, 0x36413f93, 0xc622c298, 0xf5a42ab8, 0x8a88d77b,
	0xf5ad9d0e, 0x8999220b, 0x27fb47b9};

static uint32_t *fptr = &rntb[4];
static uint32_t *rptr = &rntb[1];
static uint32_t *state = &rntb[1];
static int rand_type = 3;
static int rand_deg = 31;
static int rand_sep = 3;
static uint32_t *end_ptr = &rntb[32];

void
srrandom(int x)
{
	int i;

	state[0] = (uint32_t)x;
	if (rand_type != 0) {
		for (i = 1; i < rand_deg; i++) {
			state[i] = 1103515245U * state[i - 1] + 12345U;
		}
		fptr = &state[rand_sep];
		rptr = &state[0];
		for (i = 0; i < 10 * rand_deg; i++) {
			(void)rrandom();
		}
	}
}

long
rrandom(void)
{
	long i;

	if (rand_type == 0) {
		state[0] = (state[0] * 1103515245U + 12345U) & 0x7fffffffU;
		i = (long)state[0];
	} else {
		*fptr += *rptr;
		i = (long)((*fptr >> 1) & 0x7fffffffU);
		if (++fptr >= end_ptr) {
			fptr = state;
			++rptr;
		} else {
			if (++rptr >= end_ptr) {
				rptr = state;
			}
		}
	}
	return i;
}

int
get_rand(int x, int y)
{
	int r, t;
	long lr;

	if (x > y) {
		t = y;
		y = x;
		x = t;
	}
	lr = rrandom();
	lr &= (long)0x00007fff;
	r = (int)lr;
	r = (r % ((y - x) + 1)) + x;
	return r;
}

int
rand_percent(int percentage)
{
	return (get_rand(1, 100) <= percentage);
}

int
coin_toss(void)
{

	return (((rrandom() & 01) ? 1 : 0));
}
