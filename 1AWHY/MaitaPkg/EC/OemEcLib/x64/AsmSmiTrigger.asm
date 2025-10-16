.code
;Refer:
;http://www.sciencezero.org/index.php?title=How_to_write_x64_assembly_functions_in_Visual_C%2B%2B
;
;------------------------------------------------------------------------------
;  VOID
;  EFIAPI
;  AsmSmiDmiEditTrigger (
;    IN   UINT16  sub_func    ; DmiEdit sub function. 0x50, 0x51, 0x52
;    IN   UINT32  reg_ecx,    ; x64 high 32-bit address
;    IN   UINT32  reg_edx,    ; x64 low 32-bit address
;    )
;------------------------------------------------------------------------------
AsmSmiDmiEditTrigger PROC
  push rax
  push rbx
  push rcx
  push rdx

  mov ax, cx
  mov ecx, edx            ;ecx is high address
  mov ebx, r8d

  mov dx, 0b2h            ;B2h is Intel SW SMI command port

  out dx, ax              ;Trigger SW SMI

  pop rdx
  pop rcx
  pop rbx
  pop rax
  ret
AsmSmiDmiEditTrigger endp
END

