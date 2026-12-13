

Disassembly of section .init:
Disassembly of section .plt:
Disassembly of section .text:

0804f500 <_start>:
 804f500:	31 ed                	xor    %ebp,%ebp
 804f502:	5e                   	pop    %esi
 804f503:	89 e1                	mov    %esp,%ecx
 804f505:	83 e4 f0             	and    $0xfffffff0,%esp
 804f508:	50                   	push   %eax
 804f509:	54                   	push   %esp
 804f50a:	52                   	push   %edx
 804f50b:	68 90 41 88 08       	push   $0x8884190
 804f510:	68 a0 41 88 08       	push   $0x88841a0
 804f515:	51                   	push   %ecx
 804f516:	56                   	push   %esi
 804f517:	68 b0 2a 05 08       	push   $0x8052ab0
 804f51c:	e8 ef ea ff ff       	call   804e010 <__libc_start_main@plt>
 804f521:	f4                   	hlt    
 804f522:	90                   	nop    
 804f523:	90                   	nop    
 804f524:	90                   	nop    
 804f525:	90                   	nop    
 804f526:	90                   	nop    
 804f527:	90                   	nop    
 804f528:	90                   	nop    
 804f529:	90                   	nop    
 804f52a:	90                   	nop    
 804f52b:	90                   	nop    
 804f52c:	90                   	nop    
 804f52d:	90                   	nop    
 804f52e:	90                   	nop    
 804f52f:	90                   	nop    

0804f530 <__do_global_dtors_aux>:
 804f530:	55                   	push   %ebp
 804f531:	89 e5                	mov    %esp,%ebp
 804f533:	83 ec 08             	sub    $0x8,%esp
 804f536:	80 3d 00 0f 99 08 00 	cmpb   $0x0,0x8990f00
 804f53d:	75 2d                	jne    804f56c <__do_global_dtors_aux+0x3c>
 804f53f:	a1 08 4f 98 08       	mov    0x8984f08,%eax
 804f544:	8b 10                	mov    (%eax),%edx
 804f546:	85 d2                	test   %edx,%edx
 804f548:	74 1b                	je     804f565 <__do_global_dtors_aux+0x35>
 804f54a:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
 804f550:	83 c0 04             	add    $0x4,%eax
 804f553:	a3 08 4f 98 08       	mov    %eax,0x8984f08
 804f558:	ff d2                	call   *%edx
 804f55a:	a1 08 4f 98 08       	mov    0x8984f08,%eax
 804f55f:	8b 10                	mov    (%eax),%edx
 804f561:	85 d2                	test   %edx,%edx
 804f563:	75 eb                	jne    804f550 <__do_global_dtors_aux+0x20>
 804f565:	c6 05 00 0f 99 08 01 	movb   $0x1,0x8990f00
 804f56c:	c9                   	leave  
 804f56d:	c3                   	ret    
 804f56e:	66 90                	xchg   %ax,%ax

0804f570 <frame_dummy>:
 804f570:	55                   	push   %ebp
 804f571:	89 e5                	mov    %esp,%ebp
 804f573:	83 ec 08             	sub    $0x8,%esp
 804f576:	a1 84 48 98 08       	mov    0x8984884,%eax
 804f57b:	85 c0                	test   %eax,%eax
 804f57d:	74 21                	je     804f5a0 <frame_dummy+0x30>
 804f57f:	b8 00 00 00 00       	mov    $0x0,%eax
 804f584:	85 c0                	test   %eax,%eax
 804f586:	74 18                	je     804f5a0 <frame_dummy+0x30>
 804f588:	c7 04 24 84 48 98 08 	movl   $0x8984884,(%esp)
 804f58f:	e8 6c 0a fb f7       	call   0 <_init-0x804dfa0>
 804f594:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
 804f59a:	8d bf 00 00 00 00    	lea    0x0(%edi),%edi
 804f5a0:	89 ec                	mov    %ebp,%esp
 804f5a2:	5d                   	pop    %ebp
 804f5a3:	c3                   	ret    
 804f5a4:	90                   	nop    
 804f5a5:	90                   	nop    
 804f5a6:	90                   	nop    
 804f5a7:	90                   	nop    
 804f5a8:	90                   	nop    
 804f5a9:	90                   	nop    
 804f5aa:	90                   	nop    
 804f5ab:	90                   	nop    
 804f5ac:	90                   	nop    
 804f5ad:	90                   	nop    
 804f5ae:	90                   	nop    
 804f5af:	90                   	nop    

0804f5b0 <_ZN44_GLOBAL__N_Memory_AllocInfoManager.cppxmsAbd21get_current_thread_idEv>:
 804f5b0:	55                   	push   %ebp
 804f5b1:	89 e5                	mov    %esp,%ebp
 804f5b3:	5d                   	pop    %ebp
 804f5b4:	e9 97 fa ff ff       	jmp    804f050 <pthread_self@plt>
 804f5b9:	90                   	nop    
 804f5ba:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi

0804f5c0 <_ZN4dice3hfe6memory16AllocInfoManager14hash_callstackEPNS1_14CallStackEntryEi>:
 804f5c0:	55                   	push   %ebp
 804f5c1:	b8 e9 da 9f 71       	mov    $0x719fdae9,%eax
 804f5c6:	89 e5                	mov    %esp,%ebp
 804f5c8:	8b 55 0c             	mov    0xc(%ebp),%edx
 804f5cb:	8b 4d 08             	mov    0x8(%ebp),%ecx
 804f5ce:	85 d2                	test   %edx,%edx
 804f5d0:	7e 19                	jle    804f5eb <_ZN4dice3hfe6memory16AllocInfoManager14hash_callstackEPNS1_14CallStackEntryEi+0x2b>
 804f5d2:	8d b4 26 00 00 00 00 	lea    0x0(%esi),%esi
 804f5d9:	8d bc 27 00 00 00 00 	lea    0x0(%edi),%edi
 804f5e0:	33 01                	xor    (%ecx),%eax
 804f5e2:	83 c1 04             	add    $0x4,%ecx
 804f5e5:	c1 c0 08             	rol    $0x8,%eax
 804f5e8:	4a                   	dec    %edx
 804f5e9:	75 f5                	jne    804f5e0 <_ZN4dice3hfe6memory16AllocInfoManager14hash_callstackEPNS1_14CallStackEntryEi+0x20>
 804f5eb:	5d                   	pop    %ebp
 804f5ec:	c3                   	ret    
 804f5ed:	90                   	nop    
 804f5ee:	66 90                	xchg   %ax,%ax

0804f5f0 <_ZN4dice3hfe6memory16AllocInfoManager4initEi>:
 804f5f0:	55                   	push   %ebp
 804f5f1:	89 e5                	mov    %esp,%ebp
 804f5f3:	83 ec 18             	sub    $0x18,%esp
 804f5f6:	89 5d f8             	mov    %ebx,-0x8(%ebp)
 804f5f9:	8b 5d 08             	mov    0x8(%ebp),%ebx
 804f5fc:	89 7d fc             	mov    %edi,-0x4(%ebp)
 804f5ff:	89 1d 20 0f 99 08    	mov    %ebx,0x8990f20
 804f605:	c1 e3 02             	shl    $0x2,%ebx
 804f608:	89 1c 24             	mov    %ebx,(%esp)
 804f60b:	e8 50 fb ff ff       	call   804f160 <malloc@plt>
 804f610:	a3 24 0f 99 08       	mov    %eax,0x8990f24
 804f615:	83 fb 07             	cmp    $0x7,%ebx
 804f618:	89 c7                	mov    %eax,%edi
 804f61a:	89 d8                	mov    %ebx,%eax
 804f61c:	76 22                	jbe    804f640 <_ZN4dice3hfe6memory16AllocInfoManager4initEi+0x50>
 804f61e:	f7 c7 04 00 00 00    	test   $0x4,%edi
 804f624:	74 1a                	je     804f640 <_ZN4dice3hfe6memory16AllocInfoManager4initEi+0x50>
 804f626:	c7 07 00 00 00 00    	movl   $0x0,(%edi)
 804f62c:	83 e8 04             	sub    $0x4,%eax
 804f62f:	83 c7 04             	add    $0x4,%edi
 804f632:	8d b4 26 00 00 00 00 	lea    0x0(%esi),%esi
 804f639:	8d bc 27 00 00 00 00 	lea    0x0(%edi),%edi
 804f640:	fc                   	cld    
 804f641:	89 c1                	mov    %eax,%ecx
 804f643:	8b 5d f8             	mov    -0x8(%ebp),%ebx
 804f646:	c1 e9 02             	shr    $0x2,%ecx
 804f649:	31 c0                	xor    %eax,%eax
 804f64b:	f3 ab                	rep stos %eax,%es:(%edi)
 804f64d:	8b 7d fc             	mov    -0x4(%ebp),%edi
 804f650:	89 ec                	mov    %ebp,%esp
 804f652:	5d                   	pop    %ebp
 804f653:	c3                   	ret    
 804f654:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
 804f65a:	8d bf 00 00 00 00    	lea    0x0(%edi),%edi

0804f660 <_ZN4dice3hfe6memory16AllocInfoManager6finishEPKcb>:
 804f660:	55                   	push   %ebp
 804f661:	b8 01 00 00 00       	mov    $0x1,%eax
 804f666:	89 e5                	mov    %esp,%ebp
 804f668:	83 ec 18             	sub    $0x18,%esp
 804f66b:	ba ff ff ff ff       	mov    $0xffffffff,%edx
 804f670:	89 44 24 08          	mov    %eax,0x8(%esp)
