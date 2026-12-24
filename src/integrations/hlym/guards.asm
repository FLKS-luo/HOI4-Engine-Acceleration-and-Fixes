option casemap:none
EXTERN hq126_original:QWORD
EXTERN hq126_skip:QWORD
EXTERN HQ126Decide:PROC
.code
PUBLIC HQ126Damage
HQ126Damage PROC FRAME
 sub rsp,0C0h
 .allocstack 0C0h
 .endprolog
 mov [rsp+32],rax
 mov [rsp+40],rcx
 mov [rsp+48],rdx
 mov [rsp+56],r8
 mov [rsp+64],r9
 mov [rsp+72],r10
 mov [rsp+80],r11
 movdqu [rsp+96],xmm0
 movdqu [rsp+112],xmm1
 movdqu [rsp+128],xmm2
 movdqu [rsp+144],xmm3
 movdqu [rsp+160],xmm4
 movdqu [rsp+176],xmm5
 mov ecx,0
 mov rdx,r13
 mov r8,rdi
 mov r9,rsi
 call HQ126Decide
 test al,al
 movdqu xmm5,[rsp+176]
 movdqu xmm4,[rsp+160]
 movdqu xmm3,[rsp+144]
 movdqu xmm2,[rsp+128]
 movdqu xmm1,[rsp+112]
 movdqu xmm0,[rsp+96]
 mov r11,[rsp+80]
 mov r10,[rsp+72]
 mov r9,[rsp+64]
 mov r8,[rsp+56]
 mov rdx,[rsp+48]
 mov rcx,[rsp+40]
 mov rax,[rsp+32]
 jnz skipDamage
 add rsp,0C0h
 jmp QWORD PTR [hq126_original+0]
skipDamage:
 add rsp,0C0h
 jmp QWORD PTR [hq126_skip+0]
HQ126Damage ENDP
PUBLIC HQ126Units
HQ126Units PROC FRAME
 sub rsp,0C0h
 .allocstack 0C0h
 .endprolog
 mov [rsp+32],rax
 mov [rsp+40],rcx
 mov [rsp+48],rdx
 mov [rsp+56],r8
 mov [rsp+64],r9
 mov [rsp+72],r10
 mov [rsp+80],r11
 movdqu [rsp+96],xmm0
 movdqu [rsp+112],xmm1
 movdqu [rsp+128],xmm2
 movdqu [rsp+144],xmm3
 movdqu [rsp+160],xmm4
 movdqu [rsp+176],xmm5
 mov ecx,2
 test r14,r14
 jle ratios182
 mov ecx,6
 mov rax,rsi
 or rax,rbx
 or rax,rdi
 jz ratios182
 mov ecx,7
ratios182:
 mov edx,[rbp+1f8h]
 mov r8d,[rbp+200h]
 ; Evaluated ratios at the HQ133 site; RDI holds the separate stockpile ratio.
 mov r9,r14
 or r9,rsi
 or r9,rbx
 call HQ126Decide
 test al,al
 movdqu xmm5,[rsp+176]
 movdqu xmm4,[rsp+160]
 movdqu xmm3,[rsp+144]
 movdqu xmm2,[rsp+128]
 movdqu xmm1,[rsp+112]
 movdqu xmm0,[rsp+96]
 mov r11,[rsp+80]
 mov r10,[rsp+72]
 mov r9,[rsp+64]
 mov r8,[rsp+56]
 mov rdx,[rsp+48]
 mov rcx,[rsp+40]
 mov rax,[rsp+32]
 jnz skipUnits
 add rsp,0C0h
 jmp QWORD PTR [hq126_original+16]
skipUnits:
 add rsp,0C0h
 jmp QWORD PTR [hq126_skip+16]
HQ126Units ENDP
END
