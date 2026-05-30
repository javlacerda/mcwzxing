#ifndef _MCW_ZXING_H
#define _MCW_ZXING_H

#include <extcomp.he>

#define LIB_RES_NAME 1000

enum TipoOutput
{
   toPNG, 
   toSVG
};

const qlong cEncodeAztec2PNGFunction = 1;
const qlong cEncodeAztec2SVGFunction = 2;
const qlong cEncodeAztec2PNGFileFunction = 3;
const qlong cEncodeAztec2SVGFileFunction = 4;
const qlong cGetErrorMessageFunction = 20;

qbool MCWEncodeAztec(EXTCompInfo* pEci, TipoOutput tipoOutput);
qbool MCWEncodeAztecFile(EXTCompInfo* pEci, TipoOutput tipoOutput);
qbool MCWMethodCall(EXTCompInfo* pEci);
void MCWGetErrorMessage(EXTCompInfo* pEci);
bool validarLerParametros(EXTCompInfo* pEci, std::string& texto, int& largura, int& altura, int& margem, int& nivelCorrecaoErro);
#endif