#ifdef GCWINNT
/* SEAHOST.H: Worldgroup 3 for Windows NT, the server this Sea Battle was sold for. */
#ifndef SEAHOST_H
#define SEAHOST_H

#define HOSTNAME "WG3NT"

#endif
#else
/* SEAHOST.H: what differs between the servers Sea Battle was sold for.
   GCDOS is defined by the options of the Worldgroup 3 SDK only. */
#ifndef SEAHOST_H
#define SEAHOST_H

#ifdef GCDOS                       /* Worldgroup 3 for DOS                   */
#define HOSTNAME "WG3D"
#else                              /* Worldgroup 1 and 2                     */
#define HOSTNAME "WG12"
#define HMCVFILE FILE *            /* an open message file                   */
#define GBOOL    int
#define VOID     void
#define USHORT   unsigned
#define usroff(chan) (&user[chan])
#define usrcls   class             /* same field, renamed in Worldgroup 3    */
                                   /* no field descriptions on this server   */
#define senddpk(chan,app,pri,name,len,value,fda) senddpk(chan,app,pri,name,len,value)
#define rsp2read(name,len,value,fda) rsp2read(name,len,value)
#define rsp2write(ok,len,value,fda) rsp2write(ok,len,value)
#endif

#endif
#endif
