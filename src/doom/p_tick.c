//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	Archiving: SaveGame I/O.
//	Thinker, Ticker.
//


#include "z_zone.h"
#include "p_local.h"

#include "doomstat.h"


int	leveltime;

//
// THINKERS
// All thinkers should be allocated by Z_Malloc
// so they can be operated on uniformly.
// The actual structures will vary in size,
// but the first element must be thinker_t.
//



// Both the head and tail of the thinker list.
thinker_t	thinkercap;


//
// P_InitThinkers
//
void P_InitThinkers (void)
{
    thinkercap.prev = thinkercap.next  = &thinkercap;
}




//
// P_AddThinker
// Adds a new thinker at the end of the list.
//
void P_AddThinker (thinker_t* thinker)
{
    thinkercap.prev->next = thinker;
    thinker->next = &thinkercap;
    thinker->prev = thinkercap.prev;
    thinkercap.prev = thinker;
}



//
// P_RemoveThinker
// Deallocation is lazy -- it will not actually be freed
// until its thinking turn comes up.
//
void P_RemoveThinker (thinker_t* thinker)
{
  // FIXME: NOP.
  thinker->function.acv = (actionf_v)(-1);
}



//
// P_AllocateThinker
// Allocates memory and adds a new thinker at the end of the list.
//
void P_AllocateThinker (thinker_t*	thinker)
{
}



//
// P_RunThinkers
//
void P_RunThinkers (void)
{
    thinker_t *currentthinker, *nextthinker;

    currentthinker = thinkercap.next;
    while (currentthinker != &thinkercap)
    {
	if ( currentthinker->function.acv == (actionf_v)(-1) )
	{
	    // time to remove it
            nextthinker = currentthinker->next;
	    currentthinker->next->prev = currentthinker->prev;
	    currentthinker->prev->next = currentthinker->next;
	    Z_Free(currentthinker);
	}
	else
	{
	    if (currentthinker->function.acp1)
		currentthinker->function.acp1 (currentthinker);
            nextthinker = currentthinker->next;
	}
	currentthinker = nextthinker;
    }
}



#ifdef STATE_TRACE
//
// P_TraceState
// Writes one line per tic to the file $STATE_TRACE names: the tic and a hash of
// every map object's place, movement and health and of the random index, then a
// hash of the picture drawn last. Two builds that play a demo alike write the
// same lines (but the melt between two levels depends on the clock).
//
#include <stdio.h>
#include <stdlib.h>

#include "i_video.h"

extern int prndindex;

static void P_TraceState (void)
{
    static FILE*	file;
    thinker_t*		th;
    uint64_t		hash = 14695981039346656037u;
    int			i;

#define ADD(value) (hash = (hash ^ (uint32_t)(value)) * 1099511628211u)
    if (file == NULL)
    {
	const char* name = getenv("STATE_TRACE");
	file = fopen(name != NULL ? name : "/dev/null", "w");
	if (file == NULL)
	    return;
    }
    for (th = thinkercap.next ; th != &thinkercap ; th = th->next)
	if (th->function.acp1 == (actionf_p1)P_MobjThinker)
	{
	    mobj_t* mo = (mobj_t *)th;
	    ADD(mo->x); ADD(mo->y); ADD(mo->z); ADD(mo->angle);
	    ADD(mo->momx); ADD(mo->momy); ADD(mo->momz);
	    ADD(mo->floorz); ADD(mo->ceilingz); ADD(mo->health); ADD(mo->type);
	}
    ADD(prndindex);
    fprintf(file, "%d %d %d %016llx", gameepisode, gamemap, leveltime,
	    (unsigned long long)hash);
    hash = 14695981039346656037u;
    for (i=0 ; i<SCREENWIDTH*SCREENHEIGHT ; i++)
	ADD(I_VideoBuffer[i]);
    fprintf(file, " %016llx\n", (unsigned long long)hash);
#undef ADD
}
#endif

//
// P_Ticker
//

void P_Ticker (void)
{
    int		i;
    
    // run the tic
    if (paused)
	return;
		
    // pause if in menu and at least one tic has been run
    if ( !netgame
	 && menuactive
	 && !demoplayback
	 && players[consoleplayer].viewz != 1)
    {
	return;
    }
    
		
    for (i=0 ; i<MAXPLAYERS ; i++)
	if (playeringame[i])
	    P_PlayerThink (&players[i]);
			
    P_RunThinkers ();
    P_UpdateSpecials ();
    P_RespawnSpecials ();

    // for par times
    leveltime++;	
#ifdef STATE_TRACE
    P_TraceState ();
#endif
}
