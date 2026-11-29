#include "audio/directmusicinstance.h"

#include "audio/audiohelpers.h"

#include <string.h>

DECOMP_SIZE_ASSERT(DirectMusicInstance, 0x417c)
DECOMP_SIZE_ASSERT(DirectMusicInstance::AdpcmHeader, 0x10)

// FUNCTION: LEGORACERS 0x00419700
DirectMusicInstance::DirectMusicInstance()
{
	m_file = (HANDLE) c_invalidFileHandle;
	m_streamError = FALSE;
}

// FUNCTION: LEGORACERS 0x00419740
DirectMusicInstance::~DirectMusicInstance()
{
	ReleaseResources();
}

// FUNCTION: LEGORACERS 0x00419790
void DirectMusicInstance::ReleaseResources()
{
	CloseFile();
}

// FUNCTION: LEGORACERS 0x004197a0
LegoS32 DirectMusicInstance::FillBuffer(LegoS32 p_blocks)
{
	DWORD playCursor;
	DWORD writeCursor;
	LPVOID audioPtr1;
	LPVOID audioPtr2;
	DWORD audioBytes1;
	DWORD audioBytes2;
	DWORD numberOfBytesRead;
	LegoS32 bytesAvailable = 0;

	if (m_directSoundBuffer && m_file && !m_directSoundBuffer->GetCurrentPosition(&playCursor, &writeCursor)) {

		LegoS32 writeBytes = playCursor - m_writeCursor;
		if (writeBytes <= 0) {
			writeBytes = writeBytes + m_bufferSize - 4;
		}
		else if (writeBytes > 4) {
			writeBytes -= 4;
		}

		if (!m_remainingBytes && !m_loopCount) {
			LegoS32 alignment = m_averageBytesPerSecond >> 2;
			alignment = alignment & ~3;
			LegoS32 silenceBytes = alignment - m_bufferSize + m_silenceBytes;

			if (silenceBytes > 0) {
				if (writeBytes > silenceBytes) {
					writeBytes = silenceBytes;
				}

				if (!m_directSoundBuffer
						 ->Lock(m_writeCursor, writeBytes, &audioPtr1, &audioBytes1, &audioPtr2, &audioBytes2, 0)) {
					if (!(audioBytes1 & 3)) {
						__asm {
							mov ecx, audioBytes1
							xor eax, eax
							shr ecx, 2
							mov edi, audioPtr1
							rep stosd
						}

						if (audioPtr2)
						{
							__asm {
								mov ecx, audioBytes2
								xor eax, eax
								shr ecx, 2
								mov edi, audioPtr2
								rep stosd
							}
						}
					}
					else {
						m_silenceBytes = 0;
					}

					m_directSoundBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
				}
			}

			m_writeCursor += writeBytes;
			if (m_writeCursor >= m_bufferSize) {
				m_writeCursor -= m_bufferSize;
			}

			m_silenceBytes -= writeBytes;
		}
		else {
			LegoS32 maxWriteBytes = p_blocks << 12;
			writeBytes &= ~(c_streamBufferAlignment - 1);
			if (!writeBytes) {
				return 0;
			}

			if (writeBytes > maxWriteBytes) {
				writeBytes = maxWriteBytes;
			}

			bytesAvailable = writeBytes;
			if (m_channelCount == 2) {
				if (m_sourceChannelCount == 2) {
					if (writeBytes) {
						do {
							LegoS32 readBytes = writeBytes >> 2;
							if (readBytes > c_readChunkSize) {
								readBytes = c_readChunkSize;
							}
							if (readBytes > m_remainingBytes) {
								readBytes = m_remainingBytes;
							}

							if (!ReadFile(m_file, m_streamBuffer, readBytes, &numberOfBytesRead, NULL)) {
								m_streamError = TRUE;
								break;
							}

							HRESULT result = m_directSoundBuffer->Lock(
								m_writeCursor,
								readBytes << 2,
								&audioPtr1,
								&audioBytes1,
								&audioPtr2,
								&audioBytes2,
								0
							);

							if (!result) {
								DecodeStereoPcmToStereo(
									m_streamBuffer,
									(LegoS16*) audioPtr1,
									audioBytes1 >> 2,
									m_leftState,
									m_rightState
								);

								if (audioPtr2) {
									DecodeStereoPcmToStereo(
										m_streamBuffer + (audioBytes1 >> 2),
										(LegoS16*) audioPtr2,
										audioBytes2 >> 2,
										m_leftState,
										m_rightState
									);
									m_writeCursor = audioBytes2;
								}
								else {
									m_writeCursor += audioBytes1;
									if (m_writeCursor >= m_bufferSize) {
										m_writeCursor -= m_bufferSize;
									}
								}

								m_directSoundBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
							}
							else {
								if (result == c_lostBuffer) {
									m_directSoundBuffer->Restore();
									writeBytes = 0;
								}
							}

							m_remainingBytes -= readBytes;
							if (!m_remainingBytes) {
								break;
							}

							writeBytes -= 4 * readBytes;
						} while (writeBytes);
					}
				}
				else {
					if (writeBytes) {
						do {
							LegoS32 readBytes = writeBytes >> 3;
							if (readBytes > c_readChunkSize) {
								readBytes = c_readChunkSize;
							}
							if (readBytes > m_remainingBytes) {
								readBytes = m_remainingBytes;
							}

							if (!ReadFile(m_file, m_streamBuffer, readBytes, &numberOfBytesRead, NULL)) {
								m_streamError = TRUE;
								break;
							}

							HRESULT result = m_directSoundBuffer->Lock(
								m_writeCursor,
								readBytes << 3,
								&audioPtr1,
								&audioBytes1,
								&audioPtr2,
								&audioBytes2,
								0
							);

							if (!result) {
								DecodeMonoPcmToStereo(
									m_streamBuffer,
									(LegoS16*) audioPtr1,
									audioBytes1 >> 3,
									m_leftState
								);

								if (audioPtr2) {
									DecodeMonoPcmToStereo(
										m_streamBuffer + (audioBytes1 >> 3),
										(LegoS16*) audioPtr2,
										audioBytes2 >> 3,
										m_leftState
									);
									m_writeCursor = audioBytes2;
								}
								else {
									m_writeCursor += audioBytes1;
									if (m_writeCursor >= m_bufferSize) {
										m_writeCursor -= m_bufferSize;
									}
								}

								m_directSoundBuffer->Unlock(audioPtr1, audioBytes1, audioPtr2, audioBytes2);
							}
							else {
								if (result == c_lostBuffer) {
									m_directSoundBuffer->Restore();
									writeBytes = 0;
								}
							}

							m_remainingBytes -= readBytes;
							if (!m_remainingBytes) {
								break;
							}

							writeBytes -= 8 * readBytes;
						} while (writeBytes);
					}
				}
			}

			if (!m_remainingBytes) {
				if (m_loopCount) {
					if (m_loopCount > 0) {
						m_loopCount--;
					}
					SetFilePointer(m_file, m_dataStart, NULL, FILE_BEGIN);
					m_leftState[1] = 0;
					m_leftState[0] = 0;
					m_rightState[1] = 0;
					m_rightState[0] = 0;
					m_remainingBytes = m_fileSize - m_dataStart;
					return bytesAvailable;
				}
				else {
					m_silenceBytes = m_bufferSize;
				}
			}
		}
	}
	return bytesAvailable;
}

// FUNCTION: LEGORACERS 0x00419c50
void DirectMusicInstance::Service()
{
	if (m_directSoundBuffer) {
		if (m_restartRequested) {
			m_restartRequested = FALSE;
		}

		if (m_playing) {
			FillBuffer(m_serviceBlocks);
			if (!m_remainingBytes && !m_loopCount && (LegoS32) m_silenceBytes <= 0) {
				CloseFile();
				m_streamError = FALSE;
			}
		}

		if (m_streamError) {
			CloseFile();
			m_streamError = FALSE;
			m_restartRequested = TRUE;
		}
	}
}

// FUNCTION: LEGORACERS 0x00419cd0
void DirectMusicInstance::StopBuffer()
{
	if (m_directSoundBuffer) {
		WaitForSingleObject(m_mutex, INFINITE);
		m_directSoundBuffer->Stop();
		m_paused = FALSE;
		m_playing = FALSE;
		m_wasPaused = m_playFlag;
		ReleaseMutex(m_mutex);
	}
}

// FUNCTION: LEGORACERS 0x00419d10
void DirectMusicInstance::CloseFile()
{
	if (m_directSoundBuffer) {
		WaitForSingleObject(m_mutex, INFINITE);
		StopBuffer();

		if (m_file != (HANDLE) c_invalidFileHandle) {
			CloseHandle(m_file);
			m_file = (HANDLE) c_invalidFileHandle;
		}

		m_directSoundBuffer->SetCurrentPosition(0);
		ReleaseMutex(m_mutex);
	}
}

// FUNCTION: LEGORACERS 0x00419d60
LegoBool32 DirectMusicInstance::OpenFileAndPlay(LegoBool p_play)
{
	CloseFile();

	m_leftState[1] = 0;
	m_leftState[0] = 0;
	m_rightState[1] = 0;
	m_rightState[0] = 0;

	m_file = CreateFile(
		m_path,
		GENERIC_READ,
		FILE_SHARE_READ,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
		NULL
	);

	if (m_file != (HANDLE) c_invalidFileHandle) {
		m_streamError = FALSE;
		m_dataStart = 0;
		m_sourceChannelCount = 1;
		m_fileSize = GetFileSize(m_file, NULL);

		if (m_fileSize >= c_adpcmHeaderSize) {
			ReadFile(m_file, &m_adpcmHeader, c_adpcmHeaderSize, (DWORD*) &m_remainingBytes, NULL);

			if (m_adpcmHeader.m_magic == c_adpcmMagic && m_adpcmHeader.m_format == c_adpcmFormat) {
				LegoU32 dataStart = m_adpcmHeader.m_dataOffset;
				m_sourceChannelCount = m_adpcmHeader.m_channelCount;
				m_dataStart = dataStart + 8;
			}

			SetFilePointer(m_file, m_dataStart, NULL, FILE_BEGIN);
		}

		m_remainingBytes = m_fileSize - m_dataStart;
		m_silenceBytes = m_bufferSize;
		m_writeCursor = 0;
		FillBuffer(m_silenceBytes / c_prefillBlockSize);

		if (m_streamError) {
			CloseFile();
			m_streamError = FALSE;
		}
		else {
			m_directSoundBuffer->SetCurrentPosition(0);
			m_playing = p_play;
			if (p_play) {
				if (!m_wasPaused) {
					m_directSoundBuffer->Play(0, 0, DSBPLAY_LOOPING);
				}
			}

			return TRUE;
		}
	}

	return FALSE;
}

// FUNCTION: LEGORACERS 0x00419eb0
void DirectMusicInstance::PauseDirectSoundBuffer()
{
	if (m_directSoundBuffer) {
		WaitForSingleObject(m_mutex, INFINITE);
		m_directSoundBuffer->Stop();
		ReleaseMutex(m_mutex);
	}
}

// FUNCTION: LEGORACERS 0x00419ee0
void DirectMusicInstance::ResumeDirectSoundBuffer()
{
	if (m_directSoundBuffer) {
		WaitForSingleObject(m_mutex, INFINITE);
		m_directSoundBuffer->Play(0, 0, DSBPLAY_LOOPING);
		ReleaseMutex(m_mutex);
	}
}

// FUNCTION: LEGORACERS 0x00419f20
LegoBool32 DirectMusicInstance::Play(LegoBool32 p_loop)
{
	if (!m_directSoundBuffer) {
		return FALSE;
	}

	WaitForSingleObject(m_mutex, INFINITE);
	if (p_loop) {
		m_loopCount = -1;
	}
	else {
		m_loopCount = 0;
	}

	if (m_playing) {
		if (m_paused) {
			Resume();
		}
	}
	else {
		OpenFileAndPlay(TRUE);
	}

	LegoBool32 result = m_playing;
	ReleaseMutex(m_mutex);
	return result;
}

// FUNCTION: LEGORACERS 0x00419fa0
void DirectMusicInstance::Stop()
{
	if (m_directSoundBuffer) {
		WaitForSingleObject(m_mutex, INFINITE);
		if (m_playing) {
			StopBuffer();
		}
		ReleaseMutex(m_mutex);
	}
}

// FUNCTION: LEGORACERS 0x00419fd0
void DirectMusicInstance::Pause()
{
	if (m_directSoundBuffer) {
		WaitForSingleObject(m_mutex, INFINITE);
		LegoBool wasPaused = m_wasPaused;
		m_paused = TRUE;
		if (!wasPaused) {
			m_wasPaused = TRUE;
			if (m_playing) {
				PauseDirectSoundBuffer();
			}
		}
		ReleaseMutex(m_mutex);
	}
}

// FUNCTION: LEGORACERS 0x0041a010
void DirectMusicInstance::Resume()
{
	if (m_directSoundBuffer) {
		WaitForSingleObject(m_mutex, INFINITE);
		LegoBool wasPaused = m_playFlag;
		m_paused = FALSE;
		m_wasPaused = wasPaused;
		if (!wasPaused) {
			if (m_playing) {
				ResumeDirectSoundBuffer();
			}
		}
		ReleaseMutex(m_mutex);
	}
}

// FUNCTION: LEGORACERS 0x0041a050
LegoBool32 DirectMusicInstance::IsPlaying()
{
	if (m_wasPaused) {
		return FALSE;
	}

	return m_playing;
}

// FUNCTION: LEGORACERS 0x0041a060
LegoBool32 DirectMusicInstance::SetPath(const LegoChar* p_path)
{
	if (!m_directSoundBuffer) {
		return FALSE;
	}

	WaitForSingleObject(m_mutex, INFINITE);
	m_streamError = FALSE;
	m_restartRequested = FALSE;
	strncpy(m_path, p_path, c_pathLength);
	m_path[c_pathLength - 1] = '\0';
	DWORD attributes = GetFileAttributes(m_path);
	ReleaseMutex(m_mutex);

	if (attributes & FILE_ATTRIBUTE_DIRECTORY) {
		return FALSE;
	}

	return TRUE;
}

// FUNCTION: LEGORACERS 0x004513d0 FOLDED
void DirectMusicInstance::VTable0x1c(undefined4)
{
}

// FUNCTION: LEGORACERS 0x004513d0 FOLDED
void DirectMusicInstance::VTable0x20(undefined4)
{
}
