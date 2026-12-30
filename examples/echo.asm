; sends back everything you type

console = 0

loop:   wait            ; crossing = the next key
        send console
        jmp loop
