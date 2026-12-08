// Public interface of D2Client: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Client)
#error "D2Client header included by a module that may not use D2Client (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2Game/D2Game.h"
#include "Source/Storm/Storm.h"

// Forward declarations
struct ButtonImplementation;
struct ButtonImplementationVtable;
struct ButtonWrapper;
struct ButtonWrapperVtable;
struct D2AiGeneralStrc;
struct D2AutomapCellStrc;
struct D2BNetClientCallbacksStrc;
struct D2BNetSystemInfoStrc;
struct D2BeltsEntryStrc;
struct D2BitBufferStrc;
struct D2CharSelSaveDataStrc;
struct D2ClientHotKeyStrc;
struct D2ClientSoundChannelStrc;
struct D2ClientStrc;
struct D2ClientVisibilityBufferStrc;
struct D2ClientVisibilityEntryStrc;
struct D2CofTextureCacheEntryStrc;
struct D2ControlMsg;
struct D2ControlStrc;
struct D2DialogStringData;
struct D2DialogSubStrc;
struct D2DrlgRoomCoordsStrc;
struct D2GSPacketSrv0x27_Entry;
struct D2GameNpcArrayStrc;
struct D2GameRecordEntryStrc;
struct D2GameViewStrc;
struct D2GfxLightExStrc;
struct D2GfxLightStrc;
struct D2IniConfigStrc;
struct D2ItemsTxt;
struct D2LightMapStrc;
struct D2ListBoxItemStrc;
struct D2MPQFileStrc;
struct D2MonStats2Txt;
struct D2MonStatsTxt;
struct D2MonsterAiParameterStruct;
struct D2NpcMenuOptions;
struct D2ObjectControlSub0x1110;
struct D2ObjectRngShrines;
struct D2ObjectRngStrc;
struct D2PacketListStrc;
struct D2PalShiftEntryStrc;
struct D2ParticleOffset3DVectorStrc;
struct D2PlayerBasicsData;
struct D2PlayerListStrc;
struct D2PlayerListSubStrc;
struct D2PoolManagerStrc;
struct D2QServerClientStrcExt;
struct D2QuestDataStrc;
struct D2QuestLogEntryStrc;
struct D2QuestTimerStrc;
struct D2RoomStrc;
struct D2RosterLinkListStrc;
struct D2RosterPetSeedStrc;
struct D2RosterStrc;
struct D2SaveFileHeaderStrc;
struct D2SkillStrc;
struct D2SoundChannelStrc;
struct D2SoundListNodeStrc;
struct D2SoundSmpStrc;
struct D2SoundsTxt;
struct D2SpeechBankStrc;
struct D2SpriteCache;
struct D2TextLineStrc;
struct D2TileLibraryEntryStrc;
struct D2TimerListStrc;
struct D2TimerStrc;
struct D2UIFlagInitStrc;
struct D2UIMouseMsgStrc;
struct D2UiPartyBoxStrc;
struct D2UnitPartyControlSub;
struct D2UnitPartyControlSubSub;
struct D2UnitStrc;
struct D2Wall2CellStrc;
struct D2Wall2DrawEntryStrc;
struct D2Wall2DrawListStrc;
struct D2WardenModuleObjectStrc;
struct D2WaypointStrc;
struct DC6;
struct DC6Block;
struct EditBoxImplementation;
struct EditBoxImplementationVtable;
struct EditBoxWrapper;
struct EditBoxWrapperVtable;
struct IDirectDraw;
struct IDirectSound3DBuffer;
struct IDirectSound3DBufferVtbl;
struct IDirectSoundBuffer;
struct IKsPropertySet;
struct IKsPropertySetVtbl;
struct Library;
struct ListBoxImplementation;
struct ListBoxImplementationVtable;
struct ListBoxWrapper;
struct ListBoxWrapperVtable;
struct SGAMEDATA;
struct ScreenMessage_t;
struct SpinnerImplementation;
struct SpinnerImplementationVtable;
struct SpinnerWrapper;
struct SpinnerWrapperVtable;
struct UIWidget;
struct UIWidgetVtable;
struct WardenClient;

#ifndef RECON_FPTD_ACTCALLBACKFN
#define RECON_FPTD_ACTCALLBACKFN
typedef void (__fastcall *ACTCALLBACKFN)(struct D2RoomStrc * pRoom);
#endif
#ifndef RECON_FPTD_AddRef
#define RECON_FPTD_AddRef
typedef ULONG (__stdcall *AddRef)(struct IDirectDraw * This);
#endif
#ifndef RECON_FPTD_D2NpcMenuOptionFunc
#define RECON_FPTD_D2NpcMenuOptionFunc
typedef int (__stdcall *D2NpcMenuOptionFunc)();
#endif
#ifndef RECON_FPTD_Draw
#define RECON_FPTD_Draw
typedef BOOL (__fastcall *Draw)(struct D2ControlStrc * pControl);
#endif
#ifndef RECON_FPTD_QueryInterface
#define RECON_FPTD_QueryInterface
typedef HRESULT (__stdcall *QueryInterface)(struct IDirectDraw * This, IID * riid, LPVOID * ppvObj);
#endif
#ifndef RECON_FPTD_Release
#define RECON_FPTD_Release
typedef ULONG (__stdcall *Release)(struct IDirectDraw * This);
#endif
#ifndef RECON_FPTD_WndProcB
#define RECON_FPTD_WndProcB
typedef LRESULT (__stdcall *WndProcB)(HWND param_1, uint32_t uMsg, uint32_t param_3, LPARAM param_4);
#endif
#ifndef RECON_FPTD_fnAppModeRun
#define RECON_FPTD_fnAppModeRun
typedef int32_t (__fastcall *fnAppModeRun)(struct D2IniConfigStrc * pD2IniConfig);
#endif
#ifndef RECON_FPTD_fpGameLoopFunction
#define RECON_FPTD_fpGameLoopFunction
typedef uint32_t (__stdcall *fpGameLoopFunction)(uint32_t param_1);
#endif
#ifndef RECON_FPTD_fpRequiredUserAction
#define RECON_FPTD_fpRequiredUserAction
typedef BOOL (*fpRequiredUserAction)();
#endif

// Data types
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/ButtonWrapper.h"
#include "Source/D2Client/UI/Button/ButtonWrapper.h"
#include "Source/D2Client/ButtonWrapper.h"
#include "Source/D2Client/ButtonWrapper.h"
#include "Source/D2Client/ClientModeInGame.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Common/DataTbls/TokTbls.h"
#include "Source/D2Client/UI/Inv.h"
#include "Source/D2Client/D2AutomapCellStrc.h"
#include "Source/D2Client/D2AutomapLayerStrc.h"
#include "Source/D2Common/DataTbls/LvlTbls.h"
#include "Source/D2Client/UI/Automap.h"
#include "Source/D2Client/D2BattleNetEventCallbackTable.h"
#include "Source/D2Common/DataTbls/BeltsTbls.h"
#include "Source/D2Common/DataTbls/BeltsTbls.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Client/D2BNetGatewayAccessStr.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Client/UI/Chat.h"
#include "Source/D2Client/UI/Chat.h"
#include "Source/D2Client/UI/Chat.h"
#include "Source/D2Client/UI/SpellSel.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/D2ControlStrc.h"
#include "Source/D2Client/Unit/CUnitEvent.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/D2DialogStrc.h"
#include "Source/D2Client/D2DialogStrc.h"
#include "Source/D2Client/UI/Dialog.h"
#include "Source/D2Client/Game/Draw.h"
#include "Source/D2Client/UI/SkillDesc.h"
#ifndef D2_DEFINED_D2EscMenuHeaderStrc
#define D2_DEFINED_D2EscMenuHeaderStrc
struct D2EscMenuHeaderStrc {
    /* 0x00 */ int nItemCount; // Number of menu items in this menu
    /* 0x04 */ int nVerticalSpacing; // Vertical spacing between menu items in pixels
    /* 0x08 */ int nRowHeight; // Height of each menu row
    /* 0x0C */ int nStarOffset; // Horizontal offset for rotating star decoration
    /* 0x10 */ int nBarYOffset;
};
#endif // D2_DEFINED_D2EscMenuHeaderStrc
#ifndef D2_DEFINED_D2EscMenuItemStrc
#define D2_DEFINED_D2EscMenuItemStrc
struct D2EscMenuItemStrc {
    /* 0x000 */ int nMenuItemType; // 0=centered, 1=split_dual, 2=progress_bar, -1=disabled
    /* 0x004 */ int nExpansionOnly; // 0=always visible, 1=expansion only
    /* 0x008 */ int nYPosition; // Calculated Y position on screen
    /* 0x00C */ char szLocalizedImagePath[260]; // Path to main localized DC6 image
    /* 0x110 */ BOOL (__stdcall *fpVisibilityCheck)(); // Returns whether the row is available on this system; called with no arguments
    /* 0x114 */ void (__fastcall *fpClickCallback)(struct D2EscMenuItemStrc *, struct D2UIMouseMsgStrc *); // Invoked when the item is activated; ESCMENU_ClickMenuItem loads ECX with the item
    /* 0x118 */ void (__fastcall *fpInitCallback)(struct D2EscMenuItemStrc *, struct D2UIMouseMsgStrc *); // Invoked once from ESCMENU_LoadLocalizedImages to seed nImageIndex from the live setting
    /* 0x11C */ void (__fastcall *fpDrawCallback)(struct D2EscMenuItemStrc *, struct D2UIMouseMsgStrc *); // Invoked every frame from DRAW_EscMenu to refresh nImageIndex before the row is drawn
    /* 0x120 */ uint32_t nSubImageCount; // Number of sub-images (max 4)
    /* 0x124 */ uint32_t nImageIndex; // Current image index or state
    /* 0x128 */ int bSelected; // Boolean: is this item selected
    /* 0x12C */ char szSubImage1Path[260]; // Path to first sub-image
    /* 0x230 */ char szSubImage2Path[260]; // Path to second sub-image
    /* 0x334 */ char szSubImage3Path[260]; // Path to third sub-image
    /* 0x438 */ char szSubImage4Path[260]; // Path to fourth sub-image
    /* 0x53C */ struct DC6 * pDC6Main; // Loaded main DC6 image
    /* 0x540 */ struct DC6 * pDC6SubImages[4]; // Array of loaded sub-image DC6 pointers
};
#endif // D2_DEFINED_D2EscMenuItemStrc
#ifndef D2_DEFINED_D2EscMenuUIFlagStrc
#define D2_DEFINED_D2EscMenuUIFlagStrc
struct D2EscMenuUIFlagStrc {
    /* 0x00 */ int nEnabled;
    /* 0x04 */ int nHideable;
    /* 0x08 */ int nSavedState;
};
#endif // D2_DEFINED_D2EscMenuUIFlagStrc
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/Game/PalShift.h"
#include "Source/D2Client/Game/Record.h"
#include "Source/D2Client/Game/Record.h"
#include "Source/D2Client/Game/Record.h"
#include "Source/D2Client/Game/Wall2.h"
#include "Source/D2Client/D2GameViewStrc.h"
#include "Source/D2Client/D2GameViewStrc.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/Game/Draw.h"
#include "Source/D2Client/Game/Draw.h"
#include "Source/D2Client/D2GfxMemoryStrc.h"
#include "Source/D2Client/D2GfxSettingsStrc.h"
#include "Source/D2Client/Engine/Gfx.h"
#include "Source/D2Client/UI/ShowItems.h"
#include "Source/D2Client/D2GSPacket0x18Decoded.h"
#include "Source/D2Client/D2GSPacket0x95Decoded.h"
#include "Source/D2Client/D2GSPacket0x96Decoded.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x03.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x27.h"
#include "Source/D2Client/D2GSPacketSrv0x27.h"
#include "Source/D2Client/D2GSPacketSrv0x28.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x2A.h"
#include "Source/D2Client/Game/SCmd.h"
#ifndef D2_DEFINED_D2GSPacketSrv0x40
#define D2_DEFINED_D2GSPacketSrv0x40
D2_PACKED_BEGIN struct __attribute__((packed)) D2GSPacketSrv0x40 {
    /* 0x00 */ uint8_t nPacketId;
    /* 0x01 */ uint32_t dwItemGUID;
    /* 0x05 */ eD2ItemFlag eItemFlag;
    /* 0x09 */ BOOL bSet;
}; D2_PACKED_END
#endif // D2_DEFINED_D2GSPacketSrv0x40
#include "Source/D2Client/Unit/Item.h"
#include "Source/D2Client/D2GSPacketSrv0x47.h"
#include "Source/D2Client/D2GSPacketSrv0x48.h"
#include "Source/D2Client/D2GSPacketSrv0x4E.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x5B.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x73.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x76.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x7A.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2GSPacketSrv0x81.h"
#include "Source/D2Client/D2GSPacketSrv0x82.h"
#include "Source/D2Client/D2GSPacketSrv0x8B.h"
#include "Source/D2Client/D2GSPacketSrv0x8E.h"
#include "Source/D2Client/D2GSPacketSrv0x91.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/UI/Hireables.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Common/DataTbls/TokTbls.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/D2Client/Unit/Item.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/Inventory/Inventory.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/D2Client/UI/CmdTbl.h"
#include "Source/D2Client/Draw/dLightMap.h"
#include "Source/D2Client/D2LightMapStrc.h"
#include "Source/D2Client/UI/ListBox/ListBoxWrapper.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Client/Unit/Missile.h"
#include "Source/D2Client/Unit/Missile.h"
#include "Source/D2Client/Unit/Missile.h"
#include "Source/D2Client/Unit/Missile.h"
#include "Source/D2Common/Composit/Composit.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/UI/UseItem.h"
#include "Source/D2Client/Game/Sound.h"
#include "Source/D2Client/UI/npcmenu.h"
#include "Source/D2Client/UI/npcmenu.h"
#include "Source/D2Client/UI/Inv.h"
#include "Source/D2Client/UI/npcmenu.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/Unit/Object.h"
#include "Source/D2Client/Game/PalShift.h"
#include "Source/D2Client/D2GfxInfoStrc.h"
#include "Source/D2Client/D2GfxInfoStrc.h"
#include "Source/D2Common/Path/Path.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/D2RosterStrc.h"
#include "Source/D2Client/Unit/PlayerList.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/Warden/WardenClient.h"
#include "Source/D2Client/Game/Roster.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Client/D2RosterPartyListStrc.h"
#include "Source/D2Client/Game/Roster.h"
#include "Source/D2Client/Game/Roster.h"
#include "Source/D2Client/D2RosterStrc.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/Game/SCmd.h"
#include "Source/D2Common/DataTbls/ObjectTbls.h"
#include "Source/D2Client/UI/SkillDesc.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Game/Sound.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Game/Sound.h"
#include "Source/D2Client/Game/Sound.h"
#include "Source/D2Client/Game/Sound.h"
#include "Source/D2Client/UI/npcmenu.h"
#include "Source/D2Client/UI/SpellSel.h"
#include "Source/D2Client/D2GfxMemoryStrc.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/D2UiPartyStrc.h"
#include "Source/D2Client/D2UiPartyStrc.h"
#include "Source/D2Client/D2UnderMouseStrc.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/D2UnitPartyControlSub.h"
#include "Source/D2Client/D2GameViewStrc.h"
#include "Source/D2Client/Warden/WardenClient.h"
#include "Source/D2Client/Warden/WardenClient.h"
#include "Source/D2Client/UI/Waypoint.h"
#include "Source/D2Client/Game/Env.h"
#include "Source/D2Client/Direct3D.h"
#include "Source/D2Client/UI/Editbox/EditBoxWrapper.h"
#include "Source/D2Client/UI/Editbox/EditBoxWrapper.h"
#include "Source/D2Client/UI/Editbox/EditBoxWrapper.h"
#include "Source/D2Client/UI/Editbox/EditBoxWrapper.h"
#ifndef D2_DEFINED_IDirectSound3DBuffer
#define D2_DEFINED_IDirectSound3DBuffer
struct IDirectSound3DBuffer {
    /* 0x00 */ struct IDirectSound3DBufferVtbl * lpVtbl;
};
#endif // D2_DEFINED_IDirectSound3DBuffer
#include "Source/D2Client/Sound/Sound.h"
#ifndef D2_DEFINED_IKsPropertySet
#define D2_DEFINED_IKsPropertySet
struct IKsPropertySet {
    /* 0x00 */ struct IKsPropertySetVtbl * lpVtbl;
};
#endif // D2_DEFINED_IKsPropertySet
#include "Source/D2Client/Sound/Sound.h"
#include "Source/D2Client/Unit/Item.h"
#include "Source/D2Client/Warden/WardenClasses.h"
#include "Source/D2Client/UI/ListBox/ListBoxWrapper.h"
#include "Source/D2Client/UI/ListBox/ListBoxWrapper.h"
#include "Source/D2Client/UI/ListBox/ListBoxWrapper.h"
#include "Source/D2Client/UI/ListBox/ListBoxWrapper.h"
#include "Source/D2Client/mcp0x03data.h"
#include "Source/D2Client/MCPPacketSrv0x04.h"
#include "Source/D2Client/UI/Text.h"
#include "Source/D2Client/UI/Spinner/SpinnerWrapper.h"
#include "Source/D2Client/UI/Spinner/SpinnerWrapper.h"
#include "Source/D2Client/UI/Spinner/SpinnerWrapper.h"
#include "Source/D2Client/UI/Spinner/SpinnerWrapper.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Client/UI/Dialog.h"
#include "Source/D2Client/UI/Dialog.h"

// Functions
namespace D2Client::_Message {
LRESULT __stdcall WndProcB(HWND hWnd, uint32_t uMsg, WPARAM wParam, LPARAM lParam);
} // namespace D2Client::_Message
namespace D2Client::ClientModeInGame {
fnAppModeRun * (__fastcall AppModeClientInit)(HMODULE hModule);
// Client app mode shutdown: close server/profiler logging.
void __stdcall AppModeClientShutdown();
} // namespace D2Client::ClientModeInGame
namespace D2Client::Draw::LightMap {
// Client-side light-map activation callback. Iterates the gpLightMap linked list looking for dynamic (nLightType==2) entries. For each, resolves the owning unit (client- or server-side lookup via bUnknown flag) and checks whether the light radius edge (±nRadiusX>>3 cells in X and Y) touches pRoom via DRLGROOM_FindBetterNearbyRoom. If the light bleeds into pRoom, marks bPixelMapReady=0 so the renderer will rebuild the pixel map for that room on the next frame.
void __fastcall ACTCALLBACKFN(struct D2RoomStrc * pRoom);
} // namespace D2Client::Draw::LightMap
namespace D2Client::Engine {
// Simple UI draw loop used by MessageGameLoop (clear, palette, popup/ok/cancel, cursor).
// Returns nonzero to exit.
// @abi __stdcall uint32_t(uint32_t dwUnused). Ends RET 4 - exactly one stack parameter and no
// register parameter - which is precisely the fpGameLoopFunction funcdef's shape.
// @evidence It previously carried convention 'unknown' with an extra ESI parameter, so its arity
// read 2 against the funcdef's 1. That ESI parameter was fabricated: the body never reads it, and
// both references (00460568, 00460608) only register the address with MOV ECX,0x460490 / CALL
// 00451bb0 - neither loads ESI. Here the funcdef was right and the implementation was the outlier.
uint32_t __stdcall fpGameLoopFunction(uint32_t dwUnused);
BOOL fpRequiredUserAction();
} // namespace D2Client::Engine
namespace D2Client::GAME::Game {
::SGAMEDATA * __thiscall ScalarDeletingDestructor(::SGAMEDATA * pThis, uint32_t dwFlags);
} // namespace D2Client::GAME::Game
namespace D2Client::GAME::Rendering {
void __stdcall ResetStats();
} // namespace D2Client::GAME::Rendering
namespace D2Client::Source::ClientEngine {
void __fastcall DenOfEvilLight(struct D2RoomStrc * pRoom);
} // namespace D2Client::Source::ClientEngine
namespace D2Client::UI::Button::ButtonImplementation {
int __thiscall GetValue(::ButtonImplementation * pThis);
void __thiscall SetAccelerator(::ButtonImplementation * pThis, BOOL bEnable);
int __thiscall OnMouseDown(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnChar(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnDownArrow(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnRightArrow(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseWheel(::ButtonImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
::ButtonImplementation * __thiscall ScalarDeletingDestructor(::ButtonImplementation * pThis, uint32_t nFlags);
void __thiscall Draw(::ButtonImplementation * pThis);
} // namespace D2Client::UI::Button::ButtonImplementation
namespace D2Client::UI::Button::ButtonWrapper {
::ButtonWrapper * __thiscall ScalarDeletingDestructor(::ButtonWrapper * pThis, uint32_t nFlags);
int __thiscall OnMouseWheel(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseDown(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
void __thiscall Draw(::ButtonWrapper * pThis);
int __thiscall OnChar(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnDownArrow(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnRightArrow(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::ButtonWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall GetValue(::ButtonWrapper * pThis);
void __thiscall SetAccelerator(::ButtonWrapper * pThis, BOOL bEnable);
} // namespace D2Client::UI::Button::ButtonWrapper
namespace D2Client::UI::Editbox::EditBoxImplementation {
void __thiscall SetNumericOnly(::EditBoxImplementation * pThis, BOOL bNumericOnly);
void __thiscall Draw(::EditBoxImplementation * pThis);
// Formats nNumber as decimal text and stores it as the edit box text.
// EditBoxImplementation vtable slot 15.
void __thiscall SetNumber(::EditBoxImplementation * pThis, int nNumber);
// Converts the narrow string szText to wide text and stores it as the edit box text.
// EditBoxImplementation vtable slot 14.
void __thiscall SetText(::EditBoxImplementation * pThis, char * szText);
int __thiscall GetValue(::EditBoxImplementation * pThis);
void __thiscall GetText(::EditBoxImplementation * pThis, char * szBuffer);
int __thiscall GetRepeatDelta(::EditBoxImplementation * pThis);
int __thiscall OnMouseDown(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseWheel(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnChar(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnDownArrow(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
void __thiscall SetWidth(::EditBoxImplementation * pThis, int nWidth);
void __thiscall SetKeyRepeat(::EditBoxImplementation * pThis, BOOL bAllow);
int __thiscall OnRightArrow(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::EditBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
::EditBoxImplementation * __thiscall ScalarDeletingDestructor(::EditBoxImplementation * pThis, uint32_t nFlags);
} // namespace D2Client::UI::Editbox::EditBoxImplementation
namespace D2Client::UI::Editbox::EditBoxWrapper {
::EditBoxWrapper * __thiscall ScalarDeletingDestructor(::EditBoxWrapper * pThis, uint32_t nFlags);
int __thiscall OnMouseWheel(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseDown(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
void __thiscall Draw(::EditBoxWrapper * pThis);
int __thiscall OnChar(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnDownArrow(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnRightArrow(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::EditBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall GetValue(::EditBoxWrapper * pThis);
int __thiscall GetRepeatDelta(::EditBoxWrapper * pThis, int nUnused);
// Forwards SetNumber to the wrapped EditBoxImplementation through vtable slot 15.
void __thiscall SetNumber(::EditBoxWrapper * pThis, int nNumber);
// Forwards SetText to the wrapped EditBoxImplementation through vtable slot 14.
void __thiscall SetText(::EditBoxWrapper * pThis, char * szText);
void __thiscall GetText(::EditBoxWrapper * pThis, char * szBuffer);
void __thiscall SetWidth(::EditBoxWrapper * pThis, int nWidth);
void __thiscall SetKeyRepeat(::EditBoxWrapper * pThis, BOOL bAllow);
void __thiscall SetNumericOnly(::EditBoxWrapper * pThis, BOOL bNumericOnly);
} // namespace D2Client::UI::Editbox::EditBoxWrapper
namespace D2Client::UI::ListBox::ListBoxImplementation {
int __thiscall GetItemCount(::ListBoxImplementation * pThis);
void __thiscall Clear(::ListBoxImplementation * pThis);
void __thiscall DrawScrollbar(::ListBoxImplementation * pThis);
void __thiscall AddItem(::ListBoxImplementation * pThis, uint16_t * wszLine0, uint16_t * wszLine1, uint16_t * wszLine2, uint16_t * wszLine3, uint16_t * wszLine4, uint16_t * wszLine5, uint32_t dwItemData, int nColor, BOOL bUseDefaultColor, int nFont);
int __thiscall OnMouseWheel(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnDownArrow(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnRightArrow(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnChar(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall GetValue(::ListBoxImplementation * pThis);
uint32_t __thiscall GetItemUserData(::ListBoxImplementation * pThis, int nIndex);
void __thiscall Draw(::ListBoxImplementation * pThis);
int __thiscall OnMouseDown(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::ListBoxImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
::ListBoxImplementation * __thiscall ScalarDeletingDestructor(::ListBoxImplementation * pThis, uint32_t nFlags);
} // namespace D2Client::UI::ListBox::ListBoxImplementation
namespace D2Client::UI::ListBox::ListBoxWrapper {
::ListBoxWrapper * __thiscall ScalarDeletingDestructor(::ListBoxWrapper * pThis, uint32_t nFlags);
int __thiscall OnDownArrow(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnRightArrow(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseDown(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnChar(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall GetValue(::ListBoxWrapper * pThis);
void __thiscall Draw(::ListBoxWrapper * pThis);
void __thiscall AddItem(::ListBoxWrapper * pThis, uint16_t * wszLine0, uint16_t * wszLine1, uint16_t * wszLine2, uint16_t * wszLine3, uint16_t * wszLine4, uint16_t * wszLine5, uint32_t dwItemData, int nColor, BOOL bUseDefaultColor, int nFont);
uint32_t __thiscall GetItemUserData(::ListBoxWrapper * pThis, int nIndex);
int __thiscall GetItemCount(::ListBoxWrapper * pThis);
void __thiscall Clear(::ListBoxWrapper * pThis);
int __thiscall OnMouseWheel(::ListBoxWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
} // namespace D2Client::UI::ListBox::ListBoxWrapper
namespace D2Client::UI::Spinner::SpinnerImplementation {
void __thiscall Draw(::SpinnerImplementation * pThis);
int __thiscall GetValue(::SpinnerImplementation * pThis);
int __thiscall GetRepeatDelta(::SpinnerImplementation * pThis);
int __thiscall OnMouseWheel(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseDown(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnChar(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnDownArrow(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnRightArrow(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::SpinnerImplementation * pThis, struct D2UIMouseMsgStrc * pMsg);
::SpinnerImplementation * __thiscall ScalarDeletingDestructor(::SpinnerImplementation * pThis, uint32_t nFlags);
} // namespace D2Client::UI::Spinner::SpinnerImplementation
namespace D2Client::UI::Spinner::SpinnerWrapper {
::SpinnerWrapper * __thiscall ScalarDeletingDestructor(::SpinnerWrapper * pThis, uint32_t nFlags);
int __thiscall OnMouseWheel(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseDown(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseUp(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnMouseMove(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
void __thiscall Draw(::SpinnerWrapper * pThis);
int __thiscall OnChar(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnDownArrow(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnUpArrow(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnRightArrow(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall OnLeftArrow(::SpinnerWrapper * pThis, struct D2UIMouseMsgStrc * pMsg);
int __thiscall GetValue(::SpinnerWrapper * pThis);
int __thiscall GetRepeatDelta(::SpinnerWrapper * pThis, int nUnused);
} // namespace D2Client::UI::Spinner::SpinnerWrapper
namespace D2Client::UI::ui {
void __stdcall CONTROLCONFIG_CalculateColumnBounds();
void __stdcall DRAW_ConfigControlsMenu();
} // namespace D2Client::UI::ui
namespace D2Client::Warden {
void __thiscall SendPacket(::WardenClient * pThis, void * pData, uint32_t nLen);
bool __thiscall CheckModule(::WardenClient * pThis, uint8_t * pModuleHash, void * pRc4Key);
void __thiscall LoadModule(::WardenClient * pThis, uint8_t * pModuleHash, void * pData, uint32_t nSize);
// @sourcefile .\WARDEN\WardenClient.cpp
void * __thiscall AllocateMemory(::WardenClient * pThis, uint32_t nSize);
// @sourcefile .\WARDEN\WardenClient.cpp
void __thiscall FreeMemory(::WardenClient * pThis, void * pMem);
// @sourcefile .\WARDEN\WardenClient.cpp
void __thiscall SetRC4Data(::WardenClient * pThis, void * pData, uint32_t nSize);
// @sourcefile .\WARDEN\WardenClient.cpp
bool __thiscall GetRC4Data(::WardenClient * pThis, void * pDest, uint32_t * pnSize);
} // namespace D2Client::Warden

// Globals
extern int gnScaleFactor;
extern RGBQUAD nColor;
extern D2SoundsTxt * pTxtSounds;
namespace D2Client::GAME::Game {
extern char s___AUSGAMEDATA___0070f56c[16];
} // namespace D2Client::GAME::Game
namespace D2Client::NPC {
extern struct D2NpcMenuOptions D2NpcMenuOptions[48];
} // namespace D2Client::NPC
namespace D2Client::UI::Chat {
extern int gnLanguageCode;
} // namespace D2Client::UI::Chat
namespace D2Client::UI::Inv {
extern uint32_t nScreenMode;
} // namespace D2Client::UI::Inv
namespace D2Client::UI::npcmenu {
extern uint16_t nMercNameId;
} // namespace D2Client::UI::npcmenu
namespace D2Client::UNIT::CUnit {
extern D2UnitStrc * pPlayerUnit;
} // namespace D2Client::UNIT::CUnit
namespace D2Client::Waypoint {
extern D2WaypointStrc * pWaypoint;
} // namespace D2Client::Waypoint

// Inline functions: the module compiled these into each caller
