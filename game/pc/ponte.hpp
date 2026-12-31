// Vida de Craque no computador: o motor recebe pedidos e conta o que acontece por texto. Faz o papel que o JNI tem no Android. GPL v3.
#ifndef _HPP_VDC_PONTE
#define _HPP_VDC_PONTE

// true quando o motor foi aberto pelo programa do PC (VDC_PONTE=1): sem menus antigos, sem placar proprio, comandos pela ponte
bool NaPonte();
void PonteComeca();
void PonteFimDeJogo();

#endif
