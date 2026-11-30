#ifndef CRTSYMBOLS_H
#define CRTSYMBOLS_H

// Compiler-generated helpers for dynamically initialized globals: $E<n> functions are the
// initializer thunks and atexit destructor stubs VC6 emits per object. The compiler numbers them
// per object, so the same name appears in several objects; each one is listed with the source
// file whose object it comes from.

// golfont.cpp
// SYNTHETIC: GOLDP 0x100043c0
// $E4

// golimage.cpp
// SYNTHETIC: GOLDP 0x10004fc0
// $E4

// gold3dtexture.cpp
// SYNTHETIC: GOLDP 0x10015b40
// $E7

// gold3dtexture.cpp
// SYNTHETIC: GOLDP 0x10015b60
// $E5

// gamemain.cpp
// SYNTHETIC: LEGORACERS 0x0042f860
// $E4

// directmusicstream.cpp
// SYNTHETIC: LEGORACERS 0x0041a0e0
// $E2

// nullstreamingsoundinstanceglobal.cpp
// SYNTHETIC: LEGORACERS 0x00443a40
// $E2

// staticnullsoundinstance.cpp
// SYNTHETIC: LEGORACERS 0x004439f0
// $E2

// gdbpartvertexpool.cpp: CRT entry thunk: jumps to g_gdbPartTexCoordScale's initializer ($E1).
// SYNTHETIC: LEGORACERS 0x00407f80
// $E2

// gdbpartvertexpool.cpp: g_gdbPartNormalScale's initializer.
// SYNTHETIC: LEGORACERS 0x00407fc0
// $E4

// carvisuals.cpp
// SYNTHETIC: LEGORACERS 0x0043d570
// $E11

// drivecontroller.cpp
// SYNTHETIC: LEGORACERS 0x0041fb20
// $E11

// racer.cpp
// SYNTHETIC: LEGORACERS 0x00436960
// $E11

// racerphysics.cpp
// SYNTHETIC: LEGORACERS 0x00429000
// $E11

// racestate.cpp
// SYNTHETIC: LEGORACERS 0x0043ae10
// $E11

// golfontbase.cpp
// SYNTHETIC: LEGORACERS 0x00408b00
// $E6

// golfontbase.cpp
// SYNTHETIC: GOLDP 0x1001de40
// SYNTHETIC: LEGORACERS 0x00408b30
// $E4

// goltextureimgfiles.cpp
// SYNTHETIC: LEGORACERS 0x0040a820
// $E4

// goltextureimgfiles.cpp
// SYNTHETIC: GOLDP 0x1001f190
// SYNTHETIC: LEGORACERS 0x0040a850
// $E2

// goltextureimgfiles.cpp
// SYNTHETIC: GOLDP 0x1001f1c0
// SYNTHETIC: LEGORACERS 0x0040a890
// $E7

// GolDP's DllMain is LIBCMT's default one (dllmain.obj, built /O1), so it sits among the CRT functions.
// SYNTHETIC: GOLDP 0x100502e3
// _DllMain@12

#endif // CRTSYMBOLS_H
