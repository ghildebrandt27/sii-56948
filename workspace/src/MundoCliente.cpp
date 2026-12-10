// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoCliente.h"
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
	//close(tubo_cliente_servidor);
	//unlink("/tmp/tuberia_teclas");
	comunicacion.Close();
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

	// Datos para el bot
	pdatos->raqueta1 = jugador2;  
	pdatos->esfera = esfera;

	// Acción del bot -> se envía como tecla al servidor
	if (pdatos->accion == 1)
		OnKeyboardDown('o', 0, 0);
	else if (pdatos->accion == -1)
		OnKeyboardDown('l', 0, 0);

	// Recibir el estado desde el servidor
	char cad[200];
	//int n = read(tubo_servidor_cliente, cad, sizeof(cad));
	int n = comunicacion.Receive(cad, sizeof(cad));
	if (n <= 0) {
		exit(0);
	}
	sscanf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
	       &esfera.centro.x, &esfera.centro.y,
	       &jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
	       &jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2,
	       &puntos1, &puntos2);
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	/*switch(key)
	{
	case 'a':jugador1.velocidad.x=-1;break;
	case 'd':jugador1.velocidad.x=1;break;
	case 'l':jugador1.velocidad.y=-4;break;
	case 'o':jugador1.velocidad.y=4;break;
	case 's':jugador2.velocidad.y=-4;break;
	case 'w':jugador2.velocidad.y=4;break;

	}
	*/
	
	char cad[100];
    	sprintf(cad, "%c", key);
    	//write(tubo_cliente_servidor, cad, strlen(cad) + 1);
    	comunicacion.Send(cad, strlen(cad) + 1);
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
	
	//Fichero para el bot (primero, antes de cualquier open bloqueante)
	int fd = open("/tmp/datosbot", O_RDWR | O_CREAT | O_TRUNC, 0666);
	if (fd == -1)
		{ perror("Error al crear el fichero"); exit(1); }

	ftruncate(fd, sizeof(DatosMemCompartida));
	char* direccion = (char*)mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (direccion == MAP_FAILED)
		{ perror("Error en mmap"); close(fd); exit(1); }

	close(fd);
	
	pdatos = (DatosMemCompartida*)direccion;
	pdatos->accion = 0;
	
	char nombre[100];
	printf("Introduce tu nombre: ");
	scanf("%99s", nombre);
	
	char ip[] = "127.0.0.1";
	int puerto = 3500;
	if (comunicacion.Connect(ip, puerto) < 0) {
		printf("Cliente: no se pudo conectar con el servidor\n");
		exit(1);
	}
	
	comunicacion.Send(nombre, strlen(nombre) + 1);
	
	//mkfifo("/tmp/tuberia_teclas", 0600);

	//Tuberia servidor cliente
	//tubo_servidor_cliente = open("/tmp/tuberia_servidor_cliente", O_RDONLY);

	//Tuberia cliente servidor
	//tubo_cliente_servidor = open("/tmp/tuberia_teclas", O_WRONLY);
}
