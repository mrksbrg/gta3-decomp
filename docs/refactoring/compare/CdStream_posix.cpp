// The old and the new thread that reads from the disc side by side. There are no real threads here: what the other thread could do happens inside sem_wait, by chance but the same for both
// settings: ONE_THREAD_PER_CHANNEL
// not compared under: _WIN32, with it the file is empty
// not compared under: GTA_PC, without it the file holds none of these functions
// drawn: src/core/CdStream_posix.cpp 611b4d828 2830a876c
// missed: RemoveFirstInQueue: `;` for `return;` in `return;`, the thread calls it only with a channel in the queue
// missed: CdStreamThread: `+` for `*` in `int channel = *((int*)param);`, it builds in no setting that holds this line
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
#define ASSERT(x) L(x)
#define debug(...) L(99)
#define nil NULL
typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8;
enum{STREAM_NONE=0,STREAM_WAITING=5,STREAM_ERROR=254,CDSTREAM_SECTOR_SIZE=2048};
#undef SEEK_SET
#define SEEK_SET 0
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);}
namespace Old {
#ifndef __linux__
#define __linux__ 1
#endif
#undef PRIO_PROCESS
#undef SYS_gettid
typedef int pid_t; enum{SYS_gettid=1,PRIO_PROCESS=2}; int syscall(int n){L(7);return n;} int getpid(){return 3;} int getpriority(int a,int b){L(a);L(b);return 4;} int setpriority(int a,int b,int c){L(8);L(a);L(b);L(c);return 0;}
#undef free
void Free(void*p){L(9);free(p);}
#define free Free
typedef int sem_t; struct CdReadInfo{uint32 nSectorOffset,nSectorsToRead;void*pBuffer;bool bLocked,bReading;int32 nStatus;
#ifdef ONE_THREAD_PER_CHANNEL
int8 nThreadStatus;sem_t*pStartSemaphore;
#endif
sem_t*pDoneSemaphore;int32 hFile;}; struct Queue{int32*items;int32 head,tail,size;};
CdReadInfo*gpReadInfo; int32 gNumChannels; int32 gCdStreamThreadStatus; Queue gChannelRequestQ; sem_t gSema; sem_t*gCdStreamSema=&gSema; int rounds;
void state(){for(int i=0;i<gNumChannels;i++){CdReadInfo&c=gpReadInfo[i];L(c.nSectorOffset);L(c.nSectorsToRead);L(c.bLocked|c.bReading<<1);L(c.nStatus);L(c.hFile);}L(gChannelRequestQ.head);L(gChannelRequestQ.tail);L(gCdStreamThreadStatus);}
long lseek(int f,size_t o,int w){L(1);L(f);L((uint32)o);L(w);state();return 0;}
long read(int f,void*,size_t n){L(2);L(f);L((uint32)n);for(int i=0;i<gNumChannels;i++)if(gpReadInfo[i].bReading&&R(3)==0){gpReadInfo[i].bLocked=true;if(R(2))gpReadInfo[i].nSectorsToRead=0;}return R(4)?(long)n:-1;}
void sem_post(sem_t*s){L(3);L(*s);state();}
void add(int c){gChannelRequestQ.items[gChannelRequestQ.tail]=c;gChannelRequestQ.tail=(gChannelRequestQ.tail+1)%gChannelRequestQ.size;}
void sem_wait(sem_t*s){L(4);L(*s);state();for(int i=0;i<gNumChannels;i++)if(R(2)){CdReadInfo&c=gpReadInfo[i];c.nSectorOffset=R(9999);c.nSectorsToRead=R(4)?R(99):0;c.nStatus=R(5)?STREAM_NONE:STREAM_ERROR;c.hFile=R(9);if((gChannelRequestQ.tail+1)%gChannelRequestQ.size!=gChannelRequestQ.head)add(i);}
 if(++rounds>12){gCdStreamThreadStatus=2;
#ifdef ONE_THREAD_PER_CHANNEL
  for(int i=0;i<gNumChannels;i++)gpReadInfo[i].nThreadStatus=2;
#endif
 }}
#define RE3_SEM_CLOSE(sem,format,...) closed(sem,format,##__VA_ARGS__)
void closed(sem_t*s,const char*f,int i=-1){L(5);L(*s);L((uint32)strlen(f));L(i);} void pthread_exit(void*p){L(6);L(p==nil);L(gpReadInfo==nil);}
int32
GetFirstInQueue(Queue *queue)
{
	ASSERT( queue != nil );
	if ( queue->head == queue->tail )
		return -1;

	ASSERT( queue->items != nil );
	return queue->items[queue->head];
}

void
RemoveFirstInQueue(Queue *queue)
{
	ASSERT( queue != nil );
	if ( queue->head == queue->tail )
	{
		debug("Queue is empty\n");
		return;
	}

	queue->head = (queue->head + 1) % queue->size;
}

static void
ReadSectors(CdReadInfo *pChannel)
{
	if ( pChannel->nStatus == STREAM_NONE )
	{
		ASSERT(pChannel->hFile >= 0);
		ASSERT(pChannel->pBuffer != nil );

		lseek(pChannel->hFile, (size_t)pChannel->nSectorOffset * (size_t)CDSTREAM_SECTOR_SIZE, SEEK_SET);
		if (read(pChannel->hFile, pChannel->pBuffer, pChannel->nSectorsToRead * CDSTREAM_SECTOR_SIZE) == -1) {
			// pChannel->nSectorsToRead == 0 at this point means we wanted to flush channel
			// STREAM_WAITING is a little hack to make CStreaming not process this data
			pChannel->nStatus = pChannel->nSectorsToRead == 0 ? STREAM_WAITING : STREAM_ERROR;
		} else {
			pChannel->nStatus = STREAM_NONE;
		}
	}
}

static void
UnlockChannel(CdReadInfo *pChannel)
{
	if ( pChannel->bLocked )
	{
		pChannel->bLocked = 0;
		sem_post(pChannel->pDoneSemaphore);
	}
}

static void
RaiseThreadPriority(int32 channel)
{
	// Not standard POSIX :shrug:
#ifdef __linux__
#ifdef ONE_THREAD_PER_CHANNEL
	if (gpReadInfo[channel].nThreadStatus == 0){
		gpReadInfo[channel].nThreadStatus = 1;
#else
	if (gCdStreamThreadStatus == 0){
		gCdStreamThreadStatus = 1;
#endif
		pid_t tid = syscall(SYS_gettid);
		int ret = setpriority(PRIO_PROCESS, tid, getpriority(PRIO_PROCESS, getpid()) + 1);
	}
#endif
}

#ifndef ONE_THREAD_PER_CHANNEL
static void
CloseSemaphoresOfAllChannels(void)
{
	for ( int32 i = 0; i < gNumChannels; i++ )
	{
		RE3_SEM_CLOSE(gpReadInfo[i].pDoneSemaphore, "/semaphore_done%d", i);
	}
	RE3_SEM_CLOSE(gCdStreamSema, "/semaphore_cd_stream");
	free(gChannelRequestQ.items);
}
#endif

void *CdStreamThread(void *param)
{
	debug("Created cdstream thread\n");

#ifndef ONE_THREAD_PER_CHANNEL
	while (gCdStreamThreadStatus != 2) {
		sem_wait(gCdStreamSema);

		int32 channel = GetFirstInQueue(&gChannelRequestQ);
		
		// spurious wakeup
		if (channel == -1)
			continue;
#else
	int channel = *((int*)param);
	while (gpReadInfo[channel].nThreadStatus != 2){
		sem_wait(gpReadInfo[channel].pStartSemaphore);
#endif

		CdReadInfo *pChannel = &gpReadInfo[channel];
		ASSERT( pChannel != nil );

		// spurious wakeup or we sent interrupt signal for flushing
		if(pChannel->nSectorsToRead == 0)
			continue;

		pChannel->bReading = true;

		RaiseThreadPriority(channel);
		ReadSectors(pChannel);

#ifndef ONE_THREAD_PER_CHANNEL
		RemoveFirstInQueue(&gChannelRequestQ);
#endif

		pChannel->nSectorsToRead = 0;
		UnlockChannel(pChannel);
		pChannel->bReading = false;
	}
	char semName[20];
#ifndef ONE_THREAD_PER_CHANNEL
	CloseSemaphoresOfAllChannels();
#else
	RE3_SEM_CLOSE(gpReadInfo[channel].pStartSemaphore, "/semaphore_start%d", channel);

	RE3_SEM_CLOSE(gpReadInfo[channel].pDoneSemaphore, "/semaphore_done%d", channel);
#endif
	if (gpReadInfo)
		free(gpReadInfo);
	gpReadInfo = nil;
	pthread_exit(nil);
}

}
namespace New {
#ifndef __linux__
#define __linux__ 1
#endif
#undef PRIO_PROCESS
#undef SYS_gettid
typedef int pid_t; enum{SYS_gettid=1,PRIO_PROCESS=2}; int syscall(int n){L(7);return n;} int getpid(){return 3;} int getpriority(int a,int b){L(a);L(b);return 4;} int setpriority(int a,int b,int c){L(8);L(a);L(b);L(c);return 0;}
#undef free
void Free(void*p){L(9);free(p);}
#define free Free
typedef int sem_t; struct CdReadInfo{uint32 nSectorOffset,nSectorsToRead;void*pBuffer;bool bLocked,bReading;int32 nStatus;
#ifdef ONE_THREAD_PER_CHANNEL
int8 nThreadStatus;sem_t*pStartSemaphore;
#endif
sem_t*pDoneSemaphore;int32 hFile;}; struct Queue{int32*items;int32 head,tail,size;};
CdReadInfo*gpReadInfo; int32 gNumChannels; int32 gCdStreamThreadStatus; Queue gChannelRequestQ; sem_t gSema; sem_t*gCdStreamSema=&gSema; int rounds;
void state(){for(int i=0;i<gNumChannels;i++){CdReadInfo&c=gpReadInfo[i];L(c.nSectorOffset);L(c.nSectorsToRead);L(c.bLocked|c.bReading<<1);L(c.nStatus);L(c.hFile);}L(gChannelRequestQ.head);L(gChannelRequestQ.tail);L(gCdStreamThreadStatus);}
long lseek(int f,size_t o,int w){L(1);L(f);L((uint32)o);L(w);state();return 0;}
long read(int f,void*,size_t n){L(2);L(f);L((uint32)n);for(int i=0;i<gNumChannels;i++)if(gpReadInfo[i].bReading&&R(3)==0){gpReadInfo[i].bLocked=true;if(R(2))gpReadInfo[i].nSectorsToRead=0;}return R(4)?(long)n:-1;}
void sem_post(sem_t*s){L(3);L(*s);state();}
void add(int c){gChannelRequestQ.items[gChannelRequestQ.tail]=c;gChannelRequestQ.tail=(gChannelRequestQ.tail+1)%gChannelRequestQ.size;}
void sem_wait(sem_t*s){L(4);L(*s);state();for(int i=0;i<gNumChannels;i++)if(R(2)){CdReadInfo&c=gpReadInfo[i];c.nSectorOffset=R(9999);c.nSectorsToRead=R(4)?R(99):0;c.nStatus=R(5)?STREAM_NONE:STREAM_ERROR;c.hFile=R(9);if((gChannelRequestQ.tail+1)%gChannelRequestQ.size!=gChannelRequestQ.head)add(i);}
 if(++rounds>12){gCdStreamThreadStatus=2;
#ifdef ONE_THREAD_PER_CHANNEL
  for(int i=0;i<gNumChannels;i++)gpReadInfo[i].nThreadStatus=2;
#endif
 }}
#define RE3_SEM_CLOSE(sem,format,...) closed(sem,format,##__VA_ARGS__)
void closed(sem_t*s,const char*f,int i=-1){L(5);L(*s);L((uint32)strlen(f));L(i);} void pthread_exit(void*p){L(6);L(p==nil);L(gpReadInfo==nil);}
// NEW CODE: above stand the stand-ins, below the words of the draft
int32
GetFirstInQueue(Queue *queue)
{
	ASSERT( queue != nil );
	if ( queue->head == queue->tail )
		return -1;

	ASSERT( queue->items != nil );
	return queue->items[queue->head];
}

void
RemoveFirstInQueue(Queue *queue)
{
	ASSERT( queue != nil );
	if ( queue->head == queue->tail )
	{
		debug("Queue is empty\n");
		return;
	}

	queue->head = (queue->head + 1) % queue->size;
}

static void
ReadSectors(CdReadInfo *pChannel)
{
	if ( pChannel->nStatus == STREAM_NONE )
	{
		ASSERT(pChannel->hFile >= 0);
		ASSERT(pChannel->pBuffer != nil );

		lseek(pChannel->hFile, (size_t)pChannel->nSectorOffset * (size_t)CDSTREAM_SECTOR_SIZE, SEEK_SET);
		if (read(pChannel->hFile, pChannel->pBuffer, pChannel->nSectorsToRead * CDSTREAM_SECTOR_SIZE) == -1) {
			// pChannel->nSectorsToRead == 0 at this point means we wanted to flush channel
			// STREAM_WAITING is a little hack to make CStreaming not process this data
			pChannel->nStatus = pChannel->nSectorsToRead == 0 ? STREAM_WAITING : STREAM_ERROR;
		} else {
			pChannel->nStatus = STREAM_NONE;
		}
	}
}

static void
UnlockChannel(CdReadInfo *pChannel)
{
	if ( pChannel->bLocked )
	{
		pChannel->bLocked = 0;
		sem_post(pChannel->pDoneSemaphore);
	}
}

static void
RaiseThreadPriority(int32 channel)
{
	// Not standard POSIX :shrug:
#ifdef __linux__
#ifdef ONE_THREAD_PER_CHANNEL
	if (gpReadInfo[channel].nThreadStatus == 0){
		gpReadInfo[channel].nThreadStatus = 1;
#else
	if (gCdStreamThreadStatus == 0){
		gCdStreamThreadStatus = 1;
#endif
		pid_t tid = syscall(SYS_gettid);
		int ret = setpriority(PRIO_PROCESS, tid, getpriority(PRIO_PROCESS, getpid()) + 1);
	}
#endif
}

#ifndef ONE_THREAD_PER_CHANNEL
static void
CloseSemaphoresOfAllChannels(void)
{
	for ( int32 i = 0; i < gNumChannels; i++ )
	{
		RE3_SEM_CLOSE(gpReadInfo[i].pDoneSemaphore, "/semaphore_done%d", i);
	}
	RE3_SEM_CLOSE(gCdStreamSema, "/semaphore_cd_stream");
	free(gChannelRequestQ.items);
}
#endif

static void
ReadForChannel(int32 channel)
{
	CdReadInfo *pChannel = &gpReadInfo[channel];
	ASSERT( pChannel != nil );

	// spurious wakeup or we sent interrupt signal for flushing
	if(pChannel->nSectorsToRead == 0)
		return;

	pChannel->bReading = true;

	RaiseThreadPriority(channel);
	ReadSectors(pChannel);

#ifndef ONE_THREAD_PER_CHANNEL
	RemoveFirstInQueue(&gChannelRequestQ);
#endif

	pChannel->nSectorsToRead = 0;
	UnlockChannel(pChannel);
	pChannel->bReading = false;
}

void *CdStreamThread(void *param)
{
	debug("Created cdstream thread\n");

#ifndef ONE_THREAD_PER_CHANNEL
	while (gCdStreamThreadStatus != 2) {
		sem_wait(gCdStreamSema);

		int32 channel = GetFirstInQueue(&gChannelRequestQ);
		
		// spurious wakeup
		if (channel == -1)
			continue;
#else
	int channel = *((int*)param);
	while (gpReadInfo[channel].nThreadStatus != 2){
		sem_wait(gpReadInfo[channel].pStartSemaphore);
#endif

		ReadForChannel(channel);
	}
	char semName[20];
#ifndef ONE_THREAD_PER_CHANNEL
	CloseSemaphoresOfAllChannels();
#else
	RE3_SEM_CLOSE(gpReadInfo[channel].pStartSemaphore, "/semaphore_start%d", channel);

	RE3_SEM_CLOSE(gpReadInfo[channel].pDoneSemaphore, "/semaphore_done%d", channel);
#endif
	if (gpReadInfo)
		free(gpReadInfo);
	gpReadInfo = nil;
	pthread_exit(nil);
}

}
// END OF NEW
#define RUN(NS,l) {using namespace NS;lg=&l;l.clear();sd=s0;NS::rounds=0;NS::gCdStreamThreadStatus=0;NS::gNumChannels=4;NS::gpReadInfo=(NS::CdReadInfo*)calloc(4,sizeof(NS::CdReadInfo));NS::gChannelRequestQ.size=5;NS::gChannelRequestQ.head=NS::gChannelRequestQ.tail=0;NS::gChannelRequestQ.items=(int32*)calloc(5,4);for(int i=0;i<4;i++){NS::gpReadInfo[i].pBuffer=l.data();NS::gpReadInfo[i].pDoneSemaphore=&sems[i];START(NS)}int c=ch;NS::CdStreamThread(&c);}
#ifdef ONE_THREAD_PER_CHANNEL
#define START(NS) NS::gpReadInfo[i].pStartSemaphore=&sems[4+i];
#else
#define START(NS)
#endif
int main(){const int n=50000;int sems[8]={10,11,12,13,14,15,16,17};std::vector<uint32>a,b;a.reserve(9);b.reserve(9);
 for(int k=0;k<n;k++){int ch=R(4);uint32 s0=sd;RUN(Old,a)uint32 s1=sd;RUN(New,b)if(a!=b||s1!=sd){printf("differs at thread %d\n",k);return 1;}}
 printf("same: %d threads\n",n);}
