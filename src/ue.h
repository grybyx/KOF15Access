// Unreal Engine 4.26 - Zugriff per Reflexion
#pragma once
#include "mod.h"

typedef struct { wchar* data; i32 num, max; } FString;
typedef struct { void* data; i32 num, max; } TArray;

#define OBJ_FLAGS(o)   (*(u32*)((u8*)(o) + 0x08))
#define OBJ_INDEX(o)   (*(i32*)((u8*)(o) + 0x0C))
#define OBJ_CLASS(o)   (*(void**)((u8*)(o) + 0x10))
#define OBJ_FNAME(o)   (*(u32*)((u8*)(o) + 0x18))
#define OBJ_FNUM(o)    (*(u32*)((u8*)(o) + 0x1C))
#define OBJ_OUTER(o)   (*(void**)((u8*)(o) + 0x20))
#define STRUCT_SUPER(s)     (*(void**)((u8*)(s) + 0x40))
#define STRUCT_CHILDREN(s)  (*(void**)((u8*)(s) + 0x48))
#define STRUCT_PROPS(s)     (*(void**)((u8*)(s) + 0x50))
#define STRUCT_SIZE(s)      (*(i32*)((u8*)(s) + 0x58))
#define FIELD_NEXT(f)       (*(void**)((u8*)(f) + 0x28))
#define FUNC_FLAGS(f)       (*(u32*)((u8*)(f) + 0xB0))
#define FUNC_PARMSSIZE(f)   (*(u16*)((u8*)(f) + 0xB6))
#define FUNC_RETOFF(f)      (*(u16*)((u8*)(f) + 0xB8))
#define FUNC_NATIVE(f)      (*(void**)((u8*)(f) + 0xD8))
#define PROP_CLASS(p)       (*(void**)((u8*)(p) + 0x08))
#define PROP_NEXT(p)        (*(void**)((u8*)(p) + 0x20))
#define PROP_FNAME(p)       (*(u32*)((u8*)(p) + 0x28))
#define PROP_ARRAYDIM(p)    (*(i32*)((u8*)(p) + 0x38))
#define PROP_ELEMSIZE(p)    (*(i32*)((u8*)(p) + 0x3C))
#define PROP_FLAGS(p)       (*(u64*)((u8*)(p) + 0x40))
#define PROP_OFFSET(p)      (*(i32*)((u8*)(p) + 0x4C))
#define PROP_X78(p)         (*(void**)((u8*)(p) + 0x78))
#define PROP_X80(p)         (*(void**)((u8*)(p) + 0x80))
#define RF_CDO 0x10
#define RF_ARCHETYPE 0x20
#define CPF_PARM 0x80
#define CPF_OUTPARM 0x100
#define CPF_RETURNPARM 0x400

extern int g_ueReady;
extern void* g_processEvent;
extern void (*o_ProcessEvent)(void*, void*, void*);

int ue_num_objects(void);
void* ue_object_at(int i);
int ue_valid(void* obj);
int ue_fname_str(u32 idx, u32 num, char* out, int cap);
const char* ue_name(void* obj, char* buf, int cap);
const char* ue_class_name(void* obj, char* buf, int cap);
int ue_name_is(void* obj, const char* s);
u32 ue_fname_lookup(const char* s);
void ue_path(void* obj, char* out, int cap);
void* ue_find_class(const char* name);
int ue_isa(void* obj, void* cls);
int ue_class_isa(void* cls, void* base);
int ue_class_isa_name(void* cls, const char* name);
void* ue_prop(void* ustruct, const char* name);
int ue_off(void* cls, const char* name);
void* ue_func(void* cls, const char* name);
const char* ue_prop_type(void* prop, char* buf, int cap);
int ue_call(void* obj, void* fn, void* parms);
int ue_text(void* ftext, char* out, int cap);
int ue_fstr(void* fstr, char* out, int cap);
const char* ue_enum_name(void* uenum, i64 v, char* buf, int cap);
void* ue_prop_enum(void* prop);
int ue_prop_bool(void* prop, void* base);
void* ue_first_instance(void* cls);
void* ue_cdo(void* cls);
extern volatile int g_inOwnCall;
