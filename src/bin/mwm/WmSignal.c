/*
 * Motif
 *
 * Copyright (c) 1987-2012, The Open Group. All rights reserved.
 *
 * These libraries and programs are free software; you can
 * redistribute them and/or modify them under the terms of the GNU
 * Lesser General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * These libraries and programs are distributed in the hope that
 * they will be useful, but WITHOUT ANY WARRANTY; without even the
 * implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
 * PURPOSE. See the GNU Lesser General Public License for more
 * details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with these librararies and programs; if not, write
 * to the Free Software Foundation, Inc., 51 Franklin Street, Fifth
 * Floor, Boston, MA 02110-1301 USA
*/
/*
 * Motif Release 1.2
*/

/*
 * Included Files:
 */

#include "WmGlobal.h" /* This should be the first include */
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>


/*
 * include extern functions
 */

#include "WmFeedback.h"
#include "WmFunction.h"


/*
 * Function Declarations:
 */

#include "WmSignal.h"


/*
 * Global Variables:
 */



/*
 * The termination signals are only noted in the signal handler; the
 * work (a confirmation dialog or the shutdown) is done by
 * QuitWmSignalCallback from the event loop, because Xlib and Xt are
 * not async-signal-safe.
 */
static XtSignalId quitSignalId;

static void QuitWmSignalCallback (XtPointer client_data, XtSignalId *id);


/*************************************<->*************************************
 *
 *  SetupWmSignalHandlers ()
 *
 *
 *  Description:
 *  -----------
 *  This function sets up the signal handlers for the window manager.
 *  It must be called after wmGD.mwmAppContext has been created.
 *
 *************************************<->***********************************/

void SetupWmSignalHandlers (int dummy)
{
    void (*signalHandler) (int);

    quitSignalId = XtAppAddSignal (wmGD.mwmAppContext, QuitWmSignalCallback,
				   NULL);


    signalHandler = signal (SIGINT, SIG_IGN);
    if (signalHandler != SIG_IGN)
    {
	signal (SIGINT, QuitWmSignalHandler);
    }

    signalHandler = signal (SIGHUP, SIG_IGN);
    if (signalHandler != SIG_IGN)
    {
	signal (SIGHUP, QuitWmSignalHandler);
    }

    signal (SIGQUIT, QuitWmSignalHandler);

    signal (SIGTERM, QuitWmSignalHandler);

    signal (SIGCHLD, ChildProcSignalHandler);


} /* END OF FUNCTION SetupWmSignalHandlers */


/*************************************<->*************************************
 *
 *  QuitWmSignalHandler ()
 *
 *
 *  Description:
 *  -----------
 *  This function is called on receipt of a signal that is to terminate the
 *  window manager.  It only tells Xt about the signal (XtNoticeSignal is
 *  the one Xt function that may be called from a signal handler); the
 *  event loop then calls QuitWmSignalCallback.
 *
 *************************************<->***********************************/

void QuitWmSignalHandler (int dummy)
{
    XtNoticeSignal (quitSignalId);

} /* END OF FUNCTION QuitWmSignalHandler */


/*************************************<->*************************************
 *
 *  QuitWmSignalCallback ()
 *
 *
 *  Description:
 *  -----------
 *  Called from the event loop after a signal that is to terminate the
 *  window manager: asks for confirmation if the "kill" feedback is on,
 *  otherwise quits.
 *
 *************************************<->***********************************/

static void QuitWmSignalCallback (XtPointer client_data, XtSignalId *id)
{
    if (wmGD.showFeedback & WM_SHOW_FB_KILL)
    {
	ConfirmAction (ACTIVE_PSD, QUIT_MWM_ACTION);
	XFlush(DISPLAY);
    }
    else
    {
	Do_Quit_Mwm(False);
    }

} /* END OF FUNCTION QuitWmSignalCallback */


/*************************************<->*************************************
 *
 *  ChildProcSignalHandler ()
 *
 *
 *  Description:
 *  -----------
 *  This function is called on receipt of a signal that the child of the
 *  window manager has terminated.
 *  This child signal handler is primarily used to wait() for child
 *  processes that were inherited from the user's .xsession if the last
 *  command in the .xsession is a "exec mwm".  These inherited child
 *  processes were not spawned the WmFunction.c:F_Exec() routine and
 *  therefore would not be reaped by the wait() in that routine until
 *  a menu item using F_Exec() was invoked by the user.
 *
 *************************************<->***********************************/

void ChildProcSignalHandler (int dummy)
{
   int status;
   void (*intStat) (int);
   void (*quitStat) (int);

   intStat = signal (SIGINT, SIG_IGN);
   quitStat = signal (SIGQUIT, SIG_IGN);

   wait(&status);
   signal(SIGCHLD, ChildProcSignalHandler);

   signal (SIGINT, intStat);
   signal (SIGQUIT, quitStat);
}
