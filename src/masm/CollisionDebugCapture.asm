INCLUDE CommonMacros.inc

.DATA
EXTERN g_CollisionDebugCapture_DisabledAddr:QWORD
EXTERN g_CollisionDebugCapture_EnabledAddr:QWORD
EXTERN g_CollisionDebugCaptureCall:QWORD

.CODE
CollisionDebugCaptureDetour PROC
	; dmc3.exe+5BB68 - 48 8B 48 30 - mov rcx,[rax+30h]
	; dmc3.exe+5BB6C - 80 B9 C6 00 00 00 00 - cmp byte ptr [rcx+0C6h],0
	; dmc3.exe+5BB73 - 75 50 - jne dmc3.exe+5BBC5
	mov rcx, qword ptr [rax+30h]
	cmp byte ptr [rcx+0C6h], 0
	jne Disabled

	PushAllRegsAndXmm
	mov rcx, rbx
	mov edx, 1
	sub rsp, 20h
	call qword ptr [g_CollisionDebugCaptureCall]
	add rsp, 20h
	PopAllRegsAndXmm
	mov rcx, qword ptr [rax+30h]
	cmp byte ptr [rcx+0C6h], 0
	jmp qword ptr [g_CollisionDebugCapture_EnabledAddr]

Disabled:
	PushAllRegsAndXmm
	mov rcx, rbx
	xor edx, edx
	sub rsp, 20h
	call qword ptr [g_CollisionDebugCaptureCall]
	add rsp, 20h
	PopAllRegsAndXmm
	mov rcx, qword ptr [rax+30h]
	cmp byte ptr [rcx+0C6h], 0
	jmp qword ptr [g_CollisionDebugCapture_DisabledAddr]
CollisionDebugCaptureDetour ENDP

END
