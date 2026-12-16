	.section .rodata
	.balign 4
	.global asSound
asSound:
	.incbin "sound.bin"
	.balign 4
	.global asRooms
asRooms:
	.incbin "rooms.bin"
	.balign 4
