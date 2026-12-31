#include "Source/D2Common/DataTbls/ObjectTbls.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/Waypoints.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"

static D2ShrinesTxt * pTxtShrines = 0; D2_STATIC_GUARD(pTxtShrines, "pTxtShrines");
static int nTxtShrinesSize = 0; D2_STATIC_GUARD(nTxtShrinesSize, "nTxtShrinesSize");
namespace D2Common::DATATBLS::ObjectTbls {
D2ObjectsTxt * sgpTxtObjects = 0; D2_GLOBAL_GUARD(sgpTxtObjects, "D2Common::DATATBLS::ObjectTbls::sgpTxtObjects");
int nTxtObjectsSize = 0; D2_GLOBAL_GUARD(nTxtObjectsSize, "D2Common::DATATBLS::ObjectTbls::nTxtObjectsSize");
} // namespace D2Common::DATATBLS::ObjectTbls
static D2ObjGroupTxt * pTxtObjGroup = 0; D2_STATIC_GUARD(pTxtObjGroup, "pTxtObjGroup");
static int nTxtObjGroupSize = 0; D2_STATIC_GUARD(nTxtObjGroupSize, "nTxtObjGroupSize");
static D2ObjSpawnTxt * sgpTxtObjSpawn = 0; D2_STATIC_GUARD(sgpTxtObjSpawn, "sgpTxtObjSpawn");
static int nTxtObjSpawnSize = 0; D2_STATIC_GUARD(nTxtObjSpawnSize, "nTxtObjSpawnSize");
static D2ObjSpawnPoolTxt * sgpTxtObjSpawnPool = 0; D2_STATIC_GUARD(sgpTxtObjSpawnPool, "sgpTxtObjSpawnPool");
static int nTxtObjSpawnPoolSize = 0; D2_STATIC_GUARD(nTxtObjSpawnPoolSize, "nTxtObjSpawnPoolSize");
static D2ObjClusterTxt * sgpTxtObjCluster = 0; D2_STATIC_GUARD(sgpTxtObjCluster, "sgpTxtObjCluster");
static int nTxtObjClusterSize = 0; D2_STATIC_GUARD(nTxtObjClusterSize, "nTxtObjClusterSize");
static D2ObjClusterPoolTxt * sgpTxtObjClusterPool = 0; D2_STATIC_GUARD(sgpTxtObjClusterPool, "sgpTxtObjClusterPool");
static int nTxtObjClusterPoolSize = 0; D2_STATIC_GUARD(nTxtObjClusterPoolSize, "nTxtObjClusterPoolSize");
static D2ObjKeyTxt * sgpTxtObjKey = 0; D2_STATIC_GUARD(sgpTxtObjKey, "sgpTxtObjKey");
static int nTxtObjKeySize = 0; D2_STATIC_GUARD(nTxtObjKeySize, "nTxtObjKeySize");
static int gaObjKeyClass[OBJKEY_COUNT]; D2_STATIC_GUARD(gaObjKeyClass, "gaObjKeyClass");
#define D2_OBJKEY_NAME(k) #k,
static const char * const gaObjKeyNames[OBJKEY_COUNT] = { D2_OBJKEY_LIST(D2_OBJKEY_NAME) }; D2_STATIC_GUARD(gaObjKeyNames, "gaObjKeyNames");
static D2ObjPresetTxt * sgpTxtObjPreset = 0; D2_STATIC_GUARD(sgpTxtObjPreset, "sgpTxtObjPreset");
static int nTxtObjPresetSize = 0; D2_STATIC_GUARD(nTxtObjPresetSize, "nTxtObjPresetSize");
#define OBJPRESET_ACTS 5
#define OBJPRESET_IDS 1024
static int gaObjPresetResolved[OBJPRESET_ACTS * OBJPRESET_IDS]; D2_STATIC_GUARD(gaObjPresetResolved, "gaObjPresetResolved");

namespace D2Common::DATATBLS::ObjectTbls {

// Builds the field-descriptor table for Objects.txt (158 columns: name, animation frame counts/deltas, per-mode flags, components, parms, draw/AI function indices, etc.) and compiles it into the global sgpTxtObjects bin table via CompileTxt (row stride 0x1c0). Post-compile per row: zeroes the wide-name buffer, resolves the localized display name from the string table into it, and left-shifts the eight FrameCnt fields by 8 (fixed-point scale). Side-effects: writes sgpTxtObjects / nTxtObjectsSize. __fastcall, pMemory = the data-table memory pool. Called once at data-table load.
// 1.14d mac: 0014ab5d
void __fastcall TXT_AllocTxt_objects(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc objects[179] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0, 0},
      {"Token", eD2BinFieldInputType::FIELDTYPE_ASCII, 2, 0xc0, 0},
      {"SpawnMax", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc3, 0}, //@ The most of the object that can be put in a level. (Described from the data, not verified in the game code.)
      {"Selectable0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc4, 0},
      {"Selectable1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc5, 0},
      {"Selectable2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc6, 0},
      {"Selectable3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 199, 0},
      {"Selectable4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 200, 0},
      {"Selectable5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc9, 0},
      {"Selectable6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xca, 0},
      {"Selectable7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcb, 0},
      {"TrapProb", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcc, 0}, //@ The chance in percent that the object is trapped. (Described from the data, not verified in the game code.)
      {"SizeX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd0, 0},
      {"SizeY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd4, 0},
      {"FrameCnt0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd8, 0},
      {"FrameCnt1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xdc, 0},
      {"FrameCnt2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe0, 0},
      {"FrameCnt3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe4, 0},
      {"FrameCnt4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe8, 0},
      {"FrameCnt5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xec, 0},
      {"FrameCnt6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf0, 0},
      {"FrameCnt7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf4, 0},
      {"FrameDelta0", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf8, 0},
      {"FrameDelta1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xfa, 0},
      {"FrameDelta2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xfc, 0},
      {"FrameDelta3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xfe, 0},
      {"FrameDelta4", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x100, 0},
      {"FrameDelta5", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x102, 0},
      {"FrameDelta6", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x104, 0},
      {"FrameDelta7", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x106, 0},
      {"CycleAnim0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x108, 0},
      {"CycleAnim1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x109, 0},
      {"CycleAnim2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10a, 0},
      {"CycleAnim3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10b, 0},
      {"CycleAnim4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10c, 0},
      {"CycleAnim5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10d, 0},
      {"CycleAnim6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10e, 0},
      {"CycleAnim7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10f, 0},
      {"Lit0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x110, 0},
      {"Lit1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x111, 0},
      {"Lit2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x112, 0},
      {"Lit3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x113, 0},
      {"Lit4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x114, 0},
      {"Lit5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x115, 0},
      {"Lit6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x116, 0},
      {"Lit7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x117, 0},
      {"BlocksLight0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x118, 0},
      {"BlocksLight1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x119, 0},
      {"BlocksLight2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11a, 0},
      {"BlocksLight3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11b, 0},
      {"BlocksLight4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11c, 0},
      {"BlocksLight5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11d, 0},
      {"BlocksLight6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11e, 0},
      {"BlocksLight7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11f, 0},
      {"HasCollision0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x120, 0},
      {"HasCollision1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x121, 0},
      {"HasCollision2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x122, 0},
      {"HasCollision3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x123, 0},
      {"HasCollision4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x124, 0},
      {"HasCollision5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x125, 0},
      {"HasCollision6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x126, 0},
      {"HasCollision7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x127, 0},
      {"IsAttackable0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x128, 0},
      {"Start0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x129, 0},
      {"Start1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12a, 0},
      {"Start2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 299, 0},
      {"Start3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 300, 0},
      {"Start4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12d, 0},
      {"Start5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12e, 0},
      {"Start6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12f, 0},
      {"Start7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x130, 0},
      {"OrderFlag0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x131, 0},
      {"OrderFlag1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x132, 0},
      {"OrderFlag2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x133, 0},
      {"OrderFlag3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x134, 0},
      {"OrderFlag4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x135, 0},
      {"OrderFlag5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x136, 0},
      {"OrderFlag6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x137, 0},
      {"OrderFlag7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x138, 0},
      {"EnvEffect", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x139, 0},
      {"IsDoor", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x13a, 0},
      {"BlocksVis", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x13b, 0},
      {"Orientation", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x13c, 0},
      {"Trans", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x13e, 0}, //@ How transparent the object is drawn. (Described from the data, not verified in the game code.)
      {"PreOperate", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x13d, 0},
      {"Mode0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x13f, 0},
      {"Mode1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x140, 0},
      {"Mode2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x141, 0},
      {"Mode3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x142, 0},
      {"Mode4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x143, 0},
      {"Mode5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x144, 0},
      {"Mode6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x145, 0},
      {"Mode7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x146, 0},
      {"Xoffset", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x148, 0},
      {"Yoffset", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14c, 0},
      {"Draw", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x150, 0},
      {"HD", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x151, 0},
      {"TR", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x152, 0},
      {"LG", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x153, 0},
      {"RA", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x154, 0},
      {"LA", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x155, 0},
      {"RH", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x156, 0},
      {"LH", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x157, 0},
      {"SH", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x158, 0},
      {"S1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x159, 0},
      {"S2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x15a, 0},
      {"S3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x15b, 0},
      {"S4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x15c, 0},
      {"S5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x15d, 0},
      {"S6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x15e, 0},
      {"S7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x15f, 0},
      {"S8", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x160, 0},
      {"TotalPieces", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x161, 0},
      {"XSpace", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x162, 0},
      {"YSpace", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x163, 0},
      {"Red", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x164, 0},
      {"Green", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x165, 0},
      {"Blue", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x166, 0},
      {"SubClass", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x167, 0},
      {"NameOffset", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x168, 0},
      {"MonsterOK", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x16d, 0},
      {"OperateRange", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x16e, 0}, //@ How far from the object a unit can use it, in subtiles. (Described from the data, not verified in the game code.)
      {"ShrineFunction", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x16f, 0},
      {"Act", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x170, 0}, //@ Read by the game. In the original data the values go up to 16 and its exact meaning is not documented.
      {"Restore", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x173, 0},
      {"RestoreVirgins", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x174, 0},
      {"Parm0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x178, 0},
      {"Parm1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x17c, 0},
      {"Parm2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x180, 0},
      {"Parm3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x184, 0},
      {"Parm4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x188, 0},
      {"Parm5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18c, 0}, //@ The fifth parameter of the object. What it does depends on the class of the object (its Operate function).
      {"Parm6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 400, 0}, //@ The sixth parameter of the object.
      {"Parm7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x194, 0}, //@ The seventh parameter of the object.
      {"Lockable", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x171, 0},
      {"Gore", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x172, 0},
      {"Sync", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x175, 0},
      {"Beta", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b0, 0}, //@ 1 = the object is only used in the beta of the game. (Described from the data, not verified in the game code.)
      {"nTgtFX", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x198, 0}, //@ The X offset in subtiles of the spot in front of the object that a unit moves to to use it. (Described from the data, not verified in the game code.)
      {"nTgtFY", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x199, 0}, //@ The Y offset in subtiles of the spot in front of the object that a unit moves to to use it. (Described from the data, not verified in the game code.)
      {"nTgtBX", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19a, 0}, //@ The X offset in subtiles of the spot behind the object that a unit moves to to use it. (Described from the data, not verified in the game code.)
      {"nTgtBY", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19b, 0}, //@ The Y offset in subtiles of the spot behind the object that a unit moves to to use it. (Described from the data, not verified in the game code.)
      {"Damage", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19c, 0},
      {"CollisionSubst", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19d, 0},
      {"Left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1a0, 0},
      {"Top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1a4, 0},
      {"Width", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1a8, 0},
      {"Height", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1ac, 0},
      {"OperateFn", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b3, 0},
      {"PopulateFn", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b2, 0},
      {"ClientFn", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b4, 0},
      {"InitFn", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b1, 0},
      {"Overlay", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b5, 0},
      {"BlockMissile", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b6, 0},
      {"DrawUnder", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b7, 0},
      {"OpenWarp", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1b8, 0},
      {"AutoMap", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1bc, 0},
      {"TreasureClass", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1c0, &MonsterTbls::sgtDataTable.pTxtMonsterTblsLink}, //@ The treasure class the object drops from in Normal difficulty when it is opened or destroyed, instead of the chest treasure class of the act. Empty = the chest treasure class. (redivivus addition) | ref treasureclassex.Treasure Class
      {"TreasureClass(N)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1c2, &MonsterTbls::sgtDataTable.pTxtMonsterTblsLink}, //@ The same as TreasureClass in Nightmare difficulty. Empty = the one of Normal. | ref treasureclassex.Treasure Class
      {"TreasureClass(H)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1c4, &MonsterTbls::sgtDataTable.pTxtMonsterTblsLink}, //@ The same as TreasureClass in Hell difficulty. Empty = the one of Normal. | ref treasureclassex.Treasure Class
      {"SoundMode0", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1c6, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ The sound the object plays on the client when it goes into mode 0 (the mode columns of this file: 0 NU, 1 OP, 2 ON, 3 S1, ...). | ref sounds.Sound
      {"SoundMode1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1c8, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 1
      {"SoundMode2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1ca, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 2
      {"SoundMode3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1cc, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 3
      {"SoundMode4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1ce, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 4
      {"SoundMode5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1d0, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 5
      {"SoundMode6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1d2, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 6
      {"SoundMode7", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1d4, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 7
      {"SoundSpecial0", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1d6, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ The special sound of the object in mode 0: the sound the client asks for when the object is in that mode (used for the quest voice lines of the objects that have them). | ref sounds.Sound
      {"SoundSpecial1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1d8, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 1
      {"SoundSpecial2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1da, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 2
      {"SoundSpecial3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1dc, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 3
      {"SoundSpecial4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1de, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 4
      {"SoundSpecial5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1e0, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 5
      {"SoundSpecial6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1e2, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 6
      {"SoundSpecial7", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1e4, &MonsterTbls::sgtDataTable.pTxtSoundsLink}, //@ ditto, mode 7
      {"Waypoint", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1e8, D2Common::Waypoints::GetWaypointsLink()}, //@ The row of Waypoints.txt that the object is, for an object with the waypoint operate function. Empty = the object is the first waypoint of the level it stands in. | ref waypoints.Id
      {"SoundUpOnly", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1e6, 0}, //@ 1 if the SoundMode sound is only played when the mode goes up (from a lower mode number to the same or a higher one), so the object does not play it going back.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtObjects = (D2ObjectsTxt*)DataTbls::CompileTxt(pMemory, "objects", objects, &nTxtObjectsSize, 0x1ec);
    int nObjIdx = 0;
    if (nTxtObjectsSize <= 0) {
      return;
    }

    do {
      D2ObjectsTxt* pObjRow;
      pObjRow = &sgpTxtObjects[nObjIdx];
      memset(pObjRow->NameWideString, 0, sizeof(pObjRow->NameWideString));
      D2Lang::Unicode::UNISYS::WSTRING_PutWideCharIntoBuffer(pObjRow->NameWideString, D2Lang::StrTable::strtable::STRTABLE_GetStringByKey((uint8_t*)pObjRow->Name), 0x40);
      pObjRow->FrameCnt[0] <<= 8;
      pObjRow->FrameCnt[1] <<= 8;
      pObjRow->FrameCnt[2] <<= 8;
      pObjRow->FrameCnt[3] <<= 8;
      pObjRow->FrameCnt[4] <<= 8;
      pObjRow->FrameCnt[5] <<= 8;
      pObjRow->FrameCnt[6] <<= 8;
      pObjRow->FrameCnt[7] <<= 8;
      nObjIdx++;
    } while (nObjIdx < nTxtObjectsSize);
}

// 1.14d mac: 0014ac81
D2ObjectsTxt * __stdcall TXT_Objects_GetLine(int32_t nClassId) {
    if (!(nClassId < nTxtObjectsSize)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xdd);
      exit(-1);
    }
    if (!(nClassId >= 0)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xde);
      exit(-1);
    }

    return sgpTxtObjects + nClassId;
}

int32_t __fastcall OBJECTTBLS_GetObjectCount() {
    return nTxtObjectsSize;
}

// Compiles objspawn.txt (redivivus addition): the random object spawns. Row 0 must be the kind "none".
void __fastcall TXT_AllocTxt_objspawn(D2PoolManagerStrc * pMemory) {
    //@file objspawn | ObjSpawn.txt | This file lists the random object spawns: what a DS1 object that is not a fixed object turns into when its room is populated. Objects.txt rows are never listed here. Row 0 is nothing.
    //@enum ObjSpawnKind | The kinds of spawn.
    //@value 0 = Nothing is spawned
    //@value 1 = A random shrine: the object Class, with the Shrines.txt row rolled from ShrineMin to ShrineMax
    //@value 2 = A random sparkly chest (the class comes from the pool rows)
    //@value 3 = A random chest (the class comes from the pool rows)
    //@value 4 = The Arcane Sanctuary tomb portal
    D2BinFieldInputStrc objspawn[8] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x00, 0}, //@ A name for the row, only used to find it again.
      {"Kind", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0}, //@ What is spawned. | enum ObjSpawnKind
      {"Class", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0}, //@ Shrines: the object that is created (the shrine object). -1 for the other kinds. | ref objects.Id
      {"ShrineMin", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0}, //@ Shrines: the first row of Shrines.txt that may be rolled.
      {"ShrineMax", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0}, //@ Shrines: the last row of Shrines.txt that may be rolled (equal to ShrineMin: always that row).
      {"Pool", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0}, //@ Chests: the row of this file whose ObjSpawnPool.txt rows are used when this row has none that fit the level. -1 = none.
      {"SkipOneIn", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0}, //@ 0 = always spawned. A power of two N = the level seed skips the spawn one time in N.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtObjSpawn = (D2ObjSpawnTxt*)DataTbls::CompileTxt(pMemory, "objspawn", objspawn, &nTxtObjSpawnSize, sizeof(D2ObjSpawnTxt));
}

// Compiles objpreset.txt (redivivus addition): what the DS1 object ids stand for, per act. A DS1 refers to the Nth row of its act, rows counted in file order.
// An id past the last row of the act is nothing.
void __fastcall TXT_AllocTxt_objpreset(D2PoolManagerStrc * pMemory) {
    //@file objpreset | ObjPreset.txt | This file says what a DS1 object is: a row of Objects.txt or a row of ObjSpawn.txt. The object id in the DS1 file is the number of the row among the rows of the act of the DS1, counted from 0 in file order, so rows of an act must not be moved or inserted before ones that are in use. At most 1024 rows per act are used.
    D2BinFieldInputStrc objpreset[5] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x00, 0}, //@ A name for the row, only used to find it again.
      {"Act", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0}, //@ The act, 0 to 4.
      {"Class", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0}, //@ The object it stands for. -1 if it is a spawn. | ref objects.Id
      {"Spawner", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0}, //@ The spawn it stands for, a row of ObjSpawn.txt. -1 if it is an object.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtObjPreset = (D2ObjPresetTxt*)DataTbls::CompileTxt(pMemory, "objpreset", objpreset, &nTxtObjPresetSize, sizeof(D2ObjPresetTxt));
    for (int32_t i = 0; i < OBJPRESET_ACTS * OBJPRESET_IDS; i++) {
      gaObjPresetResolved[i] = D2_OBJECT_SPAWNER_CLASS(0);
    }

    int32_t aActRows[OBJPRESET_ACTS] = { 0, 0, 0, 0, 0 };
    for (int32_t i = 0; i < nTxtObjPresetSize; i++) {
      D2ObjPresetTxt* pRow = &sgpTxtObjPreset[i];
      if (pRow->nAct < 0 || pRow->nAct >= OBJPRESET_ACTS) {
        continue;
      }

      const int32_t nIndex = aActRows[pRow->nAct]++;
      if (nIndex >= OBJPRESET_IDS) {
        continue;
      }

      if (pRow->nSpawner >= 0) {
        gaObjPresetResolved[pRow->nAct * OBJPRESET_IDS + nIndex] = D2_OBJECT_SPAWNER_CLASS(pRow->nSpawner);
      } else if (pRow->nClass >= 0) {
        gaObjPresetResolved[pRow->nAct * OBJPRESET_IDS + nIndex] = pRow->nClass;
      }
    }
}

// Compiles objspawnpool.txt (redivivus addition): the classes the chest spawns pick from.
void __fastcall TXT_AllocTxt_objspawnpool(D2PoolManagerStrc * pMemory) {
    //@file objspawnpool | ObjSpawnPool.txt | This file lists the objects a random chest spawn may create. For a level, the rows for that level are used; if there are none, the rows for its act; if there are none, the rows with Act and Level both -1; if there are none, the rows of the Pool row of ObjSpawn.txt. One of the rows that are used is picked at random, all with the same chance.
    D2BinFieldInputStrc objspawnpool[6] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x00, 0}, //@ A name for the row, only used to find it again.
      {"Spawner", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0}, //@ The spawn the row belongs to, a row of ObjSpawn.txt.
      {"Act", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0}, //@ The act the row is for, 0 to 4. -1 = every act.
      {"Level", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0}, //@ The level the row is for. -1 = every level. | ref levels.Id
      {"Class", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0}, //@ The object that may be created. | ref objects.Id
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtObjSpawnPool = (D2ObjSpawnPoolTxt*)DataTbls::CompileTxt(pMemory, "objspawnpool", objspawnpool, &nTxtObjSpawnPoolSize, sizeof(D2ObjSpawnPoolTxt));
}

// Whether a pool row fits (nAct, nLevel) at the given tier: 2 = a row for the level, 1 = a row for the act, 0 = a row for every act.
static BOOL OBJSPAWN_RowFits(const D2ObjSpawnPoolTxt * pRow, int32_t nSpawner, int32_t nAct, int32_t nLevel, int32_t nTier) {
    if (pRow->nSpawner != nSpawner) {
      return FALSE;
    }

    if (nTier == 2) {
      return pRow->nLevel >= 0 && pRow->nLevel == nLevel;
    }

    if (nTier == 1) {
      return pRow->nLevel < 0 && pRow->nAct >= 0 && pRow->nAct == nAct;
    }

    return pRow->nLevel < 0 && pRow->nAct < 0;
}

int32_t __fastcall OBJSPAWN_PickClass(int32_t nSpawner, int32_t nAct, int32_t nLevel, uint32_t dwRoll) {
    for (int32_t nDepth = 0; nDepth < 4; nDepth++) {
      D2ObjSpawnTxt* pSpawn = TXT_ObjSpawn_GetLine(nSpawner);
      if (!pSpawn) {
        return -1;
      }

      for (int32_t nTier = 2; nTier >= 0; nTier--) {
        int32_t nCount = 0;
        for (int32_t i = 0; i < nTxtObjSpawnPoolSize; i++) {
          if (OBJSPAWN_RowFits(&sgpTxtObjSpawnPool[i], nSpawner, nAct, nLevel, nTier)) {
            nCount++;
          }
        }

        if (nCount > 0) {
          int32_t nPick = (int32_t)(dwRoll % (uint32_t)nCount);
          for (int32_t i = 0; i < nTxtObjSpawnPoolSize; i++) {
            if (OBJSPAWN_RowFits(&sgpTxtObjSpawnPool[i], nSpawner, nAct, nLevel, nTier)) {
              if (nPick == 0) {
                return sgpTxtObjSpawnPool[i].nClass;
              }
              nPick--;
            }
          }
        }
      }

      nSpawner = pSpawn->nPool;
    }

    return -1;
}

// Compiles objkey.txt (redivivus addition): the Objects.txt row of each key the game code names. Every key of eD2ObjectKey must have a row.
void __fastcall TXT_AllocTxt_objkey(D2PoolManagerStrc * pMemory) {
    //@file objkey | ObjKey.txt | This file says which Objects.txt row the game code means when it names an object: the town portal, the bank (stash), the Horadric staff orifice and so on. The keys are fixed by the code and every one of them must be listed. Move a row of Objects.txt and change its Class here.
    D2BinFieldInputStrc objkey[4] = {
      {"Key", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x00, 0}, //@ The name of the key. Fixed by the game code.
      {"Class", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0}, //@ The object it stands for. | ref objects.Id
      {"Description", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x24, 0}, //@ A description, only for people.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtObjKey = (D2ObjKeyTxt*)DataTbls::CompileTxt(pMemory, "objkey", objkey, &nTxtObjKeySize, sizeof(D2ObjKeyTxt));
    for (int32_t i = 0; i < OBJKEY_COUNT; i++) {
      gaObjKeyClass[i] = -1;
      for (int32_t j = 0; j < nTxtObjKeySize; j++) {
        if (!strcmp(sgpTxtObjKey[j].szKey, gaObjKeyNames[i])) {
          if (sgpTxtObjKey[j].nClass >= 0 && sgpTxtObjKey[j].nClass < nTxtObjectsSize) {
            gaObjKeyClass[i] = sgpTxtObjKey[j].nClass;
          }
          break;
        }
      }

      if (gaObjKeyClass[i] < 0) {
        static char szObjKeyError[96];
        snprintf(szObjKeyError, sizeof(szObjKeyError), "ObjKey.txt: no valid row for the key %s", gaObjKeyNames[i]);
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt(szObjKeyError, Fog::Src::ErrorManager::GetInstructionPointer(), 0x2a0);
        exit(-1);
      }
    }
}

int32_t __fastcall OBJKEY_Class(int32_t nKey) {
    if (nKey < 0 || nKey >= OBJKEY_COUNT) {
      return -1;
    }

    return gaObjKeyClass[nKey];
}

// Compiles objcluster.txt and objclusterpool.txt (redivivus additions): how objects are scattered by the room populate functions, and the weighted pools they pick from.
void __fastcall TXT_AllocTxt_objcluster(D2PoolManagerStrc * pMemory) {
    //@file objcluster | ObjCluster.txt | This file says how the room populate functions (the PopulateFn column of Objects.txt) scatter an object: which pool of ObjClusterPool.txt its clusters are made of, and how far apart and how often they are placed. A row is found by the object the function runs for; an object without a row is not scattered by the functions that need one.
    D2BinFieldInputStrc objcluster[10] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x00, 0}, //@ A name for the row, only used to find it again.
      {"Class", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0}, //@ The object the populate function runs for. | ref objects.Id
      {"Pool", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0}, //@ The pool of ObjClusterPool.txt the objects come from. -1 = the object itself.
      {"FollowPool", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0}, //@ The pool for the objects that follow the first of a cluster. -1 = the same as Pool.
      {"GridPool", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0}, //@ The pool used when the object is placed on a grid. -1 = none.
      {"MaxRetries", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0}, //@ How many times a room is tried for a cluster.
      {"SpreadBase", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0}, //@ The least distance between the objects of a cluster, in steps of 2 subtiles.
      {"SpreadRange", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0}, //@ A random distance added to SpreadBase, 0 up to this less 1.
      {"SimpleCollision", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0}, //@ 1 = only the object's own cell has to be free.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtObjCluster = (D2ObjClusterTxt*)DataTbls::CompileTxt(pMemory, "objcluster", objcluster, &nTxtObjClusterSize, sizeof(D2ObjClusterTxt));

    //@file objclusterpool | ObjClusterPool.txt | This file lists the objects of the pools that ObjCluster.txt refers to. The object of a pool is picked by weight: one roll, taken modulo the sum of the weights, goes through the rows of the pool in file order.
    D2BinFieldInputStrc objclusterpool[5] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x00, 0}, //@ A name for the row, only used to find it again.
      {"Pool", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0}, //@ The number of the pool.
      {"Class", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0}, //@ The object that may be created. | ref objects.Id
      {"Weight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0}, //@ How often it is picked compared to the others of the pool. 0 = never.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtObjClusterPool = (D2ObjClusterPoolTxt*)DataTbls::CompileTxt(pMemory, "objclusterpool", objclusterpool, &nTxtObjClusterPoolSize, sizeof(D2ObjClusterPoolTxt));
}

D2ObjClusterTxt * __fastcall OBJCLUSTER_FindByClass(int32_t nClass) {
    for (int32_t i = 0; i < nTxtObjClusterSize; i++) {
      if (sgpTxtObjCluster[i].nClass == nClass) {
        return &sgpTxtObjCluster[i];
      }
    }

    return nullptr;
}

int32_t __fastcall OBJPOOL_Total(int32_t nPool) {
    int32_t nTotal = 0;
    for (int32_t i = 0; i < nTxtObjClusterPoolSize; i++) {
      if (sgpTxtObjClusterPool[i].nPool == nPool && sgpTxtObjClusterPool[i].nWeight > 0) {
        nTotal += sgpTxtObjClusterPool[i].nWeight;
      }
    }

    return nTotal;
}

int32_t __fastcall OBJPOOL_Pick(int32_t nPool, int32_t nPlace) {
    for (int32_t i = 0; i < nTxtObjClusterPoolSize; i++) {
      if (sgpTxtObjClusterPool[i].nPool == nPool && sgpTxtObjClusterPool[i].nWeight > 0) {
        if (nPlace < sgpTxtObjClusterPool[i].nWeight) {
          return sgpTxtObjClusterPool[i].nClass;
        }
        nPlace -= sgpTxtObjClusterPool[i].nWeight;
      }
    }

    return -1;
}

void __stdcall TXT_FreeTxt_ObjPreset() {
    DataTbls::UnloadBin(sgpTxtObjCluster);
    sgpTxtObjCluster = 0;
    nTxtObjClusterSize = 0;
    DataTbls::UnloadBin(sgpTxtObjClusterPool);
    sgpTxtObjClusterPool = 0;
    nTxtObjClusterPoolSize = 0;
    DataTbls::UnloadBin(sgpTxtObjKey);
    sgpTxtObjKey = 0;
    nTxtObjKeySize = 0;
    DataTbls::UnloadBin(sgpTxtObjSpawnPool);
    sgpTxtObjSpawnPool = 0;
    nTxtObjSpawnPoolSize = 0;
    DataTbls::UnloadBin(sgpTxtObjSpawn);
    sgpTxtObjSpawn = 0;
    nTxtObjSpawnSize = 0;
    DataTbls::UnloadBin(sgpTxtObjPreset);
    sgpTxtObjPreset = 0;
    nTxtObjPresetSize = 0;
}

int32_t __fastcall OBJPRESET_Resolve(int32_t nAct, int32_t nIndex) {
    if (nAct < 0 || nAct >= OBJPRESET_ACTS || nIndex < 0 || nIndex >= OBJPRESET_IDS) {
      return D2_OBJECT_SPAWNER_CLASS(0);
    }

    return gaObjPresetResolved[nAct * OBJPRESET_IDS + nIndex];
}

D2ObjSpawnTxt * __fastcall TXT_ObjSpawn_GetLine(int32_t nIndex) {
    if (nIndex < 0 || nIndex >= nTxtObjSpawnSize) {
      return nullptr;
    }

    return &sgpTxtObjSpawn[nIndex];
}

// 1.14d mac: 0014acef
void __stdcall TXT_FreeTxt_Objects() {
    DataTbls::UnloadBin(sgpTxtObjects);
    sgpTxtObjects = 0;
    nTxtObjectsSize = 0;
}

// 1.14d mac: 0014ad22
void __stdcall OBJECTTBLS_FreeObjGroupTxt() {
    DataTbls::UnloadBin(pTxtObjGroup);
    pTxtObjGroup = 0;
    nTxtObjGroupSize = 0;
}

// Builds the static D2BinFieldInputStrc field-descriptor table for objgroup.txt (8 object slots: ID0-7 INT, DENSITY0-7 CHAR, PROB0-7 CHAR, plus SHRINES and WELLS CHAR), each entry naming the column, its field type and byte offset within the record. Passes the table to DataTbls::CompileTxt(pMemory, "objgroup", ..., recordSize=0x34) to parse/compile objgroup.txt into the global pTxtObjGroup array (count in nTxtObjGroupSize). Called once during data-table load; pMemory is the pool allocator.
// 1.14d mac: 0014ad55
void __fastcall TXT_AllocTxt_objgroup(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc objgroup[27] = {
      {"ID0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"DENSITY0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x20, 0},
      {"PROB0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x28, 0},
      {"ID1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"DENSITY1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x21, 0},
      {"PROB1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x29, 0},
      {"ID2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"DENSITY2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x22, 0},
      {"PROB2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2a, 0},
      {"ID3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"DENSITY3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23, 0},
      {"PROB3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2b, 0},
      {"ID4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"DENSITY4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x24, 0},
      {"PROB4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2c, 0},
      {"ID5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"DENSITY5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25, 0},
      {"PROB5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2d, 0},
      {"ID6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"DENSITY6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x26, 0},
      {"PROB6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2e, 0},
      {"ID7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"DENSITY7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x27, 0},
      {"PROB7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2f, 0},
      {"SHRINES", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x30, 0}, //@ 1 = the group is made of shrines. (Described from the data, not verified in the game code.)
      {"WELLS", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x31, 0}, //@ 1 = the group is made of wells. (Described from the data, not verified in the game code.)
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    pTxtObjGroup = (D2ObjGroupTxt*)DataTbls::CompileTxt(pMemory, "objgroup", objgroup, &nTxtObjGroupSize, 0x34);
}

// Returns the D2ObjGroupTxt record at the given index, or NULL if the index is out of range (>= nTxtObjGroupSize).
// 1.14d mac: 0014adda
D2ObjGroupTxt * __stdcall DATATBLS_GetObjGroupTxtRecord(int32_t nIndex) {
    if (nTxtObjGroupSize > nIndex) {
      return pTxtObjGroup + nIndex;
    }

    return nullptr;
}

// Initialises and compiles the shrines.txt binary table into sgtDataTable. Declares an 11-entry D2BinFieldInputStrc descriptor array mapping shrines columns (Code, Arg0, Arg1, Duration in frames, reset time in minutes, rarity, view name, niftyphrase, effectclass, LevelMin) to their offsets within D2ShrinesTxt (row size 0xB8), then calls CompileTxt to parse and store the result in pTxtShrines/nTxtShrinesSize.
// 1.14d mac: 0014adfd
void __fastcall TXT_AllocTxt_shrines(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc shrines[11] = {
      {"Code", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0, 0},
      {"Arg0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"Arg1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"Duration in frames", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"reset time in minutes", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10, 0},
      {"rarity", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11, 0}, //@ How often the shrine is picked compared to the other shrines (1 to 3).
      {"view name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x12, 0}, //@ The text key of the name that is shown for the shrine.
      {"niftyphrase", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x7f, 0x32, 0}, //@ A phrase that the shrine shows. Not used by the game (blah in the original data).
      {"effectclass", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb2, 0},
      {"LevelMin", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb4, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    pTxtShrines = (D2ShrinesTxt*)DataTbls::CompileTxt(pMemory, "shrines", shrines, &nTxtShrinesSize, 0xb8);
}

// 1.14d mac: 0014ae82
D2ShrinesTxt * __stdcall TXT_Shrines_GetLine(int32_t nShrineId) {
    if (!(nShrineId < nTxtShrinesSize)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x15f);
      exit(-1);
    }
    if (!(nShrineId >= 0)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x160);
      exit(-1);
    }

    return pTxtShrines + nShrineId;
}

// 1.14d mac: 0014aef0
int32_t __stdcall GetShrinesSize() {
    return nTxtShrinesSize;
}

// 1.14d mac: 0014af01
void __stdcall TXT_Shrines_Free() {
    DataTbls::UnloadBin(pTxtShrines);
    pTxtShrines = 0;
    nTxtShrinesSize = 0;
}

} // namespace D2Common::DATATBLS::ObjectTbls