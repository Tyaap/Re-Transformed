#pragma once
// Hand-written. The leaderboards' ids by table and column, the columns of each table in an array of
// their own: the SumoNet board readers and writers each have a copy. A file's table points at its copy:
// const unsigned int *const table[3] = {s_NetBoardIds_Table0, s_NetBoardIds_Table1, s_NetBoardIds_Table2};
// Guessed: the names and what a table stands for.

static const unsigned int s_NetBoardIds_Table0[10] = { 101, 102, 103, 104, 105, 106, 107, 108, 109, 110 };
static const unsigned int s_NetBoardIds_Table2[3] = { 45, 46, 47 };
static const unsigned int s_NetBoardIds_Table1[42] =
{
	201, 202, 203, 204, 205, 206, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221,
	251, 252, 253, 254, 255,
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
};
