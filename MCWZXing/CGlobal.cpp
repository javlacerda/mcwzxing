/*
** MCWZXing - Create Aztec 2D Barcodes using zxing library
*/

#include "CGlobal.h"

CGlobal *CGlobal::instancia = nullptr;

CGlobal::CGlobal()
{
    initMensagem();
}

/*
** Get pointer to singleton instance
*/
CGlobal *CGlobal::GetInstancia()
{
    if (instancia == nullptr) {
        instancia = new CGlobal();
    }

    return instancia;
}

void CGlobal::initMensagem()
{
    mensagem = "";
}

void CGlobal::setMensagem(const std::string &valor)
{
    mensagem = valor;
}

std::string CGlobal::getMensagem() const
{
    return mensagem;
}
