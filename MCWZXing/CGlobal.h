#ifndef _CGLOBAL_H
#define _CGLOBAL_H

#include <string>

class CGlobal
{
private:
    CGlobal();

    static CGlobal *instancia;
    std::string mensagem;

public:
    static CGlobal *GetInstancia();

    void initMensagem();
    void setMensagem(const std::string &valor);
    std::string getMensagem() const;
};

#endif