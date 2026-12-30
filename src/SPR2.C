/***************************************************************************
 *                                                                         *
 *   SPR2.C                                                                *
 *                                                                         *
 *   spr2(), the printf-style front of the text ring of VSPR2.C.           *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "seahost.h"
#include "sfalib.h"

/*
Formats text printf-style into the text ring (VSPR2.C) and returns it.
*/
char* spr2(           /* printf into the string ring          */
           char* fmt, /*   printf-style format                */
           ...)       /*   arguments for the format           */
{
  char* p;
  va_list ap;

  va_start(ap, fmt);
  p = vspr2(fmt, ap);
  return (p);
}
