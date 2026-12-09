@ ScePafGraphics imports for wave.cpp, generated with vita-libs-gen-2 from
@ VitaSDK's db (360/ScePaf.yml): the paf component's stubs don't have them.
@ Weak (0x8), like the rest of our ScePaf imports: paf loads after *main starts.
.arch armv7a

.section .vitalink.fstubs.ScePafGraphics,"ax",%progbits
	.align 4
	.global scePafGraphicsUpdateCurrentWave
	.type scePafGraphicsUpdateCurrentWave, %function
scePafGraphicsUpdateCurrentWave:
	.word 0x00000008
	.word 0xA070D6A7
	.word 0x2E30F1B5
	.align 4

.section .vitalink.vstubs.ScePafGraphics,"",%progbits
	.align 4
	.global scePafGraphicsCurrentWave
	.type scePafGraphicsCurrentWave, %object
scePafGraphicsCurrentWave:
	.word 0x00000008
	.word 0xA070D6A7
	.word 0xE71DB07B
	.align 4
