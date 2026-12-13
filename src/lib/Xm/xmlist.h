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
 *
 */
#ifndef _LIST_H
#define _LIST_H
#include <Xm/Ext.h>
#include <Xm/Xm.h>
#ifdef __cplusplus
extern "C" {
#endif
/************************************************************
 *
 * Stack Data structure.
 *
 ************************************************************/
typedef struct _XmStackRec {
  int top, alloc;   /* The top node of the stack, and the number
                         of allocated nodes. */
  XtPointer *elems; /* The stack elements. */
} XmStackRec, *XmStack;

/************************************************************
 *
 *  Global function defs.
 *
 ************************************************************/
XmStack _XmStackInit(void);
void _XmStackFree(XmStack), _XmStackPush(XmStack, XtPointer);
XtPointer _XmStackPop(XmStack);

/************************************************************
 *
 * Queue Data structure.
 *
 ************************************************************/
typedef struct __XmQElem {
  struct __XmQElem *next, *prev; /* doubly linked list. */
  XtPointer data;                /* The data associated with this element. */
  Boolean alloced;
} _XmQElem;

typedef struct _XmQueueRec {
  _XmQElem *first, *last; /* the first and last elements. */
  _XmQElem *free_elems;   /* Unused elements. */
} XmQueueRec, *XmQueue;

/************************************************************
 *
 *  Global function defs.
 *
 ************************************************************/
XmQueue _XmQueueInit(void);
void _XmQueueFree(XmQueue), _XmQueuePush(XmQueue, XtPointer);
XtPointer _XmQueuePop(XmQueue);
int _XmQueueCount(XmQueue);
/*
 * Internal functions used only by other parts of the utils library.
 */
void _Xm_AddQueue(XmQueue, _XmQElem *, _XmQElem *);
_XmQElem *_Xm_RemQueue(_XmQElem **);
_XmQElem *_Xm_GetNewElement(XmQueue);
/************************************************************
 *
 * New types.
 *
 ************************************************************/
typedef _XmQElem XmListElem;
typedef XmQueueRec *XmList;
typedef Boolean (*XmListFunc)(XmListElem *, XtPointer);
/************************************************************
 *
 * Macros.
 *
 ************************************************************/
#define XmListElemNext(elem) (elem)->next
#define XmListElemPrev(elem) (elem)->prev
#define XmListElemData(elem) (elem)->data
#define XmListFirst(list) (list)->first
#define XmListLast(list) (list)->last
/************************************************************
 *
 *  Global function defs.
 *
 ************************************************************/
void _XmListFree(XmList), _XmListRemove(XmList, XmListElem *);
XmListElem *_XmListAddAfter(XmList, XmListElem *, XtPointer);
XmListElem *_XmListAddBefore(XmList, XmListElem *, XtPointer);
XmList _XmListInit(void);
int _XmListCount(XmList);
XmListElem *_XmListExec(XmList, XmListElem *, XmListElem *, XmListFunc, XtPointer);
#ifdef __cplusplus
} /* Closes scope of 'extern "C"' declaration */
#endif
/* #ifdef XmRENAME_WIDGETS */
/* #define USE_OLD_NAMES */
/* #endif */
#endif /* _LIST_H */
