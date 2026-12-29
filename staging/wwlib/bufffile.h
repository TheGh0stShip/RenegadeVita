/*
**	Command & Conquer Renegade(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/*********************************************************************************************** 
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               *** 
 *********************************************************************************************** 
 *                                                                                             * 
 *                 Project Name : Command & Conquer                                            * 
 *                                                                                             * 
 *                     $Archive:: /Commando/Code/wwlib/bufffile.h                             $* 
 *                                                                                             * 
 *                      $Author:: Ian_l                                                       $*
 *                                                                                             * 
 *                     $Modtime:: 10/31/01 3:33p                                              $*
 *                                                                                             * 
 *                    $Revision:: 3                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------* 
 * Functions:                                                                                  * 
 *   RawFileClass::File_Name -- Returns with the filename associate with the file object.      *
 *   RawFileClass::RawFileClass -- Default constructor for a file object.                      *
 *   RawFileClass::~RawFileClass -- Default deconstructor for a file object.                   *
 *   RawFileClass::Is_Open -- Checks to see if the file is open or not.                        *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000

#ifndef BUFFFILE_H
#define BUFFFILE_H

#include	"rawfile.h"
#include <string.h>


/*
**	This is the definition of a buffered read raw file class. 
*/
class BufferedFileClass : public RawFileClass
{
	typedef RawFileClass BASECLASS;

	public:

		BufferedFileClass(char const *filename);
		BufferedFileClass(void);
		BufferedFileClass (RawFileClass const & f);
		BufferedFileClass & operator = (BufferedFileClass const & f);
		virtual ~BufferedFileClass(void);

		virtual int Read(void *buffer, int size);
		virtual int Seek(int pos, int dir=SEEK_CUR);
		virtual int Write(void const *buffer, int size);
		virtual void Close(void);

	protected:

		static	void		Set_Desired_Buffer_Size( int size ) { _DesiredBufferSize = size; }

		void					Reset_Buffer( void );

		// Chunk headers and fields commonly fit entirely in the current refill.
		// Copy exactly the requested bytes, including from unaligned offsets.
		bool Read_Small_Buffered(void *out, int size)
		{
			if (size <= 0 || size > 32 || size > BufferAvailable) return false;
			const unsigned char *data = Buffer + BufferOffset;
			switch (size) {
				case 1:  ::memcpy(out, data, 1); break;
				case 2:  ::memcpy(out, data, 2); break;
				case 4:  ::memcpy(out, data, 4); break;
				case 8:  ::memcpy(out, data, 8); break;
				case 12: ::memcpy(out, data, 12); break;
				case 32: ::memcpy(out, data, 32); break;
				default: ::memcpy(out, data, size); break;
			}
			BufferOffset += size;
			BufferAvailable -= size;
			return true;
		}

		// The caller must already know the logical position. Advancing
		// within unread data leaves the underlying file cursor unchanged.
		bool Skip_Buffered(int amount)
		{
			if (amount <= 0 || amount > BufferAvailable) return false;
			BufferOffset += amount;
			BufferAvailable -= amount;
			return true;
		}
		
	private:
		unsigned char *	Buffer;				// The read buffer 
		unsigned int		BufferSize;			// The allocated size of the read buffer
		int					BufferAvailable;	// The amount of data in the read buffer
		int					BufferOffset;		// The data already given out
		static	int		_DesiredBufferSize;
};

#endif
