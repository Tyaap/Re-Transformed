#pragma once

// the play task's payload: the loop flag and the file name, its characters inline (written by
// MoviePlayer2::PlayMovie, read by the render thread's play task)
struct PlayMovieRequest
{
	int m_loop;                                     // +0x00
	char m_name[4];                                 // +0x04 (as long as the name)
};
