.arm
.text
.global _start

_start:
    b main                  @ Punto de entrada en 0x08000000
    .space 188              @ Espacio reservado para la cabecera de GBA (192 bytes en total)

main:
    mov r0, #0x04000000

loop:
    b loop                  @ Bucle infinito
