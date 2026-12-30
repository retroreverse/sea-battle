/***************************************************************************
 *   SEAUTIL.C                                                             *
 *                                                                         *
 *   Sea Battle:  the boards, the computer's fleet and shots, challenges   *
 *   and the parts of the screen that the whole module uses.               *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "seahost.h"
#include "sfasea.h"
#include "sfaseam.h"
#include "sfalib.h"

struct player *
plroff(                            /* the record of a channel                */
int chan)
{
     return(ptrblok(players,chan));
}

int
find_opponent(                     /* channel that plays against this one    */
int chan)
{
     int i;
     struct player *p;

     for (i=0 ; i < nterms-1 ; i++) {
          if (usroff(chan)->usrcls != 0) {
               p=plroff(i);
               if (p->opponent-1 == chan) {
                    break;
               }
          }
     }
     return(i);
}

/***************************************************************************
 *   The boards                                                            *
 ***************************************************************************/

int                                /*   the ship, or -1                      */
sunk_ship(                         /* has the shot sunk a ship               */
int mine,                          /*   1 = this user's ships                */
char row,                          /*   square that was hit                  */
int col)
{
     char r;
     int i,j,c,dir,hits,found=0,sunk;

     for (i=0 ; i < NSHIPS && !found ; i++) {
          if (mine) {
               r=me->row[i];
               c=me->col[i];
               dir=me->dir[i];
          }
          else if (me->flags&VSUSER) {
               r=opp->row[i];
               c=opp->col[i];
               dir=opp->dir[i];
          }
          else {
               r=me->crow[i];
               c=me->ccol[i];
               dir=me->cdir[i];
          }
          if (r) {
               for (j=0,hits=0,sunk=-1 ; j < shiptypes[i].size ; j++) {
                    if (r == row && c == col) {
                         found=1;
                    }
                    if (shot_square(r,c,mine) == HIT) {
                         hits++;
                    }
                    if (dir == DOWN) {
                         r=r+1;
                    }
                    else {
                         c++;
                    }
               }
          }
          if (found > 0 && shiptypes[i].size == hits) {
               sunk=i;
          }
     }
     return(sunk);
}

int
shot_square(                       /* what is on a square of a board         */
char row,
int col,
int mine)                          /*   1 = this user's, 0 = the other's     */
{
     if (mine) {
          return(me->grid[CELL(row,col)]);
     }
     if (me->flags&VSUSER) {
          return(opp->grid[CELL(row,col)]);
     }
     return(me->cgrid[CELL(row,col)]);
}

void
pick_square(                       /* pick one of the open squares           */
char *row,
int *col)
{
     int n;

     n=rndint(0,strlen(me->openrow)-1);
     *row=me->openrow[n];
     *col=me->opencol[n];
#ifdef GCWINNT
     movmem(me->opencol+n+1,me->opencol+n,
            strlen(&me->openrow[n])*sizeof(int));
#else
     movmem(&me->opencol[n+1],&me->opencol[n],
            strlen(&me->openrow[n])*sizeof(int));
#endif
     movmem(&me->openrow[n+1],&me->openrow[n],strlen(&me->openrow[n]));
}

void
computer_fleet(void)               /* set up the computer's ships            */
{
     char row,r;
     int i,j,col,c,dir,tries;

     open_squares();
     me->cships=NSHIPS;
     for (i=0 ; i < NSHIPS ; i++) {
          tries=1;
          while (tries) {
               pick_square(&row,&col);
               dir=rndint(DOWN,ACROSS);
               for (j=0,r=row,c=col ; j < shiptypes[i].size ; j++) {
                    if (r < 'A' || r > 'I' || c < 1 || c > NCOLS
                     || shot_square(r,c,0)) {
                         tries++;
                         break;
                    }
                    if (dir == DOWN) {
                         r=r+1;
                    }
                    else {
                         c++;
                    }
               }
               if (--tries <= 0) {
                    me->crow[i]=row;
                    me->ccol[i]=col;
                    me->cdir[i]=dir;
                    for (j=0,r=row,c=col ; j < shiptypes[i].size ; j++) {
                         me->cgrid[CELL(r,c)]=SHIP;
                         if (dir == DOWN) {
                              r=r+1;
                         }
                         else {
                              c++;
                         }
                    }
               }
          }
     }
     open_squares();
}

void
open_squares(void)                 /* list all squares as open               */
{
     char row;
     int col;

     for (row='A' ; row < 'A'+NROWS ; row++) {
          for (col=1 ; col < NCOLS+1 ; col++) {
               me->openrow[CELL(row,col)]=row;
               me->opencol[CELL(row,col)]=col;
          }
     }
}

int
own_square(                        /* what is on a square of the user's board*/
char row,
int col)
{
     return(me->grid[CELL(row,col)]);
}

/***************************************************************************
 *   The users                                                             *
 ***************************************************************************/

struct player *                    /*   his record; opp is set too           */
find_player(void)                  /* find the records of this user's game   */
{
     struct player *p;

     p=plroff(usrnum);
#ifdef GCWINNT
     if (p->opponent > 0) {
          opp=plroff(p->opponent-1);
     }
     else {
          opp=plroff(find_opponent(usrnum));
     }
#else
     opp=plroff(p->opponent > 0 ? p->opponent-1 : find_opponent(usrnum));
#endif
     return(p);
}

int                                /*   1 = asked, less than 0 = why not     */
challenge(                         /* ask another user for a game            */
char *uid,
char quiet)                        /*   1 = for the client: no messages      */
{
     if (!quiet) {
          uid=cncuid();
     }
     if (sameas(uid,usaptr->userid)) {
          if (quiet) {
               return(-1);
          }
          msgreprompt(NOTYOU);
     }
     else if (!onsys(uid)) {
          if (quiet) {
               return(-2);
          }
          msgreprompt(NOTONL,uid);
     }
     else if ((othusp->flags&ISGCSU) && !(usroff(usrnum)->flags&ISGCSU)) {
          prfmsg(OCSUSER,uid);
     }
     else {
          if (!quiet) {
               prfmsg(othusp->state == seastt ? REQPLA : GOSEAP,
                      usaptr->userid);
          }
          else {
               prfmsg(othusp->state == seastt ? QUITSEA : PLAYSEA,
                      usaptr->userid);
          }
          if (injoth()) {
               me->opponent=othusn+1;
               me->flags|=ASKED;
               me->flags|=VSUSER;
               if (!quiet) {
                    prfmsg(NOTIFD,uid,othuap->sex == 'M' ? "him" : "her");
                    show_prompt(SEAMNU);
                    cncall();
               }
               else {
                    return(1);
               }
          }
          else if (!quiet) {
               msgreprompt(CNTRCH,uid);
          }
          else {
               return(-3);
          }
     }
     return(0);
}

int                                /*   0 = he is not in the module          */
select_user(                       /* make another user the present one      */
int chan)
{
     if (usroff(chan)->usrcls == ACTUSR && usroff(chan)->state == seastt) {
          othusn=chan;
          othusp=usroff(othusn);
          othuap=uacoff(othusn);
          me=find_player();
          return(1);
     }
     return(0);
}

/***************************************************************************
 *   Prompts                                                               *
 ***************************************************************************/

void
show_prompt(                       /* enter a substate and show its prompt   */
int state)
{
     char *start,*last;

     start=prfptr;
     switch (substt=state) {
     case SEAMNU:
          prfmsg(me->lastmenu == substt ? substt+1 : substt,reglabel());
          me->lastmenu=substt;
          break;
     case SEACMD:
          show_arrow();
          break;
     default:
          prfmsg(substt);
     }
     me->dftkey='\0';
     if (prfptr > start) {         /* a letter at the end is the default     */
          last=prfptr-1;
          if (!isspace(*last) && *last != ':' && *last != '\b') {
               me->dftkey=*last;
               *last='\0';
          }
     }
}

void
show_arrow(void)                   /* put the cursor on the command line     */
{
     set_color(37);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",23,4);
     prf(ESC"[K");
#else
     prf("\x1b[%d;%dH",23,4);
     prf("\x1b[K");
#endif
     cncall();
}

void
set_color(                         /* change the colour, if the user has any */
int color)
{
     if (me->flags&COLOR) {
#ifdef GCWINNT
          prf(ESC"[%d;1m",color);
#else
          prf("\x1b[%d;1m",color);
#endif
     }
}

int
count_players(void)                /* users who play a game                  */
{
     int i,n;
     struct player *p;

     for (i=0,n=0 ; i < nterms ; i++) {
          if (usroff(i)->usrcls == ACTUSR) {
               p=plroff(i);
               if (p->flags&COUNTED) {
                    n++;
               }
          }
     }
     return(n);
}

/***************************************************************************
 *   The computer's shot                                                   *
 ***************************************************************************/

int                                /*   what it did                          */
computer_fire(                     /* let the computer shoot                 */
struct shot *s,                    /*   gets the square                      */
char quiet)                        /*   1 = for the client: no screen        */
{
#ifdef GCWINNT
     int col,ship,result,square;
#else
     int col,result,square;
#endif
     char row;
#ifndef GCWINNT
     int ship;
#endif
     char open;

#ifdef GCWINNT
     if ((me->flags&HUNTING) == 0) {
#else
     if (!(me->flags&HUNTING)) {
#endif
          do {
               pick_square(&row,&col);
          } while (own_square(row,col) == MISS || own_square(row,col) == HIT);
     }
     else {
#ifdef GCWINNT
          col=me->nextcol;
          row=me->nextrow;
#else
          col=me->next.col;
          row=me->next.row;
#endif
     }
     s->col=col;
     s->row=row-'@';
     result=own_square(row,col);
     square=own_square(row,col);
     switch (square) {
     case SHIP:
          if (me->hunthits == 0) {
#ifdef GCWINNT
               me->firstcol=col;
               me->firstrow=row;
#else
               me->first.col=col;
               me->first.row=row;
#endif
               me->flags|=HUNTING;
               me->hunt=1;
#ifdef GCWINNT
               me->nextcol=me->firstcol;
               me->nextrow=me->firstrow;
#else
               me->next.col=me->first.col;
               me->next.row=me->first.row;
#endif
          }
          me->grid[CELL(row,col)]=HIT;
          me->hunthits++;
          if (!quiet) {
               mark_shot(-1,1,row,col);
          }
          if ((ship=sunk_ship(1,row,col)) >= 0) {
               me->row[ship]=0;
               result=SHOTSUNK;
               if (!quiet) {
                    erase_ship(0,ship,me->dir[ship],me->row[ship],me->col[ship],
                               me->flags&SHOTGRID);
                    say(SAYTOP,"Ship at %c%d sunk! ",row,col);
               }
               if (--me->ships <= 0) {
                    result=SHOTWON;
                    break;
               }
               me->flags&=~HUNTING;
               me->hunthits=0;
          }
          else {
               do {                /* along the ship, back, up, down         */
                    switch (me->hunt) {
                    case 1:
#ifdef GCWINNT
                         if (me->nextcol < NCOLS) {
                              me->nextcol++;
#else
                         if (me->next.col < NCOLS) {
                              me->next.col++;
#endif
                         }
                         else {
#ifdef GCWINNT
                              me->nextcol=me->firstcol-1;
#else
                              me->next.col=me->first.col-1;
#endif
                              me->hunt=2;
                         }
                         break;
                    case 2:
#ifdef GCWINNT
                         if (me->nextcol > 1) {
                              me->nextcol--;
#else
                         if (me->next.col > 1) {
                              me->next.col--;
#endif
                         }
                         else {
#ifdef GCWINNT
                              me->nextcol=me->firstcol;
                              me->nextrow=me->firstrow-1;
#else
                              me->next.col=me->first.col;
                              me->next.row=me->first.row-1;
#endif
                              me->hunt=3;
                         }
                         break;
                    case 3:
#ifdef GCWINNT
                         if (me->nextrow > 'A') {
                              me->nextrow--;
#else
                         if (me->next.row > 'A') {
                              me->next.row--;
#endif
                         }
                         else {
#ifdef GCWINNT
                              me->nextrow=me->firstrow+1;
#else
                              me->next.row=me->first.row+1;
#endif
                              me->hunt=4;
                         }
                         break;
                    case 4:
#ifdef GCWINNT
                         if (me->nextrow < 'I') {
                              me->nextrow++;
#else
                         if (me->next.row < 'I') {
                              me->next.row++;
#endif
                         }
                         else {
#ifdef GCWINNT
                              me->nextcol++;
#else
                              me->next.col++;
#endif
                              me->hunt=1;
                         }
                         break;
                    }
#ifdef GCWINNT
                    open=own_square(me->nextrow,me->nextcol);
#else
                    open=own_square(me->next.row,me->next.col);
#endif
                    if (open == MISS || open == HIT) {
                         open=0;
                    }
                    else {
                         open=1;
                    }
               } while (!open);
               if (!quiet) {
                    say(SAYTOP,"Ship at %c%d hit!",row,col);
               }
          }
          if (!quiet) {
               say(SAYNEXT,"Your move, %s",usaptr->userid);
          }
          break;
     default:
          me->grid[CELL(row,col)]=MISS;
          if (me->hunthits > 0) {  /* try the next direction                 */
               do {
                    switch (me->hunt) {
                    case 1:
#ifdef GCWINNT
                         me->nextcol=me->firstcol-1;
#else
                         me->next.col=me->first.col-1;
#endif
                         me->hunt=2;
                         break;
                    case 2:
#ifdef GCWINNT
                         me->nextcol=me->firstcol;
                         me->nextrow=me->firstrow-1;
#else
                         me->next.col=me->first.col;
                         me->next.row=me->first.row-1;
#endif
                         me->hunt=3;
                         break;
                    case 3:
#ifdef GCWINNT
                         me->nextrow=me->firstrow+1;
#else
                         me->next.row=me->first.row+1;
#endif
                         me->hunt=4;
                         break;
                    case 4:
#ifdef GCWINNT
                         me->nextrow=me->firstrow;
                         me->nextcol=me->firstcol+1;
#else
                         me->next.row=me->first.row;
                         me->next.col=me->first.col+1;
#endif
                         me->hunt=1;
                         break;
                    }
#ifdef GCWINNT
                    if (me->nextcol > NCOLS || me->nextcol < 1
                     || me->nextrow > 'I' || me->nextrow < 'A') {
#else
                    if (me->next.col > NCOLS || me->next.col < 1
                     || me->next.row > 'I' || me->next.row < 'A') {
#endif
                         open=0;
                    }
                    else {
#ifdef GCWINNT
                         open=own_square(me->nextrow,me->nextcol);
#else
                         open=own_square(me->next.row,me->next.col);
#endif
                         if (open == MISS || open == HIT) {
                              open=0;
                         }
                         else {
                              open=1;
                         }
                    }
               } while (!open);
          }
          if (!quiet) {
               mark_shot(-1,0,row,col);
               say(SAYTOP,"Enemy fire missed!");
               say(SAYNEXT,"Your move, %s",usaptr->userid);
          }
     }
     me->flags|=MYTURN;
     if (!quiet) {
          show_arrow();
          outprf(usrnum);
     }
     return(result);
}

void
you_lost(void)                     /* tell a player that he has lost         */
{
     say(SAYNEXT,"Your fleet is destroyed!");
     say(SAYNEXT,"     - GAME OVER -");
     say(SAYNEXT,"");
     say(SAYNEXT,"Press RETURN");
}

/***************************************************************************
 *   Drawing                                                               *
 ***************************************************************************/

void
erase_ship(                        /* take a ship off the screen             */
int clear,                         /*   1 = off the board too                */
int ship,
int dir,
char row,
int col,
int hidden)                        /*   1 = the screen shows the shots       */
{
     int i;

     if (!hidden) {
          set_color(34);
          for (i=0 ; i < shiptypes[ship].size ; i++) {
#ifdef GCWINNT
               prf(ESC"[%d;%dH",LINE(row),col*4+1);
#else
               prf("\x1b[%d;%dH",(row-'@')*2,col*4+1);
#endif
               if (clear) {
                    prf(" ");
                    me->grid[CELL(row,col)]=EMPTY;
               }
               else {
#ifdef GCWINNT
                    prf(ESC"[%dC",1);
#else
                    prf("\x1b[%dC",1);
#endif
               }
               if (i < shiptypes[ship].size-1) {
                    if (dir == DOWN) {
#ifdef GCWINNT
                         prf(ESC"[%dB",1);
                         prf(ESC"[%dD",1);
#else
                         prf("\x1b[%dB",1);
                         prf("\x1b[%dD",1);
#endif
                         prf("─");
                    }
                    else {
                         prf(" │ ");
                    }
               }
               if (dir == DOWN) {
                    row=row+1;
               }
               else {
                    col++;
               }
          }
     }
}

void
say(                               /* write to the message window            */
int where,                         /*   SAYNEXT, SAYTOP, SAYLAST, SAYONLY    */
char *fmt,
...)
{
     int i;
     va_list ap;

     if (where == SAYTOP || where == SAYONLY) {
#ifdef GCWINNT
          prf(ESC"[%d;%dH",14,54);
#else
          prf("\x1b[%d;%dH",14,54);
#endif
          for (i=14 ; i < 21 ; i++) {
#ifdef GCWINNT
               prf(ESC"[K");
               prf(ESC"[%dB",1);
#else
               prf("\x1b[K");
               prf("\x1b[%dB",1);
#endif
          }
          msgline=14;
     }
     set_color(37);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",msgline++,54);
#else
     prf("\x1b[%d;%dH",msgline++,54);
#endif
     va_start(ap,fmt);
     vprf(fmt,ap);
     if (where == SAYLAST || where == SAYONLY) {
          show_arrow();
     }
}

void
mark_shot(                         /* draw a shot, if its grid is on screen  */
int fromother,                     /*   1 = on the other user's screen,      */
                                   /*   0 = own shot, -1 = the computer's    */
int hit,
char row,
int col)
{
     if ((fromother > 0 && !(me->flags&SHOTGRID))
      || (fromother == 0 && (me->flags&SHOTGRID))
      || (fromother < 0 && !(me->flags&SHOTGRID))) {
          if (hit) {
               show_hit(row,col);
          }
          else {
               show_miss(row,col);
          }
     }
}

void
clear_player(                      /* forget a player's game                 */
struct player *p)
{
     setmem(p,sizeof(struct player),0);
}

void
show_hit(                          /* draw a hit                             */
char row,
int col)
{
     set_color(31);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",LINE(row),col*4+1);
     prf(HITMARK);
#else
     prf("\x1b[%d;%dH",(row-'@')*2,col*4+1);
     prf("\x0f");
#endif
}

void
show_miss(                         /* draw a miss                            */
char row,
int col)
{
     set_color(36);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",LINE(row),col*4+1);
#else
     prf("\x1b[%d;%dH",(row-'@')*2,col*4+1);
#endif
     prf("o");
}
