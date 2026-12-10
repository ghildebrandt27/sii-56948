// Mundo.h: interface for the CMundo class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MUNDO_H__9510340A_3D75_485F_93DC_302A43B8039A__INCLUDED_)
#define AFX_MUNDO_H__9510340A_3D75_485F_93DC_302A43B8039A__INCLUDED_

#include <vector>
#include "Plano.h"
#include <pthread.h>
#include "Socket.h"
#include <string>

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemCompartida.h"
class CMundo  
{
public:
	void Init();
	CMundo();
	virtual ~CMundo();	
	
	void InitGL();	
	void OnKeyboardDown(unsigned char key, int x, int y);
	void OnTimer(int value);
	void OnDraw();	

	Esfera esfera;
	std::vector<Plano> paredes;
	Plano fondo_izq;
	Plano fondo_dcho;
	Raqueta jugador1;
	Raqueta jugador2;
	DatosMemCompartida *pdatos;

	int puntos1;
	int puntos2;
	
	int tubo_logger;
	pthread_t thid_conexiones;
	
	//int tubo_servidor_cliente;
	//int tubo_cliente_servidor;
	//Socket conexion;
	//Socket comunicacion;
	Socket servidor;
   	std::vector<Socket> conexiones;
   	std::vector<std::string> nombres;
   	void GestionaConexiones();
   	void RecibeComandosJugador(int indice);
	//void RecibeComandosJugador();
	
};

#endif // !defined(AFX_MUNDO_H__9510340A_3D75_485F_93DC_302A43B8039A__INCLUDED_)
