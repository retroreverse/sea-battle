/* AGENTLIB.H: the part of the Soft Arts library for client/server agents */
#ifdef GCWINNT
#ifndef AGENTLIB_H
#define AGENTLIB_H

extern short rsplen;                /* length of the answer, -1 = a text      */
extern char *rspptr;               /* the answer                             */
extern struct flddef *rspfda;      /* its field descriptions, NULL = none    */

void agent_read(int direction,struct saunam *dpknam);
void agent_write(struct saunam *dpknam,USHORT length,VOID *value);
void agent_done(void);
void abort(void);
void finish_response(void);
void hold_response(void);
void clean_text(char *text);
void skip_to_letter(char *text);
void join_lines(char *text);

/* the module's own: what agent_read() and agent_write() call */
int sea_read(int direction,struct saunam *dpknam);
int sea_write(struct saunam *dpknam,USHORT length,void *value);

#endif
#else
#ifndef AGENTLIB_H
#define AGENTLIB_H

extern int rsplen;                 /* length of the answer, -1 = a text      */
extern char *rspptr;               /* the answer                             */

void agent_read(int direction,struct saunam *dpknam);
void agent_write(struct saunam *dpknam,USHORT length,VOID *value);
void agent_done(void);
void abort(void);
void finish_response(void);
void hold_response(void);
void clean_text(char *text);
void skip_to_letter(char *text);
void join_lines(char *text);

/* the module's own: what agent_read() and agent_write() call */
int sea_read(int direction,struct saunam *dpknam);
int sea_write(struct saunam *dpknam,unsigned length,void *value);

#endif
#endif
