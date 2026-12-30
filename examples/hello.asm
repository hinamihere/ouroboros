; prints Hello, world!

console = 0

start:  lit hello       ; crossing = where the string is
        call print
.idle:  wait
        jmp .idle

print:  turn a, 1       ; keep the way back
        get b:1         ; crossing = where the string is
.next:  turn a, 1       ; set that place aside in a:1
        get a:1
        load            ; crossing = the letter at that place
        jnz .show       ; not the 0 at the end? show it
        turn a, -2      ; crossing = the way back
        ret
.show:  send console
        turn b, -1      ; undo the turn that send made
        turn a, -1      ; crossing = the place again
        add 1           ; move to the next letter
        jmp .next

hello:  str "Hello, world!\n"
