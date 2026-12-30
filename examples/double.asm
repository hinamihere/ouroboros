; sends the letter A

console = 0

start:  lit 21
        call double     ; crossing = 42
        add 23          ; 65 is 'A'
        send console
.idle:  wait
        jmp .idle

double: turn a, 1       ; keep the way back
        get b:1         ; the number we were given
        add b:1
        sto b:1         ; the answer goes here
        turn a, -1      ; crossing = the way back
        ret
