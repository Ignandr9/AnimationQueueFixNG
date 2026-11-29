#pragma once
#include "PCH.h"
#include <REL/Relocation.h>

static void** g_animationFileManager = (void**)REL::VariantID(520994, 407512, 0x30A9F50).address(); 

typedef void (*tUpdateQueue)(void* a_this);
static REL::Relocation<tUpdateQueue> AnimationFileManagerSingleton_UpdateQueue{ REL::VariantID(63080, 63995, 0xB45AB0) }; 
