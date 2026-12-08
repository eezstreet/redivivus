#include "Source/D2Common/DataTbls/BeltsTbls.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"

namespace D2Common::DATATBLS::BeltsTbls {
D2BeltsTxt * pTxtBelts = 0; D2_GLOBAL_GUARD(pTxtBelts, "D2Common::DATATBLS::BeltsTbls::pTxtBelts");
} // namespace D2Common::DATATBLS::BeltsTbls

namespace D2Common::DATATBLS::BeltsTbls {

// Builds the D2BinFieldInputStrc schema for belts.txt and compiles it via DataTbls::CompileTxt into the pTxtBelts table. Schema: numboxes plus 16 belt box screen rectangles (boxN left/right/top/bottom) defining the in-belt potion slot layout per belt type. Record stride 0x108. Asserts the produced record count divided by 2 equals 7 (NUM_BELT_STATS across the resolution variants), else fatal Fog error. Called once during data-table init; allocates from the passed D2PoolManagerStrc.
// 1.14d mac: 0013b276
void __fastcall LoadBeltsTxt(D2PoolManagerStrc * pMemory) {
    int nTxtBeltsSize;
    D2BinFieldInputStrc belts[66] = {
      {"numboxes", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 4, 0},
      {"box1left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"box1right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"box1top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"box1bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"box2left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"box2right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"box2top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"box2bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"box3left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"box3right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"box3top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"box3bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"box4left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"box4right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"box4top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"box4bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"box5left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"box5right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"box5top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"box5bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"box6left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"box6right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"box6top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"box6bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"box7left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"box7right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"box7top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"box7bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0},
      {"box8left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0},
      {"box8right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x7c, 0},
      {"box8top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x80, 0},
      {"box8bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x84, 0},
      {"box9left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x88, 0},
      {"box9right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x8c, 0},
      {"box9top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x90, 0},
      {"box9bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x94, 0},
      {"box10left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x98, 0},
      {"box10right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x9c, 0},
      {"box10top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa0, 0},
      {"box10bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa4, 0},
      {"box11left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa8, 0},
      {"box11right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xac, 0},
      {"box11top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb0, 0},
      {"box11bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb4, 0},
      {"box12left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb8, 0},
      {"box12right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xbc, 0},
      {"box12top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc0, 0},
      {"box12bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc4, 0},
      {"box13left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 200, 0},
      {"box13right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xcc, 0},
      {"box13top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd0, 0},
      {"box13bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd4, 0},
      {"box14left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd8, 0},
      {"box14right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xdc, 0},
      {"box14top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe0, 0},
      {"box14bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe4, 0},
      {"box15left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe8, 0},
      {"box15right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xec, 0},
      {"box15top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf0, 0},
      {"box15bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf4, 0},
      {"box16left", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf8, 0},
      {"box16right", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xfc, 0},
      {"box16top", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x100, 0},
      {"box16bottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x104, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    pTxtBelts = (D2BeltsTxt*)DataTbls::CompileTxt(pMemory, "belts", belts, &nTxtBeltsSize, 0x108);
    /* "nSize / NUM_GAME_RESOLUTIONS == NUM_BELT_STATS" */ if (nTxtBeltsSize / 2 == 7) {
      return;
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x6a);
    exit(-1);
}

// 1.14d mac: 0013b328
void __stdcall FreeBeltsTxt() {
    DataTbls::UnloadBin(pTxtBelts);
}

// nIndex in EAX: returns &pTxtBelts[nIndex]; halts (BeltTbls.cpp line 121, sgptBeltInitStats) when the table is not loaded and (line 122) when the result is NULL.
// No call site in 1.14d: GetInvRectFromBeltsTxt expands it (its halts carry this helper's lines 0x79/0x7a), and this out-of-line copy stays. Lines from docs/data/win-assert-oracle.tsv.
static inline D2BeltsTxt * __stdcall TXT_Belts_GetLine(int nIndex) {
    if (!pTxtBelts) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x79);
      exit(-1);
    }

    D2BeltsTxt* pRecord = &pTxtBelts[nIndex];
    if (!pRecord) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x7a);
      exit(-1);
    }

    return pRecord;
}

// 1.14d mac: 0013b347
void __stdcall GetBeltsLine(int32_t nIndex, int32_t bHigherRes, D2BeltsTxt * pRecord) {
    int32_t iLoop;
    uint8_t byPadByte0;
    uint8_t byPadByte1;
    uint8_t byPadByte2;
    if (!(pTxtBelts + nIndex)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", (void*)Fog::Src::ErrorManager::GetInstructionPointer(), 0x83);
      exit(-1);
    }

    D2BeltsTxt* pSrcEntry = pTxtBelts + bHigherRes * 7 + nIndex;
    *pRecord = *pSrcEntry;
}

// 1.14d mac: 0013b3bb
void __stdcall GetInvRectFromBeltsTxt(int32_t nIndex, int32_t bHigherRes, int32_t * pInvRect, int32_t nBoxId) {
    D2BeltsEntryStrc* pBeltEntry = &TXT_Belts_GetLine(bHigherRes * 7 + nIndex)->beltBoxes[nBoxId];
    if (!pBeltEntry) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", (void*)Fog::Src::ErrorManager::GetInstructionPointer(), 0x8f);
      exit(-1);
    }

    *pInvRect = pBeltEntry->nLeft;
    pInvRect[1] = pBeltEntry->nRight;
    pInvRect[2] = pBeltEntry->nTop;
    pInvRect[3] = pBeltEntry->nBottom;
}

static void * keep_00660c70 = (0 ? (TXT_Belts_GetLine(*(int *)0), (void *)0) : (void *)0);

} // namespace D2Common::DATATBLS::BeltsTbls