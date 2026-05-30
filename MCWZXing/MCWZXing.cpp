/*
** MCWZXing - Create Aztec 2D Barcodes using zxing library
** DLL Entry point
*/

#include <fstream>

#include <ZXing/BarcodeFormat.h>
#include <ZXing/BitMatrix.h>
#include <ZXing/MultiFormatWriter.h>
#include <ZXing/CharacterSet.h>
#include <ZXing/BitMatrixIO.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "MCWZXing.h"
#include "CGlobal.h"
#include "Utils.h"

const qshort VERSION_MAJOR = 1;
const qshort VERSION_MINOR = 2;

/*
** Global variables used in the communication with Omnis
*/
ECOparam paramsEncodeAztecPNG[] =
{
    {7000, fftCharacter, 0, 0},
    {7001, fftBinary,    0, 0},
    {7002, fftInteger,   0, 0},
    {7003, fftInteger,   0, 0},
    {7004, fftInteger,   0, 0},
    {7005, fftInteger,   0, 0}
};

ECOparam paramsEncodeAztecSVG[] =
{
    {7000, fftCharacter, 0, 0},
    {7006, fftBinary,    0, 0},
    {7002, fftInteger,   0, 0},
    {7003, fftInteger,   0, 0},
    {7004, fftInteger,   0, 0},
    {7005, fftInteger,   0, 0}
};

ECOparam paramsEncodeAztecPNGSVGFile[] =
{
    {7000, fftCharacter, 0, 0},
    {7007, fftCharacter, 0, 0},
    {7002, fftInteger,   0, 0},
    {7003, fftInteger,   0, 0},
    {7004, fftInteger,   0, 0},
    {7005, fftInteger,   0, 0}
};

ECOmethodEvent encodeFuncs[] =
{
    {cEncodeAztec2PNGFunction,     6000, fftBoolean,   sizeof(paramsEncodeAztecPNG) / sizeof(ECOparam),        paramsEncodeAztecPNG,        0, 0},
    {cEncodeAztec2SVGFunction,     6001, fftBoolean,   sizeof(paramsEncodeAztecSVG) / sizeof(ECOparam),        paramsEncodeAztecSVG,        0, 0},
    {cEncodeAztec2PNGFileFunction, 6002, fftBoolean,   sizeof(paramsEncodeAztecPNGSVGFile) / sizeof(ECOparam), paramsEncodeAztecPNGSVGFile, 0, 0},
    {cEncodeAztec2SVGFileFunction, 6003, fftBoolean,   sizeof(paramsEncodeAztecPNGSVGFile) / sizeof(ECOparam), paramsEncodeAztecPNGSVGFile, 0, 0},
    {cGetErrorMessageFunction,     6020, fftCharacter, 0,                                                      0,                           0, 0}
};

#define cFunctionsCount (sizeof(encodeFuncs) / sizeof(encodeFuncs[0]))

/*
** DLL entry point function
*/
extern "C" LRESULT OMNISWNDPROC MCWZXingWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, EXTCompInfo * pEci)
{
   ECOsetupCallbacks(hwnd, pEci);

   switch (msg) {
   case ECM_CONNECT:
      return EXT_FLAG_LOADED | EXT_FLAG_ALWAYS_USABLE | EXT_FLAG_REMAINLOADED | EXT_FLAG_NVOBJECTS;

   case ECM_GETSTATICOBJECT:
      return ECOreturnMethods(gInstLib, pEci, &encodeFuncs[0], cFunctionsCount);

   case ECM_METHODCALL:
      return MCWMethodCall(pEci);

   case ECM_GETCOMPLIBINFO:
      return ECOreturnCompInfo(gInstLib, pEci, LIB_RES_NAME, 0);

   case ECM_ISUNICODE:
      return qtrue;

   case ECM_GETVERSION:
      return ECOreturnVersion(VERSION_MAJOR, VERSION_MINOR);
   }

   return WNDdefWindowProc(hwnd, msg, wParam, lParam, pEci);
}

/*
**
*/
qbool MCWMethodCall(EXTCompInfo* pEci)
{
   qlong funcId = ECOgetId(pEci);

   if (funcId == cGetErrorMessageFunction) {
      MCWGetErrorMessage(pEci);
      return qtrue;
   }

   qbool rtnCode;
   CGlobal::GetInstancia()->initMensagem();

   switch (funcId) {
      case cEncodeAztec2PNGFunction:
         rtnCode = MCWEncodeAztec(pEci, toPNG);
         break;
      case cEncodeAztec2SVGFunction:
         rtnCode = MCWEncodeAztec(pEci, toSVG);
         break;
      case cEncodeAztec2PNGFileFunction:
         rtnCode = MCWEncodeAztecFile(pEci, toPNG);
         break;
      case cEncodeAztec2SVGFileFunction:
         rtnCode = MCWEncodeAztecFile(pEci, toSVG);
         break;
      default:
         rtnCode = qfalse;
   }

   EXTfldval rtnVal;
   rtnVal.setBool((rtnCode == qtrue) ? preBoolTrue : preBoolFalse);
   ECOaddParam(pEci, &rtnVal);
   return rtnCode;
}

/*
** Returns error message from last operation
*/
void MCWGetErrorMessage(EXTCompInfo* pEci)
{
   EXTfldval result;
   stringToEXTfldval(CGlobal::GetInstancia()->getMensagem(), result);
   ECOaddParam(pEci, &result);
}

/*
** Encodes a string into a PNG or SVG image and returns it to Omnis as a binary variable
*/
qbool MCWEncodeAztec(EXTCompInfo* pEci, TipoOutput tipoOutput)
{
   std::string texto;
   int altura = 100;
   int largura = 100;
   int margem = 10;
   int nivelCorrecaoErro = -1;

   if (!validarLerParametros(pEci, texto, largura, altura, margem, nivelCorrecaoErro))
      return qfalse;

   try {
      ZXing::MultiFormatWriter writer = 
         ZXing::MultiFormatWriter(ZXing::BarcodeFormat::Aztec)
            .setMargin(margem)
            .setEccLevel(nivelCorrecaoErro)
            .setEncoding(ZXing::CharacterSet::UTF8);

      ZXing::BitMatrix matrix = writer.encode(texto, largura, altura);

      if (tipoOutput == toPNG) {
         ZXing::Matrix<uint8_t> bitmap = ZXing::ToMatrix<uint8_t>(matrix);
         int tamanhoAztec = 0;
         unsigned char *aztecPng = stbi_write_png_to_mem(reinterpret_cast<const unsigned char*>(bitmap.data()), 0, bitmap.width(), bitmap.height(), 1, &tamanhoAztec);

         if (!binaryToEXTCompInfo(pEci, 2, aztecPng, tamanhoAztec)) {
            CGlobal::GetInstancia()->setMensagem("Não é possível calcular o Aztec Code porque não foi disponibilizado o parâmetro 2.");
            return qfalse;
         }

         STBIW_FREE(aztecPng);
         aztecPng = nullptr;
      }
      else {
         std::string aztecSvg = ZXing::ToSVG(matrix);
         if (!binaryToEXTCompInfo(pEci, 2, aztecSvg.data(), static_cast<int>(aztecSvg.size()))) {
            CGlobal::GetInstancia()->setMensagem("Não é possível calcular o Aztec Code porque não foi disponibilizado o parâmetro 2.");
            return qfalse;
         }
      }
   }
   catch (const std::exception& ex) {
      CGlobal::GetInstancia()->setMensagem(std::string() + "Erro ao criar o Aztec Code: " + ex.what());
      return qfalse;
   }

   return qtrue;
}

/*
** Encodes a string into a PNG or SVG image and saves it to a file
*/
qbool MCWEncodeAztecFile(EXTCompInfo* pEci, TipoOutput tipoOutput)
{
   std::string texto;
   std::string nomeFicheiro;
   int altura = 100;
   int largura = 100;
   int margem = 10;
   int nivelCorrecaoErro = -1;

   if (!validarLerParametros(pEci, texto, largura, altura, margem, nivelCorrecaoErro))
      return qfalse;

   if (!getStringFromEXTCompInfo(pEci, 2, nomeFicheiro)) {
      CGlobal::GetInstancia()->setMensagem("Não é possível calcular o Aztec Code porque não foi definido o nome do ficheiro de destino.");
      return qfalse;
   }
   if (nomeFicheiro.size() == 0) {
      CGlobal::GetInstancia()->setMensagem("Não é possível calcular o Aztec Code porque não foi definido o nome do ficheiro de destino.");
      return qfalse;
   }

   try {
      ZXing::MultiFormatWriter writer =
         ZXing::MultiFormatWriter(ZXing::BarcodeFormat::Aztec)
            .setMargin(margem)
            .setEccLevel(nivelCorrecaoErro)
            .setEncoding(ZXing::CharacterSet::UTF8);

      ZXing::BitMatrix matrix = writer.encode(texto, largura, altura);

      if (tipoOutput == toPNG) {
         ZXing::Matrix<uint8_t> bitmap = ZXing::ToMatrix<uint8_t>(matrix);
         //int tamanhoAztec = 0;
         //unsigned char* aztecPng = stbi_write_png_to_mem(reinterpret_cast<const unsigned char*>(bitmap.data()), 0, bitmap.width(), bitmap.height(), 1, &tamanhoAztec);

         int rc = stbi_write_png(nomeFicheiro.c_str(), bitmap.width(), bitmap.height(), 1, reinterpret_cast<const void*>(bitmap.data()), 0);
         if (rc == 0) {
            CGlobal::GetInstancia()->setMensagem("Erro ao gerar o ficheiro.");
            return qfalse;
         }

         //std::ofstream ficheiro(nomeFicheiro, std::ios::binary | std::ios::out | std::ios::trunc);
         //if (ficheiro.is_open()) {
         //   ficheiro.write(reinterpret_cast<char *>(aztecPng), tamanhoAztec);
         //   ficheiro.close();
         //}
         //else {
         //   CGlobal::GetInstancia()->setMensagem("Erro ao abrir o ficheiro.");
         //   STBIW_FREE(aztecPng);
         //   aztecPng = nullptr;
         //   return qfalse;
         //}

         //STBIW_FREE(aztecPng);
         //aztecPng = nullptr;
      }
      else {
         std::string aztecSvg = ZXing::ToSVG(matrix);

         std::ofstream ficheiro(nomeFicheiro, std::ios::binary | std::ios::out | std::ios::trunc);
         if (ficheiro.is_open()) {
            ficheiro.write(aztecSvg.c_str(), aztecSvg.size());
            ficheiro.close();
         }
         else {
            CGlobal::GetInstancia()->setMensagem("Erro ao abrir o ficheiro.");
            return qfalse;
         }
      }
   }
   catch (const std::exception& ex) {
      CGlobal::GetInstancia()->setMensagem(std::string() + "Erro ao criar o Aztec Code: " + ex.what());
      return qfalse;
   }

   return qtrue;
}

/*
** parameter check
*/

bool validarLerParametros(EXTCompInfo* pEci, std::string& texto, int& largura, int& altura, int& margem, int& nivelCorrecaoErro)
{
   if (!getStringFromEXTCompInfo(pEci, 1, texto)) {
      CGlobal::GetInstancia()->setMensagem("Não é possível calcular o Aztec Code porque não foi definido texto a codificar.");
      return qfalse;
   }
   if (texto.size() == 0) {
      CGlobal::GetInstancia()->setMensagem("Não é possível calcular o Aztec Code porque não foi definido texto a codificar.");
      return qfalse;
   }
   if (getIntFromEXTCompInfo(pEci, 3, largura)) {
      if (largura <= 0)
         largura = 100;
   }
   if (getIntFromEXTCompInfo(pEci, 4, altura)) {
      if (altura <= 0)
         altura = 100;
   }
   if (getIntFromEXTCompInfo(pEci, 5, margem)) {
      if (margem <= 0)
         margem = 10;
   }
   if (getIntFromEXTCompInfo(pEci, 6, nivelCorrecaoErro)) {
      nivelCorrecaoErro = (nivelCorrecaoErro < -1) ? -1 : nivelCorrecaoErro;
      nivelCorrecaoErro = (nivelCorrecaoErro > 8) ? 8 : nivelCorrecaoErro;
   }

   return qtrue;
}