#ifndef D2TOOL_PNG_H
#define D2TOOL_PNG_H

// Pictures for the data tools: an RGB image, a tiny digit font and a PNG writer.

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct D2ToolImgStrc {
    unsigned char* pbRgb; // nW * nH * 3
    int nW;
    int nH;
};

void D2TOOL_ImgInit(D2ToolImgStrc* pImg, int nW, int nH, const unsigned char* pbBackground);
void D2TOOL_ImgFree(D2ToolImgStrc* pImg);
// Out of range pixels are ignored.
void D2TOOL_ImgPixel(D2ToolImgStrc* pImg, int nX, int nY, const unsigned char* pbColor);
// 3 x 5 pixel digits, 4 pixels per character. Returns the x after the number.
int D2TOOL_ImgNumberWidth(int nValue);
int D2TOOL_ImgDrawNumber(D2ToolImgStrc* pImg, int nX, int nY, int nValue, const unsigned char* pbColor);

// Creates the folders of szPath and writes a truecolor PNG. 0 on failure.
int D2TOOL_PngWrite(const char* szPath, const D2ToolImgStrc* pImg);
// Creates every folder of a file path.
void D2TOOL_MakeDirs(const char* szFile);

#endif
