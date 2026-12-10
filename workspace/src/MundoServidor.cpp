// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	//close(tubo_servidor_cliente);
	close(tubo_logger);
	//unlink("/tmp/tuberia_servidor_cliente");
	//close(tubo_cliente_servidor);
	//comunicacion.Close();
	//conexion.Close();
	for (size_t i = 0; i < conexiones.size(); i++)
		conexiones[i].Close();
	servidor.Close();
}

void CMundo::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundo::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{	
	/*pdatos->raqueta1 = jugador1;
	pdatos->esfera = esfera;
	
	if (pdatos->accion == 1)
		OnKeyboardDown('o', 0, 0);
	else if (pdatos->accion == -1)
		OnKeyboardDown('l', 0, 0);
	*/
	
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		//Enviar datos tuberia
		char mensaje[100];
		sprintf(mensaje, "Jugador2 marca 1 punto, lleva un total de %d puntos.\n", puntos2);
		write(tubo_logger, mensaje, strlen(mensaje) + 1);
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		//Enviar datos tuberia
		char mensaje[100];
		sprintf(mensaje, "Jugador1 marca 1 punto, lleva un total de %d puntos.\n", puntos1);
		write(tubo_logger, mensaje, strlen(mensaje) + 1);
	}
	
	//Escrituraq de datos en la FIFO
    	char cad[200];
	sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
        	esfera.centro.x, esfera.centro.y, jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
        	jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2, puntos1, puntos2);
	//write(tubo_servidor_cliente, cad, strlen(cad) + 1);
	//comunicacion.Send(cad, strlen(cad) + 1);
	for (size_t i = 0; i < conexiones.size(); i++)
		conexiones[i].Send(cad, strlen(cad) + 1);
	
	//Parada si se alcanzan los 3 puntos
	/*if (puntos1 >= 15 || puntos2 >= 15) 
	{
	char fin [200];
	sprintf(fin, "%f %f %f %f %f %f %f %f %f %f %d %d",
		        esfera.centro.x, esfera.centro.y, jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		        jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2, puntos1, puntos2);
	
	comunicacion.Send(fin, strlen(fin) + 1);
	comunicacion.Close();
	conexion.Close();
	exit(0);
        //close(tubo_servidor_cliente);
        exit(0); 
    	}*/
    	
    	if (puntos1 >= 8 || puntos2 >= 8)
	{
		char fin[200];
		sprintf(fin, "%f %f %f %f %f %f %f %f %f %f %d %d",
		        esfera.centro.x, esfera.centro.y, jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		        jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2, puntos1, puntos2);

		for (size_t i = 0; i < conexiones.size(); i++) {
			conexiones[i].Send(fin, strlen(fin) + 1);
			conexiones[i].Close();
		}
		servidor.Close();
		exit(0);
	}
    
	
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{

}

void* hilo_conexiones(void* d)
{
	CMundo* p = (CMundo*) d;
	p->GestionaConexiones();
	return NULL;
}

struct ArgsCliente {
	CMundo* mundo;
	int indice;
};

void* hilo_comandos(void* d)
{
	ArgsCliente* a = (ArgsCliente*) d;
	a->mundo->RecibeComandosJugador(a->indice);
	delete a;                 // se reserva con new al crear el hilo
	return NULL;
}

/*void CMundo::RecibeComandosJugador()
{
     while (1) {
            usleep(10);
            char cad[100];
            //read(tubo_cliente_servidor, cad, sizeof(cad));
            int n = comunicacion.Receive(cad, sizeof(cad));
            unsigned char key;
            sscanf(cad,"%c",&key);
            if(key=='s')jugador1.velocidad.y=-4;
            if(key=='w')jugador1.velocidad.y=4;
            if(key=='l')jugador2.velocidad.y=-4;
            if(key=='o')jugador2.velocidad.y=4;
      }
}*/

void CMundo::RecibeComandosJugador(int indice)
{
	while (1) {
		char cad[100];
		int n = conexiones[indice].Receive(cad, sizeof(cad));
		if (n <= 0) break;
		unsigned char key;
		sscanf(cad, "%c", &key);

		if (indice == 0) {
			if (key == 'w') jugador1.velocidad.y =  4;
			if (key == 's') jugador1.velocidad.y = -4;
		} else if (indice == 1) {
			if (key == 'w') jugador2.velocidad.y =  4;
			if (key == 's') jugador2.velocidad.y = -4;
		}
	}
}


void CMundo::GestionaConexiones()
{
	while (1) {
		Socket s = servidor.Accept(); 
		
		char nombre[100];
		if (s.Receive(nombre, sizeof(nombre)) <= 0)
			continue;
		printf("Cliente conectado: %s\n", nombre);

		conexiones.push_back(s);
		nombres.push_back(nombre);
		int indice = conexiones.size() - 1;

		ArgsCliente* a = new ArgsCliente;
		a->mundo = this;
		a->indice = indice;

		pthread_t th;
		pthread_create(&th, NULL, hilo_comandos, a);
		pthread_detach(th);
	}
}

void CMundo::Init()
{
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;
	
	//Tuberia logger
	
	tubo_logger = open("/tmp/tuberia_logger", O_WRONLY);
        if (tubo_logger < 0) perror("Servidor: no se puede abrir el FIFO del logger");
        
        //Sockets
        char ip[]= "127.0.0.1";
        int puerto = 3500;
        
        if (servidor.InitServer(ip, puerto) < 0) {
		printf("Servidor: no se pudo iniciar el socket de conexion\n");
		exit(1);
	}
	
	//comunicacion = conexion.Accept();
	//char nombre[100];
	//if (comunicacion.Receive(nombre, sizeof(nombre)) > 0)
	//	printf("Cliente conectado: %s\n", nombre);

	//Tuberia servidor cliente
	//mkfifo("/tmp/tuberia_servidor_cliente", 0600);
	//tubo_servidor_cliente = open("/tmp/tuberia_servidor_cliente", O_WRONLY);
	
	//Tuberia teclas
	//tubo_cliente_servidor = open("/tmp/tuberia_teclas", O_RDONLY);
	
	//Creación del hilo
	pthread_create(&thid_conexiones, NULL, hilo_comandos, this);
	
	
	
	//Fichero para el bot
	/*int fd = open("/tmp/datosbot", O_RDWR | O_CREAT | O_TRUNC, 0666);
	if (fd == -1)
		{ perror("Error al crear el fichero"); exit(1); }
		
	ftruncate(fd, sizeof(DatosMemCompartida));
	char* direccion = (char*)mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (direccion == MAP_FAILED) 
		{ perror("Error en mmap"); close(fd); exit(1); }
	
	close (fd);
	
	pdatos = (DatosMemCompartida*)direccion;
	pdatos->accion = 0;
	*/
}
