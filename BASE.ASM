; Por Germ n M‚ndez Bravo. Copyright(C) 2000. todos los derechos reservados
;-------------------------------------------------------------------------
; BASE.ASM
; Funciones hechas para ser llamadas desde C en modelo SMALL
; contiene todas las primitivas necesarias para el proyecto de
; Arquitectura de Computadoras II, incluyendo entradas y salidas
; de teclado-raton/video y utilizacion del disco duro y disquetes
; por medio de archivos y por medio de lectura/escritura fisica por
; medio de uso de sectores, pistas, caras y clusters.
;-------------------------------------------------------------------------
         DOSSEG
         .MODEL  COMPACT
         .CODE
         PUBLIC  _GetDriveType
         PUBLIC  _mouseInit
         PUBLIC  _mouseShow
         PUBLIC  _mouseHide
         PUBLIC  _mouseGetInfo
         PUBLIC  _scrollup
         PUBLIC  _DiskReset
         PUBLIC  _DiskPrepare
         PUBLIC  _track_format
         PUBLIC  _track_verify
         PUBLIC  _track_write
         PUBLIC  _track_read
         PUBLIC  _print
         PUBLIC  __kbhit
         PUBLIC  __getch
         PUBLIC  __gotoxy

NO_DRIVE  EQU  0
DD_525    EQU  1
DD_35     EQU  2
HD_525    EQU  3
HD_35     EQU  4

;/*Ä[Prototipos]ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
;³ GetDriveType : obtiene el tipo de una ud. de disquetes               ³
;³ Entrada      : DRIVE = n£mero de unidad                              ³
;³ Salida       : c¢digo de ud. como constante (DD_525, HD_525 etc.)    ³
;\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
;-------------------------------------------------------------------------
; Function prototipo:
;       extern unsigned int LineCount(char * near StringToCount,
;              unsigned int near * CharacterCountPtr);
; Entrada:
;       char near * StringToCount: pointer to the string on which a
;       line count is to be performed
;
;       unsigned int near * CharacterCountPtr: pointer to the
;                int variable in which the character count is to be stored
;
_GetDriveType PROC
         push    bp         ; Obtenemos el stackframe
         mov     bp,sp      ;
         push    es
         push    di
          mov     dl, [bp+4] ;
          mov     ah, 8      ;
          int     13h        ; Llamamos al servicio 8 de la int 13h

          jnc     GDT_1
          mov     al, NO_DRIVE
         pop     di
         pop     es
         pop     bp
         ret
       GDT_1:
          mov     al, bl
         pop     di
         pop     es
         pop     bp
         ret
_GetDriveType ENDP

;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" int __cdecl mouseInit();
; Entrada: Ninguna
; Salida:  Regresa el estado del raton
_mouseInit    PROC
         xor     ax, ax
         int     33h
         ret
_mouseInit    ENDP

;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" void __cdecl mouseShow();
; Entrada: Ninguna
; Salida:  Regresa el estado del raton
_mouseShow    PROC
         mov     ax, 1
         int     33h
         ret
_mouseShow    ENDP

;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" void __cdecl mouseHide();
; Entrada: Ninguna
; Salida:  Regresa el estado del raton
_mouseHide    PROC
         mov     ax, 2
         int     33h
         ret
_mouseHide    ENDP

;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" int __cdecl mouseGetInfo(int boton, int far *x, int far *y);
; Entrada: Ninguna
; Salida:  Regresa el estado del raton
_mouseGetInfo PROC
         push    bp         ; Obtenemos el stackframe
         mov     bp,sp      ;
         push    ds

         mov     ax, 5
         mov     bx, [bp+4]   ; boton
         int     33h
         push    bx

         mov     ax, word ptr [bp+8]  ; segmento de x
         mov     ds, ax
         mov     bx, word ptr [bp+6]  ; offset de x
         shr     cx, 3
         mov     word ptr [bx], cx    ; escribimos el nuevo valor

         mov     ax, word ptr [bp+12] ; segmento de y
         mov     ds, ax
         mov     bx, word ptr [bp+10]  ; offset de y
         shr     dx, 3
         mov     word ptr [bx], dx    ; escribimos el nuevo valor

         pop     ax
         pop     ds
         pop     bp
         ret
_mouseGetInfo ENDP
;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" void __cdecl scrollup(int x1, int y1, int x2, int y2, int l, char att);
_scrollup     PROC
         push    bp
         mov     bp, sp
         mov     ah, 6
         mov     al, [bp+12]
         mov     ch, [bp+6]
         mov     cl, [bp+4]
         mov     dh, [bp+10]
         mov     dl, [bp+8]
         mov     bh, [bp+14]
         int     10h
         pop     bp
         ret
_scrollup     ENDP
;/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
;³ DiskReset : Disk-Reset en todas las unidades                         ³
;³ Entrada   : ninguna                                                  ³
;³ Salida    : no tiene                                                 ³
;³ Info      : Independientemente del n£mero de unidad cargado en DL    ³
;³             se realiza el reset en todas las unidades de             ³
;³             disquete                                                 ³
;\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" BYTE __cdecl DiskReset(void);

_DiskReset    PROC
         xor     ax, ax          ; N§ de func. para llamada de interr.
         xor     dl, dl          ; Unidad a: (ver Info)
         int     13h             ; Llamada interr.
         mov     al, ah
         ret
_DiskReset    ENDP

;/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
;³ DiskPrepare: prepara la unidad, ajusta la tasa de transferencia      ³
;³              de datos                                                ³
;³ Entrada    : DRIVE = n£mero de unidad                                ³
;³              PDATA = Tabla con los par metros f¡sicos                ³
;³ Salida     : ninguna                                                 ³
;\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" void __cdecl DiskPrepare( BYTE Drive, PhysDataType PData );
_DiskPrepare  PROC
         push    bp
         mov     bp, sp
         push    es
         push    di
          mov     ah, 18h         ; N§ de func. para llamada de interr.
          mov     ch, [bp+7]      ;
          dec     ch              ; n§ de pistas por cara
          mov     cl, [bp+8]      ; n§ sectores por pista
          mov     dl, [bp+4]      ; n§ de unidad
          int     13h             ; Llamada interr.
         pop     di
         pop     es
         pop     bp
         ret
_DiskPrepare  ENDP

;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" BYTE __cdecl track_format(BYTE Unidad, BYTE Pista, BYTE Cara, BYTE Sectores, void far *buffer);
_track_format PROC
         push    bp
         mov     bp, sp
         push    es
         mov     ah, 5            ; N§ de func. para llamada de interr.
         mov     al, [bp+10]      ; n§ sectores por pista
         mov     bx, [bp+14]      ;
         mov     es, bx           ; direcc. de segmento
         mov     bx, [bp+12]      ; direcc. de offset del buffer
         mov     dh, [bp+8]       ; n§ de la cara
         mov     dl, [bp+4]       ; n£mero de unidad
         mov     ch, [bp+6]       ; n§ de la pista
         int     13h              ; Llamar interrupci¢n BIOS
         jnc     tf1              ; ¨Error?
         push    ax
         call    _DiskReset       ;   si, resetea las unidades
         pop     ax
       tf1:
         mov     al, ah
         pop     es
         pop     bp
         ret
_track_format ENDP

;-------------------------------------------------------------------------
; Function prototipo:
;       extern "C" BYTE __cdecl track_verify(BYTE Unidad, BYTE Pista, BYTE Cara, BYTE Sectores, void far *buffer);
_track_verify PROC
         push    bp
         mov     bp, sp
         push    es
         mov     ax, [bp+14]      ; direcc. de segmento
         mov     es, ax
         mov     ah, 4            ; N§ de func. para llamada de interr.
         mov     al, [bp+10]      ; n§ sectores por pista
         mov     bx, [bp+12]      ; direcc. de offset del buffer
         mov     dh, [bp+8]       ; n§ de la cara
         mov     dl, [bp+4]       ; n£mero de unidad
         mov     ch, [bp+6]       ; n§ de la pista
         mov     cl, 1            ; inicio en sector 1
         int     13h              ; Llamar interrupci¢n BIOS
         jnc     tv1              ; ¨Error?
         push    ax
         call    _DiskReset       ;   si, resetea las unidades
         pop     ax
       tv1:
         mov     al, ah
         pop     es
         pop     bp
         ret
_track_verify ENDP

;/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
;³ track_read: Leer pista                                               ³
;³ Entrada   : ver abajo                                                ³
;³ Salida    : c¢digo de error (0=OK)                                   ³
;\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
; Funcion prototipo:
; extern "C"
; BYTE __cdecl track_read( BYTE Unidad,              // n£mero de unidad
;                          BYTE Cara,                // n§ de cara
;                          BYTE Pista,               // n§ de pista
;                          BYTE Start,               // comenzar en sector
;                          BYTE Sectores,            // n§ sectores por pista
;                          void far *Datos );        // puntero a campo de datos
_track_read   PROC
         push    bp
         mov     bp, sp
         push    es
         mov     ah, 2
         jmp     track_rw
_track_read   ENDP

;/*ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ\
;³ track_write: Escribir pista                                          ³
;³ Entrada    : ver abajo                                               ³
;³ Salida     : c¢digo de error (0=OK)                                  ³
;\ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ*/
; Funcion prototipo:
; extern "C"
; BYTE __cdecl track_write( BYTE Unidad,             // n£mero de unidad
;                           BYTE Cara,               // n§ de cara
;                           BYTE Pista,              // n§ de pista
;                           BYTE Start,              // comenzar en sector
;                           BYTE Sectores,           // n§ sectores por pista
;                           void far *Datos );        // puntero a campo de datos
_track_write  PROC
         push    bp
         mov     bp, sp
         push    es
         mov     ah, 3
         jmp     track_rw
_track_write  ENDP
; complemento de read_track y write_track
track_rw PROC
         mov     al, [bp+12]             ; n§ sectores por pista
         mov     ch, [bp+8]              ; n§ de la pista
         mov     cl, [bp+10]             ; comenzar en sector
         mov     dl, [bp+4]              ; n£mero de unidad
         mov     dh, [bp+6]              ; n§ de cara
         mov     bx, [bp+16]             ;
         mov     es, bx                  ;direcc. de segmento
         mov     bx, [bp+14]             ; direcc. de offset del buffer
         int     13h
         jnc     trw1
         push    ax
         call    _DiskReset       ;   si, resetea las unidades
         pop     ax
       trw1:
         mov     al, ah
         pop     es
         pop     bp
         ret
track_rw ENDP

; Funcion prototipo:
; extern "C" void __cdecl print(char c, int x, int y, char atributo)
_print   PROC
         push    bp
         mov     bp, sp
         push    es
          mov     ax, 0b800h      ; el segmento de la memoria de video es B800h
          mov     es, ax
          mov     bx, [bp+8]      ; BX = y
          mov     cx, bx          ;
          shl     bx, 4           ; BX=y*80
          shl     cx, 6           ;
          add     bx, cx          ;
          add     bx, [bp+6]      ; BX=(y*80)+x
          shl     bx, 1           ; BX=((y*80)+x)*2
          mov     al, [bp+4]      ;
          mov     es:[bx], al     ; escribimos caracter
          mov     al, [bp+10]     ;
          mov     es:[bx+1], al   ; escribimos atributo
         pop     es
         pop     bp
         ret
_print   ENDP

; Funcion prototipo:
; extern "C" int __cdecl _kbhit()
__kbhit  PROC
         push    es
          mov     ax, 40h
          mov     es, ax
          xor     ax, ax
          mov     bx, es:[1ah]   ; direccion de la cabeza
          mov     cx, es:[1ch]   ; direccion de la cola
          cmp     bx, cx
          je      nada           ; hay teclas esperando?
          inc     ax             ;   si, incrementa AX
        nada:
         pop     es
         ret
__kbhit  ENDP

; Funcion prototipo:
; extern "C" char __cdecl _getch();
__getch  PROC
         mov     ah, 7
         int     21h
         ret
__getch  ENDP

; Funcion prototipo:
; extern "C" void __cdecl _gotoxy(int x, int y);
__gotoxy PROC
         push    bp
         mov     bp, sp
          mov     ah, 2
          mov     dl, [bp+4]
          mov     dh, [bp+6]
          xor     bh, bh
          int     10h
         pop     bp
         ret
__gotoxy ENDP

         END
