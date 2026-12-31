INCLUDE CommonMacros.inc
.DATA
extern g_ReduceInputLatencyPace_ReturnAddr:QWORD
extern g_ReduceInputLatencyPace_Call:QWORD
extern g_ReduceInputLatencyRender_Ctx:QWORD
extern g_ReduceInputLatencyRender_FrameCall:QWORD
extern g_ReduceInputLatencyRender_TickCall:QWORD
extern g_ReduceInputLatencyRender_LoopTopAddr:QWORD

.CODE
ReduceInputLatencyPaceDetour PROC
    sub rsp, 20h ; Reserving shadow-space for the call
    call qword ptr [g_ReduceInputLatencyPace_Call]
    add rsp, 20h

    jmp qword ptr [g_ReduceInputLatencyPace_ReturnAddr]

ReduceInputLatencyPaceDetour ENDP

ReduceInputLatencyRenderDetour PROC
    mov rcx, qword ptr [g_ReduceInputLatencyRender_Ctx]
    sub rsp, 20h ; Reserving shadow-space for the calls
    call qword ptr [g_ReduceInputLatencyRender_FrameCall]
    call qword ptr [g_ReduceInputLatencyRender_TickCall]
    add rsp, 20h

    jmp qword ptr [g_ReduceInputLatencyRender_LoopTopAddr]

ReduceInputLatencyRenderDetour ENDP

END
