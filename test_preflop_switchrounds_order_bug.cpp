/*****************************************************************************
 * PokerTH - The open source texas holdem engine                             *
 * Copyright (C) 2006-2012 Felix Hammer, Florian Thauer, Lothar May          *
 *                                                                           *
 * This program is free software: you can redistribute it and/or modify      *
 * it under the terms of the GNU Affero General Public License as            *
 * published by the Free Software Foundation, either version 3 of the        *
 * License, or (at your option) any later version.                           *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the             *
 * GNU Affero General Public License for more details.                       *
 *                                                                           *
 * You should have received a copy of the GNU Affero General Public License  *
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.     *
 *****************************************************************************/

// Regression test: LocalBeRoPreflop round-end ordering.
//
// Bug: preflop advanced currentRound to FLOP before calling switchRounds().
// switchRounds() reads currentRound / myBeRo[currentRound] for all-in
// detection and has preflop-only exceptions (small blind / big blind edge
// cases) guarded by `currentRound == GAME_STATE_PREFLOP`. Advancing early
// makes switchRounds() observe the wrong round, skipping preflop exceptions
// and evaluating against the wrong BeRo.
//
// The base LocalBeRo (flop/turn/river) does it correctly: switchRounds() first,
// then advance currentRound only if switchRounds() did not set POST_RIVER.

#include <cstdio>

enum Round {
	GAME_STATE_PREFLOP = 0,
	GAME_STATE_FLOP = 1,
	GAME_STATE_TURN = 2,
	GAME_STATE_RIVER = 3,
	GAME_STATE_POST_RIVER = 4
};

struct State {
	Round currentRound{GAME_STATE_PREFLOP};
	Round roundSeenBySwitch{GAME_STATE_PREFLOP};
	bool switchWouldSetPostRiver{false};
};

static void switchRounds(State& s)
{
	s.roundSeenBySwitch = s.currentRound;
	// Mirrors: when only one non-fold player remains, switchRounds sets POST_RIVER.
	if (s.switchWouldSetPostRiver)
		s.currentRound = GAME_STATE_POST_RIVER;
}

// Buggy preflop order (before fix).
static void preflopEndBuggy(State& s)
{
	s.currentRound = GAME_STATE_FLOP;   // wrong: advance before switchRounds
	switchRounds(s);
}

// Fixed preflop order (matches LocalBeRo base).
static void preflopEndFixed(State& s)
{
	switchRounds(s);
	if (s.currentRound < GAME_STATE_POST_RIVER)
		s.currentRound = GAME_STATE_FLOP;
}

int main()
{
	int failures = 0;

	// Case 1: normal round completion — switchRounds must see PREFLOP.
	{
		State s;
		preflopEndBuggy(s);
		if (s.roundSeenBySwitch != GAME_STATE_PREFLOP) {
			printf("CONFIRMED BUG case1: switchRounds saw %d, expected PREFLOP (%d)\n",
			       (int)s.roundSeenBySwitch, (int)GAME_STATE_PREFLOP);
		} else {
			printf("UNEXPECTED case1: buggy path did not expose the bug\n");
			failures++;
		}
	}
	{
		State s;
		preflopEndFixed(s);
		if (s.roundSeenBySwitch != GAME_STATE_PREFLOP) {
			printf("FAIL case1 fixed: switchRounds saw %d, expected PREFLOP (%d)\n",
			       (int)s.roundSeenBySwitch, (int)GAME_STATE_PREFLOP);
			failures++;
		}
		if (s.currentRound != GAME_STATE_FLOP) {
			printf("FAIL case1 fixed: final round %d, expected FLOP (%d)\n",
			       (int)s.currentRound, (int)GAME_STATE_FLOP);
			failures++;
		}
		if (s.roundSeenBySwitch == GAME_STATE_PREFLOP && s.currentRound == GAME_STATE_FLOP)
			printf("PASS case1 fixed: saw PREFLOP and advanced to FLOP\n");
	}

	// Case 2: switchRounds sets POST_RIVER (only one non-fold player remains).
	// The fixed path must preserve POST_RIVER and still let switchRounds see PREFLOP.
	{
		State s;
		s.switchWouldSetPostRiver = true;
		preflopEndBuggy(s);
		if (s.roundSeenBySwitch != GAME_STATE_PREFLOP) {
			printf("CONFIRMED BUG case2: switchRounds saw %d, expected PREFLOP (%d)\n",
			       (int)s.roundSeenBySwitch, (int)GAME_STATE_PREFLOP);
		} else {
			printf("UNEXPECTED case2: buggy path did not expose the bug\n");
			failures++;
		}
	}
	{
		State s;
		s.switchWouldSetPostRiver = true;
		preflopEndFixed(s);
		if (s.roundSeenBySwitch != GAME_STATE_PREFLOP) {
			printf("FAIL case2 fixed: switchRounds saw %d, expected PREFLOP (%d)\n",
			       (int)s.roundSeenBySwitch, (int)GAME_STATE_PREFLOP);
			failures++;
		}
		if (s.currentRound != GAME_STATE_POST_RIVER) {
			printf("FAIL case2 fixed: final round %d, expected POST_RIVER (%d)\n",
			       (int)s.currentRound, (int)GAME_STATE_POST_RIVER);
			failures++;
		}
		if (s.roundSeenBySwitch == GAME_STATE_PREFLOP && s.currentRound == GAME_STATE_POST_RIVER)
			printf("PASS case2 fixed: saw PREFLOP and preserved POST_RIVER\n");
	}

	if (failures) {
		printf("\n%d failure(s)\n", failures);
		return 1;
	}
	printf("\nAll checks passed\n");
	return 0;
}
