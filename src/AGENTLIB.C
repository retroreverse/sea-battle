/***************************************************************************
 *   AGENTLIB.C                                                            *
 *                                                                         *
 *   The Soft Arts library:  the routines of a client/server agent.  The   *
 *   module's sea_read() and sea_write() write the answer to prfbuf, or    *
 *   set rspptr and rsplen; these send it.                                 *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "gcspsrv.h"
#include "seahost.h"
#include "agentlib.h"

#ifdef GCWINNT
short rsplen;
#else
int rsplen;
#endif
char *rspptr;
#ifdef GCWINNT
struct flddef *rspfda;
#endif

void
agent_read(                        /* the client reads a dynapak             */
int direction,
struct saunam *dpknam)
{
     if (sea_read(direction,dpknam)) {
          finish_response();
#ifdef GCWINNT
          rsp2read(dpknam,rsplen,rspptr,rspfda);
#else
          rsp2read(dpknam,rsplen,rspptr,NULL);
#endif
     }
     else {
          rejectreq();
     }
     clrprf();
}

void
agent_write(                       /* the client writes a dynapak            */
struct saunam *dpknam,
USHORT length,
VOID *value)
{
     if (sea_write(dpknam,length,value)) {
          finish_response();
#ifdef GCWINNT
          rsp2write(1,rsplen,rspptr,rspfda);
#else
          rsp2write(1,rsplen,rspptr,NULL);
#endif
     }
     else {
          rejectreq();
     }
     clrprf();
}

void
agent_done(void)                   /* a transfer is done                     */
{
}

#ifdef GCWINNT
/* The released module never calls this one: the linker searched the C library before this library, so the agent
   table got the C library's abort(), which ends the server. */
#else
/* The name is the original's: in the Worldgroup 1/2 build the linker took abort() of the
   C start-up object for the agent table instead of this one. */
#endif
void
abort(void)                        /* a transfer was broken off              */
{
}

void
finish_response(void)              /* clean an answer that is in prfbuf      */
{
     if (rspptr == prfbuf) {
          if (*prfbuf == ' ') {
               movmem(prfbuf+1,prfbuf,strlen(prfbuf));
               clean_text(prfbuf);
          }
          else {
               clean_text(prfbuf+1);
          }
     }
}

void
hold_response(void)                /* move the answer from prfbuf to rsptmp  */
{
     int n;

     n=strlen(prfbuf);
     movmem(prfbuf,rsptmp,n+1);
     rspptr=rsptmp;
     rsplen=n;
}

void
clean_text(                        /* make text fit for a client             */
char *text)
{
     stpans(text);
     skip_to_letter(text);
     join_lines(text);
}

void
skip_to_letter(                    /* drop what comes before the first letter*/
char *text)
{
     char *p;

     for (p=text ; *p != '\0' && !isalpha(*p) ; p++) {
     }
     movmem(p,text,strlen(p)+1);
}

void
join_lines(                        /* a line feed becomes a space, or a      */
char *text)                        /*   return after a return                */
{
     int before=-1;
     char *p;

     for (p=text ; *p != '\0' ; p++) {
          switch (*p) {
          case '\n':
               if (before == '\r') {
                    *p='\r';
               }
               else {
                    *p=' ';
               }
               break;
          }
          before=*p;
     }
}
