// Host-only link stubs for tools/host_rejected_load_discard_test.cpp.
// saveload.cpp force-links the Twiddler definition factory, which pulls in the
// whole definition system; the rejected-load probe never loads definitions.
void _Force_Link_Twiddler(void) {}

// refcount.cpp's debug lists need Win32 DebugBreak; here only the count matters.
#include "refcount.h"
void RefCountClass::Add_Ref(void) { ++NumRefs; }
RefCountClass *RefCountClass::Add_Active_Ref(RefCountClass *object) { return object; }
void RefCountClass::Remove_Active_Ref(RefCountClass *) {}
void RefCountClass::Inc_Total_Refs(RefCountClass *) {}
void RefCountClass::Dec_Total_Refs(RefCountClass *) {}

// Loading-screen status text (saveloadstatus.cpp needs the full StringClass).
#include "saveloadstatus.h"
void SaveLoadStatus::Inc_Status_Count(void) {}
void SaveLoadStatus::Set_Status_Text(const char *, int) {}
