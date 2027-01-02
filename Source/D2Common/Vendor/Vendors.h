#pragma once

#include <stdint.h>

struct D2PoolManagerStrc;
struct D2VendorsTxt;
struct D2NpcTxt;
struct D2TxtLinkStrc;
struct D2CubeInputStrc;

namespace D2Common::Vendors {

struct D2TxtLinkStrc * * __stdcall GetVendorsLink();
void __fastcall TXT_AllocTxt_vendors(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_Vendors();
int32_t __stdcall GetVendorCount();
struct D2VendorsTxt * __stdcall GetVendorLine(int32_t nVendor);
// The row of Vendors.txt of an NPC (a monster class), or -1 when its row of Npc.txt names none.
int32_t __stdcall GetVendorOfNpc(int32_t nMonsterClass);
// The row of Npc.txt of a monster class, or null.
struct D2NpcTxt * __stdcall GetNpcLine(int32_t nMonsterClass);
// Checks every quest gate of Npc.txt and Vendors.txt against the quest registry (which has to be filled). Writes what is wrong,
// one gate a line, to szOut and returns how many gates are. Run it once at startup.
int32_t __stdcall ValidateQuestGates(char * szOut, int32_t nSize);
// Reads what a stock slot sells (see Cube.h ParseItemSpec). The text is changed.
int32_t __stdcall ParseItemSpec(char * pszField, struct D2CubeInputStrc * pInput);

} // namespace D2Common::Vendors
