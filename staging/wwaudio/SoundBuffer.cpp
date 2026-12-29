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
 *                 Project Name : WWAudio                                                      *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/WWAudio/SoundBuffer.cpp                      $*
 *                                                                                             *
 *                       Author:: Patrick Smith                                                *
 *                                                                                             *
 *                     $Modtime:: 11/01/01 11:00a                                             $*
 *                                                                                             *
 *                    $Revision:: 12                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */


#include "soundbuffer.h"
#include "rawfile.h"
#include "wwdebug.h"
#include "utils.h"
#include "ffactory.h"
#include "win.h"
#include "wwprofile.h"
#include "renegade_sound_arrivals.h"

// What the header of a sound says, as the sound library reports it.
static AILSOUNDINFO
Info_Of (const RenegadeSoundFormat &format)
{
	AILSOUNDINFO info = { 0 };
	info.rate = format.rate;
	info.channels = format.channels;
	info.bits = format.bits;
	info.format = format.type;
	info.samples = format.samples;
	return info;
}
#if defined(RENEGADE_VITA_FRAME_PROFILE)
#include "renegade_vita_frame_profile.h"
#endif


/////////////////////////////////////////////////////////////////////////////////
//	FileMappingClass
/////////////////////////////////////////////////////////////////////////////////
class FileMappingClass
{
public:
	StringClass			Filename;
	HANDLE				FileMapping;
	int					RefCount;	

	bool operator== (const FileMappingClass &src)	{ return false; }
	bool operator!= (const FileMappingClass &src)	{ return false; }
};

static DynamicVectorClass<FileMappingClass> MappingList;

// Playing time of a sound whose file exists but could not be read. It is the
// two seconds that dialogue already gives a line without a sound, so whoever
// waits for the end of this sound continues instead of waiting forever.
static const unsigned long UNREADABLE_SOUND_MS = 2000;



/////////////////////////////////////////////////////////////////////////////////
//
//	SoundBufferClass
//
SoundBufferClass::SoundBufferClass (void)
	: m_Buffer (NULL),
	  m_Length (0),
	  m_Filename (NULL),
	  m_Duration (0),
	  m_Rate (0),
	  m_Bits (0),
	  m_Channels (0),
	  m_Type (WAVE_FORMAT_IMA_ADPCM),
	  m_Load (NULL)
{
	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	~SoundBufferClass
//
SoundBufferClass::~SoundBufferClass (void)
{
	SAFE_FREE (m_Filename);
	Free_Buffer ();
	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Free_Buffer
//
void
SoundBufferClass::Free_Buffer (void)
{
	// Free the buffer's memory
	if (m_Load != NULL) {
		::Renegade_Sound_Load_Release (m_Load);
		m_Load = NULL;
		m_Buffer = NULL;
	} else if (m_Buffer != NULL) {
		delete [] m_Buffer;
		m_Buffer = NULL;
	}

	// Make sure we reset the length
	m_Length = 0L;
	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Determine_Stats
//
void
SoundBufferClass::Determine_Stats (unsigned char *buffer, unsigned long available_bytes)
{
	WWPROFILE ("Determine_Stats");

	MMSLockClass lock;

	m_Duration = 0;
	m_Rate = 0;
	m_Channels = 0;
	m_Bits = 0;
	m_Type = WAVE_FORMAT_IMA_ADPCM;

	// Attempt to get statistical information about this sound
	AILSOUNDINFO info = { 0 };
	if ((buffer != NULL) && (::AIL_WAV_info_bounded (buffer, available_bytes, &info) != 0)) {

		Set_Stats (info);
	}

	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Set_Stats
//
void
SoundBufferClass::Set_Stats (const AILSOUNDINFO &info)
{
	// Cache this information
	m_Rate = info.rate;
	m_Channels = info.channels;
	m_Bits = info.bits;
	m_Type = info.format;

	// Determine how long this sound will play for.
	if (info.samples != 0 && m_Rate != 0) {
		m_Duration = (unsigned long)((static_cast<double>(info.samples) *
			1000.0) / static_cast<double>(m_Rate));
	} else {
		float bytes_sec = float((m_Channels * m_Rate * m_Bits) >> 3);
		m_Duration = (unsigned long)((((float)m_Length) / bytes_sec) * 1000.0F);
	}

	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Set_Filename
//
void
SoundBufferClass::Set_Filename (const char *name)
{
	SAFE_FREE (m_Filename);
	if (name != NULL) {
		m_Filename = ::strdup (name);
	}

	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Load_From_File
//
bool
SoundBufferClass::Load_From_File (const char *filename)
{
	WWPROFILE ("SoundBufferClass::Load_From_File");
	WWDEBUG_SAY(( "Loading sound file %s.\r\n", filename));

	// Assume failure
	bool retval = false;

	// Param OK?
	WWASSERT (filename != NULL);
	if (filename != NULL) {

		// Create a file object and pass it onto the appropriate function
		FileClass *file=_TheFileFactory->Get_File(filename);
		if ( file ) {
			retval = Load_From_File(*file);
			_TheFileFactory->Return_File(file);
		}
		file=NULL;
	}

	// Return the true/false result code
	return retval;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Load_From_File
//
bool
SoundBufferClass::Load_From_File (FileClass &file)
{
	WWPROFILE ("SoundBufferClass::Load_From_File");

	// During play the storage must not hold up the game. What the engine needs
	// now is in the file's header, which is known; the bytes arrive later.
	char const *archive = NULL;
	int start = 0;
	int size = 0;
	RenegadeSoundFormat format;
	if (m_Filename != NULL && file.Get_Place (&archive, &start, &size)) {
		RenegadeSoundLoad *load = ::Renegade_Sound_Load_Begin (m_Filename, archive, start, size, &format);
		if (load != NULL) {
			MMSLockClass lock;
			Free_Buffer ();
			m_Load = load;
			m_Buffer = ::Renegade_Sound_Load_Image (load);
			m_Length = size;
			Set_Stats (Info_Of (format));
			return true;
		}
	}
#if defined(RENEGADE_VITA_FRAME_PROFILE)
	RenegadeSoundLoadProfile timing;
#endif

	// A MIX read can outlast several output buffers. Keep file I/O and
	// temporary storage private, then publish the complete state under
	// the original recursive Miles lock.
	const bool already_open = file.Is_Open ();
	const bool we_opened = !already_open && file.Open () == TRUE;
	const int length = already_open || we_opened ? file.Size () : 0;
#if defined(RENEGADE_VITA_FRAME_PROFILE)
	timing.Mark(RenegadeSoundLoadProfile::Open);
#endif
	unsigned char *data = length > 0 ? new unsigned char[length] : NULL;
#if defined(RENEGADE_VITA_FRAME_PROFILE)
	timing.Mark(RenegadeSoundLoadProfile::Allocate);
#endif
	const bool retval = data != NULL && file.Read (data, length) == length;
#if defined(RENEGADE_VITA_FRAME_PROFILE)
	timing.Mark(RenegadeSoundLoadProfile::Read);
#endif
	if (!retval) {
		delete [] data;
		data = NULL;
	}

	{
		MMSLockClass lock;
#if defined(RENEGADE_VITA_FRAME_PROFILE)
		timing.Mark(RenegadeSoundLoadProfile::Lock);
#endif
		Free_Buffer ();
		m_Load = retval ? ::Renegade_Sound_Load_Adopt (m_Filename, data, length) : NULL;
		Set_Filename (file.File_Name ());
		m_Buffer = data;
		m_Length = retval ? length : 0;
		Determine_Stats (m_Buffer, m_Length);
		if (!retval) {
			m_Duration = UNREADABLE_SOUND_MS;
		}
#if defined(RENEGADE_VITA_FRAME_PROFILE)
		timing.Mark(RenegadeSoundLoadProfile::Publish);
#endif
	}

	// Close the file if necessary
	if (we_opened) {
		file.Close ();
	}

#if defined(RENEGADE_VITA_FRAME_PROFILE)
	timing.Finish(Get_Filename(), length, retval);
#endif
	// Return the true/false result code
	return retval;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Load_From_Memory
//
bool
SoundBufferClass::Load_From_Memory
(
	unsigned char *mem_buffer,
	unsigned long size
)
{
	MMSLockClass lock;

	// Assume failure
	bool retval = false;

	// Start from scratch
	Free_Buffer ();
	Set_Filename ("unknown.wav");

	// Params OK?
	WWASSERT (mem_buffer != NULL);
	WWASSERT (size > 0L);
	if ((mem_buffer != NULL) && (size > 0L)) {

		// Allocate a new buffer of the correct length and copy the contents
		// into the buffer
		m_Length = size;
		m_Buffer = new unsigned char[m_Length];
		::memcpy (m_Buffer, mem_buffer, size);
		retval = true;

		// If we failed, free the buffer
		if (retval == false) {
			Free_Buffer ();
		}
		Determine_Stats (m_Buffer, m_Length);
	}

	// Return the true/false result code
	return retval;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	StreamSoundBufferClass
//
StreamSoundBufferClass::StreamSoundBufferClass (void)	:
	  SoundBufferClass ()
{
	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	~StreamSoundBufferClass
//
StreamSoundBufferClass::~StreamSoundBufferClass (void)
{
	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Free_Buffer
//
void
StreamSoundBufferClass::Free_Buffer (void)
{
	return ;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Load_From_File
//
/////////////////////////////////////////////////////////////////////////////////
bool
StreamSoundBufferClass::Load_From_File
(
	HANDLE			/*hfile*/,
	unsigned long	/*size*/,
	unsigned long	/*offset*/
)
{
	WWPROFILE ("StreamSoundBufferClass::Load_From_File");
	return true;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Load_From_File
//
/////////////////////////////////////////////////////////////////////////////////
bool
StreamSoundBufferClass::Load_From_File (const char *filename)
{
	WWPROFILE ("StreamSoundBufferClass::Load_From_File");
	return true;
}


/////////////////////////////////////////////////////////////////////////////////
//
//	Load_From_File
//
/////////////////////////////////////////////////////////////////////////////////
bool
StreamSoundBufferClass::Load_From_File (FileClass &file)
{
	WWPROFILE ("StreamSoundBufferClass::Load_From_File");

	// The header is known, and the stream's own open reads the file.
	char const *archive = NULL;
	int start = 0;
	int size = 0;
	RenegadeSoundFormat format;
	if (m_Filename != NULL && file.Get_Place (&archive, &start, &size) &&
		::Renegade_Sound_Describe (m_Filename, archive, start, size, &format))
	{
		MMSLockClass lock;
		Free_Buffer ();
		m_Length = size;
		Set_Stats (Info_Of (format));
		return true;
	}

	// A MIX read can outlast several output buffers. Keep file I/O and
	// temporary storage private, then publish the complete state under
	// the original recursive Miles lock.
	const bool already_open = file.Is_Open ();
	const bool we_opened = !already_open && file.Open () == TRUE;
	const int length = already_open || we_opened ? file.Size () : 0;
	unsigned char buffer[4096];
	const int header = length < static_cast<int>(sizeof (buffer)) ? length : static_cast<int>(sizeof (buffer));
	const bool complete = header > 0 && file.Read (buffer, header) == header;

	{
		MMSLockClass lock;
		AILSOUNDINFO info = { 0 };
		const bool parsed = complete &&
			::Renegade_Miles_Locked_Stream_Info (lock, buffer, header, &info) != 0;
		Free_Buffer ();
		Set_Filename (file.File_Name ());
		m_Length = complete ? length : 0;
		if (parsed) Set_Stats (info);
		else Determine_Stats (NULL, 0);
		if (!complete) {
			m_Duration = UNREADABLE_SOUND_MS;
		}
	}

	// Close the file if necessary
	if (we_opened) {
		file.Close ();
	}

	return complete;
}

