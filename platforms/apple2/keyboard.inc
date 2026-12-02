; keyboard.inc - key codes returned by kbd_read (Apple II keyboard.s)
;
; The same codes as on the MPF-II (platforms/mpf2/keyboard.inc), so the C
; game reads both machines alike: printable keys give their ASCII code
; (letters upper case), special keys the Apple II codes without bit 7.

KEY_LEFT   = $08
KEY_RIGHT  = $15
KEY_DOWN   = $0A
KEY_UP     = $0B
KEY_RETURN = $0D
