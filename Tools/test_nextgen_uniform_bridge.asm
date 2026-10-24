EXTERN MetroNextGenUniformBridge:PROC
.code
PUBLIC TestMetroUniformBridge
PUBLIC MetroTestUniformReturn
TestMetroUniformBridge PROC FRAME
    push rbx
    .pushreg rbx
    sub rsp, 20h
    .allocstack 20h
    .endprolog
    mov rbx, r9
    call MetroNextGenUniformBridge
MetroTestUniformReturn LABEL BYTE
    add rsp, 20h
    pop rbx
    ret
TestMetroUniformBridge ENDP
END
