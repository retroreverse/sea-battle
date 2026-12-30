/***************************************************************************
 *   SEAAGENT.C                                                            *
 *                                                                         *
 *   Sea Battle:  the agent for the client program.  The client reads and  *
 *   writes dynapaks named "sau:..."; the answers are fields with tabs     *
 *   between them.                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"
#include "seahost.h"
#include "sfasea.h"
#include "sfaseam.h"
#include "sfalib.h"
#include "agentlib.h"

/* bits of the answer to "sau:keys" */
#define MAYSYSOP 1                 /* is the sysop                           */
#define MAYPLAY  2                 /* has the key to play                    */
#define MAYAGENT 5                 /* has the key for the client             */

void begin_request(void);
int may_play(void);
void send_access(void);
void notify(int chan,char *event);
void find_challenge(void);
void accept_player(void);
void ask_player(char *name);
void new_game(void);
void deploy_boat(char *name);
int place_boat(struct boat *b);
void fire_shot(char *name);
int player_shot(struct shot *s,int *ship);
void quit_client(void);
void list_online(void);

struct agent seaagent={
     "SFASEA",agent_read,agent_write,agent_done,abort
};
char rowletters[]="ABCDEFGHI";
#ifdef GCWINNT
short rights;                      /* the answer to "sau:keys"               */
#else
int rights;                        /* the answer to "sau:keys"               */
#endif
char *agtkey;                      /* key for the client                     */

void
begin_request(void)                /* get ready to answer a request          */
{
     prf(" ");
     setmbk(seamb);
     me=find_player();
     rspptr=prfbuf;
     rsplen=-1;
#ifdef GCWINNT
     rspfda=NULL;
#endif
}

int                                /*   0 = no, the reason is in prfbuf      */
may_play(void)                     /* may this user play                     */
{
     if (usroff(usrnum)->flags&INVISB) {
          prf("%hd",-6);
          return(0);
     }
     if (!hasmkey(PLAYKEY)) {
          prf("%hd",-4);
          return(0);
     }
     if (regedition > 0 && count_players() >= regedition) {
          prf("%hd",-5);
          return(0);
     }
     return(1);
}

void
init_agent(void)                   /* start-up of the agent                  */
{
     register_agent(&seaagent);
     agtkey=stgopt(AGTKEY);
}

void
send_access(void)                  /* what may this user do                  */
{
     rights=0;
     if ((char)((usrptr->flags&MASTER) ? 1 : 0)) {
          rights|=MAYSYSOP;
     }
     if (hasmkey(PLAYKEY)) {
          rights|=MAYPLAY;
     }
     if (haskey(agtkey)) {
          rights|=MAYAGENT;
     }
     rspptr=(char *)&rights;
     rsplen=sizeof(rights);
}

void
notify(                            /* send an event to a client              */
int chan,
char *event)
{
     char *appid="SFASEA";
     struct saunam name;

     if (qroom(chan,3)) {
          cnvd2s(spr2("sa=%s;u=%s;:%s",appid,uacoff(chan)->userid,event),
                 &name);
          senddpk(chan,appid,3,&name,-1,prfbuf,NULL);
     }
}

int                                /*   0 = reject the request               */
sea_read(                          /* the client reads a dynapak             */
int direction,
struct saunam *dpknam)
{
     char *name;

     if (stdchk(agtkey)) {
          begin_request();
          if (regdemo && me->hits+me->misses >= DEMOLIM) {
               notify(usrnum,"Demo");
               if (me->flags&VSUSER) {
                    if (me->opponent > 0) {
                         notify(me->opponent-1,"Demo");
                    }
                    else {
                         notify(find_opponent(usrnum),"Demo");
                    }
                    setmem(opp,sizeof(struct player),0);
               }
               setmem(me,sizeof(struct player),0);
               return(1);
          }
          name=cnvs2d(dpknam);
          if (sameas("sau:keys",name)) {
               send_access();
               return(1);
          }
          if (sameas("sau:Challenged",name)) {
               if (me->flags&PLAYING) {
                    prf("Already playing");
               }
               else {
                    find_challenge();
               }
               hold_response();
               return(1);
          }
          if (sameto("sau:Playwith",name)) {
               if (me->flags&PLAYING) {
                    prf("Already playing");
               }
               else {
                    ask_player(name);
               }
               return(1);
          }
          if (sameas("sau:Accepted",name)) {
               if (me->flags&PLAYING) {
                    prf("Already playing");
               }
               else {
                    accept_player();
               }
               hold_response();
               return(1);
          }
          if (sameas("sau:Newgame",name)) {
               if (me->flags&PLAYING) {
                    prf("Already playing");
               }
               else {
                    new_game();
               }
               return(1);
          }
          if (sameas("sau:Online",name)) {
               list_online();
               hold_response();
               return(1);
          }
          if (me->flags&PLAYING) {
               if (sameto("sau:Deployboat",name) && (me->flags&PLACING)) {
                    deploy_boat(name);
                    hold_response();
                    return(1);
               }
               if (sameto("sau:Shot",name) && (me->flags&READY)) {
                    fire_shot(name);
                    hold_response();
                    return(1);
               }
          }
          if (sameas("sau:quit",name)) {
               quit_client();
               return(1);
          }
          if (sameas("sau:exit",name)) {
               quit_client();
               return(1);
          }
     }
     return(0);
}

int                                /*   0 = reject the request               */
#ifdef GCWINNT
sea_write(                         /* the client writes a dynapak            */
struct saunam *dpknam,
USHORT length,
void *value)
#else
sea_write(                         /* the client writes a dynapak            */
struct saunam *dpknam,
unsigned length,
void *value)
#endif
{
     char *name;

     if (stdchk(agtkey)) {
          begin_request();
          name=cnvs2d(dpknam);
          if ((me->flags&PLAYING) && sameto("sau:SendMsg",name)) {
               if (me->flags&VSUSER) {
                    prf(value);
                    if (me->opponent > 0) {
                         notify(me->opponent-1,"Message");
                    }
                    else {
                         notify(find_opponent(usrnum),"Message");
                    }
               }
               hold_response();
               return(1);
          }
     }
     return(0);
}

void
find_challenge(void)               /* who has challenged this user           */
{
     char *uid;
     struct player *p;
     int i,found=0;

#ifdef GCWINNT
     if (!may_play()) {
          return;
     }
     me->flags|=COUNTED;
     for (i=0 ; i < nterms ; i++) {
          if (i != usrnum) {
               p=plroff(i);
               if (p->opponent-1 == usrnum) {
                    found=1;
                    uid=uacoff(i)->userid;
                    prf("%d\t%s",found,uid);
                    return;
#else
     if (may_play()) {
          me->flags|=COUNTED;
          for (i=0 ; i < nterms ; i++) {
               if (i != usrnum) {
                    p=plroff(i);
                    if (p->opponent-1 == usrnum) {
                         found=1;
                         uid=uacoff(i)->userid;
                         prf("%d\t%s",found,uid);
                         return;
                    }
#endif
               }
          }
#ifndef GCWINNT
          prf("%d\t",found);
#endif
     }
#ifdef GCWINNT
     prf("%d\t",found);
#endif
}

void
accept_player(void)                /* take up the challenge                  */
{
     int i;
     struct player *p;

     for (i=0 ; i < nterms ; i++) {
          if (i != usrnum) {
               p=plroff(i);
               if (p->opponent-1 == usrnum) {
                    notify(i,"Accepted");
                    me->flags|=VSUSER;
                    p->flags|=VSUSER;
                    return;
               }
          }
     }
}

void
ask_player(                        /* challenge a user, or the computer      */
char *name)
{
     char *uid;
     int result;

     usrptr->crdrat+=surcharge;
     uid=itemidx(name,1);
     uid[strlen(uid)]='\0';
     if (!sameas(uid,"Computer")) {
          result=challenge(uid,1);
     }
     else {
          result=1;
          me->opponent=-1;
     }
     prf("%d\t",result);
}

void
new_game(void)                     /* start a game                           */
{
     int i;

     if (me->flags&VSUSER) {
          opp->ships=NSHIPS;
          opp->flags|=PLAYING;
          opp->flags|=PLACING;
     }
     else {
          computer_fleet();
          for (i=0 ; i < NSHIPS ; i++) {
               me->boats[i*3]=me->ccol[i];
               me->boats[i*3+1]=me->crow[i]-'@';
               me->boats[i*3+2]=me->cdir[i];
          }
     }
     me->flags|=PLAYING;
     me->flags|=PLACING;
     me->ships=NSHIPS;
}

void
deploy_boat(                       /* set up a ship                          */
char *name)
{
     int result;
     struct boat b;
     int i;

     b.ship=atol(itemidx(name,1));
     b.dir=atol(itemidx(name,2));
     b.col=atol(itemidx(name,3));
     b.row=rowletters[(int)atol(itemidx(name,4))-1];
     result=place_boat(&b);
     prf("%d\t",result);
     if (result) {
          me->placed++;
     }
     if (me->placed == NSHIPS) {
          if (me->flags&VSUSER) {
               for (i=0 ; i < NSHIPS ; i++) {
                    me->boats[i*3]=me->col[i];
                    me->boats[i*3+1]=me->row[i]-'@';
                    me->boats[i*3+2]=me->dir[i];
               }
               if (opp->placed == NSHIPS) {
                    me->flags|=READY;
                    opp->flags|=READY;
                    notify(usrnum,"Ready");
                    if (me->opponent > 0) {
                         notify(me->opponent-1,"Ready");
                    }
                    else {
                         notify(find_opponent(usrnum),"Ready");
                    }
               }
               if (me->opponent > 0) {
                    me->flags|=MYTURN;
               }
          }
          else {
               me->flags|=MYTURN;
               me->flags|=READY;
               notify(usrnum,"Ready");
          }
          me->flags&=~PLACING;
     }
}

int                                /*   1 = placed                           */
place_boat(                        /* put a client's ship on the board       */
struct boat *b)
{
     int i,ship,dir,col,c;
     char row,r;

     ship=b->ship;
     dir=b->dir;
     col=b->col;
     row=b->row;
     for (c=col,r=row,i=0 ; i < shiptypes[ship].size ; i++) {
#ifdef GCWINNT
          if (row < 'A' || row > 'I' || col < 1 || col > NCOLS) {
               return(0);
          }
          if (own_square(r,c)) {
#else
          if (row < 'A' || row > 'I' || col < 1 || col > NCOLS
           || own_square(r,c)) {
#endif
               return(0);
          }
          if (dir == DOWN) {
               r++;
          }
          else {
               c++;
          }
     }
     me->row[ship]=row;
     me->col[ship]=col;
     me->dir[ship]=dir;
     for (i=0 ; i < shiptypes[ship].size ; i++) {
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

void
fire_shot(                         /* a shot of the client                   */
char *name)
{
     int result,answer,i;
     struct shot s;
     int ship;
     struct boat b;

     s.col=atol(itemidx(name,1));
     s.row=rowletters[(int)atol(itemidx(name,2))-1];
     result=player_shot(&s,&ship);
     if (result == SHOTDUP || result == SHOTTURN) {
          prf("%d\t",result);
     }
     else if (result == SHOTWON) {
          if (me->flags&VSUSER) {
               b.dir=opp->boats[ship*3+2];
               b.col=opp->boats[ship*3];
               b.row=opp->boats[ship*3+1];
               if (me->opponent > 0) {
                    for (i=0 ; i < NSHIPS ; i++) {
                         prf("%d\t%d\t%d\t",me->boats[i*3],me->boats[i*3+1],
                             me->boats[i*3+2]);
                    }
                    prf("%d\t%d",s.col,s.row-'@');
                    notify(me->opponent-1,"You Lost");
               }
               else {
                    for (i=0 ; i < NSHIPS ; i++) {
                         prf("%d\t%d\t%d\t",me->boats[i*3],me->boats[i*3+1],
                             me->boats[i*3+2]);
                    }
                    prf("%d\t%d",s.col,s.row-'@');
                    notify(find_opponent(usrnum),"You Lost");
               }
               clrprf();
               s.col=opp->last.col;
               s.row=opp->last.row-'@';
               s.result=opp->last.result;
               setmem(opp,sizeof(struct player),0);
          }
          else {
               b.dir=me->cdir[ship];
               b.col=me->boats[ship*3];
               b.row=me->boats[ship*3+1];
          }
          if (b.dir == DOWN) {
               ship+=NSHIPS;
          }
          prf(" %d\t",result);
          if (me->flags&VSUSER) {
               prf("%d\t%d\t%d\t",s.col,s.row,s.result);
          }
          prf("%d\t%d\t%d",b.col,b.row,ship);
          setmem(me,sizeof(struct player),0);
     }
     else {
          prf("%d\t",result);
          if (me->flags&VSUSER) {
               me->last.col=s.col;
               me->last.row=s.row;
               me->last.result=result;
               prf("%d\t%d\t%d\t",opp->last.col,opp->last.row-'@',
                   opp->last.result);
               if (result == SHOTSUNK) {
                    b.dir=opp->boats[ship*3+2];
                    b.col=opp->boats[ship*3];
                    b.row=opp->boats[ship*3+1];
                    if (b.dir == DOWN) {
                         ship+=NSHIPS;
                    }
                    prf("%d\t%d\t%d",b.col,b.row,ship);
               }
          }
          else {
               answer=computer_fire(&s,1);
               s.result=answer;
               prf("%d\t%d\t%d\t",s.col,s.row,s.result);
               if (answer == SHOTWON) {
                    for (i=0 ; i < NSHIPS ; i++) {
                         prf("%d\t%d\t%d\t",me->boats[i*3],me->boats[i*3+1],
                             me->boats[i*3+2]);
                    }
                    setmem(me,sizeof(struct player),0);
               }
               else if (result == SHOTSUNK) {
                    i=ship;
                    if (me->cdir[i] == DOWN) {
                         ship+=NSHIPS;
                    }
                    prf("%d\t%d\t%d",me->boats[i*3],me->boats[i*3+1],ship);
               }
          }
     }
}

int                                /*   what it did                          */
player_shot(                       /* shoot at the other side                */
struct shot *s,
int *ship)                         /*   gets the ship that was sunk          */
{
#ifdef GCWINNT
     int col,sunk,won=0,result;
#else
     int col,won=0,result;
#endif
     char row;
#ifndef GCWINNT
     int sunk;
#endif

     col=s->col;
     row=s->row;
     if (me->flags&MYTURN) {
          switch (shot_square(row,col,0)) {
          case SHIP:
               result=SHIP;
               if (me->flags&VSUSER) {
                    opp->grid[CELL(row,col)]=HIT;
                    if ((sunk=sunk_ship(0,row,col)) >= 0) {
                         opp->row[sunk]=0;
                         result=SHOTSUNK;
                         *ship=sunk;
                         if (--opp->ships <= 0) {
                              result=SHOTWON;
                              won=1;
                         }
                    }
               }
               else {
                    me->cgrid[CELL(row,col)]=HIT;
                    if ((sunk=sunk_ship(0,row,col)) >= 0) {
                         *ship=sunk;
                         me->crow[sunk]=0;
                         if (--me->cships <= 0) {
                              won=1;
                         }
                    }
               }
               if (sunk >= 0) {
                    result=SHOTSUNK;
                    if (won) {
                         result=SHOTWON;
                    }
               }
               me->hits++;
               break;
          case EMPTY:
               result=EMPTY;
               if (me->flags&VSUSER) {
                    opp->grid[CELL(row,col)]=MISS;
               }
               else {
                    me->cgrid[CELL(row,col)]=MISS;
               }
               me->misses++;
               break;
          default:
               result=SHOTDUP;
               me->misses++;
               return(result);
          }
          if (!won) {
               if (me->flags&VSUSER) {
                    opp->flags|=MYTURN;
                    if (me->opponent > 0) {
                         notify(me->opponent-1,"Turn");
                    }
                    else {
                         notify(find_opponent(usrnum),"Turn");
                    }
               }
               else {
                    me->flags|=COMPTURN;
               }
               me->flags&=~MYTURN;
          }
     }
     else {
          result=SHOTTURN;
     }
     return(result);
}

void
quit_client(void)                  /* the client leaves the game             */
{
     int chan;

     if (me->flags&VSUSER) {
          if (me->opponent > 0) {
               notify(me->opponent-1,"Quit");
          }
          else {
               chan=find_opponent(usrnum);
               notify(chan,"Quit");
          }
          setmem(opp,sizeof(struct player),0);
     }
     setmem(me,sizeof(struct player),0);
}

void
list_online(void)                  /* the clients that can be challenged     */
{
     int i;
     char *uid;

     for (i=0 ; i < nterms-1 ; i++) {
          if (i != usrnum && usroff(i)->usrcls == ACTUSR) {
               uid=uacoff(i)->userid;
               if (!(usroff(i)->flags&INVISB) && (usroff(i)->flags&ISGCSU)
                && !(usroff(i)->flags&NOINJO)) {
                    prf("%s\t",uid);
               }
          }
     }
}
