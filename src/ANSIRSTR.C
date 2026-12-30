/***************************************************************************
 *                                                                         *
 *   ANSIRSTR.C                                                            *
 *                                                                         *
 *   Output translation for Sea Battle.  ansirstrxf() runs the              *
 *   kernel's rstrxf() with the user's page-break length set to            *
 *   "continuous" (CTNUOS) and puts the user's setting back afterwards.    *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "seahost.h"
#include "sfalib.h"

/*
Runs rstrxf() (the kernel's translation of the user's output stream)
with the screen-break length in the user's account set to CTNUOS (continuous
output, as the SDK's own sources do around rstrxf()), and puts the
user's own setting back afterwards.
*/
void ansirstrxf(void) /* rstrxf() with page breaks off        */
{
  char saved;

  /* the registration guard runs on every call */
  regguard();
  /* keep the user's screen-break setting */
  saved = usaptr->scnbrk;
  /* continuous output: no page breaks */
  usaptr->scnbrk = CTNUOS;
  /* translate the output */
  rstrxf();
  /* put the setting back */
  usaptr->scnbrk = saved;
}
