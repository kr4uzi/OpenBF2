

Disassembly of section .plt:

0804dfd0 <_ZNKSs7compareEjjRKSs@plt-0x10>:
 804dfd0:	ff 35 9c 49 98 08    	pushl  0x898499c
 804dfd6:	ff 25 a0 49 98 08    	jmp    *0x89849a0
 804dfdc:	00 00                	add    %al,(%eax)
	...

0804dfe0 <_ZNKSs7compareEjjRKSs@plt>:
 804dfe0:	ff 25 a4 49 98 08    	jmp    *0x89849a4
 804dfe6:	68 00 00 00 00       	push   $0x0
 804dfeb:	e9 e0 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804dff0 <strncasecmp@plt>:
 804dff0:	ff 25 a8 49 98 08    	jmp    *0x89849a8
 804dff6:	68 08 00 00 00       	push   $0x8
 804dffb:	e9 d0 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e000 <rename@plt>:
 804e000:	ff 25 ac 49 98 08    	jmp    *0x89849ac
 804e006:	68 10 00 00 00       	push   $0x10
 804e00b:	e9 c0 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e010 <__libc_start_main@plt>:
 804e010:	ff 25 b0 49 98 08    	jmp    *0x89849b0
 804e016:	68 18 00 00 00       	push   $0x18
 804e01b:	e9 b0 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e020 <time@plt>:
 804e020:	ff 25 b4 49 98 08    	jmp    *0x89849b4
 804e026:	68 20 00 00 00       	push   $0x20
 804e02b:	e9 a0 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e030 <listen@plt>:
 804e030:	ff 25 b8 49 98 08    	jmp    *0x89849b8
 804e036:	68 28 00 00 00       	push   $0x28
 804e03b:	e9 90 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e040 <_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_c@plt>:
 804e040:	ff 25 bc 49 98 08    	jmp    *0x89849bc
 804e046:	68 30 00 00 00       	push   $0x30
 804e04b:	e9 80 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e050 <__udivdi3@plt>:
 804e050:	ff 25 c0 49 98 08    	jmp    *0x89849c0
 804e056:	68 38 00 00 00       	push   $0x38
 804e05b:	e9 70 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e060 <tanf@plt>:
 804e060:	ff 25 c4 49 98 08    	jmp    *0x89849c4
 804e066:	68 40 00 00 00       	push   $0x40
 804e06b:	e9 60 ff ff ff       	jmp    804dfd0 <_init+0x30>

0804e070 <intrflush@plt>:
 804e070:	ff 25 c8 49 98 08    	jmp    *0x89849c8
 804e076:	68 48 00 00 00       	push   $0x48
 804e07b:	e9 50 ff ff ff       	jmp    804dfd0 <_init+0x30>
