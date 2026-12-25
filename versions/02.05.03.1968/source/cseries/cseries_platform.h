#ifndef __CSERIES_PLATFORM_H__
#define __CSERIES_PLATFORM_H__
#pragma once

/* ---------- headers */

/* The system's headers: the Xbox SDK for the game, Windows and DirectX 8 for the tools. */
#ifdef _XBOX
#include <xtl.h>
#else
#include <windows.h>
#include <d3d8.h>
#include <dsound.h>
#endif

#endif // __CSERIES_PLATFORM_H__
