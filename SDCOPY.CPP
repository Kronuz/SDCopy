/**********************************************************************/
/*                             SDCOPY.CPP                             */
/*--------------------------------------------------------------------*/
/*    Tarea         : Formatea y copia disquetes de 3,5" y 5,25"      */
/*--------------------------------------------------------------------*/
/*    Autor         : Germ n M‚ndez Bravo                             */
/*    desarrollado  : 13.05.2000                                      */
/*    £ltimo  Update: 04.06.2000                                      */
/*--------------------------------------------------------------------*/
/*    Modelo de memoria: COMPACT                                      */
/*--------------------------------------------------------------------*/
/*    Atenci¢n      : Mensajes de error:                              */
/*                    "warning: Initializing Formatos with int"       */
/*                    "warning: Assigning int to Formatos"            */
/*                    en compiladores de Borland son intencionados    */
/**********************************************************************/
/*== Typedefs ========================================================*/
enum Formatos { Bad=0, f360, f720, f1200, f1440};

typedef unsigned char BYTE;         // Tipo de datos Bytes
typedef BYTE DDPTType[ 11 ];        // Campo para una DDPT
typedef DDPTType *DDPTPTR;          // puntero a una DDPT

struct PhysDataType {               // par metros f¡sicos de formateo
  BYTE    Caras,                    // n§ de caras
  Pistas,                           // pistas por cara
  Sectores;                         // sectores por pista
  DDPTPTR DDPT;                     // puntero a DDPTR
};

struct LogDataType {                // par metros l¢gicos de formato
  BYTE Media;                       // Media-Byte
  BYTE Cluster;                     // n§ sectores por cluster
  BYTE FAT;                         // n§ sectores para la FAT
  BYTE RootSize;                    // entrada en el direct. raiz
};

typedef BYTE PistaBufType[21*512];       // memoria para una pista

extern "C" {
  BYTE __cdecl GetDriveType( BYTE Drive );
  int  __cdecl mouseInit();
  void __cdecl mouseShow();
  void __cdecl mouseHide();
  int  __cdecl mouseGetInfo(int boton, int far *x, int far *y);
  void __cdecl scrollup(int x1, int y1, int x2, int y2, int l, char att);
  BYTE __cdecl DiskReset(void);
  void __cdecl DiskPrepare( BYTE Drive, PhysDataType PData );
  BYTE __cdecl track_format(BYTE Unidad, BYTE Pista, BYTE Cara, BYTE Sectores, void far *buffer);
  BYTE __cdecl track_verify(BYTE Unidad, BYTE Pista, BYTE Cara, BYTE Sectores, void far *buffer);
  BYTE __cdecl track_write( BYTE Unidad,             // n£mero de unidad
                            BYTE Cara,               // n§ de cara
                            BYTE Pista,              // n§ de pista
                            BYTE Start,              // comenzar en sector
                            BYTE Sectores,           // n§ sectores por pista
                            void far *Datos );        // puntero a campo de datos
  BYTE __cdecl track_read( BYTE Unidad,             // n£mero de unidad
                           BYTE Cara,               // n§ de cara
                           BYTE Pista,              // n§ de pista
                           BYTE Start,              // comenzar en sector
                           BYTE Sectores,           // n§ sectores por pista
                           void far *Datos );        // puntero a campo de datos
  void __cdecl print(char c, int x, int y, char atributo);
  int  __cdecl _kbhit();
  char __cdecl _getch();
  void __cdecl _gotoxy(int x, int y);
}
/*== enlazar archivos Include  =======================================*/
#include <dos.h>
#include <string.h>
#include <conio.h>
#include <stdio.h>

/*== Macros ==========================================================*/

#ifdef MK_FP                              /* ¨Macro MK_FP ya definida?*/
  #undef MK_FP                                                   /* Si*/
#endif

#define MK_FP(seg,ofs) ((void far *) (((unsigned long)seg)<<16|((unsigned long)ofs)))
#define LO( valor ) ( ( BYTE ) ( valor & 0xFF ) )
#define HI( valor ) ( ( BYTE ) ( valor >> 8 ) )
#define SEG( p ) ( ( unsigned int ) ( ( ( long ) p ) >> 16 ) )
#define OFS( p ) ( ( unsigned int ) ( p ) )

/*== Constantes ======================================================*/

#define NO_DRIVE     0                             /* Unidad no existe*/
#define DD_525       1                             /* Unidad: 5,25" DD*/
#define DD_35        2                              /* Unidad: 3,5" DD*/
#define HD_525       3                             /* Unidad: 5,25" HD*/
#define HD_35        4                              /* Unidad: 3,5" HD*/

#define INTENTOSMAX  3                             /* N§ m x. intentos*/

#define TRUE         ( 0 == 0 )           /* constantes simplifican la*/
#define FALSE        ( 1 == 0 )       /* lectura del texto de programa*/

/*== Variables globales ==============================================*/
  PistaBufType BufferPista;
  int ActMenu=0;
  BYTE DriveOrigen=0;
  BYTE DriveDestino=0;
  BYTE Verify=1;          // bandera para varify
  BYTE CFAT=0;
  BYTE SFormat=0;
  BYTE SFX=1;
  char BufferName[100];
  BYTE SectToCpy[2][80];
  BYTE JustFormat=0;
  BYTE JustVerify=0;
  Formatos Readfmt=0;
  // Estructura de la Disk-Drive-Parameter-Table (DDPT)
  // Offset   Significado                                   Tipo
  // 00h      Step-Rate y Head-Unload-Time                  1 BYTE
  // 01h      Head-Load-Time                                1 BYTE
  // 02h      Tiempo de paro del motor de la unidad         1 BYTE
  // 03h      Tama¤o de sector                              1 BYTE
  // 04h      Sectores por pista                            1 BYTE
  // 05h      Longitud de GAP3 al leer/escribir             1 BYTE
  // 06h      DTL (Data Length)                             1 BYTE
  // 07h      Longitud de GAP3 al formatear                 1 BYTE
  // 08h      Byte de relleno para formatear                1 BYTE
  // 09h      Head-Settle-Time                              1 BYTE
  // 0Ah      Tiempo de arranque del motor de la unidad     1 BYTE
  static DDPTType DDPT_360  = { 0xDF, 0x02, 0x25, 0x02, 0x09, 0x2A,
                                0xFF, 0x50, 0xF6, 0x0F, 0x08 };
  static DDPTType DDPT_1200 = { 0xDF, 0x02, 0x25, 0x02, 0x0F, 0x1B,
                                0xFF, 0x54, 0xF6, 0x0F, 0x08 };
  static DDPTType DDPT_1440 = { 0xDF, 0x02, 0x25, 0x02, 0x12, 0x1B,
                                0xFF, 0x6C, 0xF6, 0x0F, 0x08 };
  static DDPTType DDPT_720  = { 0xDF, 0x02, 0x25, 0x02, 0x09, 0x2A,
                                0xFF, 0x50, 0xF6, 0x0F, 0x08 };  /**/
// Aceleracion:

  static LogDataType LOG_360  = { 0xFD, 2, 2, 0x70 };
  static LogDataType LOG_1200 = { 0xF9, 1, 7, 0xE0 };
  static LogDataType LOG_720  = { 0xF9, 2, 3, 0x70 };
  static LogDataType LOG_1440 = { 0xF0, 1, 9, 0xE0 };

  static PhysDataType PHYS_360  = { 2, 40,  9, &DDPT_360 };
  static PhysDataType PHYS_1200 = { 2, 80, 15, &DDPT_1200 };
  static PhysDataType PHYS_720  = { 2, 80,  9, &DDPT_720 };
  static PhysDataType PHYS_1440 = { 2, 80, 18, &DDPT_1440 };
char sdisk[5][12]  = {"(ninguno) " ,
                      "( , 5¬ DD) " ,
                      "( , 3« DD) " ,
                      "( , 5¬ HD) " ,
                      "( , 3« HD) " };
char sdiskt[5][13] = { "ninguno" ,
                       "40x9 360Kb" ,
                       "80x9 720Kb" ,
                       "80x15 1.2Mb" ,
                       "80x18 1.44Mb" };
char buffer100[100];
/*-- parte invariable del sector de arranque -------------------------*/
BYTE BootMask[ 102 ] = {
      0xEB, 0x35,             // 0000   JMP 0037
      0x90,                   // 0002   NOP
    /*-- Datos del BPB ------------------------------*/
      0x47, 0x4D, 0x42, 0x53, 0x6F, 0x66, 0x74, 0x21,  // Fabricante
      0x00, 0x02,    // +0Bh  Bytes por sector
      0x00,          // +0Dh  Sectores por cluster
      0x01, 0x00,    // +0Eh  N£mero de sectores reservados
      0x02,          // +10h  N£mero de File-Allocation-Tables (FAT)
      0x00, 0x00,    // +11h  N£mero de entrada en el dir. raiz
      0x00, 0x00,    // +13h  N£mero de sectores del volumen
      0x00,          // +15h  Media-Descriptor
      0x00, 0x00,    // +16h  N£mero de sectores por FAT
      0x00, 0x00,    // +18h  Sectores por pista
      0x00, 0x00,    // +1Ah  Numero de cabezales de lectura/escritura
      0x00, 0x00,    // +1Ch  Distancia del primer sector en el volumen
                     //       del primer sector en el medio de almacenamiento
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // +1E
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // +26
      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // +2E
      0x00,                                            // +36
    /*-- programa de carga en si --------------------*/
      0xFA,                   // 0037   CLI
      0xB8, 0x30, 0x00,       // 0038   MOV     AX,0030
      0x8E, 0xD0,             // 003B   MOV     SS,AX
      0xBC, 0xFC, 0x00,       // 003D   MOV     SP,00FC
      0xFB,                   // 0040   STI
      0x0E,                   // 0041   PUSH    CS
      0x1F,                   // 0042   POP     DS
      0xBE, 0x66, 0x7C,       // 0043   MOV     SI,7C66
      0xB4, 0x0E,             // 0046   MOV     AH,0E
      0xFC,                   // 0048   CLD
      0xAC,                   // 0049   LODSB
      0x0A, 0xC0,             // 004A   OR      AL,AL
      0x74, 0x04,             // 004C   JZ      0052
      0xCD, 0x10,             // 004E   INT     10
      0xEB, 0xF7,             // 0050   JMP     0049
      0xB4, 0x01,             // 0052   MOV     AH,01
      0xCD, 0x16,             // 0054   INT     16
      0x74, 0x06,             // 0056   JZ      005E
      0xB4, 0x00,             // 0058   MOV     AH,00
      0xCD, 0x16,             // 005A   INT     16
      0xEB, 0xF4,             // 005C   JMP     0052
      0xB4, 0x00,             // 005E   MOV     AH,00
      0xCD, 0x16,             // 0060   INT     16
      0x33, 0xD2,             // 0062   XOR     DX,DX
      0xCD, 0x19 };           // 0064   INT     19

  char BootMes[] =
  "\nGMBSoft (C) 2000 by Germ n M‚ndez Bravo\n\n" \
  "No es disquete de sistema o disquete defectuoso!\n" \
  "Por favor, cambie el disquete y pulse una tecla" \
  "\n\n";
int sonido[] = { 100,      // A
                 200,
                 300,
                 400,
                 500,
                 600,
                 700,
                 800,
                 900,
                 1000,
                 1100,
                 1200,
                 1300,
                 1400,     // N
                 1500,
                 1600,
                 1700,
                 1800,
                 1900,
                 2000,
                 2100,
                 2200,
                 2300,
                 2400,
                 2500,
                 2600 };
void play(char *m)
{
  while(*m) {
    if(*m=='0') nosound();
    else if(*m>'0'&&*m<='9') {
      delay((*m-'0')*125);
    }
    else if(*m>='A'&&*m<='Z') {
      sound(sonido[*m-'A']);
      delay(50);
    }
    else break;
    m++;
  }
  nosound();
}
void music(int num) {
  if(!SFX) return;
  switch(num) {
    case 1: play("ABCDEFG");   break;      // escribir
    case 2: play("GFEDCBA");   break;      // leer
    case 3: play("NBVAD");     break;      // ERROR
    case 4: play("YULIBY");    break;      // ENTRADA
    case 5: play("ABC1BA");    break;      // cancelar
    case -1: play("S1");       break;      // cancelar
  }  /**/
}
/**********************************************************************/
/* GetIntVec: lee un vector de interrupciones                         */
/* Entrada  : Numero = N£mero de interrupci¢n                         */
/* Salida   : Vector de interrupci¢n                                  */
/**********************************************************************/
void far *GetIntVec( int Numero )
{
  return( *( ( void far * far * ) MK_FP( 0, Numero * 4 ) ) );
}

/**********************************************************************/
/* SetIntVec: fija un vector de interr.                               */
/* Entrada  : Numero = N£mero de interrupci¢n                         */
/*            Puntero = vector de interr.                             */
/* Salida   : ninguna                                                 */
/**********************************************************************/
void SetIntVec( int Numero, void far *Puntero )
{
  asm cli;
  *( ( void far * far * ) MK_FP( 0, Numero * 4 ) ) = Puntero;
  asm sti;
}
/**********************************************************************/
/* upcase        : convierte una letra en may£sculas                  */
/* Entrada       : letra                                              */
/* Salida        : May£scula                                          */
/**********************************************************************/
char upcase( char letter )
{                                                               /* XXX*/
 if ( ( letter > 0x60 ) && ( letter < 0x7B ) )          /* ¨Convertir?*/
  return (unsigned char) letter & 0xDF;                          /* S¡*/
 else
  return letter;                           /* No, devolver sin cambios*/
}
void Ventana(int get, char att=0) {
  static char buff[80*25*2];
  char *ptr=buff;
  char far *pantalla=(char far*)MK_FP(0xB800,0);
  for(long t=0;t<80*25;t++) {
    if(get) {
      *ptr++=*pantalla;
      if(att) *pantalla++=' ';
      else pantalla++;
      *ptr++=*pantalla;
      if(att) *pantalla++=att;
      else pantalla++;
    }
    else {
      *pantalla++=*ptr++;
      *pantalla++=*ptr++;
    }
  }
}
void print(char *c, int x, int y, char atributo)
{
  while(*c) print(*c++,x++,y,atributo);
}
void cls(char att)
{
  int x,y;
  for(x=0;x<80;x++)
    for(y=0;y<25;y++)
      print(' ',x,y,att);
  _gotoxy(0,0);
}
void PrintEstado(char estado, int vx, int y, char att, int factor)
{
  int tx=vx/42;
  y+=(tx*factor);
  vx-=(tx*42);
  print(estado,1+vx, y, att);
}
void PrintEstadof(char estado, int vx, int y, int cara, char att, int factor)
{
  PrintEstado(estado, vx, y+cara, att, factor);
  int x=vx/42;
  x*=42;
  x=vx-x;
  if(cara==0) {
    if(x>0) print(' ', x, y+2,0x17);
    else print(' ', 42, y+2,0x17);
    if(vx/42) print(25, 1+x, y+2,0x17);
    else print(24, 1+x, y+2,0x17);
  }
}
/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
³  char *TraduceError(int status);                                          ³
³  Modificado por ultima vez el 2 de Junio del 2000.                        ³
³  Identifica el error con un mensaje de error verdadero.                   ³
³                                                                           ³
³  Recibe: Un valor entero con el codigo de error.                          ³
³  Regresa: Una cadena con la explicacion correspondiente.                  ³
\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
char *TraduceError(int status)
{
  static char error[80];
  switch (status) {
	case 0x00: strcpy(error, "Operaci¢n completada.                     "); break;
	case 0x01: strcpy(error, "Comando desconocido.                      "); break;
	case 0x02: strcpy(error, "Marca de direcci¢n no encontrada.         "); break;
        case 0x03: strcpy(error, "Se intont¢ escribir en un disco protegido."); break;
	case 0x04: strcpy(error, "Sector no encontrado.                     "); break;
	case 0x05: strcpy(error, "Fallo el reset (disco duro).              "); break;
	case 0x06: strcpy(error, "El dico cambi¢ desde la £ltima operacion. "); break;
	case 0x07: strcpy(error, "Fall¢ actividad param‚trica del drive.    "); break;
	case 0x08: strcpy(error, "Sobreflujo de DMA.                        "); break;
	case 0x09: strcpy(error, "El DMA sobrepas¢ los 64K bytes. 	    "); break;
	case 0x0A: strcpy(error, "Examinando la unidad... (medio invalido?) "); break;
	case 0x0B: strcpy(error, "Se detect¢ una pista da¤ada.              "); break;
	case 0x0C: strcpy(error, "Pista no soportada.			    "); break;
	case 0x10: strcpy(error, "Error de CRC/ECC en el disco. 	    "); break;
	case 0x11: strcpy(error, "Error de datos CRC/ECC corregido. 	    "); break;
	case 0x20: strcpy(error, "El controlador ha fallado. 		    "); break;
	case 0x40: strcpy(error, "Fall¢ la operaci¢n de posicionamiento.    "); break;
	case 0x80: strcpy(error, "La unidad no responde.                    "); break;
	case 0xAA: strcpy(error, "El disco no est  listo (disco duro).      "); break;
	case 0xBB: strcpy(error, "Error indefinido (disco duro).            "); break;
	case 0xCC: strcpy(error, "Falla al escribir.                        "); break;
	case 0xE0: strcpy(error, "Error de estado. 	                    "); break;
	case 0xFF: strcpy(error, "Operaci¢n de b£squeda fallida.            "); break;
        default:   strcpy(error, "Error Desconocido.                        "); break;
  }
  print(error,1,22,0x1e);
  return error;
}
void box(int x1, int y1, int x2, int y2, char att, BYTE tipo)
{
  char tv='º',
       th='Í',
       t1='É',
       t2='È',
       t3='»',
       t4='¼';
  if(tipo) {
    tv='³';
    th='Ä';
    t1='Ú';
    t2='À';
    t3='¿';
    t4='Ù';
  }
  for(int y=y1; y<y2; y++) {
    print(tv,x1,y,att);
    print(tv,x2,y,att);
  }
  for(int x=x1; x<x2; x++) {
    print(th,x,y1,att);
    print(th,x,y2,att);
  }
  print(t1,x1,y1,att);
  print(t2,x1,y2,att);
  print(t3,x2,y1,att);
  print(t4,x2,y2,att);
}
void pantalla_data(Formatos fmt, char a, char b) {
  PhysDataType PData;
  char m;
  if(fmt==f360) PData=PHYS_360;
  else if(fmt==f720) PData=PHYS_720;
  else if(fmt==f1200) PData=PHYS_1200;
  else if(fmt==f1440) PData=PHYS_1440;

  for(int P=0;P<84;P++) {
    for(int C=0;C<2;C++) {
      if(SectToCpy[C][P]||(a!=7&&b!=7)||JustVerify||JustFormat) {
        if(P>=PData.Pistas || C>=PData.Caras) a=' ', b=' ';
        if(a) PrintEstado(a, P, 2+C, 0x17, 3);
        if(b) PrintEstado(b, P, 15+C, 0x17, 3);
      }
    }
  }
}
void PintaMenu(int num)
{
  BYTE mnu[15][2];
  for(int i=0;i<15;i++) {
    mnu[i][0]=0x1e;
    mnu[i][1]=0x1c;
  }
  if(num!=-1) {
    mnu[num][0]=0x71;
    mnu[num][1]=0x74;
  }
  switch(num) {
    case 0 : print("Leer al buffer el disco origen.                    ",2,24,0x70); break;
    case 1 : print("Escribir en el disco destino desde el buffer.      ",2,24,0x70); break;
    case 2 : print("Verificar los sectores del disco destino.          ",2,24,0x70); break;
    case 3 : print("Verificar los sectores del disco origen.           ",2,24,0x70); break;
    case 4 : print("Dar formato al disco destino.                      ",2,24,0x70); break;
    case 5 : print("Guardar el buffer en un archivo.                   ",2,24,0x70); break;
    case 6 : print("Leer un archivo al buffer.                         ",2,24,0x70); break;
    case 7 : print("Mostrar informacion sobre el programa.             ",2,24,0x70); break;
    case 8 : print("Salir del programa.                                ",2,24,0x70); break;
    case 9 : print("Disco de origen actual (ENTER cambiar).            ",2,24,0x70); break;
    case 10: print("Disco de destino actual (ENTER cambiar).           ",2,24,0x70); break;
    case 11: print("Verificar sectores automaticamente (ENTER cambiar).",2,24,0x70); break;
    case 12: print("Dar formato al disco destino. (ENTER cambiar).     ",2,24,0x70); break;
    case 13: print("Verificar sectores automaticamente (ENTER cambiar).",2,24,0x70); break;
    case 14: print("Encender/Apagar efectos de sonido (ENTER cambiar). ",2,24,0x70); break;
    default: print("                                                   ",2,24,0x70); break;
  }

  print("Leer             ",46,2, mnu[0][0]);
  print("Escribir         ",46,3, mnu[1][0]);
  print("Verificar destino",46,4, mnu[2][0]);
  print("Verificar origen ",46,5, mnu[3][0]);
  print("Formatear        ",46,6, mnu[4][0]);
  print("Escribir archivo ",46,7, mnu[5][0]);
  print("Leer de archivo  ",46,8, mnu[6][0]);
  print("Acerca de...     ",46,9, mnu[7][0]);
  print("Escapar (Salir)  ",46,11,mnu[8][0]);

  print("Origen        ",64,2, mnu[9][0]);
  print("Destino       ",64,3, mnu[10][0]);
  print("AutoVerifica  ",64,4, mnu[11][0]);
  print("SeleccionFAT  ",64,5, mnu[12][0]);
  print("FormatDest    ",64,6, mnu[13][0]);
  print("Sonido        ",64,11,mnu[14][0]);
  print(DriveOrigen+'A',77,2,mnu[9][0]);
  print(DriveDestino+'A',77,3,mnu[10][0]);
  if(Verify) print('+',77,4,mnu[11][0]);
  else print('-',77,4,mnu[11][0]);
  if(CFAT) print('+',77,5,mnu[12][0]);
  else print('-',77,5,mnu[12][0]);
  if(SFormat) print('+',77,6,mnu[13][0]);
  else print('-',77,6,mnu[13][0]);
  if(SFX) print('+',77,11,mnu[14][0]);
  else print('-',77,11,mnu[14][0]);

  print('L',46,2,   mnu[0][1]);
  print('E',46,3,   mnu[1][1]);
  print('V',46,4,   mnu[2][1]);
  print('r',48,5,   mnu[3][1]);
  print('F',46,6,   mnu[4][1]);
  print('s',47,7,   mnu[5][1]);
  print('a',54,8,   mnu[6][1]);
  print('c',47,9,   mnu[7][1]);
  print("Esc",46,11,mnu[8][1]);

  print('O',64,2, mnu[9][1]);
  print('D',64,3, mnu[10][1]);
  print('u',65,4, mnu[11][1]);
  print('T',75,5, mnu[12][1]);
  print('m',67,6, mnu[13][1]);
  print('n',66,11,mnu[14][1]);
}

void PintaMenu2(int num)
{
  BYTE mnu[5][2];
  for(int i=0;i<5;i++) {
    mnu[i][0]=0x1e;
    mnu[i][1]=0x1c;
  }
  if(num!=-1) {
    mnu[num][0]=0x71;
    mnu[num][1]=0x74;
  }
  switch(num) {
    case 0 : print("Utilizar disco de 5 1/4\"  360K                     ",2,24,0x70); break;
    case 1 : print("Utilizar disco de 3 1/2\"  720K                     ",2,24,0x70); break;
    case 2 : print("Utilizar disco de 5 1/4\"  1.2M                     ",2,24,0x70); break;
    case 3 : print("Utilizar disco de 3 1/2\"  1.44M                    ",2,24,0x70); break;
    case 4 : print("Cancelar.                                          ",2,24,0x70); break;
    default: print("                                                   ",2,24,0x70); break;
  }
  print("1. 5¬ DD 360K    ",46,2, mnu[0][0]);
  print("2. 3« DD 720K    ",46,3, mnu[1][0]);
  print("3. 5¬ HD 1.2M    ",46,4, mnu[2][0]);
  print("4. 3« HD 1.44M   ",46,5, mnu[3][0]);
  print("Escapar (Salir)  ",46,6, mnu[4][0]);

  print('1',46,2,   mnu[0][1]);
  print('2',46,3,   mnu[1][1]);
  print('3',46,4,   mnu[2][1]);
  print('4',46,5,   mnu[3][1]);
  print("Esc",46,6,mnu[4][1]);

  print("                 ",46,7, 0x11);
  print("                 ",46,8, 0x11);
  print("                 ",46,9, 0x11);
  print("                 ",46,11,0x11);

  print("              ",64,2, 0x11);
  print("              ",64,3, 0x11);
  print("              ",64,4, 0x11);
  print("              ",64,5, 0x11);
  print("              ",64,6, 0x11);
  print("              ",64,11,0x11);

}

void limpia(BYTE donde=0, int activa=4, Formatos fmt=0, int setup=0)
{
  static Formatos Leido=0;
  BYTE wnd[6][2];
  for(int i=0; i<6; i++) {
    wnd[i][0]=1;
    wnd[i][1]=0x17;
  }
  wnd[activa][0]=0;         // Forma de la ventana activa
  wnd[activa][1]=0x1f;      // color de la ventana activa

  box(0,1,43,7,wnd[0][1],wnd[0][0]);
  box(0,8,43,13,wnd[1][1],wnd[1][0]);
  box(0,14,43,20,wnd[2][1],wnd[2][0]);
  box(0,21,43,23,wnd[3][1],wnd[3][0]);

  box(44,1,79,12,wnd[4][1],wnd[4][0]);
  box(44,13,79,23,wnd[5][1],wnd[5][0]);

  print(" Origen ",3,1,wnd[0][1]);
  print(" Buffer ",3,8,wnd[1][1]);
  print(" Destino ",3,14,wnd[2][1]);
  print(" Analisis de sector ",3,21,wnd[3][1]);
  print(" Men£ ",46,1,wnd[4][1]);
  print(" Mensajes ",46,13,wnd[5][1]);

  if(setup) Leido=fmt;
  char *ptr=BufferName+strlen(BufferName)-1;
  for(int t=0;t<12 && ptr>BufferName && *(ptr-1)!='\\';t++, ptr--);
  if(BufferName[0]) {
    if(Leido) sprintf(buffer100,"(%s) - %s",sdiskt[Leido], ptr);
    else sprintf(buffer100,"(%s) - %s",sdiskt[GetDriveType( DriveOrigen )], ptr);
  }
  else sprintf(buffer100,"(vacio)");
  print(buffer100,11,8,wnd[1][1]);

  print(sdisk[GetDriveType( DriveOrigen )],11,1,wnd[0][1]);
  print(sdisk[GetDriveType( DriveDestino )],12,14,wnd[2][1]);
  print(DriveOrigen+'A',12,1,wnd[0][1]);
  print(DriveDestino+'A',13,14,wnd[2][1]);

  for(int C=1;C<=42;C++) {
    print(' ',C,4,0x11);
    print(' ',C,17,0x11);
  }
  print("                                          ", 1, 22, 0x11);
  if(donde) {
    PintaMenu(-1);
    if(JustVerify==0&&JustFormat==0)
      for(C=2;C<=42;C+=3)
         print('',C,donde,0x9b);
  }
  else PintaMenu(ActMenu);
}
void pantalla() {
  cls(0x11);
  limpia();
  print("  Germ n M‚ndez Bravo. GMBSoft(C) Copyright(C) 2000. All rights reserved 2000   ",0,0,0x70);
  print("                                                                                ",0,24,0x70);
  print( ' ',0,0,0x77 );
  for(int P=0;P<84;P++) {
    for(int C=0;C<2;C++) {
      PrintEstado(' ', P, 2+C, 0x17,3);
      PrintEstado(' ', P, 9+C, 0x17,2);
      PrintEstado(' ', P, 15+C, 0x17,3);
    }
  }
  pantalla_data(GetDriveType(DriveOrigen),'ú',0);
  pantalla_data(GetDriveType(DriveDestino),0,'ú');
  PintaMenu(ActMenu);
}
void mensaje(char *m, char att=0)
{
  static int y=22;
  int x=46;
  if(att&0xf==0x0c) music(-1);
  if(m==0) {  // Este es el reset de los mensajes, aqui se limpia la
    y=22;     // pantalla de los mensajes y se inicializa y.
    for(int yy=14;yy<23;yy++)
      for(int xx=46;xx<79;xx++)
        print(' ', xx, yy, 0x11);
    return;
  }
  while(*m) {
    if(y>=23) {
      scrollup(46,14,78,22,1,0x11);
      y=22;
    }
    if(*m=='\n') x=46, y++, m++;
    else print(*m++,x++,y,att);
    if(x>78) x=46, y++;
  }
  y++;
}

/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
³ GetFormatParamter: obtiene los par metros l¢gicos y f¡sicos que      ³
³                    se necesitan para el formateo                     ³
³ Entrada  : FORMATO    = contiene el valorn enum del formato deseado: ³
³                         "360", "720", "1200", "1440"                 ³
³            DRIVETYPE  = c¢digo de unidad como lo devuelve            ³
³                         GetDriveType()                               ³
³            PDATAP     = puntero a estructura, que acoge par metros   ³
³                         f¡sicos de formateo                          ³
³            LDATAP     = puntero a estructura, que acoge los          ³
³                         par metros l¢gicos                           ³
³ Salida   : TRUE, cuando el formato es posible, sino FALSE            ³
³ Info     : se pueden a¤adir nuevos formatos, ampliando este          ³
³            programa                                                  ³
\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
BYTE GetFormatParameter( Formatos     Formato,
			 BYTE         DriveType,
			 PhysDataType *PDataP,
			 LogDataType  *LDataP )
{
  /*-- obtener formato compatible y rellenar las estructura pasadas ---*/
  /*-- con los datos correspondientes ---------------------------------*/
  if(Formato==f1200)               // 1,2 MB en 5,25"?
    if(DriveType==HD_525) {        // formato compatible con unidad
      memcpy( PDataP, &PHYS_1200, sizeof( PhysDataType ) );
      memcpy( LDataP, &LOG_1200, sizeof ( LogDataType ) );
      return TRUE;                 // Fin sin errores
    }
    else return FALSE;             // unidad y formato incompatibles
  else if(Formato==f360)           // 360 KB?
    if(DriveType==HD_525 || DriveType==DD_525) { // formato compatibles
      memcpy ( PDataP, &PHYS_360, sizeof( PhysDataType ) );
      memcpy ( LDataP, &LOG_360, sizeof ( LogDataType ) );
      return TRUE;                 // Fin sin errores
    }
    else return FALSE;             // unidad y formato incompatibles
  else if(Formato==f1440)          // 1,44 MB en 3,5"?
    if(DriveType==HD_35) {         // formato compatible con unidad
      memcpy ( PDataP, &PHYS_1440, sizeof( PhysDataType ) );
      memcpy ( LDataP, &LOG_1440, sizeof ( LogDataType ) );
      return TRUE;                 // Fin sin errores
    }
    else return FALSE;             // unidad y formato incompatibles
  else if(Formato==f720)           // 720 KB en 3,5"?
    if(DriveType==HD_35 || DriveType==DD_35) {   // formato compatible
      memcpy ( PDataP, &PHYS_720, sizeof( PhysDataType ) );
      memcpy ( LDataP, &LOG_720, sizeof ( LogDataType ) );
      return TRUE;                 // Fin sin errores
    }
  return FALSE;                    // unidad y formato incompatibles
}
/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
³ FormatTrack: Formatea una pista (intentar INTENTOSMAX veces)         ³
³ Entrada    : ver abajo                                               ³
³ Salida     : el estado de error                                      ³
\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
BYTE FormatTrack( BYTE Unidad,            // n£mero de unidad
                  BYTE Cara,              // el n§ de p gina
                  BYTE Pista,             // la pista
                  BYTE Numero )           // n§ de sectores para esta pista

{
  struct FormatTyp {           // informaciones de sector para la BIOS
    BYTE DPista, DCara, DContador, DLongitud;
  };

  BYTE         intentos;                    // N§ de intentos
  BYTE         Contador;                    // contador de bucle
  struct       FormatTyp CampoDatos[ 18 ];  // m ximo 18 sectores
  void far *   dfp = CampoDatos;            // puntero a campo de datos
  BYTE status;
  for(Contador=0; Contador<Numero; Contador++) {
    CampoDatos[ Contador ].DPista = Pista;
    CampoDatos[ Contador ].DCara = Cara;
    CampoDatos[ Contador ].DContador = Contador + 1;
    CampoDatos[ Contador ].DLongitud = 2; // 512 bytes por sector
  }

  intentos = INTENTOSMAX;                 // fijar n§ m ximo de intentos
  do {
    status=track_format(Unidad, Pista, Cara, Numero, dfp);
  } while ( ( --intentos != 0 ) && ( status ) );
  return status;                    // leer estado de error
}
/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
³ VerifyTrack: Comprobar pista (intentar INTENTOSMAX veces)            ³
³ Entrada    : ver abajo                                               ³
³ Salida     : estado de error                                         ³
\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
BYTE VerifyTrack( BYTE Unidad,            // n£mero de unidad
                  BYTE Cara,              // n§ de cara
                  BYTE Pista,             // n§ de pista
                  BYTE Sectores )         // n§ sectores por pista
{
  BYTE         intentos;       // N§ de intentos para llamada interr.
  BYTE         status;
  void far *sbptr = BufferPista;      // Puntero FAR al buffer de pista

  intentos = INTENTOSMAX;      // fijar n§ m ximo de intentos
  do {
    status=track_verify(Unidad, Pista, Cara, Sectores, sbptr);
  } while ( ( --intentos != 0 ) && ( status ) );
 return status;                     // leer estado de error
}
;/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
;³ ReadTrack: Leer pista (intentar INTENTOSMAX veces)                   ³
;³ Entrada  : ver abajo                                                 ³
;³ Salida   : c¢digo de error (0=OK)                                    ³
;\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
BYTE ReadTrack( BYTE Unidad,              // n£mero de unidad
                BYTE Cara,                // n§ de cara
                BYTE Pista,               // n§ de pista
                BYTE Start,               // comenzar en sector
                BYTE Sectores,            // n§ sectores por pista
                void far *Datos )         // puntero a campo de datos
{
  int intentos = INTENTOSMAX;       // fijar n§ m ximo de intentos
  BYTE status;
  do{
    status=track_read(Unidad, Cara, Pista, Start, Sectores, Datos);
  } while ( ( --intentos != 0 ) && ( status ) );
  return status;                    // leer estado de error
}
/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
³ WriteTrack: Escribir pista (intentar INTENTOSMAX veces)              ³
³ Entrada   : ver abajo                                                ³
³ Salida    : c¢digo de error (0=OK)                                   ³
\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
BYTE WriteTrack( BYTE Unidad,             // n£mero de unidad
                 BYTE Cara,               // n§ de cara
                 BYTE Pista,              // n§ de pista
                 BYTE Start,              // comenzar en sector
                 BYTE Sectores,           // n§ sectores por pista
                 void far *Datos )         // puntero a campo de datos
{
  int intentos = INTENTOSMAX;       // fijar n§ m ximo de intentos
  BYTE status;
  do{
    status=track_write(Unidad, Cara, Pista, Start, Sectores, Datos);
  } while ( ( --intentos != 0 ) && ( status ) );
  return status;                    // leer estado de error
}

/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
³ PhysicalFormat: Formateo f¡sico de un disquete (dividir en pistas    ³
³                 y sectores). Tambien copia una imagen en el disco.   ³
³ Entrada       : ver abajo                                            ³
³ Salida        : Formateo acabado sin errores                         ³
\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
BYTE PhysicalFormat(BYTE Drive,           // n£mero de unidad
                    PhysDataType PData,   // par metros f¡sicos
                    BYTE Format,          // bandera para formatear
                    FILE *Archivo)        // Copiar desde imagen
{
  BYTE Pista,                  // contador de bucle
       Cara,                   // contador de bucle
       Status;                 // valor de retorno der las funciones llamadas

  music(1);
  /*-- formatear disco pista a pista ----------------------------------*/
  for(Pista=0; Pista<PData.Pistas; Pista++) {
    for(Cara=0; Cara<PData.Caras; Cara++) {
      if(_kbhit()) {
        char m=_getch();
        if(!m) _getch();
        if(m==27) {
          music(5);
          return 2;
        }
      }
      Status=0;
      /*----------------------------------------------------------------*/
      /*--FORMATEAR-----------------------------------------------------*/
      if((Format||SFormat)&&!JustVerify) {  // Si se desea formatear
        Status = FormatTrack(Drive, Cara, Pista, PData.Sectores);
        if(Status) TraduceError(Status);
        if(Status==3) {         // ¨disquete protegido contra escritura?
          mensaje("Disquete protegido contra\n  escritura.",0x1c);
          return 1;         // terminar procedimiento con error
        }
        PrintEstadof('F', Pista, 15,Cara, 0x1d,3);
      }
      /*----------------------------------------------------------------*/
      /*--ESCRIBIR------------------------------------------------------*/
      if(Status==0 && Archivo /*&& SectToCpy[Cara][Pista]!=0*/) {
        fread(BufferPista, 512, PData.Sectores, Archivo);
        Status = WriteTrack(Drive, Cara, Pista, 1, PData.Sectores, BufferPista);
        if(Status) TraduceError(Status);
        if(Status==3) {         // ¨disquete protegido contra escritura?
          mensaje("Disquete protegido contra\n  escritura",0x1c);
          return 1;         // terminar procedimiento con error
        }
        PrintEstadof('W', Pista, 15,Cara, 0x1b,3);
      }
      /*----------------------------------------------------------------*/
      /*--VERIFICAR-----------------------------------------------------*/
      if(Status==0 && (Verify||JustVerify)) {
        Status = VerifyTrack(Drive, Cara, Pista, PData.Sectores);
        if(Status) TraduceError(Status);
        if(JustVerify==1) PrintEstadof('V', Pista, 2, Cara, 0x1a,3);
        else PrintEstadof('V', Pista, 15,Cara, 0x1a,3);
      }
      if(Status==0x80) {
        mensaje("La unidad no responde.",0x1c);
        return 1;         // terminar procedimiento con error
      }
      if(Status>0) {            // error al formatear
        PrintEstadof('B', Pista, 15,Cara, 0x1C,3);
          mensaje("Sector defectuoso",0x1c);
      }
    } // end Caras
  } // end Pistas
  return 0;                   // procedimiento finaliz¢ sin errores
}
/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
³ LogicalFormat : formateo l¢gico del disquete (Escribir sector de     ³
³                 arranque, FAT y directorio raiz)                     ³
³ Entrada       : ver abajo                                            ³
³ Salida        : TRUE, si no ha aparecido error                       ³
\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
BYTE LogicalFormat( BYTE Drive,           // n£mero de unidad
  		    PhysDataType PData,   // par metros f¡sicos
		    LogDataType LData )   // par metros f¡sicos
{
  BYTE i,                       // contador de bucle
       ActSector,
       ActSide,
       ActTrack,
       Status;
  int  SectoresTotal,           // n§ total de sectores
       Numero;                  // n§ de sectores a escribir

  memset(BufferPista, 0, 21*512);  // vaciar pista

  /*-- Sector de arranque: parte fija ---------------------------------*/
  memcpy(BufferPista, BootMask, 102 ); // copiar m scara sec. de arr.
  memcpy(&BufferPista[ 102 ], BootMes, sizeof(BootMes));
  BufferPista[ 510 ] = 0x55;      // Signo fin del sector de arranque
  BufferPista[ 511 ] = 0xAA;

  /*-- Sector de arranque: parte variable -----------------------------*/
  SectoresTotal = (int)PData.Pistas * (int)PData.Sectores * (int)PData.Caras;

  BufferPista[ 13 ] = LData.Cluster;   // tama¤o de cluster
  BufferPista[ 17 ] = LData.RootSize;  // n§ entr. del dir. raiz
  BufferPista[ 19 ] = LO( SectoresTotal );
  BufferPista[ 20 ] = HI( SectoresTotal );
  BufferPista[ 21 ] = LData.Media;     // Media-Descriptor
  BufferPista[ 22 ] = LData.FAT;       // tama¤o de la FAT
  BufferPista[ 24 ] = PData.Sectores;  // sectores por pista
  BufferPista[ 26 ] = PData.Caras;     // n§ de caras

  /*-- Crear FAT y copia de FAT ---------------------------------------*/
  BufferPista[ 512+0 ] = LData.Media;              // Crear 1. FAT*/
  BufferPista[ 512+1 ] = 0xFF;
  BufferPista[ 512+2 ] = 0xFF;
  BufferPista[ 512*(LData.FAT + 1)+0 ] = LData.Media;  // Crear 2. FAT*/
  BufferPista[ 512*(LData.FAT + 1)+1 ] = 0xFF;
  BufferPista[ 512*(LData.FAT + 1)+2 ] = 0xFF;

  /*-- Escribir sector de arranque y FAT ------------------------------*/
  Status = WriteTrack(Drive, 0, 0, 1, PData.Sectores, BufferPista);
  if(Status) {                          // ¨Error al escribir?
   TraduceError(Status);                // Si
   return 1;
  }
  PrintEstadof('W', 0, 15, 0, 0x1b,3);
  /*-- Escribir directorio raiz ---------------------------------------*/
  memset( BufferPista, 0, 512 );            // sector vac¡o
  ActSector = PData.Sectores;               // primera pista completada
  ActTrack = 0;                             // pista actual
  ActSide = 0;                              // cara actual
  BYTE termina=0;
  /*-- Obtener n§ de sectores que quedan y escribirlos ----------------*/
  Numero = LData.FAT*2 + (LData.RootSize*32/512) + 1-PData.Sectores;
  for(i=1; i<=Numero; i++) {
    if(termina) break;
    if(++ActSector > PData.Sectores) {      // ¨fin de pista?
      /*----------------------------------------------------------------*/
      /*--VERIFICAR-----------------------------------------------------*/
      if(Verify) {
        Status = VerifyTrack(Drive, ActSide, ActTrack, PData.Sectores);
        if(Status) TraduceError(Status);
        PrintEstadof('V', ActTrack, 15,ActSide, 0x1a,3);
      }
      if(Status==0x80) {
        mensaje("La unidad no responde.",0x1c);
        termina=1;         // terminar procedimiento con error
      }
      if(Status>0) {            // error al formatear
        PrintEstadof('B', ActTrack, 15, ActSide, 0x1C,3);
          mensaje("Sector defectuoso",0x1c);
      }
      ActSector = 1;                        // seguir en sector 1
      if(++ActSide == PData.Caras) {        // ¨es 2¦ cara?
        ActSide=0;                          // de nuevo cara 0
        ActTrack++;
      }
      PrintEstadof('W', ActTrack, 15, ActSide, 0x1b,3);
    }
    Status=WriteTrack(Drive, ActSide, ActTrack, ActSector, 1, BufferPista);
    if(Status) TraduceError(Status);
  }
  if(Verify) {
    Status = VerifyTrack(Drive, ActSide, ActTrack, PData.Sectores);
    if(Status) TraduceError(Status);
    PrintEstadof('V', ActTrack, 15,ActSide, 0x1a,3);
  }
  return Status;
}
BYTE IsFormated( BYTE Drive,           // n£mero de unidad
                 PhysDataType PData)   // par metros f¡sicos
{
  BYTE Buffer[512],
       Status;
  Status=ReadTrack(Drive, 0, 0, 1, 1, Buffer);
  if(Status) TraduceError(Status);
  if(Status == 0) {
    Status=(Buffer[0x18]==PData.Sectores)?0:1;
    if(Status) TraduceError(Status);
  }
  DiskReset();
  return Status;
}

Formatos Formato( BYTE Drive )           // n£mero de unidad
{
  BYTE Buffer[512],
       Status;
  Status=ReadTrack(Drive, 0, 0, 1, 1, Buffer);
  if(Status) TraduceError(Status);
  if(Status == 0) {
    BYTE ActDriveType = GetDriveType( Drive );
    if(ActDriveType==DD_525||ActDriveType==HD_525)
      if(Buffer[0x18]==9)  return f360;
    if(ActDriveType==HD_525)
      return f1200;
    if(ActDriveType==DD_35||ActDriveType==HD_35)
      if(Buffer[0x18]==9)  return f720;
    if(ActDriveType==HD_35)
      return f1440;
  }
  return Bad;
}
int VerifyDisk(BYTE Drive, Formatos fmt)
{
  BYTE ActDriveType;               // tipo de la unidad de disq. actual
  PhysDataType PData;              // par metros de formato f¡sicos
  LogDataType  LData;              // par metros l¢gicos de formato
  BYTE ok;
  void far *ViejDDPT;              // puntero a la DDPT antigua
  int ExitCode;

  BYTE Format;

  ActDriveType = GetDriveType( Drive );       // tipo de la unidad destino
  if(ActDriveType>0) {                        // ¨existe unidad?
    if(GetFormatParameter( fmt, ActDriveType, &PData, &LData )) {
      Format=IsFormated(Drive, PData);
      if(Format==0) {
        DiskPrepare( Drive, PData );
        ViejDDPT = GetIntVec( 0x1E );           // guardar DDPT antigua
        SetIntVec( 0x1E, PData.DDPT );          // fijar DDPT nueva
        sprintf(buffer100,"Verificando %s",sdiskt[fmt]);
        mensaje(buffer100,0x1b);
        if(JustVerify==1) {
          limpia(7,0);
          pantalla_data(fmt,7,0);
        }
        else  {
          limpia(13,2);
          pantalla_data(fmt,0,7);
        }
        ok=PhysicalFormat(Drive, PData, 0, 0);
      }
      else {
        mensaje("El disco no tiene formato.", 0x1e);
        ExitCode = 1;              /* interrumpido formateo con error*/
      }
      /*-- Evaluaci¢n del proceso de formateo -----------------------*/
      if(ok==0) {
        mensaje("Concluido correctamente.", 0x1e);
        ExitCode = 0;                 /* programa terminado con ‚xito*/
      }
      else if(ok==2) {
        mensaje("Interrumpido por el usuario!", 0x1c);
        ExitCode = 1;              /* interrumpido formateo con error*/
      }
      else {
        mensaje("Interrumpido por error!", 0x1c);
        ExitCode = 1;              /* interrumpido formateo con error*/
      }
      SetIntVec( 0x1E, ViejDDPT );          /* restaurar DDPT antigua*/
    }
    else {
      mensaje("No se puede utilizar la\n  unidad especificada!", 0x1c);
      ExitCode = 2;                 /* unidad y formato incompatibles*/
    }
  } // endif(ActDriveType>0);
  else {
    mensaje("La unidad indicada no existe", 0x1c);
    ExitCode = 3;                                /* Unidad no existe*/
  }
  limpia();
  return ExitCode;
}
int CopyFormat(BYTE Drive, char *Filename, Formatos fmt, int force) {
  BYTE ActDriveType;               // tipo de la unidad de disq. actual
  PhysDataType PData;              // par metros de formato f¡sicos
  LogDataType  LData;              // par metros l¢gicos de formato
  BYTE ok;
  void far *ViejDDPT;              // puntero a la DDPT antigua
  int ExitCode;
  FILE *Archivo=0;

  BYTE Format;

  if(Filename) {
    if(Filename[0]!='\0') {
      Archivo=fopen(Filename,"rb");
      if(Archivo==0&&!force) return -1;
      if(Archivo==0) return 4;
    }
  }

  ActDriveType = GetDriveType( Drive );       // tipo de la unidad destino
  if(ActDriveType>0) {                        // ¨existe unidad?
    if(GetFormatParameter( fmt, ActDriveType, &PData, &LData )) {
      Format=IsFormated(Drive, PData);
      DiskPrepare( Drive, PData );
      ViejDDPT = GetIntVec( 0x1E );           // guardar DDPT antigua
      SetIntVec( 0x1E, PData.DDPT );          // fijar DDPT nueva
      sprintf(buffer100,"Formateando %s",sdiskt[fmt]);
      if(Format) mensaje("Formateando.", 0x1b);
      if(Verify) mensaje("Verificando.", 0x1b);
      if(Archivo) {
        fread(buffer100,1,8, Archivo);
        mensaje("Copiando.", 0x1b);
        sprintf(buffer100,"Escribiendo %s",sdiskt[fmt]);
      }
      mensaje(buffer100,0x1b);
      limpia(13,2);
      pantalla_data(fmt,0,7);
      ok=PhysicalFormat(Drive, PData, Format, Archivo);
      if(ok==0 && Archivo==0)       // Si no se ha copiado un disquete...
        ok=LogicalFormat(Drive, PData, LData); // ...dar formato logico
      if(ok&&!force) ExitCode=-1;
      /*-- Evaluaci¢n del proceso de formateo -----------------------*/
      if(ok==0) {
        mensaje("Concluido correctamente.", 0x1e);
        ExitCode = 0;                 /* programa terminado con ‚xito*/
      }
      else if(ok==2) {
        mensaje("Interrumpido por el usuario!", 0x1c);
        ExitCode = 1;              /* interrumpido formateo con error*/
      }
      else {
        mensaje("Interrumpido por error!", 0x1c);
        ExitCode = 1;              /* interrumpido formateo con error*/
      }
      SetIntVec( 0x1E, ViejDDPT );          /* restaurar DDPT antigua*/
    }
    else {
      mensaje("El formato no se puede usar\n  en la unidad especificada!", 0x1c);
      ExitCode = 2;                 /* unidad y formato incompatibles*/
    }
  } // endif(ActDriveType>0);
  else {
    mensaje("La unidad indicada no existe", 0x1c);
    ExitCode = 3;                                /* Unidad no existe*/
  }
  if(Archivo) fclose(Archivo);
  limpia();
  return ExitCode;
}
void GeneraCpy(BYTE *Buffer, Formatos fmt, PhysDataType PData, LogDataType  LData)
{
  int fb=0, sb=1, cara=0, pista, sector;
  for(pista=0; pista<80;pista++)
    for(sector=0; sector<21;sector++)
      SectToCpy[cara][pista]=0;
  for(pista=0; pista<PData.Pistas;pista++) {
    for(sector=0; sector<PData.Sectores*LData.Cluster;sector++) {
      if(Buffer[512*sb+fb]!=0)
        SectToCpy[cara][pista]=Buffer[512*sb+fb];
      if(++fb==512) {
        fb=0;
        ++sb;
      }
      if(++cara==PData.Caras) cara=0;
    }
  }
  SectToCpy[0][0]=1;
  pantalla_data(fmt,7,0);
}
BYTE ReadToFile(BYTE Drive,           // n£mero de unidad
                char *Filename,       // Copiar desde imagen
                Formatos fmt)
{
  BYTE Pista,                  // contador de bucle
       Cara,                   // contador de bucle
       Status;                 // valor de retorno der las funciones llamadas
  BYTE ActDriveType;           // tipo de la unidad de disq. actual
  PhysDataType PData;          // par metros de formato f¡sicos
  LogDataType  LData;          // par metros l¢gicos de formato

  pantalla_data(GetDriveType(DriveOrigen),'ú',0);
  pantalla_data(GetDriveType(DriveDestino),0,'ú');
  limpia(7,0, fmt,1);

  SectToCpy[0][0]=1;
  ActDriveType = GetDriveType( Drive );       // tipo de la unidad destino
  if(ActDriveType>0) {                        // ¨existe unidad?
    if(GetFormatParameter( fmt, ActDriveType, &PData, &LData )) {
//      pantalla_data(fmt,7,0);
      FILE *Archivo=fopen(Filename,"wb");
      if(!Archivo)                 // Si no se puede abrir el archivo regresa.
        return 1;
      buffer100[0]='G';
      buffer100[1]='M';
      buffer100[2]='B';
      buffer100[3]=LO(fmt);
      buffer100[4]=HI(fmt);
      buffer100[5]=PData.Pistas;
      buffer100[6]=PData.Caras;
      buffer100[7]=PData.Sectores;
      fwrite(buffer100,1,8, Archivo);
      /*-- leer disco pista a pista ----------------------------------*/
      strcpy(BufferName,Filename);
      limpia(7,0, fmt,1);
      music(2);
      sprintf(buffer100,"Leyendo %s",sdiskt[fmt]);
      mensaje(buffer100,0x1b);
      for(Pista=0; Pista<PData.Pistas; Pista++) {
        for(Cara=0; Cara<PData.Caras; Cara++) {
          if(_kbhit()) {
            char m=_getch();
            if(!m) _getch();
            if(m==27) {
              music(5);
              if(Archivo) fclose(Archivo);
              BufferName[0]='\0';
              limpia();
              return 2;
            }
          }
          Status = ReadTrack(Drive, Cara, Pista, 1, PData.Sectores, BufferPista);
          if(Status)                                 // ¨Error al escribir?
            TraduceError(Status);
          PrintEstado('ş', Pista, 9+Cara, 0x1a,2);
          if(Status==0x80) {
           mensaje("La unidad no responde.",0x1c);
           return 1;         // terminar procedimiento con error
          }
          if(Status>0) {            // error al formatear
            PrintEstadof('B', Pista, 2,Cara, 0x1C,3);
            mensaje("Sector defectuoso",0x1c);
          }
          else {
            BYTE *ptr=BufferPista;
            if(Pista==0&&Cara==0) GeneraCpy(ptr, fmt, PData, LData);
            PrintEstadof('R', Pista, 2,Cara, 0x1a,3);
            fwrite(BufferPista, 512, PData.Sectores, Archivo);
          }
        } // end Caras
      } // end Pistas
      if(Archivo) fclose(Archivo);
    }
  }
  limpia();
  return 0;                   // procedimiento finaliz¢ sin errores
}
int getstr()
{
  int mx, my;
  char m;
  BYTE acepta=0;
  unsigned long q=0;
  int x=0;
  char *ptr=buffer100;
  *ptr='\0';
  while(1) {
    q++;
    if(q<=0xffff) print('_',9+x,12,0x1f);
    else if(q<=0x1ffff) print(' ',9+x,12,0x1f);
    else q=0;
    if(mouseGetInfo(0,&mx,&my)) {
      if(my<10||my>14) break;
      else if(my==13&&mx>=20&&mx<=28) {
        acepta=1;
        break;
      }
      else if(my==13&&mx>=49&&mx<=58) {
        break;
      }
    }
    if(_kbhit()) {
      m=_getch();
      if(!m) _getch();
      if(m==13) {
        *ptr='\0';
        acepta=1;
        break;
      }
      else if(m==27) break;
      else if(m>=' ') {
        if(x<60) {
          *ptr++=upcase(m);
          print(m,9+(x++),12,0x1f);
        }
        else music(-1);
      }
      else if(m==8) {
        if(x>0) {
          print(' ',9+(x--),12,0x1f);
          print(' ',9+x,12,0x1f);
        }
        else music(-1);
      }
    }
  }
  return acepta;
}
void saveFile()
{
  BYTE acepta=0;
  BYTE status=0;
  mouseHide();
  Ventana(1,0); // leemos el contenido actual de la pantalla
  box(2,10,77,14,0x1f,0);
  print(" Escribe el nombre del archivo con el que desea guardar el buffer.        ",3,11,0x1b);
  print("                                                                          ",3,12,0x1f);
  print("                 [Aceptar]                    [Cancelar]                  ",3,13,0x1e);
  mouseShow();
  acepta=getstr();
  if(acepta) status=rename(BufferName, buffer100);
  mouseHide();
  Ventana(0); // escribimos el contenido anterior de la pantalla
  mouseShow();
  if(acepta) {
    if(status==0) {
      mensaje("Archivo guardado con ‚xito.",0x17);
      strcpy(BufferName, buffer100);
      limpia();
    }
    else mensaje("Error al guardar el archivo.",0x17);
  }
}
void openFile()
{
  BYTE acepta=0;
  BYTE status=1;
  BYTE pistas, cabezas;
  mouseHide();
  Ventana(1,0); // leemos el contenido actual de la pantalla
  box(2,10,77,14,0x1f,0);
  print(" Escribe el nombre del archivo que desea abrir.                           ",3,11,0x1b);
  print("                                                                          ",3,12,0x1f);
  print("                 [Aceptar]                    [Cancelar]                  ",3,13,0x1e);
  mouseShow();
  acepta=getstr();
  if(acepta) {
    char buf[10];
    FILE *archivo=fopen(buffer100,"rb");
    if(archivo) {
      fread(buf,1,10,archivo);
      fclose(archivo);
      if( !strncmp(buf,"GMB",3) ) {  // la cabecera del archivo es GMB?
        Formatos fmt=*((Formatos *)&buf[3]);
        if(fmt>0&&fmt<5) {
          pistas=buf[5];
          cabezas=buf[6];
          BYTE sectores=buf[7];
          if(fmt==f360&&pistas==40&&cabezas==2&&sectores==9) status=0;
          if(fmt==f720&&pistas==80&&cabezas==2&&sectores==9) status=0;
          if(fmt==f1200&&pistas==80&&cabezas==2&&sectores==15) status=0;
          if(fmt==f1440&&pistas==80&&cabezas==2&&sectores==18) status=0;
          if(status==0) Readfmt=fmt;
        }
      }
    }
  }
  mouseHide();
  Ventana(0); // escribimos el contenido anterior de la pantalla
  mouseShow();
  if(acepta) {
    if(status==0) {
      mensaje("Archivo abierto con ‚xito.",0x17);
      for(int p=0; p<pistas; p++)
        for(int c=0; c<cabezas; c++)
          PrintEstado('ş', p, 9+c, 0x1a,2);
      strcpy(BufferName, buffer100);
      limpia(0,4,Readfmt,1);
    }
    else mensaje("Error al abrir el archivo.",0x17);
  }
}
/**********************************************************************/
/*                         PROGRAMA PRINCIPAL                         */
/**********************************************************************/
void main() {
  Formatos fmt;
  mouseHide();
  char state[6];
  FILE *arch;
  arch=fopen("SDCOPY.CFG","rb");
  if(arch) {
    fread(state,1,6,arch);
    fclose(arch);
    DriveOrigen =state[0];
    DriveDestino=state[1];
    Verify      =state[2];
    CFAT        =state[3];
    SFormat     =state[4];
    SFX         =state[5];
  } /**/
  pantalla();
  if(mouseInit()) mensaje("Rat¢n inicializado con ‚xito.",0x17);
  else mensaje("No se encuentra un rat¢n.",0x17);

  BYTE Leido=GetDriveType(0);
  if(Leido) sprintf(buffer100,"Drive A: detectado (%s)",sdiskt[Leido]);
  else      sprintf(buffer100,"Drive A: No detectado.");
  mensaje(buffer100,0x17);

  Leido=GetDriveType(1);
  if(Leido) sprintf(buffer100,"Drive B: detectado (%s)",sdiskt[Leido]);
  else      sprintf(buffer100,"Drive B: No detectado.");
  mensaje(buffer100,0x17);
  music(4);

  mouseShow();

  char m, n, entra=0;
  int mx, my, sy=-1;
  while(1) {
    if(mouseGetInfo(0, &mx, &my)) {
      if(mx>=0&&mx<=43&&my>=1&&my<=7) {
        entra=1;
        m='L'; // forzar a leer
      }
      else if(mx>=0&&mx<=43&&my>=14&&my<=20) {
        entra=1;
        m='E'; // forzar a escribir
      }
      else if(mx>=45&&mx<=62&&my>=2&&my<=11) {
        sy=-1;
        if(my<=9) sy=my-2;
        else if(my==11) sy=8;
      }
      else if(mx>=63&&mx<=78&&my>=2&&my<=11) {
        sy=-1;
        if(my<=6) sy=my+7;
        else if(my==11) sy=14;
      }
    }
    if(sy!=-1) {
      ActMenu=sy;
      mouseHide();
      PintaMenu(ActMenu);
      mouseShow();
      sy=-1;
      entra=1;
      m=13; // forzar a ejecutar
    }
    if(_kbhit()||entra) {
      if(entra==0) {
        m=_getch();
        if(!m) n=_getch();
      }
      if(m) {
        n=upcase(m);
        switch(n) {
          case 'L': ActMenu=0; m=13; break;
          case 'E': ActMenu=1; m=13; break;
          case 'V': ActMenu=2; m=13; break;
          case 'R': ActMenu=3; m=13; break;
          case 'F': ActMenu=4; m=13; break;
          case 'S': ActMenu=5; m=13; break;
          case 'A': ActMenu=6; m=13; break;
          case 'C': ActMenu=7; m=13; break;
          case 'O': ActMenu=9; m=13; break;
          case 'D': ActMenu=10;m=13;  break;
          case 'U': ActMenu=11;m=13;  break;
          case 'T': ActMenu=12;m=13;  break;
          case 'M': ActMenu=13;m=13;  break;
          case 'N': ActMenu=14;m=13;  break;
        }
        mouseHide();
        PintaMenu(ActMenu);
        mouseShow();
      }
      entra=0;
      if(!m) {
        if(n==72) { //arriba
          if(ActMenu>8) { if(--ActMenu<9) ActMenu=14; }
          else { if(--ActMenu<0) ActMenu=8; }

        }
        else if(n==80) { //abajo
          if(ActMenu>8) { if(++ActMenu>14) ActMenu=9; }
          else { if(++ActMenu>8) ActMenu=0; }
        }
        else if(n==75||n==77) { //izq. o der.
          switch(ActMenu) {
            case 0 : ActMenu=9; break;
            case 1 : ActMenu=10; break;
            case 2 : ActMenu=11; break;
            case 3 : ActMenu=12; break;
            case 4 : ActMenu=13; break;
            case 5 : ActMenu=13; break;
            case 6 : ActMenu=13; break;
            case 7 : ActMenu=14; break;
            case 8 : ActMenu=14; break;
            case 9 : ActMenu=0; break;
            case 10: ActMenu=1; break;
            case 11: ActMenu=2; break;
            case 12: ActMenu=3; break;
            case 13: ActMenu=4; break;
            case 14: ActMenu=8; break;
          }
        }
      }
      else if(m==27) break;
      else if(m==13) {
        if(ActMenu==8) break;
        switch(ActMenu) {
          case 5 : // Se Presiono ENTER en escribir archivo:
                 if(BufferName[0]=='\0') {
                   mensaje("El buffer est  vacio!", 0x1c);
                   music(5);
                   break;
                 }
                 saveFile();
                 break;
          case 6 : // Se Presiono ENTER en abrir archivo:
                 openFile();
                 break;
          case 7 : // Se Presiono ENTER en Acerca de...:
                 mouseHide();
                 Ventana(1,0x1f); // leemos el contenido actual de la pantalla
                 box(0,0,79,24,0x1f,0);
                 print("INSTITUTO TECNOLOGICO DE MORELIA",10,6,0x1e);
                 print("Arquitectura de computadoras II",10,8,0x1f);
                 print("Programador: Germ n M‚ndez Bravo",10,9,0x1a);
                 print("Sexto semestre de Ingenier¡a en Sistemas Computacionales",10,10,0x1f);
                 print("Copiador de discos flexibles (disquetes) mediante el uso",10,12,0x1f);
                 print("de imagenes de buffer para aumentar la velocidad del",10,13,0x1f);
                 print("copiado. Programado en Borland C/C++ v3.1 y Turbo Assembler 5",10,14,0x1f);
                 print("Todas las primitivas utilizadas estan hechas en ensamblador.",10,15,0x1f);
                 mouseShow();
                 while(!mouseGetInfo(0,&mx,&my)) if(_kbhit()) { if(!_getch()) _getch(); break; }
                 mouseHide();
                 Ventana(0); // escribimos el contenido anterior de la pantalla
                 mouseShow();
                 break;
          case 0 : // Se Presiono ENTER en Leer del disco origen:
                 fmt=Formato(DriveOrigen);
                 pantalla_data(fmt,'ú','ú');
                 ReadToFile(DriveOrigen,"FC.$$$", fmt);
                 Readfmt=fmt;
                 break;
          case 1 : // Se Presiono ENTER en Escribir el disco destino:
                 if(BufferName[0]=='\0') {
                   mensaje("El buffer est  vacio!", 0x1c);
                   music(5);
                   break;
                 }
                 fmt=Readfmt;
                 CopyFormat(DriveDestino, BufferName, fmt, TRUE);
                 break;
          case 9 : //Cambiar origen
                 if(++DriveOrigen>1) DriveOrigen=0;
                 limpia();
                 break;
          case 10: //Cambiar destino
                 if(++DriveDestino>1) DriveDestino=0;
                 limpia();
                 break;
          case 11: //Cambiar verificacion
                 if(++Verify>1) Verify=0;
                 break;
          case 12: //Cambiar Chequeo del FAT
                 if(++CFAT>1) CFAT=0;
                 break;
          case 13: //Cambiar formateo
                 if(++SFormat>1) SFormat=0;
                 break;
          case 14: //Cambiar (apaga/enciende) sonidos
                 if(++SFX>1) SFX=0;
                 break;
          case 2 : // Se Presiono ENTER en Verificar disco destino:
                 fmt=Formato(DriveDestino);
                 pantalla_data(fmt,'ú','ú');
                 JustVerify=2;
                 VerifyDisk(DriveDestino, fmt);
                 JustVerify=0;
                 break;
          case 3 : // Se Presiono ENTER en Verificar disco origen:
                 fmt=Formato(DriveOrigen);
                 pantalla_data(fmt,'ú','ú');
                 JustVerify=1;
                 VerifyDisk(DriveOrigen, fmt);
                 JustVerify=0;
                 break;
          case 4 : // Se Presiono ENTER en Formatear destino:
                 ActMenu=0;
                 mouseHide();
                 PintaMenu2(ActMenu);
                 mouseShow();
                 while(1) {
                   if(mouseGetInfo(0, &mx, &my)) {
                     if(mx>=45&&mx<=62&&my>=2&&my<=6) {
                       sy=-1;
                       sy=my-2;
                     }
                     else {
                       entra=1;
                       m=27;
                     }
                   }
                   if(sy!=-1) {
                     ActMenu=sy;
                     mouseHide();
                     PintaMenu2(ActMenu);
                     mouseShow();
                     sy=-1;
                     entra=1;
                     m=13; // forzar a ejecutar
                   }
                   if(_kbhit()||entra) {
                     if(entra==0) {
                       m=_getch();
                       if(!m) n=_getch();
                     }
                     entra=0;
                     if(m) {
                       n=upcase(m);
                       switch(n) {
                         case '1': ActMenu=0; m=13; break;
                         case '2': ActMenu=1; m=13; break;
                         case '3': ActMenu=2; m=13; break;
                         case '4': ActMenu=3; m=13; break;
                       }
                       mouseHide();
                       PintaMenu2(ActMenu);
                       mouseShow();
                     }
                     if(!m) {
                       if(n==72) { //arriba
                         if(--ActMenu<0) ActMenu=4;

                       }
                       else if(n==80) { //abajo
                         if(++ActMenu>4) ActMenu=0;
                       }
                       mouseHide();
                       PintaMenu2(ActMenu);
                       mouseShow();
                     }
                     else if(m==27) {
                       fmt=Bad;
                       break;
                     }
                     else if(m==13) {
                       fmt=ActMenu+1;
                       if(fmt==5) fmt=Bad;
                       break;
                     }
                   }
                 }
                 JustFormat=1;
                 if(fmt!=Bad)
                   CopyFormat(DriveDestino, 0, fmt, TRUE);
                 JustFormat=0;
                 ActMenu=0;
                 mouseGetInfo(0,&mx,&my);
                 break;
        }
      }
      mouseHide();
      PintaMenu(ActMenu);
      mouseShow();
    }
  }
  unlink("FC.$$$");
  arch=fopen("SDCOPY.CFG","wb");
  if(arch) {
    state[0]=DriveOrigen;
    state[1]=DriveDestino;
    state[2]=Verify;
    state[3]=CFAT;
    state[4]=SFormat;
    state[5]=SFX;
    fwrite(state,1,6,arch);
    fclose(arch);
  }
  mouseHide();
  cls(7);
}