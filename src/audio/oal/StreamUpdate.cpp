#include "common.h"

#ifdef AUDIO_OAL

#include <queue>
#include <utility>

#ifdef MULTITHREADED_AUDIO
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "MusicManager.h"
#include "stream.h"

extern std::queue<CStream*> gStreamsToProcess;
#else
#include "stream.h"
#endif

#include "sampman.h"

#ifndef _WIN32
#include "crossplatform.h"
#endif

static bool
HasLoopRunOut(int32 loopCount, bool active, ALint numBuffers)
{
	return loopCount != 1 && active && numBuffers == 0;
}

static bool
HasBuffersToStart(bool buffersQueuedAndStarted, bool buffersQueuedButNotStarted, ALint *totalBuffers, ALint *buffersProcessed)
{
	return !buffersQueuedAndStarted && (buffersQueuedButNotStarted || (totalBuffers[1] - buffersProcessed[1] != 0));
}

#ifdef MULTITHREADED_AUDIO
static void
QueueAndPlay(CStream *stream, bool &buffersQueuedAndStarted)
{
	buffersQueuedAndStarted = stream->QueueBuffers();
	if(buffersQueuedAndStarted) {
		stream->SetPlay(true);
	}
}
#endif

static void
QueueUnqueuedBuffers(CStream *stream, std::queue<std::pair<ALuint, ALuint>> &tempFillBuffer, bool &buffersQueuedButNotStarted)
{
	while (!tempFillBuffer.empty()) {
		auto elem = tempFillBuffer.front();
		tempFillBuffer.pop();
		buffersQueuedButNotStarted = stream->BufferShouldBeFilledAndQueued(&elem);
	}
}

static void
KeepBufferToRefill(bool isActive, ALuint *buffer, std::queue<std::pair<ALuint, ALuint>> &tempFillBuffer)
{
	if (isActive)
	{
		tempFillBuffer.push(std::pair<ALuint, ALuint>(buffer[0], buffer[1]));
	}
}

static bool
HasBuffersToRefill(bool active, ALint processed)
{
	return active && processed;
}

static void
RestartTrack(CStream *stream)
{
#ifdef MULTITHREADED_AUDIO
	std::lock_guard<std::mutex> lock(stream->m_mutex);

	if (stream->m_fillBuffers.empty() && stream->m_queueBuffers.emptyNts()) // we already acquired stream mutex, which is enough for second thread. thus Nts variant
#endif
	{
		stream->Setup(true, false);
		stream->BuffersShouldBeFilled(); // will also call SetPlay(true)
		if (stream->m_nLoopCount != 0)
			stream->m_nLoopCount--;
	}
}

static void
ReadBufferCounts(ALuint *sources, ALint *totalBuffers, ALint *buffersProcessed)
{
	do
	{
		//alSourcef(sources[0], AL_ROLLOFF_FACTOR, 0.0f);
		alGetSourcei(sources[0], AL_BUFFERS_QUEUED, &totalBuffers[0]);
		alGetSourcei(sources[0], AL_BUFFERS_PROCESSED, &buffersProcessed[0]);
		//alSourcef(sources[1], AL_ROLLOFF_FACTOR, 0.0f);
		alGetSourcei(sources[1], AL_BUFFERS_QUEUED, &totalBuffers[1]);
		alGetSourcei(sources[1], AL_BUFFERS_PROCESSED, &buffersProcessed[1]);
	} while (buffersProcessed[0] != buffersProcessed[1]);
}

void CStream::KeepBuffersPlaying()
{
	bool buffersQueuedAndStarted = false;
	bool buffersQueuedButNotStarted = false;
#ifdef MULTITHREADED_AUDIO
	// Put it in here because we need totalBuffers after queueing to decide when to loop audio
	if (m_bActive)
	{
		QueueAndPlay(this, buffersQueuedAndStarted);
	}
#endif

	ALint totalBuffers[2] = {0, 0};
	ALint buffersProcessed[2] = {0, 0};

	// Relying a lot on left buffer states in here

	ReadBufferCounts(m_pAlSources, totalBuffers, buffersProcessed);

	assert(buffersProcessed[0] == buffersProcessed[1]);

	// Correcting OpenAL concepts here:
	// AL_BUFFERS_QUEUED = Number of *all* buffers in queue, including processed, processing and pending
	// AL_BUFFERS_PROCESSED = Index of the buffer being processing right now. Buffers coming after that(have greater index) are pending buffers.
	// which means: totalBuffers[0] - buffersProcessed[0] = pending buffers
	
	// We should wait queue to be cleared to loop track, because position calculation relies on queue.
	if (HasLoopRunOut(m_nLoopCount, m_bActive, totalBuffers[0]))
	{
		RestartTrack(this);
	}
	else
	{
		static std::queue<std::pair<ALuint, ALuint>> tempFillBuffer;

		while ( buffersProcessed[0]-- )
		{
			ALuint buffer[2];
			
			alSourceUnqueueBuffers(m_pAlSources[0], 1, &buffer[0]);
			alSourceUnqueueBuffers(m_pAlSources[1], 1, &buffer[1]);

			KeepBufferToRefill(m_bActive, buffer, tempFillBuffer);
		}

		if (HasBuffersToRefill(m_bActive, buffersProcessed[1]))
		{
#ifdef MULTITHREADED_AUDIO
			m_mutex.lock();
#endif
			QueueUnqueuedBuffers(this, tempFillBuffer, buffersQueuedButNotStarted);
#ifdef MULTITHREADED_AUDIO
			m_mutex.unlock();
			FlagAsToBeProcessed();
#endif

		}
	}

	// Source may be starved to audio and stopped itself
	if (m_bActive && HasBuffersToStart(buffersQueuedAndStarted, buffersQueuedButNotStarted, totalBuffers, buffersProcessed))
		SetPlay(true);
}

void CStream::Update()
{
	if ( !IsOpened() )
		return;
	
	if ( !HasSource() )
		return;
	
	if ( m_bReset )
		return;
	
	if ( m_bPaused )
		return;

	
	KeepBuffersPlaying();
}

#endif
