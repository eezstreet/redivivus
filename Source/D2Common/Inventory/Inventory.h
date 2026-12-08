#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2InventoryGridInfoStrc;
struct D2InventoryStrc;
struct D2ItemInventoryNodeStrc;
struct D2PoolManagerStrc;
struct D2UnitStrc;
typedef uint32_t eD2BodyLocDWORD;
enum class eD2ItemTypes : uint32_t;
enum class eD2UnitType : uint32_t;

// Data types
#include "Source/D2Common/DataTbls/TokTbls.h"
#include "Source/D2Common/DataTbls/BeltsTbls.h"
#include "Source/D2Common/DataTbls/BeltsTbls.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#ifndef D2_DEFINED_D2ItemTypeDefaultSlotStrc
#define D2_DEFINED_D2ItemTypeDefaultSlotStrc
struct D2ItemTypeDefaultSlotStrc {
    /* 0x00 */ int nItemTypeEquiv;
    /* 0x04 */ char szItemCode[4];
};

#endif // D2_DEFINED_D2ItemTypeDefaultSlotStrc
namespace D2Common::INVENTORY::Inventory {

// Function declarations
// @sourcefile .\INVENTORY\Inventory.cpp
struct D2InventoryStrc * __stdcall STRUCT_CreatePlayerInventory(struct D2PoolManagerStrc * pMemory, struct D2UnitStrc * pUnit);
// Destroys a D2InventoryStrc and frees all associated memory. Removes the cursor item and every item in the linked list via INVENTORY_RemoveItemFromInventory, frees each grid cell array, the grids array itself, the pending-update list, and the corpse-delete list, then frees the inventory struct itself. Clears the back-pointer on the owner unit. Guards on nSignatureMagic == 0x1020304.
// @sourcefile .\INVENTORY\Inventory.cpp
void __stdcall STRUCT_FreeInventory(struct D2InventoryStrc * pInventory);
BOOL __stdcall INVENTORY_CheckDoItemBelongToInventory(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit);
struct D2UnitStrc * __stdcall INVENTORY_RemoveItem(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pItem);
BOOL __stdcall PutItemInInventory(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, uint32_t dwParam);
struct D2UnitStrc * __stdcall INVENTORY_GetFirstItem(struct D2InventoryStrc * pInventory);
// Finds a valid grid position in pInventory for pUnit (must be UNIT_ITEM) on the inventory page eInvPage. Queries the item's width/height via ITEM_GetItemsTxt_nWidthAndHeight, retrieves or creates the grid via ReinitializeInventoryGrid, then dispatches to INVENTORY_FindPlacementSlot, INVENTORY_FindGridPositionByOwner, INVENTORY_FindGridPositionByOwner2, or INVENTORY_FindGridPositionByOwner3 depending on item/inventory size class. Returns 0 on any validation failure.
// @sourcefile .\INVENTORY\Inventory.cpp
int __stdcall INVENTORY_FindItemGridPosition(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, int32_t eInvPage, int * ppnOutX, int * pnOutY, uint8_t byPage);
// @wasnamed INVENTORY_PlaceItemInGrid - one name on two different functions.
// @evidence Calls INVENTORY_FindItemGridPosition first, then 0063afd0 with
// the found x/y. The explicit-position placement is 0063afd0.
BOOL __stdcall INVENTORY_AutoPlaceItemInGrid(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, int32_t eInvPage, int32_t nGridX, uint8_t nPage, char * szFile, int32_t nLine);
// Checks whether an item (pUnit) can be placed at grid position (nGridX, nGridY) on page eInvPage in pInventory without colliding with existing items. Reads item dimensions via ITEM_GetItemsTxt_nWidthAndHeight, reinitializes the grid layout, then walks the item's footprint cells. Writes collision count to *pnParam; returns 1 if all cells are clear, 0 if any cell is occupied or inputs are invalid.
// @sourcefile .\INVENTORY\Inventory.cpp
BOOL __stdcall INVENTORY_CheckGridCollisions(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, int32_t nGridX, int32_t nGridY, int32_t eInvPage, struct D2UnitStrc * * ppCollidedItemOut, int * pnCollidingItemCount, uint8_t nPage);
// Checks whether the rectangular region [nGridX, nGridY, nGridX+itemW, nGridY+itemH] in the inventory grid for eInvPage is clear enough to place pUnit. Iterates every cell in the bounding box via the reinitialised grid; returns 0 if a box-code item blocks placement (when bCheckBox set) or if more than one distinct item occupies the region, otherwise returns 1. Writes a blocking item pointer to *pnOutItem when a conflict is found.
// @sourcefile .\INVENTORY\Inventory.cpp
BOOL __stdcall INVENTORY_CheckGridOccupancy(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, int32_t nGridX, int32_t nGridY, int32_t eInvPage, struct D2UnitStrc * * pnOutItem, uint8_t nPageByte, int bCheckBox);
BOOL __stdcall INVENTORY_PlaceItemAtCoords(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, int32_t nGridX, int32_t nGridY, int32_t eInvPage, int32_t nUnused, uint8_t bGridIndex);
void __stdcall UnusedDebug(char * szFilename, uint32_t nLine, struct D2InventoryStrc * pInventory, int32_t nX, int32_t nY, eInventoryPage eDebugPage, uint32_t dwParam, uint8_t nInvPage);
void __stdcall NullSub(struct D2InventoryStrc * pInventory);
struct D2UnitStrc * __stdcall GetUnitAndXAndY(struct D2InventoryStrc * pInventory, int32_t nGridX, int32_t nGridY, int * pnOutX, int * pnOutY, int32_t eInvPage, uint8_t nGridSize);
BOOL __stdcall INVENTORY_GetItemAtBodyLoc(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, int32_t eBodyLoc);
struct D2UnitStrc * __stdcall INVENTORY_GetItemByGridOffset(struct D2InventoryStrc * pInventory, int32_t nGridOffset);
// @wasnamed NullSub - one name on two different functions.
// @evidence Bare RET, 2 parameters. 0063bd00 is a bare RET with 1 parameter.
void __stdcall NullSub_2Arg(struct D2InventoryStrc * pInventory, uint32_t dwParam2);
struct D2UnitStrc * __stdcall GetEquipedWeapon(struct D2InventoryStrc * pInventory);
struct D2UnitStrc * __stdcall GetPrimaryWeapon(struct D2InventoryStrc * pInventory);
// Searches all equipped body slots (11 slots, stride 4) for an item matching nItemType. For weapon-animation-class items (anim 2, 3, or 0xC), type 6 returns the non-primary weapon and type 5 returns the primary weapon. For other items, matches via ITEM_GetItemsTxt_bComponent against nItemType. Returns the first matching D2UnitStrc* or NULL. Used to locate worn items by visual/functional category (e.g. right-arm vs left-arm weapon).
struct D2UnitStrc * __stdcall INVENTORY_FindWornItemByType(struct D2InventoryStrc * pInventory, uint32_t nItemType);
uint32_t __stdcall INVENTORY_IsItemLocationValid(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pItem);
int32_t __stdcall INVENTORY_GetItemXPosition(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit);
void __stdcall INVENTORY_SetCursorItem(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pItem);
// @blizzard INVENTORYGetHandItem
struct D2UnitStrc * __stdcall INVENTORY_GetHandItem(struct D2InventoryStrc * pInventory);
// Searches the stash inventory page for the first item that is socketable with pUnit1 (the socketing reagent) and has remaining stack capacity (quantity &lt; maxStack). If pUnit2 is non-null, scanning starts after pUnit2 in the page-linked list (used to resume past a previously checked item). Returns the matching D2UnitStrc* or null if none found.
struct D2UnitStrc * __stdcall INVENTORY_FindBackpackItemForStack(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit1, struct D2UnitStrc * pUnit2);
// Scans the main inventory grid of pInventory for the first item that is socketable (per IsItemSocketable) relative to pUnit1, is not fully stacked, and — if pUnit2 is non-null — appears after pUnit2 in the item list. Returns the matching D2UnitStrc* or NULL.
struct D2UnitStrc * __stdcall INVENTORY_FindEquippedItemForStack(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit1, struct D2UnitStrc * pUnit2);
// Searches the player inventory grid for a tome (ITEMTYPE_Book) that matches pScrollItem's magic suffix and is not yet full (quantity < max stack). Iterates the stash grid's item linked list starting from pStartAfterItem (or from the beginning if NULL). Returns the first matching non-full tome, or NULL if none found. Used when auto-stacking a scroll pickup into an existing tome.
struct D2UnitStrc * __stdcall INVENTORY_FindMatchingScrollBook(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pScrollItem, struct D2UnitStrc * pStartAfterItem);
// @sourcefile .\INVENTORY\Inventory.cpp
BOOL __stdcall INVENTORY_CanPlaceItemInBelt(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, uint32_t nBeltSlot);
void __stdcall INVENTORY_OnBeltChanged_NoOp(struct D2InventoryStrc * pInventory, uint32_t dwParam2);
// Finds the best belt slot index for pUnit (a potion item) and writes it to *dwParam. Prefers a column already containing the same potion type (stacking behaviour), falling back to any empty slot if the item's txt entry has bAutoBelt set. Only considers 1x1 beltable items; slot count is capped by the equipped belt's nBoxes. Does nothing if no valid slot is found.
// @sourcefile .\INVENTORY\Inventory.cpp
BOOL __stdcall INVENTORY_FindBeltSlotForPotion(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, int * pnOutSlotIndex);
int __stdcall INVENTORY_PlacePotionInBelt(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit);
struct D2UnitStrc * __stdcall INVENTORY_GetItemInBeltSlot(struct D2InventoryStrc * pInventory, uint32_t nBeltSlot);
// @sourcefile .\INVENTORY\Inventory.cpp
BOOL __stdcall INVENTORY_CheckBeltSlotAndGetItem(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pItemUnit, uint32_t nBeltSlot, struct D2UnitStrc * * ppOutItem);
// Returns true if a non-broken, non-disabled shield is equipped in either the primary (grid cell 4) or secondary (grid cell 5) weapon slot of the inventory. If ppUnit is non-null, writes the found shield unit pointer to *ppUnit. Returns false and leaves *ppUnit null if no shield is equipped.
BOOL __stdcall INVENTORY_GetEquippedShield(struct D2InventoryStrc * pInventory, struct D2UnitStrc * * ppUnit);
// Returns the currently equipped weapon from the primary (body-loc 4) or secondary (body-loc 5) weapon slot. Checks each slot via ReinitializeInventoryGrid grid-cell [4]/[5], verifies the item is not broken/disabled and is of type ITEMTYPE_Weapon, writes it to *ppUnit and its body-loc index to *eBodyLoc. Sets *bResult=1 if the returned item matches the active weapon hand. Returns 0 if no valid weapon is equipped.
BOOL __stdcall INVENTORY_GetEquippedWeaponInfo(struct D2InventoryStrc * pInventory, struct D2UnitStrc * * ppUnit, int32_t * eBodyLoc, BOOL * bResult);
uint32_t __stdcall INVENTORY_CanMoveEquippedToPage(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pPlayer, uint32_t nBodyLoc, int32_t ePage);
void __stdcall INVENTORY_RemoveAllItems(struct D2InventoryStrc * pInventory);
struct D2InventoryToBeUpdatedStrc * __stdcall GetUpdates(struct D2InventoryStrc * pInventory);
// @sourcefile .\INVENTORY\Inventory.cpp
void __stdcall FreeUpdatesFromInventory(struct D2InventoryStrc * pInventory);
// @sourcefile .\INVENTORY\Inventory.cpp
void __stdcall UpsertToUpdateList(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pItem);
struct D2InventoryToBeUpdatedStrc * __stdcall GetNextUpdate(struct D2InventoryToBeUpdatedStrc * pUpdate);
uint32_t __stdcall GetUpdatesUUid(struct D2InventoryToBeUpdatedStrc * pInventoryToBeUpdated);
int32_t __stdcall ITEM_ItemsInItem(struct D2InventoryStrc * pInventory);
// Walks the inventory item list and returns the first item matching nItemType (via IsOfType). If pAfterItem is non-null, skips items until that item is found, then continues searching from the next grid. Validates inventory magic signature before iterating. Returns NULL if the inventory is invalid, the type is not found, or iteration detects a corrupt chain.
struct D2UnitStrc * __stdcall INVENTORY_FindItemByType(struct D2InventoryStrc * pInventory, int nItemType, struct D2UnitStrc * pAfterItem);
void __stdcall INVENTORY_UpdatePrimaryWeapon(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit);
void __stdcall INVENTORY_SwapPrimaryWeaponOnRemoval(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit);
// Determines the equipped-weapon handedness for a unit. Returns -1 (no weapon), 1 (dual-wield / Barbarian dual-handed), or 2 (two-handed weapon). Reads the left-arm (slot 5) and right-arm (slot 4) body-location cells from the equipment grid, checks IsTwoHanded and BARBARIAN_CheckItemData for each combination.
int __stdcall INVENTORY_GetWeaponHandedness(struct D2UnitStrc * pUnit, struct D2InventoryStrc * pInventory);
void __stdcall INVENTORY_SetOwnerGUID(struct D2InventoryStrc * pInventory, int32_t nUnitGUID);
int32_t __stdcall INVENTORY_GetOwnerGUID(struct D2InventoryStrc * pInventory);
// @sourcefile .\INVENTORY\Inventory.cpp
// Appends a D2CorpseStrc {eUnitType, nUnitGUID, dwFlags, pNext} to pInventory->pCorpse/pCorpseLast and counts non-player corpses. The first arg carries the 0x1020304 inventory signature.
void __stdcall INVENTORY_AddCorpse(struct D2InventoryStrc * pInventory, int32_t nUnitGUID, uint32_t dwFlags, eD2UnitType eUnitType);
// Removes a corpse entry from pInventory's pCorpse linked list, matched by nGUID and eUnitType. Unlinks it from the list (updating pCorpseLast when needed), decrements nCorpseCount if the entry is not a player corpse, then frees its memory. Returns 1 on successful removal, 0 if not found or inventory is invalid.
// @sourcefile .\INVENTORY\Inventory.cpp
BOOL __stdcall INVENTORY_RemoveCorpse(struct D2InventoryStrc * pInventory, int32_t nGUID, int32_t eUnitType);
struct D2CorpseStrc * __stdcall INVENTORY_GetCorpse(struct D2InventoryStrc * pInventory);
uint32_t __stdcall INVENTORY_GetCorpseCount(struct D2InventoryStrc * pInventory);
// Returns pCorpse->pNext (+0xc).
struct D2CorpseStrc * __stdcall INVENTORY_GetNextCorpse(struct D2CorpseStrc * pCorpse);
int32_t __stdcall ROOMCORPSE_GetGUID(struct D2CorpseStrc * pCorpse);
int32_t __stdcall CORPSE_GetMercClassId(struct D2CorpseStrc * pCorpse);
eD2UnitType __stdcall CORPSE_GetData(struct D2CorpseStrc * pRoom);
// Returns the equip action code for placing pItem into body slot nParam on pUnit. First validates body location fit and equipment requirements. For arm slots (R_ARM/L_ARM and their swap pairs), retrieves both the current and paired slot items and delegates to INVENTORY_GetEquipSwapAction. For other slots, returns 1 (replace) if the slot is occupied or 1 if placing a new item; returns 3 (move to stash) if clearing an occupied slot. Returns 0 on null unit/inventory or failed fit/req check.
int32_t __stdcall INVENTORY_GetEquipActionForBodySlot(struct D2UnitStrc * pUnit, eD2BodyLocDWORD nBodyLoc, struct D2UnitStrc * pItem, int bSkipRequirementsCheck);
struct D2UnitStrc * __stdcall INVENTORY_GetNextItem(struct D2UnitStrc * pUnit);
// Returns the item unit if pUnit is of type ITEM (unitType == 4), otherwise returns null.
struct D2UnitStrc * __stdcall GetCarriedItem(struct D2UnitStrc * pUnit);
int32_t __stdcall ITEM_GetGUID(struct D2UnitStrc * pUnit);
// Returns a full 32-bit value: every return path writes all of EAX (MOV EAX,imm32 / XOR EAX,EAX / MOVZX EAX,<narrow>).
int32_t __stdcall ITEM_GetItemData_eD2InventoryGridType(struct D2UnitStrc * pUnit);
BOOL __stdcall FreeRecursiveInventorysWithChilds(struct D2InventoryStrc * pInventory);
// Determines whether two units can complete a merc-item trade by making temporary inventory copies. Allocates two scratch inventories from pMemory, copies each unit's inventory into them, then calls INVENTORY_CanTransferMercItems in both directions to find which unit is the buyer. Sets *pbMercIsBuyer accordingly (false = pUnit2 buys, true = pUnit buys). Frees both scratch inventories before returning. Returns 1 if a valid transfer direction was found, 0 otherwise.
// @sourcefile .\INVENTORY\Inventory.cpp
BOOL __stdcall INVENTORY_CanItemsBeTraded(struct D2PoolManagerStrc * pMemory, struct D2UnitStrc * pUnit, struct D2UnitStrc * pUnit2, BOOL * pnFailedSide);
void __stdcall GetCurrentItemOnBodyLocation(struct D2UnitStrc * pUnit, struct D2InventoryStrc * pInventory, struct D2UnitStrc * * ppUnit, uint32_t bodyLoc);
// Walks pUnit's inventory and builds the visual appearance arrays (pArray1=component gfx indices, pArray2=colors) from equipped items. Handles head/arms (circlet check) and torso (body-component transform loop). Used to snapshot a character's look for encoding into a packet or save record.
void __stdcall SaveCharAppearance(struct D2UnitStrc * pUnit, char * pArray1, char * pArray2);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
// Removes an item unit from its owning D2InventoryStrc. Validates inventory signature (0x1020304), removes the item from its grid slot, clears the cursor-item pointer or unlinks it from the item list, zeroes the item's inventory/grid references, clears the owner's stat bonuses via STATLIST_RemoveFromOwnerAndRecalc, and clears dwPrimaryWeaponGUID if it matched. Returns 1 on success, 0 on any validation failure.
BOOL __fastcall INVENTORY_RemoveItemFromInventory(struct D2UnitStrc * pItem);
BOOL __stdcall INVENTORY_CanAutoBeltItem(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pItem);
BOOL __stdcall SERVER_IsInToBeUpdatedList(struct D2InventoryStrc * pInventory, int32_t nUnitGuid);
void __fastcall INVENTORY_SetOrClearCursorItem(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit, BOOL bSet);
// One-time initializer (guarded by gbItemTypeTableInitialized) that builds gaItemTypeBaseIdTable and gwItemTypeEquivByIndex — a compact lookup table mapping item base-type IDs to their item-type equivalence index. Iterates all Items.txt rows, filters out non-equippable types (no weapons/armor/shields/helms/circlets), deduplicates by base-type ID, and assigns slots by weapon/armor category match. Also seeds gaItemTypeStringBuffer literals ("lit", "med", "hvy") and gnItemTypeAltGfxSentinel=0xFF.
void __stdcall INVENTORY_InitializeItemTypeTable();
struct D2UnitStrc * __stdcall INVENTORY_IsItemOwnedBy(struct D2InventoryStrc * pInventory, struct D2UnitStrc * pUnit);
#endif // D2_MODULE_D2Common
// 30 internal functions (defined in .cpp)

} // namespace D2Common::INVENTORY::Inventory