/***************************************************************************
 *   SFASEA.C                                                              *
 *                                                                         *
 *   Sea Battle (Soft Arts Ltd.):  the board game "Battleship" for one     *
 *   user against another or against the computer.  This file holds the     *
 *   module's entry points, its menu and the commands of the terminal      *
 *   game.                                                                 *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "seahost.h"
#include "sfasea.h"
#include "sfaseam.h"
#include "sfalib.h"

/*--- the module's data ---------------------------------------------------*/

char mdfname[]="SFASEA.MDF";
struct module seamod={
     "",NULL,sea_sttrou,sea_stsrou,NULL,NULL,sea_huprou,NULL,NULL,sea_finrou
};
struct shiptype shiptypes[NSHIPS]={
     {"Battleship",5},{"Cruiser",4},{"Destroyer",3},{"Submarine",3},
     {"PT-Boat",2}
};
int regmsgs[]={ACTCOD,0};          /* options that go into the key           */

char *hostname;
int seastt;
struct player *players;
struct player *me;
struct player *opp;
int substt;
int surcharge;
int msgline;
HMCVFILE seamb;
char menukey;                      /* the key typed at the menu              */

/***************************************************************************
 *   Start-up, and what the server calls                                   *
 ***************************************************************************/

void EXPORT                        /* the module's entry point               */
init__sfasea(void)
{
     int i;

     hostname=HOSTNAME;
     seamb=regcheck("SFASEA",regmsgs,1);
     stzcpy(seamod.descrp,gmdnam(mdfname),MNMSIZ);
     seastt=register_module(&seamod);
     surcharge=numopt(SURCHG,-32767,32767);
     usrnum=-1;
     players=alcblok(nterms,sizeof(struct player));
     for (i=0 ; i < nterms ; i++) {
          setmem(ptrblok(players,i),sizeof(struct player),0);
     }
     init_agent();
     show_product_line(module[seastt]->descrp);
}

GBOOL                              /*   0 = the user leaves the module       */
sea_sttrou(void)                   /* a line of input                        */
{
     me=find_player();
     setmbk(seamb);
     substt=usrptr->substt;
     if (substt == RDFILE) {
          closefile(&me->helpfp);
          btuclo(usrnum);
          show_prompt(SEAMNU);
     }
     else if (me->flags&OVER) {
          me->flags&=~OVER;
          leave_screen();
     }
#ifdef GCWINNT
     else if ((me->flags&PLAYING) == 0 || still_there()) {
#else
     else if (!(me->flags&PLAYING) || still_there()) {
#endif
          if (!short_input()) {
               do {
                    bgncnc();
                    switch (substt) {
                    case 0:
                         cncchr();
                         clear_player(me);
                         show_prompt(SEAMNU);
                         break;
                    case SEAMNU:
                         menu_command();
                         break;
                    case PLAWHO:
                         challenge("",0);
                         break;
                    case SEACMD:
                         game_command();
                         cncall();
                         break;
                    default:
                         catastro("SEA BATTLE STATE ERROR");
                    }
               } while (!endcnc());
          }
     }
     if (me->flags&LEAVING) {
          return(0);
     }
     outprf(usrnum);
     usrptr->substt=substt;
     return(1);
}

int                                /*   1 = the input has been dealt with    */
short_input(void)                  /* an empty line, X or ?                  */
{
     if (margc == 0) {
          switch (substt) {
          case PLAWHO:
               me->opponent=-1;
               start_game();
               break;
          case SEACMD:
               say(SAYTOP,"Type ? for help.");
               show_arrow();
               break;
          default:
               if (me->dftkey) {   /* RETURN stands for this key             */
                    input[0]=me->dftkey;
                    input[1]='\0';
                    margv[0]=input;
                    margn[0]=input+1;
                    margc=1;
                    inplen=1;
                    bgncnc();
                    return(0);
               }
               show_prompt(substt);
          }
          return(1);
     }
     if (margc == 1 && sameas(margv[0],"x")) {
          user_exit();
          return(1);
     }
     if (margc == 1 && sameas(margv[0],"?")) {
          show_help();
          return(1);
     }
     return(0);
}

void
user_exit(void)                    /* X: leave the module                    */
{
     if (substt == SEAMNU) {
          me->flags|=LEAVING;
     }
     else {
          switch (substt) {
          case SEACMD:
               say(SAYTOP,"If you want to quit,");
               say(SAYLAST,"type EXIT");
               break;
          default:
               show_prompt(SEAMNU);
          }
     }
     cncall();
}

void
show_help(void)                    /* ?: the long menu or the commands       */
{
     switch (substt) {
     case SEAMNU:
          me->lastmenu=-1;
          break;
     case SEACMD:
          list_commands();
          break;
     }
     show_prompt(substt);
     cncall();
}

void
menu_command(void)                 /* a key typed at the menu                */
{
     switch (menukey=cncchr()) {
     case 'I':
          if ((me->helpfp=showopen("SFASEA.INS")) == NULL) {
               msgreprompt(INSFNF);
               show_prompt(SEAMNU);
          }
          else {
               show_prompt(RDFILE);
          }
          break;
     case 'P':
          if (hasmkey(PLAYKEY)) {
               if (regedition > 0 && count_players() >= regedition) {
                    msgreprompt(PLRLIM);
               }
               else if (accept_challenge()) {
                    cncall();
                    start_game();
               }
               else {
                    show_prompt(PLAWHO);
               }
          }
          else {
               msgreprompt(NOACCS);
          }
          break;
     default:
          menu_key(menukey);
          show_prompt(SEAMNU);
     }
}

void
start_game(void)                   /* start a game for both players          */
{
     int chan;

     if (me->flags&VSUSER) {
          chan=usrnum;
          curusr(me->opponent-1);
          begin_game();
          usrptr->substt=substt;
          outprf(usrnum);
          curusr(chan);
     }
     else {
          computer_fleet();
     }
     begin_game();
}

void
begin_game(void)                   /* put this user into the game            */
{
     usrptr->crdrat+=surcharge;
     ansirstrxf();
     btutsw(usrnum,0);
     btumil(usrnum,75);
     me->flags|=COUNTED|PLAYING|COLOR|PLACING;
     if (me->flags&VSUSER) {
          opp->flags|=PLAYING|COLOR|PLACING;
     }
     cmd_redraw();
     cmd_ships();
     show_prompt(SEACMD);
}

/***************************************************************************
 *   The screen                                                            *
 ***************************************************************************/

void
cmd_redraw(void)                   /* REDRAW: send the whole screen          */
{
     int i;
     struct player *p;

     if (morcnc()) {
          if (sameas(nxtcmd,"mono")) {
               me->flags&=~COLOR;
          }
          else if (sameas(nxtcmd,"color")) {
               me->flags|=COLOR;
          }
     }
#ifdef GCWINNT
     prf(ESC"[0m");
     prf(ESC"[2J");
     prf(ESC"[%d;%dH",1,1);
#else
     prf("\x1b[0m");
     prf("\x1b[2J");
     prf("\x1b[%d;%dH",1,1);
#endif
     set_color(34);
     prfmsg(GRID);
     set_color(33);
     for (i=0 ; i < NROWS ; i++) {
#ifdef GCWINNT
          prf(ESC"[%d;%dH",i*2+2,2);
#else
          prf("\x1b[%d;%dH",(i+1)*2,2);
#endif
          prf("%c",i+'A');
     }
     for (i=1 ; i < NCOLS+1 ; i++) {
#ifdef GCWINNT
          prf(ESC"[%d;%dH",20,i*4+1);
#else
          prf("\x1b[%d;%dH",20,i*4+1);
#endif
          prf("%-2d",i);
     }
     set_color(31);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",2,56);
#else
     prf("\x1b[%d;%dH",2,56);
#endif
     prf("S E A   B A T T L E");
     set_color(35);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",3,56);
#else
     prf("\x1b[%d;%dH",3,56);
#endif
     prf(" Copyright (c)1995 ");
#ifdef GCWINNT
     prf(ESC"[%d;%dH",4,56);
#else
     prf("\x1b[%d;%dH",4,56);
#endif
     prf("   Soft Arts Ltd.  ");
     set_color(32);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",6,56);
#else
     prf("\x1b[%d;%dH",6,56);
#endif
     prf("OPPONENT :");
#ifdef GCWINNT
     prf(ESC"[%d;%dH",7,56);
#else
     prf("\x1b[%d;%dH",7,56);
#endif
     prf("SHIPS    :");
     set_color(31);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",10,56);
#else
     prf("\x1b[%d;%dH",10,56);
#endif
     prf("HITS     :");
#ifdef GCWINNT
     prf(ESC"[%d;%dH",11,56);
#else
     prf("\x1b[%d;%dH",11,56);
#endif
     prf("MISSES   :");
#ifdef GCWINNT
     prf(ESC"[%d;%dH",12,56);
#else
     prf("\x1b[%d;%dH",12,56);
#endif
     prf("LAST SHOT:");
     set_color(32);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",23,1);
#else
     prf("\x1b[%d;%dH",23,1);
#endif
     prf("==>");
     set_color(37);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",6,67);
#else
     prf("\x1b[%d;%dH",6,67);
#endif
     if (me->flags&VSUSER) {
          for (i=0 ; i < nterms ; i++) {
               p=plroff(i);
               if (p->opponent-1 == usrnum) {
                    prf(uacoff(i)->userid);
               }
          }
     }
     else {
          prf("Computer");
     }
     show_enemy();
     show_hits();
     show_misses();
     me->flags|=DRAWING;
     btuoes(usrnum,1);
}

void
screen_sent(void)                  /* the screen is out: send the grid       */
{
     me->flags&=~DRAWING;
     btuoes(usrnum,0);
     if (me->flags&SHOTGRID) {
          show_shots_grid(0);
     }
     else {
          show_ships_grid(0);
     }
}

void
cmd_grid(void)                     /* GRID: change to the other grid         */
{
     if (me->flags&READY) {
          if (me->flags&SHOTGRID) {
               show_ships_grid(1);
          }
          else {
               show_shots_grid(1);
          }
     }
}

void
show_ships_grid(                   /* show the user's own ships              */
int lines)                         /*   1 = draw the lines first             */
{
     char row;
     int i,j,col,dir;

     me->flags&=~SHOTGRID;
     if (lines) {
          draw_lines();
     }
     set_color(32);
     for (i=0 ; i < NSHIPS ; i++) {
          if (me->row[i]) {
               row=me->row[i];
               col=me->col[i];
               dir=me->dir[i];
               for (j=0 ; j < shiptypes[i].size ; j++) {
#ifdef GCWINNT
                    switch (own_square(row,col)) {
                    case HIT:
#else
                    if (own_square(row,col) == HIT) {
#endif
                         show_hit(row,col);
                         set_color(32);
#ifdef GCWINNT
                         break;
                    default:
                         prf(ESC"[%d;%dH",LINE(row),col*4+1);
#else
                    }
                    else {
                         prf("\x1b[%d;%dH",(row-'@')*2,col*4+1);
#endif
                         prf("█");
                    }
                    if (j < shiptypes[i].size-1) {
                         if (dir == DOWN) {
#ifdef GCWINNT
                              prf(ESC"[%dB",1);
                              prf(ESC"[%dD",1);
#else
                              prf("\x1b[%dB",1);
                              prf("\x1b[%dD",1);
#endif
                              prf("█");
                         }
                         else {
                              prf("███");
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
     me->flags|=GRIDDING;
     btuoes(usrnum,1);
}

void
show_shots_grid(                   /* show the user's shots                  */
int lines)                         /*   1 = draw the lines first             */
{
     me->flags|=SHOTGRID;
     if (lines) {
          draw_lines();
     }
     me->flags|=GRIDDING;
     btuoes(usrnum,1);
}

void
grid_sent(void)                    /* the grid is out: send the shots        */
{
     me->flags&=~GRIDDING;
     btuoes(usrnum,0);
     if (me->flags&SHOTGRID) {
          draw_shots(shot_square);
     }
     else {
          draw_shots(own_square);
     }
     show_arrow();
}

void
draw_lines(void)                   /* draw the empty grid                    */
{
     int i;

     set_color(34);
     for (i=0 ; i < NROWS ; i++) {
#ifdef GCWINNT
          prf(ESC"[%d;%dH",i*2+2,4);
#else
          prf("\x1b[%d;%dH",(i+1)*2,4);
#endif
          prf("   │   │   │   │   │   │   │   │   │   │   │   ");
          if (i < NROWS-1) {
#ifdef GCWINNT
               prf(ESC"[%d;%dH",i*2+3,4);
#else
               prf("\x1b[%d;%dH",(i+1)*2+1,4);
#endif
               prf("───┼───┼───┼───┼───┼───┼───┼───┼───┼───┼───┼───");
          }
     }
}

void
draw_shots(                        /* draw the hits and misses of a board    */
int (*square)())                   /*   function that looks up a square      */
{
     char row;
     int col;

     for (row='A' ; row < 'A'+NROWS ; row++) {
          for (col=1 ; col < NCOLS+1 ; col++) {
               switch ((*square)(row,col,0)) {
               case HIT:
                    show_hit(row,col);
                    break;
               case MISS:
                    show_miss(row,col);
                    break;
               }
          }
     }
}

/***************************************************************************
 *   The commands                                                          *
 ***************************************************************************/

struct command commands[]={
     {"exit",cmd_exit},
     {"quit",cmd_exit},
     {"redraw",cmd_redraw},
     {"ships",cmd_ships},
     {"put",cmd_put},
     {"ready",cmd_ready},
     {"fire",cmd_fire},
     {"grid",cmd_grid},
     {"help",cmd_help}
};
#define NCMDS (sizeof(commands)/sizeof(commands[0]))

void
game_command(void)                 /* a line typed during the game           */
{
     int i;
     struct player *p;

     for (i=0 ; i < (int)NCMDS ; i++) {
          if (sameto(commands[i].name,nxtcmd)) {
               nxtcmd+=strlen(commands[i].name);
               (*commands[i].rou)();
               show_arrow();
               return;
          }
     }
     if (me->flags&VSUSER) {       /* no command: a message                  */
          for (i=0 ; i < nterms ; i++) {
               p=plroff(i);
               if (p->opponent-1 == usrnum) {
                    send_message(nxtcmd);
                    outprf(i);
               }
          }
     }
     show_arrow();
}

void
cmd_help(void)                     /* HELP: explain a command                */
{
     if (morcnc()) {
          if (sameto(nxtcmd,"redraw")) {
               say(SAYTOP,"REDRAW");
               say(SAYNEXT,"Redraws the screen.");
               say(SAYNEXT,"");
               say(SAYNEXT,"REDRAW COLOR/MONO");
               say(SAYNEXT,"Redraws the screen in");
               say(SAYNEXT,"either color or mono.");
               return;
          }
          if (sameto(nxtcmd,"ships")) {
               say(SAYTOP,"SHIPS");
               say(SAYNEXT,"Displays ship types and");
               say(SAYNEXT,"positions.");
               return;
          }
          if (sameto(nxtcmd,"put")) {
               say(SAYTOP,"PUT <ship#>,<A/D>,<loc>");
               say(SAYNEXT,"Positions your ship on");
               say(SAYNEXT,"the grid.");
               say(SAYNEXT,"");
               say(SAYNEXT,"ex: PUT 1,across,C2 will");
               say(SAYNEXT,"position ship number 1");
               say(SAYNEXT,"at locations C2 thru C6.");
               return;
          }
          if (sameto(nxtcmd,"fire")) {
               say(SAYTOP,"FIRE <loc>");
               say(SAYNEXT,"Fires a shot at the");
               say(SAYNEXT,"enemy's ships.");
               say(SAYNEXT,"");
               say(SAYNEXT,"ex: FIRE C9");
               return;
          }
          if (sameto(nxtcmd,"grid")) {
               say(SAYTOP,"GRID");
               say(SAYNEXT,"Allows you to alternate");
               say(SAYNEXT,"between the grid which");
               say(SAYNEXT,"displays your ships, and");
               say(SAYNEXT,"the grid which displays");
               say(SAYNEXT,"your shots.");
               return;
          }
     }
     list_commands();
}

void
list_commands(void)                /* list the commands                      */
{
     say(SAYTOP,"COMMANDS:");
     say(SAYNEXT,"");
     say(SAYNEXT," REDRAW   FIRE");
     say(SAYNEXT," SHIPS    GRID");
     say(SAYNEXT," PUT");
     say(SAYNEXT,"");
     say(SAYNEXT,"Type: HELP <command>");
}

void
demo_over(                         /* an unregistered copy ends the game     */
struct player *p)
{
     say(SAYNEXT,"");
     say(SAYNEXT,"**** DEMO OVER ****");
     say(SAYNEXT,"");
     say(SAYNEXT,"Press RETURN");
     clear_player(p);
     p->flags|=OVER;
}

void
cmd_fire(void)                     /* FIRE                                   */
{
     int col,ship,won=0;
     char row,again=0;
     struct shot s;

     if (regdemo && me->hits+me->misses+1 > DEMOLIM) {
          demo_over(me);
          if (me->flags&VSUSER) {
               demo_over(opp);
          }
          return;
     }
     if (me->flags&MYTURN) {
          if (get_square(&row,&col)) {
               switch (shot_square(row,col,0)) {
               case SHIP:
                    if (me->flags&VSUSER) {
                         opp->grid[CELL(row,col)]=HIT;
                         mark_shot(1,1,row,col);
                         if ((ship=sunk_ship(0,row,col)) >= 0) {
                              erase_ship(0,ship,opp->dir[ship],opp->row[ship],
                                         opp->col[ship],opp->flags&SHOTGRID);
                              opp->row[ship]=0;
                              say(SAYTOP,"Ship at %c%d sunk!",row,col);
                              if (--opp->ships <= 0) {
                                   you_lost();
                                   setmem(opp,sizeof(struct player),0);
                                   opp->flags|=OVER;
                                   won=1;
                              }
                         }
                         else {
                              say(SAYTOP,"Ship at %c%d hit!",row,col);
                         }
                         if (!won) {
                              say(SAYNEXT,"Your move, %s",
                                  uacoff(me->opponent-1)->userid);
                         }
                         send_opponent();
                    }
                    else {
                         me->cgrid[CELL(row,col)]=HIT;
                         if ((ship=sunk_ship(0,row,col)) >= 0) {
                              me->crow[ship]=0;
                              if (--me->cships <= 0) {
                                   won=1;
                              }
                         }
                    }
                    mark_shot(0,1,row,col);
                    if (ship >= 0) {
                         show_enemy();
                         say(SAYTOP,"You sunk %s's",
                             (me->flags&VSUSER) ? uacoff(me->opponent-1)->userid
                                                : "the enemy");
                         say(SAYNEXT,"%s!",shiptypes[ship].name);
                         if (won) {
                              say(SAYNEXT,"");
                              say(SAYNEXT,"Fleet destroyed!");
                              say(SAYNEXT,"GAME OVER - YOU WON!");
                              say(SAYNEXT,"");
                              say(SAYNEXT,"Press RETURN");
                         }
                    }
                    else {
                         say(SAYTOP,"     >>> HIT! <<<");
                    }
                    me->hits++;
                    show_hits();
                    show_last(row,col);
                    if (won) {
                         clear_player(me);
                         me->flags|=OVER;
                    }
                    break;
               case EMPTY:
                    if (me->flags&VSUSER) {
                         opp->grid[CELL(row,col)]=MISS;
                         mark_shot(1,0,row,col);
                         say(SAYTOP,"%s's shot missed!",usaptr->userid);
                         say(SAYNEXT,"Your move, %s",
                             uacoff(me->opponent-1)->userid);
                         send_opponent();
                    }
                    else {
                         me->cgrid[CELL(row,col)]=MISS;
                    }
                    mark_shot(0,0,row,col);
                    say(SAYTOP,"     >>> MISS <<<");
                    me->misses++;
                    show_misses();
                    show_last(row,col);
                    break;
               default:
                    again=1;
                    if (me->flags&VSUSER) {
                         say(SAYTOP,"%s's shot missed!",usaptr->userid);
                         say(SAYNEXT,"Your move, %s",
                             uacoff(me->opponent-1)->userid);
                         send_opponent();
                    }
                    say(SAYTOP,"You already shot there!");
                    me->misses++;
                    show_misses();
                    show_last(row,col);
               }
               if (!won && !again) {
                    if (me->flags&VSUSER) {
                         me->flags&=~MYTURN;
                         opp->flags|=MYTURN;
                    }
                    else {
                         me->flags&=~MYTURN;
                         if (computer_fire(&s,0) != SHOTWON) {
                              me->flags|=MYTURN;
                         }
                         else {
                              you_lost();
                              clear_player(me);
                              me->flags|=OVER;
                         }
                    }
               }
          }
          else {
               say(SAYNEXT,"");
               say(SAYNEXT,"ex: FIRE C9");
          }
     }
     else if (me->flags&READY) {
          say(SAYTOP,"It's not your turn!");
     }
     else {
          say(SAYTOP,"The game hasn't begun");
          say(SAYNEXT,"yet!");
     }
}

int                                /*   1 = good                             */
get_square(                        /* read a square, like C5                 */
char *row,
int *col)
{
     if (morcnc()) {
#ifdef GCWINNT
          if (toupper(*row=cncchr()) >= 'A' && *row <= 'I') {
               if (morcnc() && (*col=cncint()) > 0 && *col < NCOLS+1
                && *nxtcmd == '\0') {
                    return(1);
               }
#else
          if (toupper(*row=cncchr()) >= 'A' && *row <= 'I' && morcnc()
           && (*col=cncint()) > 0 && *col < NCOLS+1 && *nxtcmd == '\0') {
               return(1);
#endif
          }
          say(SAYTOP,"Invalid coordinates!");
#ifdef GCWINNT
          return(0);
#endif
     }
     else {
          say(SAYTOP,"What coordinates?");
#ifdef GCWINNT
          return(0);
#endif
     }
#ifndef GCWINNT
     return(0);
#endif
}

void
cmd_ready(void)                    /* READY: the fleet is set up             */
{
     int i;

     if (me->flags&PLACING) {
          for (i=0 ; i < NSHIPS ; i++) {
               if (me->dir[i] == 0) {
                    say(SAYTOP,"You still have ships to");
                    say(SAYNEXT,"set up!");
                    return;
               }
          }
          me->flags&=~PLACING;
          me->flags|=READY;
          me->ships=NSHIPS;
          if (me->flags&VSUSER) {
#ifdef GCWINNT
               prf(ESC"[%d;%dH",7,67);
#else
               prf("\x1b[%d;%dH",7,67);
#endif
               prf("%3d",me->ships);
               say(SAYTOP,"Your opponent is ready!");
               if (opp->flags&READY) {
                    say(SAYLAST,"You start off the game",usaptr->userid);
                    outprf(usrnum);
                    me->flags|=MYTURN;
               }
               send_opponent();
          }
          else {
               say(SAYTOP,"You start off the");
               say(SAYNEXT,"game, %s",usaptr->userid);
               me->flags|=MYTURN;
          }
     }
}

void
cmd_ships(void)                    /* SHIPS: list the ships                  */
{
     int i;

     for (i=0 ; i < NSHIPS ; i++) {
          if (me->row[i]) {
               say(i == 0,"%c%-2d - %s",me->row[i],me->col[i],
                   shiptypes[i].name);
          }
          else if (me->flags&PLACING) {
               say(i == 0,"%d - %-10s - size(%d)",i+1,shiptypes[i].name,
                   shiptypes[i].size);
          }
          else {
               say(i == 0,"    - %-10s (sunk)",shiptypes[i].name);
          }
     }
     if (me->flags&PLACING) {
          say(SAYNEXT,"Set up your fleet,");
          say(SAYNEXT,"type READY when done.");
     }
}

void
cmd_put(void)                      /* PUT: set up a ship                     */
{
     int dir,ship,col;
     char row;

     if (!(me->flags&PLACING)) {
          say(SAYTOP,"You can't rearrange");
          say(SAYNEXT,"your ships now!");
          return;
     }
     if (morcnc() && (ship=cncint()) >= 1 && ship <= NSHIPS) {
          ship--;
          skip_comma();
          if (morcnc() && (sameto("a",nxtcmd) || sameto("d",nxtcmd))) {
               dir=ACROSS;
               if (sameto("d",nxtcmd)) {
                    dir=DOWN;
               }
               while (*nxtcmd != ',' && *nxtcmd != ' ' && *nxtcmd != '\0') {
                    nxtcmd++;
               }
               skip_comma();
               if (get_square(&row,&col) && place_ship(ship,dir,row,col)) {
                    me->row[ship]=row;
                    me->col[ship]=col;
                    me->dir[ship]=dir;
               }
               return;
          }
     }
     say(SAYTOP,"Invalid or missing");
     say(SAYNEXT,"parameters!");
     say(SAYNEXT,"");
     say(SAYNEXT,"ex: PUT 1,down,D3");
}

void
skip_comma(void)                   /* pass a comma in the input              */
{
     if (morcnc() && *nxtcmd == ',') {
          nxtcmd++;
     }
}

int                                /*   1 = placed                           */
place_ship(                        /* put a ship on the board                */
int ship,
int dir,
char row,
int col)
{
     char r;
     int i,c;

     if (me->row[ship]) {
          erase_ship(1,ship,me->dir[ship],me->row[ship],me->col[ship],
                     me->flags&SHOTGRID);
     }
     for (i=0,r=row,c=col ; i < shiptypes[ship].size ; i++) {
          if (r < 'A' || r > 'I' || c < 1 || c > NCOLS) {
               say(SAYTOP,"Ship won't fit at that");
               say(SAYNEXT,"location and direction!");
               return(0);
          }
          if (own_square(r,c)) {
               say(SAYTOP,"Position occupied, or");
               say(SAYNEXT,"overlaps another ship!");
               return(0);
          }
          if (dir == DOWN) {
               r=r+1;
          }
          else {
               c++;
          }
     }
     set_color(32);
     for (i=0 ; i < shiptypes[ship].size ; i++) {
#ifdef GCWINNT
          prf(ESC"[%d;%dH",LINE(row),col*4+1);
#else
          prf("\x1b[%d;%dH",(row-'@')*2,col*4+1);
#endif
          prf("█");
          if (i < shiptypes[ship].size-1) {
               if (dir == DOWN) {
#ifdef GCWINNT
                    prf(ESC"[%dB",1);
                    prf(ESC"[%dD",1);
#else
                    prf("\x1b[%dB",1);
                    prf("\x1b[%dD",1);
#endif
                    prf("█");
               }
               else {
                    prf("███");
               }
          }
          me->grid[CELL(row,col)]=SHIP;
          if (dir == DOWN) {
               row=row+1;
          }
          else {
               col++;
          }
     }
     return(1);
}

/***************************************************************************
 *   The end of a game                                                     *
 ***************************************************************************/

void
cmd_exit(void)                     /* EXIT, QUIT                             */
{
     quit_game();
     if ((me->flags&MYTURN) || other_turn()) {
          say(SAYTOP,"You forfeit!!");
     }
     else {
          say(SAYTOP,"Game over.");
     }
     say(SAYNEXT,"= Press RETURN =");
     clear_player(me);
     me->flags|=OVER;
}

void
quit_game(void)                    /* tell the other user that it is over    */
{
     if (me->flags&VSUSER) {
          opponent_quit(usaptr->userid);
          send_opponent();
          setmem(opp,sizeof(struct player),0);
          opp->flags|=OVER;
     }
}

void
send_opponent(void)                /* send what was written to the other user*/
{
     char *p,*q;

     show_arrow();
     if (!(opp->flags&COLOR)) {    /* take the colours out                   */
          for (p=prfbuf ; *p != '\0' ; p=q+1) {
               q=p;
#ifdef GCWINNT
               if (*p == '\033' && *(p+1) == '[') {
#else
               if (*p == '\x1b' && *(p+1) == '[') {
#endif
                    p+=2;
                    while (isdigit(*p) || *p == ';') {
                         p++;
                    }
                    if (*p == 'm') {
                         movmem(++p,q--,strlen(p)+1);
                    }
               }
          }
     }
     outprf(me->opponent-1);
}

void
opponent_quit(                     /* tell a player that the other one left  */
char *name)
{
     say(SAYTOP,"%s just quit!",name);
     if ((me->flags&MYTURN) || other_turn()) {
          say(SAYNEXT,"You win by forfeit,");
     }
     say(SAYLAST,"= Press RETURN =");
}

void
leave_screen(void)                 /* back from the game to the menu         */
{
     usrptr->crdrat-=surcharge;
     usrptr->flags&=~NOINJO;
     rstrxf();
     btutsw(usrnum,usaptr->scnwid);
#ifdef GCWINNT
     prf(ESC"[2J");
#else
     prf("\x1b[2J");
#endif
     set_color(37);
     if (regdemo) {
          prfmsg(DEMOVR);
     }
     show_prompt(SEAMNU);
     cncall();
}

/***************************************************************************
 *   The figures beside the grid                                           *
 ***************************************************************************/

void
show_enemy(void)                   /* ships the other side has left          */
{
#ifdef GCWINNT
     prf(ESC"[%d;%dH",7,67);
#else
     prf("\x1b[%d;%dH",7,67);
#endif
     prf("%3d",(me->flags&VSUSER) ? opp->ships : me->cships);
}

void
show_hits(void)
{
#ifdef GCWINNT
     prf(ESC"[%d;%dH",10,67);
#else
     prf("\x1b[%d;%dH",10,67);
#endif
     prf("%3d",me->hits);
}

void
show_misses(void)
{
#ifdef GCWINNT
     prf(ESC"[%d;%dH",11,67);
#else
     prf("\x1b[%d;%dH",11,67);
#endif
     prf("%3d",me->misses);
}

void
show_last(                         /* the last shot                          */
char row,
int col)
{
#ifdef GCWINNT
     prf(ESC"[%d;%dH",12,67);
#else
     prf("\x1b[%d;%dH",12,67);
#endif
     prf("%3s",spr2("%c%d",row,col));
}

void
send_message(                      /* show what the other player typed       */
char *text)
{
     set_color(37);
#ifdef GCWINNT
     prf(ESC"[%d;%dH",22,1);
     prf(ESC"[K");
#else
     prf("\x1b[%d;%dH",22,1);
     prf("\x1b[K");
#endif
     prf(text);
     show_arrow();
}

void
#ifdef GCWINNT
menu_key(                          /* any other key typed at the menu        */
short key)
#else
menu_key(                          /* any other key typed at the menu        */
int key)
#endif
{
     switch (key) {
     case '?':
          show_help();
          break;
     case 'X':
          user_exit();
          break;
     default:
          msgreprompt(isprint(*nxtcmd) ? BADCMD : BADSEL,key);
     }
}

/***************************************************************************
 *   More of what the server calls                                         *
 ***************************************************************************/

void
sea_finrou(void)                   /* the server shuts down                  */
{
     clsmsg(seamb);
}

int                                /*   0 = no                               */
still_there(void)                  /* is the other user still in the game    */
{
     if (me->opponent > 0 && !(me->flags&PLACING) && !(opp->flags&PLAYING)) {
          opponent_quit(uacoff(me->opponent-1)->userid);
          clear_player(me);
          me->flags|=OVER;
          return(0);
     }
     return(1);
}

void
sea_huprou(void)                   /* a user hangs up                        */
{
     if (usrptr->state == seastt) {
          substt=usrptr->substt;
          closefile(&me->helpfp);
          if ((me->flags&PLAYING) && still_there()) {
               quit_game();
          }
          usrptr->substt=substt;
     }
}

int
other_turn(void)                   /* is it the other side's turn            */
{
#ifdef GCWINNT
     if (me->flags&VSUSER) {
          return(opp->flags&MYTURN);
     }
     return(me->flags&COMPTURN);
#else
     return((me->flags&VSUSER) ? opp->flags&MYTURN : me->flags&COMPTURN);
#endif
}

void
sea_stsrou(void)                   /* a status of the channel                */
{
     setmbk(seamb);
     substt=usrptr->substt;
     switch (status) {
     case OUTMT:                   /* what was sent is out                   */
          clrprf();
          if (me->flags&DRAWING) {
               if (still_there()) {
                    screen_sent();
               }
               outprf(usrnum);
          }
          else if (me->flags&GRIDDING) {
               if (still_there()) {
                    grid_sent();
               }
               outprf(usrnum);
          }
          else {
               dfsthn();
          }
          break;
     case CYCLE:                   /* next part of the instructions          */
          if (substt == RDFILE) {
               if (!showpage(&me->helpfp)) {
                    show_prompt(SEAMNU);
                    outprf(usrnum);
               }
          }
#ifdef GCWINNT
          else if ((me->flags&PLAYING) == 0) {
#else
          else if (!(me->flags&PLAYING)) {
#endif
               dfsthn();
          }
          break;
     default:
          dfsthn();
     }
     usrptr->substt=substt;
}

int                                /*   1 = there was one                    */
accept_challenge(void)             /* take up another user's challenge       */
{
     int i;
     struct player *p;

     for (i=0 ; i < nterms ; i++) {
          if (i != usrnum) {
               p=plroff(i);
               if (p->opponent-1 == usrnum) {
                    me->flags|=VSUSER;
                    me->opponent=i+1;
#ifdef GCWINNT
                    if ((me->flags&ASKED) == 0) {
#else
                    if (!(me->flags&ASKED)) {
#endif
                         prfmsg(READYPLA);
                         outprf(i);
                    }
                    return(1);
               }
          }
     }
     return(0);
}
