/***************************************************************************
 *   SFASEA.H                                                              *
 *                                                                         *
 *   Sea Battle:  the player's record, the constants of the game and the   *
 *   functions of its three source files.                                  *
 ***************************************************************************/
#ifdef GCWINNT
#ifndef SFASEA_H
#define SFASEA_H

#define NSHIPS  5                  /* ships in a fleet                       */
#define NROWS   9                  /* rows of the board, A to I              */
#define NCOLS   12                 /* columns of the board, 1 to 12          */
#define NCELLS  (NROWS*NCOLS)      /* squares of the board                   */
#define DEMOLIM 15                 /* shots an unregistered copy allows      */

#define CELL(row,col) ((row)*NCOLS+(col)-('A'*NCOLS+1))  /* index into a board */
#define LINE(row) ((row)*2-'@'*2)  /* line of the screen of a row            */

#define ESC     "\033"             /* starts an ANSI screen command          */
#define HITMARK "\017"             /* the sign that marks a hit              */

/* values of a square */
#define EMPTY   0                  /* nothing here                           */
#define HIT     1                  /* a ship that has been hit               */
#define SHIP    2                  /* a ship                                 */
#define MISS    3                  /* a shot that hit nothing                */

/* directions of a ship */
#define DOWN    1
#define ACROSS  2

/* what a shot did */
#define SHOTSUNK 4                 /* sank a ship                            */
#define SHOTWON  5                 /* sank the last ship                     */
#define SHOTTURN 6                 /* not fired: not the player's turn       */
#define SHOTDUP  8                 /* a square that was shot at before       */

/* where say() writes */
#define SAYNEXT 0                  /* next line of the message window        */
#define SAYTOP  1                  /* clear the window, first line           */
#define SAYLAST 2                  /* next line, then the command prompt     */
#define SAYONLY 3                  /* clear, first line, then the prompt     */

/* bits of player.flags */
#define LEAVING  0x0001            /* leaves the module                      */
#define PLACING  0x0002            /* is setting up the fleet                */
#define READY    0x0004            /* the fleet is set up                    */
#define MYTURN   0x0008            /* may fire                               */
#define COLOR    0x0010            /* wants colours                          */
#define SHOTGRID 0x0020            /* looks at the grid of his shots         */
#define COMPTURN 0x0040            /* the computer's turn (client only)      */
#define HUNTING  0x0100            /* the computer has found a ship          */
#define OVER     0x0200            /* the game is over, waits for RETURN     */
#define DRAWING  0x0400            /* the screen is being sent               */
#define GRIDDING 0x0800            /* the grid is being sent                 */
#define PLAYING  0x1000            /* in a game                              */
#define VSUSER   0x2000            /*   against another user                 */
#define COUNTED  0x4000            /* counts for the limit of players        */
#define ASKED    0x8000            /* asked the other user for the game      */

struct shot {                      /* a shot                                 */
     int col;                      /* +00  1 to 12                           */
     char row;                     /* +04  'A' to 'I'                        */
     int result;                   /* +08  what it did                       */
};

struct boat {                      /* a ship as the client sends it          */
     int dir;                      /* +00  DOWN or ACROSS                    */
     int col;                      /* +04  first square                      */
     char row;                     /* +08                                    */
     int ship;                     /* +0C  number of the ship, 0 to 4        */
};

struct player {                    /* one for every channel                  */
     int opponent;                 /* +000 his channel+1; -1 = computer      */
     int lastmenu;                 /* +004 state that showed its long menu   */
     char dftkey;                  /* +008 what RETURN stands for            */
     int ships;                    /* +00C ships left                        */
     int hits;                     /* +010 shots that hit                    */
     int misses;                   /* +014 shots that did not                */
     char row[NSHIPS];             /* +018 his ships: row, 0 = none or sunk  */
     int col[NSHIPS];              /* +020            column                 */
     int dir[NSHIPS];              /* +034            direction, 0 = not set */
     int grid[NCELLS];             /* +048 his board                         */
     int cships;                   /* +1F8 the computer's ships left         */
     char crow[NSHIPS];            /* +1FC the computer's ships              */
     int ccol[NSHIPS];             /* +204                                   */
     int cdir[NSHIPS];             /* +218                                   */
     int cgrid[NCELLS];            /* +22C the computer's board              */
     char openrow[NCELLS+1];       /* +3DC squares the computer may pick     */
     int opencol[NCELLS];          /* +44C                                   */
     FILE *helpfp;                 /* +5FC the instructions, while shown     */
     short flags;                  /* +600                                   */
     struct shot last;             /* +604 his last shot (client only)       */
     int placed;                   /* +610 ships set up (client only)        */
     int boats[3*NSHIPS];          /* +614 column, row, direction of each    */
     int firstcol;                 /* +650 first hit on the ship it hunts    */
     char firstrow;                /* +654                                   */
     int nextcol;                  /* +658 where the computer shoots next    */
     char nextrow;                 /* +65C                                   */
     char hunt;                    /* +65D direction it tries, 1 to 4        */
     int hunthits;                 /* +660 hits on that ship                 */
};

struct shiptype {
     char *name;
     int size;                     /* squares                                */
};

struct command {                   /* a command of the game                  */
     char *name;
     void (*rou)(void);
};

/*--- SFASEA.C -----------------------------------------------------------*/

extern char mdfname[];             /* the module's .MDF file                 */
extern struct shiptype shiptypes[];
extern char *hostname;             /* the host it is made for                */
extern int seastt;                 /* the module's number                    */
extern struct player *players;     /* the records, one for every channel     */
extern struct player *me;          /* the record of this user                */
extern struct player *opp;         /* the record of the other player         */
extern int substt;                 /* this user's substate                   */
extern int surcharge;              /* credits a minute during a game         */
extern int msgline;                /* next line of the message window        */
extern HMCVFILE seamb;             /* SFASEA.MCV                             */

void EXPORT init__sfasea(void);
GBOOL sea_sttrou(void);
int short_input(void);
void user_exit(void);
void show_help(void);
void menu_command(void);
void start_game(void);
void begin_game(void);
void cmd_redraw(void);
void screen_sent(void);
void cmd_grid(void);
void show_ships_grid(int lines);
void show_shots_grid(int lines);
void grid_sent(void);
void draw_lines(void);
void draw_shots(int (*square)());
void game_command(void);
void cmd_help(void);
void list_commands(void);
void demo_over(struct player *p);
void cmd_fire(void);
int get_square(char *row,int *col);
void cmd_ready(void);
void cmd_ships(void);
void cmd_put(void);
void skip_comma(void);
int place_ship(int ship,int dir,char row,int col);
void cmd_exit(void);
void quit_game(void);
void send_opponent(void);
void opponent_quit(char *name);
void leave_screen(void);
void show_enemy(void);
void show_hits(void);
void show_misses(void);
void show_last(char row,int col);
void send_message(char *text);
void menu_key(short key);
void sea_finrou(void);
int still_there(void);
void sea_huprou(void);
int other_turn(void);
void sea_stsrou(void);
int accept_challenge(void);

/*--- SEAUTIL.C ----------------------------------------------------------*/

struct player *plroff(int chan);
int find_opponent(int chan);
int sunk_ship(int mine,char row,int col);
int shot_square(char row,int col,int mine);
void pick_square(char *row,int *col);
void computer_fleet(void);
void open_squares(void);
int own_square(char row,int col);
struct player *find_player(void);
int challenge(char *uid,char quiet);
int select_user(int chan);
void show_prompt(int state);
void show_arrow(void);
void set_color(int color);
int count_players(void);
int computer_fire(struct shot *s,char quiet);
void you_lost(void);
void erase_ship(int clear,int ship,int dir,char row,int col,int hidden);
void say(int where,char *fmt,...);
void mark_shot(int fromother,int hit,char row,int col);
void clear_player(struct player *p);
void show_hit(char row,int col);
void show_miss(char row,int col);

/*--- SEAAGENT.C ---------------------------------------------------------*/

void init_agent(void);

#endif
#else
#ifndef SFASEA_H
#define SFASEA_H

#define NSHIPS  5                  /* ships in a fleet                       */
#define NROWS   9                  /* rows of the board, A to I              */
#define NCOLS   12                 /* columns of the board, 1 to 12          */
#define NCELLS  (NROWS*NCOLS)      /* squares of the board                   */
#define DEMOLIM 15                 /* shots an unregistered copy allows      */

#define CELL(row,col) (((row)-'A')*NCOLS+(col)-1)  /* index into a board     */

/* values of a square */
#define EMPTY   0                  /* nothing here                           */
#define HIT     1                  /* a ship that has been hit               */
#define SHIP    2                  /* a ship                                 */
#define MISS    3                  /* a shot that hit nothing                */

/* directions of a ship */
#define DOWN    1
#define ACROSS  2

/* what a shot did */
#define SHOTSUNK 4                 /* sank a ship                            */
#define SHOTWON  5                 /* sank the last ship                     */
#define SHOTTURN 6                 /* not fired: not the player's turn       */
#define SHOTDUP  8                 /* a square that was shot at before       */

/* where say() writes */
#define SAYNEXT 0                  /* next line of the message window        */
#define SAYTOP  1                  /* clear the window, first line           */
#define SAYLAST 2                  /* next line, then the command prompt     */
#define SAYONLY 3                  /* clear, first line, then the prompt     */

/* bits of player.flags */
#define LEAVING  0x0001            /* leaves the module                      */
#define PLACING  0x0002            /* is setting up the fleet                */
#define READY    0x0004            /* the fleet is set up                    */
#define MYTURN   0x0008            /* may fire                               */
#define COLOR    0x0010            /* wants colours                          */
#define SHOTGRID 0x0020            /* looks at the grid of his shots         */
#define COMPTURN 0x0040            /* the computer's turn (client only)      */
#define HUNTING  0x0100            /* the computer has found a ship          */
#define OVER     0x0200            /* the game is over, waits for RETURN     */
#define DRAWING  0x0400            /* the screen is being sent               */
#define GRIDDING 0x0800            /* the grid is being sent                 */
#define PLAYING  0x1000            /* in a game                              */
#define VSUSER   0x2000            /*   against another user                 */
#define COUNTED  0x4000            /* counts for the limit of players        */
#define ASKED    0x8000            /* asked the other user for the game      */

struct target {                    /* a square                               */
     int col;                      /* +00  1 to 12                           */
     char row;                     /* +02  'A' to 'I'                        */
};

struct shot {                      /* a shot                                 */
     int col;                      /* +00  1 to 12                           */
     char row;                     /* +02  'A' to 'I'                        */
     int result;                   /* +03  what it did                       */
};

struct boat {                      /* a ship as the client sends it          */
     int dir;                      /* +00  DOWN or ACROSS                    */
     int col;                      /* +02  first square                      */
     char row;                     /* +04                                    */
     int ship;                     /* +05  number of the ship, 0 to 4        */
};

struct player {                    /* one for every channel                  */
     int opponent;                 /* +000 his channel+1; -1 = computer      */
     int lastmenu;                 /* +002 state that showed its long menu   */
     char dftkey;                  /* +004 what RETURN stands for            */
     int ships;                    /* +005 ships left                        */
     int hits;                     /* +007 shots that hit                    */
     int misses;                   /* +009 shots that did not                */
     char row[NSHIPS];             /* +00B his ships: row, 0 = none or sunk  */
     int col[NSHIPS];              /* +010            column                 */
     int dir[NSHIPS];              /* +01A            direction, 0 = not set */
     int grid[NCELLS];             /* +024 his board                         */
     int cships;                   /* +0FC the computer's ships left         */
     char crow[NSHIPS];            /* +0FE the computer's ships              */
     int ccol[NSHIPS];             /* +103                                   */
     int cdir[NSHIPS];             /* +10D                                   */
     int cgrid[NCELLS];            /* +117 the computer's board              */
     char openrow[NCELLS+1];       /* +1EF squares the computer may pick     */
     int opencol[NCELLS];          /* +25C                                   */
     FILE *helpfp;                 /* +334 the instructions, while shown     */
     int flags;                    /* +338                                   */
     struct shot last;             /* +33A his last shot (client only)       */
     int placed;                   /* +33F ships set up (client only)        */
     int boats[3*NSHIPS];          /* +341 column, row, direction of each    */
     struct target first;          /* +35F first hit on the ship it hunts    */
     struct target next;           /* +362 where the computer shoots next    */
     char hunt;                    /* +365 direction it tries, 1 to 4        */
     int hunthits;                 /* +366 hits on that ship                 */
};

struct shiptype {
     char *name;
     int size;                     /* squares                                */
};

struct command {                   /* a command of the game                  */
     char *name;
     void (*rou)(void);
};

/*--- SFASEA.C -----------------------------------------------------------*/

extern char mdfname[];             /* the module's .MDF file                 */
extern struct shiptype shiptypes[];
extern char *hostname;             /* the host it is made for                */
extern int seastt;                 /* the module's number                    */
extern struct player *players;     /* the records, one for every channel     */
extern struct player *me;          /* the record of this user                */
extern struct player *opp;         /* the record of the other player         */
extern int substt;                 /* this user's substate                   */
extern int surcharge;              /* credits a minute during a game         */
extern int msgline;                /* next line of the message window        */
extern HMCVFILE seamb;             /* SFASEA.MCV                             */

void EXPORT init__sfasea(void);
GBOOL sea_sttrou(void);
int short_input(void);
void user_exit(void);
void show_help(void);
void menu_command(void);
void start_game(void);
void begin_game(void);
void cmd_redraw(void);
void screen_sent(void);
void cmd_grid(void);
void show_ships_grid(int lines);
void show_shots_grid(int lines);
void grid_sent(void);
void draw_lines(void);
void draw_shots(int (*square)());
void game_command(void);
void cmd_help(void);
void list_commands(void);
void demo_over(struct player *p);
void cmd_fire(void);
int get_square(char *row,int *col);
void cmd_ready(void);
void cmd_ships(void);
void cmd_put(void);
void skip_comma(void);
int place_ship(int ship,int dir,char row,int col);
void cmd_exit(void);
void quit_game(void);
void send_opponent(void);
void opponent_quit(char *name);
void leave_screen(void);
void show_enemy(void);
void show_hits(void);
void show_misses(void);
void show_last(char row,int col);
void send_message(char *text);
void menu_key(int key);
void sea_finrou(void);
int still_there(void);
void sea_huprou(void);
int other_turn(void);
void sea_stsrou(void);
int accept_challenge(void);

/*--- SEAUTIL.C ----------------------------------------------------------*/

struct player *plroff(int chan);
int find_opponent(int chan);
int sunk_ship(int mine,char row,int col);
int shot_square(char row,int col,int mine);
void pick_square(char *row,int *col);
void computer_fleet(void);
void open_squares(void);
int own_square(char row,int col);
struct player *find_player(void);
int challenge(char *uid,char quiet);
int select_user(int chan);
void show_prompt(int state);
void show_arrow(void);
void set_color(int color);
int count_players(void);
int computer_fire(struct shot *s,char quiet);
void you_lost(void);
void erase_ship(int clear,int ship,int dir,char row,int col,int hidden);
void say(int where,char *fmt,...);
void mark_shot(int fromother,int hit,char row,int col);
void clear_player(struct player *p);
void show_hit(char row,int col);
void show_miss(char row,int col);

/*--- SEAAGENT.C ---------------------------------------------------------*/

void init_agent(void);

#endif
#endif
