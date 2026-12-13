/* $XConsortium: pack.c /main/5 1995/07/15 20:38:40 drk $ */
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
/*
 * HISTORY
 */

/*
 * pack.c: the wire format of mwm's workspace messages.  The requests,
 * replies, configuration formats and window data of the OSF WSM
 * protocol were handled here once; only the packers and the stream
 * readers that mwm's remote commands use are left.
 */

#include "wsm_proto.h"

/* this will redifine bzero to memset if needed. */
#include <Xm/XmosP.h>

/*
 * More intuitive names for various functions.
 */

#define PackListNum(d, num)	PackCARD16((d), (CARD16) (num))

static CARD32 UnpackCARD32(MessageData *data_ptr);
static CARD16 UnpackCARD16(MessageData *data_ptr);
static CARD8 UnpackCARD8(MessageData *data_ptr);

/*	Function Name: PackCARD32
 *	Description: Packs an 32 bit value into the data stream.
 *	Arguments: data - The data stream to pack into.
 *                 val - The 32 bit value to pack.
 *	Returns: data - A pointer into the next empty location in the
 *                      data stream.
 */

MessageData
PackCARD32(MessageData data, CARD32 val)
{
    CARD16 bottom = val & (0xFFFF);
    CARD16 top = val >> 16;

    data = PackCARD16(data, top);
    data = PackCARD16(data, bottom);
    return(data);
}

/*	Function Name: PackCARD16
 *	Description: Packs an 16 bit value into the data stream.
 *	Arguments: data - The data stream to pack into.
 *                 val - The 16 bit value to pack.
 *	Returns: data - A pointer into the next empty location in the
 *                      data stream.
 */

MessageData
PackCARD16(MessageData data, CARD16 val)
{
    CARD8 bottom = val & (0xFF);
    CARD8 top = val >> 8;

    data = PackCARD8(data, top);
    data = PackCARD8(data, bottom);
    return(data);
}

/*	Function Name: PackCARD8
 *	Description: Packs an 8 bit value into the data stream.
 *	Arguments: data - The data stream to pack into.
 *                 val - The 8 bit value to pack.
 *	Returns: data - A pointer into the next empty location in the
 *                      data stream.
 */

MessageData
PackCARD8(MessageData data, CARD8 val)
{
    *((char *) data) = (char) val;
    data = ((char *) data) + 1;

    return(data);
}

/*	Function Name: PackString
 *	Description: Packs a string into the data stream.
 *	Arguments: data - The data stream to pack into.
 *                 str - The string to pack.
 *	Returns: data - A pointer into the next empty location in the
 *                      data stream.
 */

MessageData
PackString(MessageData data, String str)
{
    int i, len = strlen(str);

    data = PackListNum(data, len);
    for (i = 0; i < len; i++, str++)
	data = PackCARD8(data, *str);

    return(data);
}

/*	Function Name: StreamInit
 *	Description: Starts reading a message from the wire.
 *	Arguments: stream - The stream to set up.
 *                 data - The message.
 *                 len - The length of the message in bytes.
 *	Returns: none
 */

void
StreamInit(UnpackStream *stream, MessageData data, unsigned long len)
{
    stream->data = data;
    stream->left = len;
    stream->overrun = False;
}

/*	Function Name: StreamListNum
 *	Description: Unpacks a list count from the protocol data stream.
 *	Arguments: stream - The message data stream.
 *                 elem_size - The fewest bytes each list element takes.
 *	Returns: the list count, or zero if fewer bytes are left than
 *               that many elements need.
 */

int
StreamListNum(UnpackStream *stream, unsigned long elem_size)
{
    int num = (int) StreamCARD16(stream);

    if ((unsigned long) num * elem_size > stream->left) {
	stream->overrun = True;
	return(0);
    }

    return(num);
}

/*	Function Name: StreamString
 *	Description: Unpacks a string from the protocol data stream.
 *	Arguments: stream - The message data stream.
 *	Returns: the string, empty if the stream is too short.
 */

String
StreamString(UnpackStream *stream)
{
    int i;
    int len = StreamListNum(stream, 1);
    char *str, *top = XtMalloc((len + 1) * sizeof(char));

    for (str = top, i = 0; i < len; i++, str++) {
	*str = (char) StreamCARD8(stream);
    }
    *str = '\0';

    return((String) top);
}

/*	Function Name: StreamCARD32
 *	Description: Unpacks an 32 bit value from the protocol data stream.
 *	Arguments: stream - The message data stream.
 *	Returns: the CARD32, or zero if the stream is too short.
 */

CARD32
StreamCARD32(UnpackStream *stream)
{
    if (stream->overrun || stream->left < sizeof(CARD32)) {
	stream->overrun = True;
	return(0);
    }

    stream->left -= sizeof(CARD32);
    return(UnpackCARD32(&stream->data));
}

/*	Function Name: StreamCARD16
 *	Description: Unpacks an 16 bit value from the protocol data stream.
 *	Arguments: stream - The message data stream.
 *	Returns: the CARD16, or zero if the stream is too short.
 */

CARD16
StreamCARD16(UnpackStream *stream)
{
    if (stream->overrun || stream->left < sizeof(CARD16)) {
	stream->overrun = True;
	return(0);
    }

    stream->left -= sizeof(CARD16);
    return(UnpackCARD16(&stream->data));
}

/*	Function Name: StreamCARD8
 *	Description: Unpacks an 8 bit value from the protocol data stream.
 *	Arguments: stream - The message data stream.
 *	Returns: the CARD8, or zero if the stream is too short.
 */

CARD8
StreamCARD8(UnpackStream *stream)
{
    if (stream->overrun || stream->left < sizeof(CARD8)) {
	stream->overrun = True;
	return(0);
    }

    stream->left -= sizeof(CARD8);
    return(UnpackCARD8(&stream->data));
}

/*	Function Name: UnpackCARD32
 *	Description: Unpacks an 32 bit value from the protocol data stream.
 *	Arguments: data - Pointer to the data stream.
 *	Returns: the CARD32 from the data stream.
 *
 * NOTE: data is modified to point to the next empty location in the stream.
 * NOTE: Nothing here knows where the data ends; the caller must check
 *       that there is room for the value.
 */

static CARD32
UnpackCARD32(MessageData *data_ptr)
{
    CARD32 val = UnpackCARD16(data_ptr) << 16;
    val |= UnpackCARD16(data_ptr);
    return(val);
}

/*	Function Name: UnpackCARD16
 *	Description: Unpacks an 16 bit value from the protocol data stream.
 *	Arguments: data - Pointer to the data stream.
 *	Returns: the CARD16 from the data stream.
 *
 * NOTE: data is modified to point to the next empty location in the stream.
 * NOTE: Nothing here knows where the data ends; the caller must check
 *       that there is room for the value.
 */

static CARD16
UnpackCARD16(MessageData *data_ptr)
{
    CARD16 val = UnpackCARD8(data_ptr) << 8;
    val |= UnpackCARD8(data_ptr);
    return(val);
}

/*	Function Name: UnpackCARD8
 *	Description: Unpacks an 8 bit value from the protocol data stream.
 *	Arguments: data - Pointer to the data stream.
 *	Returns: the CARD8 from the data stream.
 *
 * NOTE: data is modified to point to the next empty location in the stream.
 * NOTE: Nothing here knows where the data ends; the caller must check
 *       that there is room for the value.
 */

static CARD8
UnpackCARD8(MessageData *data_ptr)
{
    CARD8 ret_val = *((char *) *data_ptr);

    *data_ptr = ((char *) *data_ptr) + 1;

    return(ret_val);
}
