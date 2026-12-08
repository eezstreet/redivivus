#pragma once
// Pool allocation helpers shared by the decompiled sources.
//
// The three D2_*_POOL_AT macros take the file name and line number the original allocation call
// site passed to Fog's memory manager, so the allocation tracker still sees the original source
// position. They expand to Fog::Memory calls: a file that uses them must include Fog's header.
//
//   D2_ALLOC_POOL_AT(pPool, size, szFile, nLine)  allocate size bytes from pPool
//   D2_NEW_POOL_AT(pPool, T, szFile, nLine)       allocate sizeof(T) bytes from pPool, cast to T*
//   D2_FREE_POOL_AT(pPool, p, szFile, nLine)      free p back to pPool

#define D2_ALLOC_POOL_AT(pPool, size, szFile, nLine) Fog::Memory::AllocServerMemory((pPool), (size), (szFile), (nLine), 0)
#define D2_NEW_POOL_AT(pPool, T, szFile, nLine) ((T*)D2_ALLOC_POOL_AT((pPool), sizeof(T), (szFile), (nLine)))
#define D2_FREE_POOL_AT(pPool, p, szFile, nLine) Fog::Memory::FreeServerMemory((pPool), (p), (szFile), (nLine), 0)

// The value MSVC's /GS stack cookie starts from (__security_cookie before __security_init_cookie
// randomizes it). The decompiled functions that were compiled with a cookie check show it.
// Nothing in the tree references it: it is kept as documentation of that constant.
#define DEFAULT_SECURITY_COOKIE 0xBB40E64E
