#pragma once
#include "HarnessShared.h"

#ifdef REPLAY_HARNESS

// What the files for the state of the game share: see HarnessState.cpp

namespace harness {

// Reads what is private in the game's classes without a change to them: access is not checked where a
// template is instantiated explicitly.
template<class Tag, class T, T member> struct Opened { friend T Open(Tag) { return member; } };
#define OPEN(tag, type, member) \
	struct tag { friend type Open(tag); }; \
	template struct Opened<tag, type, member>;

uint64 SlotOf(uintptr p, bool only32);

typedef const char *FieldName; // of a field, for the fields file

// The hash of one kind. Every value has a name, which only the fields file shows. Eight bytes are mixed at
// once: this reads some hundred kilobytes a frame, and Hasher takes them one by one.
struct StateHasher
{
	uint64 h;
	const char *kind;
	int32 slot;
	bool names;
	StateHasher(const char *k) : h(0xcbf29ce484222325ULL), kind(k), slot(-1) {
		names = gFields && gFrame >= gFieldsFrom && gFrame <= gFieldsTo;
	}
	void Mix(uint64 v) { h = (h ^ v) * 0x9E3779B97F4A7C15ULL; h ^= h >> 32; }
	void MixNamed(FieldName name, const uint8 *b, size_t n) { // at most eight bytes
		uint64 v = 0;
		memcpy(&v, b, n);
		Mix(v);
		if(names)
			fprintf(gFields, n == 8 ? "%d %s %d %s %016llx\n" : "%d %s %d %s %llx\n", gFrame, kind, slot, name, (unsigned long long)v);
	}
	void Bytes(FieldName name, const void *p, size_t n) {
		const uint8 *b = (const uint8*)p;
		for(; n >= 8; n -= 8, b += 8)
			MixNamed(name, b, 8);
		if(n)
			MixNamed(name, b, n);
	}
	template<class T> void Add(FieldName name, T v) {
		static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value, "not a plain value");
		uint64 bits = 0;
		memcpy(&bits, &v, sizeof(T));
		Mix(bits);
		if(names){
			if(std::is_floating_point<T>::value)
				fprintf(gFields, "%d %s %d %s %.9g\n", gFrame, kind, slot, name, (double)v);
			else
				fprintf(gFields, "%d %s %d %s %lld\n", gFrame, kind, slot, name, (long long)v);
		}
	}
	void Add(FieldName name, const CVector &v) { Add(name, v.x); Add(name, v.y); Add(name, v.z); }
	void Add(FieldName name, const CVector2D &v) { Add(name, v.x); Add(name, v.y); }
	void Add(FieldName name, const CRGBA &c) { Add(name, (uint32)(c.r | c.g << 8 | c.b << 16 | (uint32)c.a << 24)); }
	void Add(FieldName name, const CMatrix &m) {
		Add(name, m.GetRight()); Add(name, m.GetForward()); Add(name, m.GetUp()); Add(name, m.GetPosition());
	}
	template<class T, size_t N> void Add(FieldName name, T (&v)[N]) { for(size_t i = 0; i < N; i++) Add(name, v[i]); }
	void Slot(int32 i) { slot = i; Mix((uint32)i); }
	void Text(FieldName name, const wchar *s) {
		uint32 sum = 0;
		if(s)
			for(int32 i = 0; i < 64 && s[i]; i++)
				sum = sum * 31 + s[i] + 1;
		Add(name, sum);
	}
	void Ref(FieldName name, const void *p) { Add(name, SlotOf((uintptr)p, false)); }
	// The game makes numbers for lights, shadows, marks and crimes from the address of a thing, in 32 bits.
	void Id(FieldName name, uint32 id) { Add(name, SlotOf(id, true)); }
};

#define PUT(from, field) hs.Add(#field, from.field)
#define PUTP(from, field) hs.Add(#field, from->field)
#define PUTREF(from, field) hs.Ref(#field, from->field)
#define PUTS(owner, field) hs.Add(#field, owner::field)

int32 AccidentIndex(const CAccident *accident);
void StateOfPeds(StateHasher &hs);
void StateOfPolice(StateHasher &hs);
void StateOfVehicles(StateHasher &hs);
void StateOfObjects(StateHasher &hs);
void StateOfBuildings(StateHasher &hs);

} // namespace harness

#endif
