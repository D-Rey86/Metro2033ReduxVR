; Exact-build observer for Metro's matrix-uniform replay. RBX is Metro's
; post-payload cursor at return842FA5; capture it before C++ can reuse RBX.
; Arguments and native shader constants pass through unchanged.
EXTERN MetroNextGenTemporalObserver:PROC
EXTERN MetroNextGenUniformTrampoline:QWORD
.code
PUBLIC MetroNextGenUniformBridge
MetroNextGenUniformBridge PROC
    cmp dl, 61
    je ObservePreviousView
    jmp QWORD PTR [MetroNextGenUniformTrampoline]
MetroNextGenUniformBridge ENDP
ObservePreviousView PROC FRAME
    sub rsp, 58h
    .allocstack 58h
    .endprolog
    mov [rsp+30h], rcx
    mov [rsp+38h], rdx
    mov [rsp+40h], r8
    mov rax, [rsp+58h]
    mov [rsp+20h], rax
    mov r9, rbx
    call MetroNextGenTemporalObserver
    mov rcx, [rsp+30h]
    mov rdx, [rsp+38h]
    mov r8, [rsp+40h]
    add rsp, 58h
    jmp QWORD PTR [MetroNextGenUniformTrampoline]
ObservePreviousView ENDP
END
