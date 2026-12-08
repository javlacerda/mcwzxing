/*
** MCWZXing - Create Aztec 2D Barcodes using zxing library
** DLL Entry point
*/

#include <cstdlib>
#include <fstream>
#include <memory>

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
const qshort VERSION_MINOR = 3;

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
** Frees the buffers allocated by stb_image_write
*/
struct StbiFree
{
   void operator()(unsigned char *p) const { STBIW_FREE(p); }
};

/*
** DLL entry point function
*/
extern "C" LRESULT OMNISWNDPROC MCWZXingWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, EXTCompInfo *pEci)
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
qbool MCWMethodCall(EXTCompInfo *pEci)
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
         rtnCode = MCWEncodeAztec(pEci, toPNG, false);
         break;
      case cEncodeAztec2SVGFunction:
         rtnCode = MCWEncodeAztec(pEci, toSVG, false);
         break;
      case cEncodeAztec2PNGFileFunction:
         rtnCode = MCWEncodeAztec(pEci, toPNG, true);
         break;
      case cEncodeAztec2SVGFileFunction:
         rtnCode = MCWEncodeAztec(pEci, toSVG, true);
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
void MCWGetErrorMessage(EXTCompInfo *pEci)
{
   EXTfldval result;
   stringToEXTfldval(CGlobal::GetInstancia()->getMensagem(), result);
   ECOaddParam(pEci, &result);
}

/*
** Creates the Aztec Code matrix.
** MultiFormatWriter is deprecated in zxing-cpp 3.x in favour of CreateBarcode(), but it is the only
** public API that scales the symbol to the requested width/height and margin. Without zint,
** CreateBarcode() still uses the same internal writer, so the deprecation warning is silenced here.
*/
static ZXing::BitMatrix criarAztec(const std::string &texto, int largura, int altura, int margem, int nivelCorrecaoErro)
{
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
   ZXing::MultiFormatWriter writer(ZXing::BarcodeFormat::Aztec);
#if defined(_MSC_VER)
#pragma warning(pop)
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

   writer.setMargin(margem).setEccLevel(nivelCorrecaoErro).setEncoding(ZXing::CharacterSet::UTF8);
   return writer.encode(texto, largura, altura);
}

/*
** Encodes a string into a PNG or SVG image and returns it to Omnis as a binary variable (parameter 2)
** or saves it to the file named in parameter 2
*/
qbool MCWEncodeAztec(EXTCompInfo *pEci, TipoOutput tipoOutput, bool paraFicheiro)
{
   std::string texto;
   std::string nomeFicheiro;
   int altura = 100;
   int largura = 100;
   int margem = 10;
   int nivelCorrecaoErro = -1;

   if (!validarLerParametros(pEci, texto, largura, altura, margem, nivelCorrecaoErro))
      return qfalse;

   if (paraFicheiro) {
      if (!getStringFromEXTCompInfo(pEci, 2, nomeFicheiro) || nomeFicheiro.empty()) {
         CGlobal::GetInstancia()->setMensagem("Unable to create the Aztec Code: the output file name was not provided.");
         return qfalse;
      }
   }
   else if (ECOfindParamNum(pEci, 2) == nullptr) {
      CGlobal::GetInstancia()->setMensagem("Unable to create the Aztec Code: parameter 2 was not provided.");
      return qfalse;
   }

   try {
      ZXing::BitMatrix matrix = criarAztec(texto, largura, altura, margem, nivelCorrecaoErro);

      if (tipoOutput == toPNG) {
         ZXing::Matrix<uint8_t> bitmap = ZXing::ToMatrix<uint8_t>(matrix);
         const unsigned char *pixels = reinterpret_cast<const unsigned char *>(bitmap.data());

         if (paraFicheiro) {
            if (stbi_write_png(nomeFicheiro.c_str(), bitmap.width(), bitmap.height(), 1, pixels, 0) == 0) {
               CGlobal::GetInstancia()->setMensagem("Error writing the file " + nomeFicheiro + ".");
               return qfalse;
            }
         }
         else {
            int tamanhoAztec = 0;
            std::unique_ptr<unsigned char, StbiFree> aztecPng(stbi_write_png_to_mem(pixels, 0, bitmap.width(), bitmap.height(), 1, &tamanhoAztec));

            if (!aztecPng) {
               CGlobal::GetInstancia()->setMensagem("Error creating the PNG image.");
               return qfalse;
            }
            binaryToEXTCompInfo(pEci, 2, aztecPng.get(), tamanhoAztec);
         }
      }
      else {
         std::string aztecSvg = ZXing::ToSVG(matrix);

         if (paraFicheiro) {
            std::ofstream ficheiro(nomeFicheiro, std::ios::binary | std::ios::out | std::ios::trunc);
            if (ficheiro.is_open())
               ficheiro.write(aztecSvg.data(), static_cast<std::streamsize>(aztecSvg.size()));

            if (!ficheiro.is_open() || !ficheiro.good()) {
               CGlobal::GetInstancia()->setMensagem("Error writing the file " + nomeFicheiro + ".");
               return qfalse;
            }
         }
         else
            binaryToEXTCompInfo(pEci, 2, aztecSvg.data(), static_cast<int>(aztecSvg.size()));
      }
   }
   catch (const std::exception &ex) {
      CGlobal::GetInstancia()->setMensagem(std::string("Error creating the Aztec Code: ") + ex.what());
      return qfalse;
   }

   return qtrue;
}

/*
** Reads and validates the common parameters
*/
bool validarLerParametros(EXTCompInfo *pEci, std::string &texto, int &largura, int &altura, int &margem, int &nivelCorrecaoErro)
{
   if (!getStringFromEXTCompInfo(pEci, 1, texto) || texto.empty()) {
      CGlobal::GetInstancia()->setMensagem("Unable to create the Aztec Code: the text to encode was not provided.");
      return false;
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
      if (nivelCorrecaoErro < 0)
         nivelCorrecaoErro = -1;
      else if (nivelCorrecaoErro > 8)
         nivelCorrecaoErro = 8;
   }

   return true;
}
