#define LOCAL_DECODE_INIT \
	struct regs_decode decode_state; \
	struct regs_decode *decode = &decode_state; \
\
	/* clear 'current regs / flags' */ \
	decode->src = 0; \
	decode->dst = 0; \
	decode->src_value = 0; \
	decode->next_src_value = 0; \
	decode->dst_value = 0; \
	decode->next_dst_value = 0; \
	decode->sub_type = 0; \
	decode->extra.u = 0; \
	decode->src_is_local = 0; \
	decode->dst_is_local = 0; \
	decode->same_src_dst = 0; \
	decode->same_src_dstf = 0; \
	decode->same_srcf_dst = 0; \


static HS_FORCEINLINE void hyperstone_op00(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_chk(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op01(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_chk(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op02(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_chk(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op03(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_chk(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op04(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_movd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op05(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_movd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op06(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_movd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op07(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_movd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op08(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_divu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op09(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_divu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op0a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_divu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op0b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_divu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op0c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_divs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op0d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_divs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op0e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_divs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op0f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_divs(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op10(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRlimdecode(decode, 0, 0);
	hyperstone_xm(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op11(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRlimdecode(decode, 0, 1);
	hyperstone_xm(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op12(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRlimdecode(decode, 1, 0);
	hyperstone_xm(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op13(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRlimdecode(decode, 1, 1);
	hyperstone_xm(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op14(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 0, 0);
	hyperstone_mask(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op15(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 0, 1);
	hyperstone_mask(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op16(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 1, 0);
	hyperstone_mask(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op17(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 1, 1);
	hyperstone_mask(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op18(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 0, 0);
	hyperstone_sum(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op19(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 0, 1);
	hyperstone_sum(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op1a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 1, 0);
	hyperstone_sum(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op1b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 1, 1);
	hyperstone_sum(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op1c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 0, 0);
	hyperstone_sums(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op1d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 0, 1);
	hyperstone_sums(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op1e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 1, 0);
	hyperstone_sums(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op1f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRconstdecode(decode, 1, 1);
	hyperstone_sums(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op20(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_cmp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op21(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_cmp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op22(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_cmp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op23(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_cmp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op24(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecodewithHflag(decode, 0, 0);
	hyperstone_mov(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op25(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecodewithHflag(decode, 0, 1);
	hyperstone_mov(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op26(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecodewithHflag(decode, 1, 0);
	hyperstone_mov(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op27(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecodewithHflag(decode, 1, 1);
	hyperstone_mov(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op28(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_add(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op29(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_add(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op2a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_add(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op2b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_add(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op2c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_adds(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op2d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_adds(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op2e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_adds(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op2f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_adds(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op30(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_cmpb(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op31(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_cmpb(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op32(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_cmpb(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op33(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_cmpb(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op34(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_andn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op35(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_andn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op36(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_andn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op37(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_andn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op38(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_or(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op39(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_or(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op3a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_or(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op3b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_or(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op3c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_xor(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op3d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_xor(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op3e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_xor(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op3f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_xor(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op40(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_subc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op41(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_subc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op42(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_subc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op43(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_subc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op44(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_not(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op45(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_not(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op46(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_not(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op47(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_not(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op48(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_sub(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op49(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_sub(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op4a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_sub(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op4b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_sub(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op4c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_subs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op4d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_subs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op4e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_subs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op4f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_subs(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op50(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_addc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op51(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_addc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op52(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_addc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op53(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_addc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op54(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_and(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op55(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_and(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op56(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_and(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op57(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_and(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op58(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_neg(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op59(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_neg(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op5a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_neg(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op5b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_neg(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op5c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_negs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op5d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_negs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op5e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_negs(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op5f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_negs(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op60(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 0);
	hyperstone_cmpi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op61(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 1);
	hyperstone_cmpi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op62(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 0);
	hyperstone_cmpi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op63(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 1);
	hyperstone_cmpi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op64(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RimmdecodewithHflag(decode, 0, 0);
	hyperstone_movi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op65(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RimmdecodewithHflag(decode, 0, 1);
	hyperstone_movi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op66(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RimmdecodewithHflag(decode, 1, 0);
	hyperstone_movi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op67(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RimmdecodewithHflag(decode, 1, 1);
	hyperstone_movi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op68(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 0);
	hyperstone_addi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op69(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 1);
	hyperstone_addi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op6a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 0);
	hyperstone_addi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op6b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 1);
	hyperstone_addi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op6c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 0);
	hyperstone_addsi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op6d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 1);
	hyperstone_addsi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op6e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 0);
	hyperstone_addsi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op6f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 1);
	hyperstone_addsi(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op70(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 0);
	hyperstone_cmpbi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op71(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 1);
	hyperstone_cmpbi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op72(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 0);
	hyperstone_cmpbi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op73(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 1);
	hyperstone_cmpbi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op74(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 0);
	hyperstone_andni(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op75(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 1);
	hyperstone_andni(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op76(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 0);
	hyperstone_andni(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op77(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 1);
	hyperstone_andni(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op78(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 0);
	hyperstone_ori(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op79(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 1);
	hyperstone_ori(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op7a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 0);
	hyperstone_ori(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op7b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 1);
	hyperstone_ori(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op7c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 0);
	hyperstone_xori(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op7d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 0, 1);
	hyperstone_xori(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op7e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 0);
	hyperstone_xori(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op7f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rimmdecode(decode, 1, 1);
	hyperstone_xori(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op80(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Lndecode(decode);
	hyperstone_shrdi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op81(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Lndecode(decode);
	hyperstone_shrdi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op82(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_shrd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op83(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_shr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op84(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Lndecode(decode);
	hyperstone_sardi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op85(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Lndecode(decode);
	hyperstone_sardi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op86(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_sard(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op87(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_sar(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op88(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Lndecode(decode);
	hyperstone_shldi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op89(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Lndecode(decode);
	hyperstone_shldi(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op8a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_shld(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op8b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_shl(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op8c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	no_decode(decode);
	reserved(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op8d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	no_decode(decode);
	reserved(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op8e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_testlz(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op8f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_rol(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_op90(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 0);
	hyperstone_ldxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op91(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 1);
	hyperstone_ldxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op92(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 0);
	hyperstone_ldxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op93(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 1);
	hyperstone_ldxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op94(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 0);
	hyperstone_ldxx2(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op95(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 1);
	hyperstone_ldxx2(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op96(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 0);
	hyperstone_ldxx2(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op97(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 1);
	hyperstone_ldxx2(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op98(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 0);
	hyperstone_stxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op99(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 1);
	hyperstone_stxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op9a(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 0);
	hyperstone_stxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op9b(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 1);
	hyperstone_stxx1(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op9c(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 0);
	hyperstone_stxx2(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op9d(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 0, 1);
	hyperstone_stxx2(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op9e(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 0);
	hyperstone_stxx2(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_op9f(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdisdecode(decode, 1, 1);
	hyperstone_stxx2(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_opa0(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_shri(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa1(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_shri(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa2(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_shri(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa3(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_shri(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa4(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_sari(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa5(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_sari(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa6(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_sari(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa7(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_sari(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa8(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_shli(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opa9(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_shli(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opaa(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_shli(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opab(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_shli(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opac(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	no_decode(decode);
	reserved(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opad(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	no_decode(decode);
	reserved(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opae(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	no_decode(decode);
	reserved(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opaf(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	no_decode(decode);
	reserved(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_opb0(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_mulu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb1(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_mulu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb2(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_mulu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb3(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_mulu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb4(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_muls(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb5(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_muls(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb6(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_muls(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb7(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_muls(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb8(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_set(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opb9(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 0);
	hyperstone_set(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opba(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_set(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opbb(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	Rndecode(decode, 1);
	hyperstone_set(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opbc(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 0);
	hyperstone_mul(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opbd(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 0, 1);
	hyperstone_mul(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opbe(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 0);
	hyperstone_mul(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opbf(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	RRdecode(decode, 1, 1);
	hyperstone_mul(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_opc0(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fadd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc1(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_faddd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc2(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fsub(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc3(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fsubd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc4(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fmul(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc5(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fmuld(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc6(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fdiv(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc7(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fdivd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc8(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fcmp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opc9(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fcmpd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opca(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fcmpu(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opcb(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fcmpud(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opcc(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fcvt(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opcd(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_fcvtd(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opce(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLextdecode(decode);
	hyperstone_extend(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opcf(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_do(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_opd0(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_ldwr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd1(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_ldwr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd2(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_lddr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd3(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_lddr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd4(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_ldwp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd5(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_ldwp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd6(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_lddp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd7(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_lddp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd8(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_stwr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opd9(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_stwr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opda(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_stdr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opdb(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_stdr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opdc(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_stwp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opdd(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_stwp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opde(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 0);
	hyperstone_stdp(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opdf(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRdecode(decode, 1);
	hyperstone_stdp(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_ope0(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbv(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope1(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbnv(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope2(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbe(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope3(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbne(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope4(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope5(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbnc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope6(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbse(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope7(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbht(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope8(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_ope9(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbnn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opea(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dble(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opeb(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbgt(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opec(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_dbr(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_oped(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LLdecode(decode);
	hyperstone_frame(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opee(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRconstdecode(decode, 0);
	hyperstone_call(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opef(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	LRconstdecode(decode, 1);
	hyperstone_call(cpustate, decode);
}



static HS_FORCEINLINE void hyperstone_opf0(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bv(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf1(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bnv(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf2(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_be(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf3(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bne(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf4(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf5(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bnc(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf6(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bse(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf7(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bht(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf8(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opf9(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bnn(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opfa(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_ble(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opfb(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_bgt(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opfc(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCreldecode(decode);
	hyperstone_br(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opfd(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCadrdecode(decode);
	hyperstone_trap(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opfe(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCadrdecode(decode);
	hyperstone_trap(cpustate, decode);
}

static HS_FORCEINLINE void hyperstone_opff(hyperstone_state *cpustate)
{
	LOCAL_DECODE_INIT;
	PCadrdecode(decode);
	hyperstone_trap(cpustate, decode);
}


/* one switch instead of a table of function pointers: the opcode functions
   are expanded inside the execute loop, with no call per instruction */
static HS_FORCEINLINE void hyperstone_dispatch(hyperstone_state *cpustate, UINT8 opcode)
{
	switch (opcode)
	{
		case 0x00: hyperstone_op00(cpustate); break;
		case 0x01: hyperstone_op01(cpustate); break;
		case 0x02: hyperstone_op02(cpustate); break;
		case 0x03: hyperstone_op03(cpustate); break;
		case 0x04: hyperstone_op04(cpustate); break;
		case 0x05: hyperstone_op05(cpustate); break;
		case 0x06: hyperstone_op06(cpustate); break;
		case 0x07: hyperstone_op07(cpustate); break;
		case 0x08: hyperstone_op08(cpustate); break;
		case 0x09: hyperstone_op09(cpustate); break;
		case 0x0a: hyperstone_op0a(cpustate); break;
		case 0x0b: hyperstone_op0b(cpustate); break;
		case 0x0c: hyperstone_op0c(cpustate); break;
		case 0x0d: hyperstone_op0d(cpustate); break;
		case 0x0e: hyperstone_op0e(cpustate); break;
		case 0x0f: hyperstone_op0f(cpustate); break;
		case 0x10: hyperstone_op10(cpustate); break;
		case 0x11: hyperstone_op11(cpustate); break;
		case 0x12: hyperstone_op12(cpustate); break;
		case 0x13: hyperstone_op13(cpustate); break;
		case 0x14: hyperstone_op14(cpustate); break;
		case 0x15: hyperstone_op15(cpustate); break;
		case 0x16: hyperstone_op16(cpustate); break;
		case 0x17: hyperstone_op17(cpustate); break;
		case 0x18: hyperstone_op18(cpustate); break;
		case 0x19: hyperstone_op19(cpustate); break;
		case 0x1a: hyperstone_op1a(cpustate); break;
		case 0x1b: hyperstone_op1b(cpustate); break;
		case 0x1c: hyperstone_op1c(cpustate); break;
		case 0x1d: hyperstone_op1d(cpustate); break;
		case 0x1e: hyperstone_op1e(cpustate); break;
		case 0x1f: hyperstone_op1f(cpustate); break;
		case 0x20: hyperstone_op20(cpustate); break;
		case 0x21: hyperstone_op21(cpustate); break;
		case 0x22: hyperstone_op22(cpustate); break;
		case 0x23: hyperstone_op23(cpustate); break;
		case 0x24: hyperstone_op24(cpustate); break;
		case 0x25: hyperstone_op25(cpustate); break;
		case 0x26: hyperstone_op26(cpustate); break;
		case 0x27: hyperstone_op27(cpustate); break;
		case 0x28: hyperstone_op28(cpustate); break;
		case 0x29: hyperstone_op29(cpustate); break;
		case 0x2a: hyperstone_op2a(cpustate); break;
		case 0x2b: hyperstone_op2b(cpustate); break;
		case 0x2c: hyperstone_op2c(cpustate); break;
		case 0x2d: hyperstone_op2d(cpustate); break;
		case 0x2e: hyperstone_op2e(cpustate); break;
		case 0x2f: hyperstone_op2f(cpustate); break;
		case 0x30: hyperstone_op30(cpustate); break;
		case 0x31: hyperstone_op31(cpustate); break;
		case 0x32: hyperstone_op32(cpustate); break;
		case 0x33: hyperstone_op33(cpustate); break;
		case 0x34: hyperstone_op34(cpustate); break;
		case 0x35: hyperstone_op35(cpustate); break;
		case 0x36: hyperstone_op36(cpustate); break;
		case 0x37: hyperstone_op37(cpustate); break;
		case 0x38: hyperstone_op38(cpustate); break;
		case 0x39: hyperstone_op39(cpustate); break;
		case 0x3a: hyperstone_op3a(cpustate); break;
		case 0x3b: hyperstone_op3b(cpustate); break;
		case 0x3c: hyperstone_op3c(cpustate); break;
		case 0x3d: hyperstone_op3d(cpustate); break;
		case 0x3e: hyperstone_op3e(cpustate); break;
		case 0x3f: hyperstone_op3f(cpustate); break;
		case 0x40: hyperstone_op40(cpustate); break;
		case 0x41: hyperstone_op41(cpustate); break;
		case 0x42: hyperstone_op42(cpustate); break;
		case 0x43: hyperstone_op43(cpustate); break;
		case 0x44: hyperstone_op44(cpustate); break;
		case 0x45: hyperstone_op45(cpustate); break;
		case 0x46: hyperstone_op46(cpustate); break;
		case 0x47: hyperstone_op47(cpustate); break;
		case 0x48: hyperstone_op48(cpustate); break;
		case 0x49: hyperstone_op49(cpustate); break;
		case 0x4a: hyperstone_op4a(cpustate); break;
		case 0x4b: hyperstone_op4b(cpustate); break;
		case 0x4c: hyperstone_op4c(cpustate); break;
		case 0x4d: hyperstone_op4d(cpustate); break;
		case 0x4e: hyperstone_op4e(cpustate); break;
		case 0x4f: hyperstone_op4f(cpustate); break;
		case 0x50: hyperstone_op50(cpustate); break;
		case 0x51: hyperstone_op51(cpustate); break;
		case 0x52: hyperstone_op52(cpustate); break;
		case 0x53: hyperstone_op53(cpustate); break;
		case 0x54: hyperstone_op54(cpustate); break;
		case 0x55: hyperstone_op55(cpustate); break;
		case 0x56: hyperstone_op56(cpustate); break;
		case 0x57: hyperstone_op57(cpustate); break;
		case 0x58: hyperstone_op58(cpustate); break;
		case 0x59: hyperstone_op59(cpustate); break;
		case 0x5a: hyperstone_op5a(cpustate); break;
		case 0x5b: hyperstone_op5b(cpustate); break;
		case 0x5c: hyperstone_op5c(cpustate); break;
		case 0x5d: hyperstone_op5d(cpustate); break;
		case 0x5e: hyperstone_op5e(cpustate); break;
		case 0x5f: hyperstone_op5f(cpustate); break;
		case 0x60: hyperstone_op60(cpustate); break;
		case 0x61: hyperstone_op61(cpustate); break;
		case 0x62: hyperstone_op62(cpustate); break;
		case 0x63: hyperstone_op63(cpustate); break;
		case 0x64: hyperstone_op64(cpustate); break;
		case 0x65: hyperstone_op65(cpustate); break;
		case 0x66: hyperstone_op66(cpustate); break;
		case 0x67: hyperstone_op67(cpustate); break;
		case 0x68: hyperstone_op68(cpustate); break;
		case 0x69: hyperstone_op69(cpustate); break;
		case 0x6a: hyperstone_op6a(cpustate); break;
		case 0x6b: hyperstone_op6b(cpustate); break;
		case 0x6c: hyperstone_op6c(cpustate); break;
		case 0x6d: hyperstone_op6d(cpustate); break;
		case 0x6e: hyperstone_op6e(cpustate); break;
		case 0x6f: hyperstone_op6f(cpustate); break;
		case 0x70: hyperstone_op70(cpustate); break;
		case 0x71: hyperstone_op71(cpustate); break;
		case 0x72: hyperstone_op72(cpustate); break;
		case 0x73: hyperstone_op73(cpustate); break;
		case 0x74: hyperstone_op74(cpustate); break;
		case 0x75: hyperstone_op75(cpustate); break;
		case 0x76: hyperstone_op76(cpustate); break;
		case 0x77: hyperstone_op77(cpustate); break;
		case 0x78: hyperstone_op78(cpustate); break;
		case 0x79: hyperstone_op79(cpustate); break;
		case 0x7a: hyperstone_op7a(cpustate); break;
		case 0x7b: hyperstone_op7b(cpustate); break;
		case 0x7c: hyperstone_op7c(cpustate); break;
		case 0x7d: hyperstone_op7d(cpustate); break;
		case 0x7e: hyperstone_op7e(cpustate); break;
		case 0x7f: hyperstone_op7f(cpustate); break;
		case 0x80: hyperstone_op80(cpustate); break;
		case 0x81: hyperstone_op81(cpustate); break;
		case 0x82: hyperstone_op82(cpustate); break;
		case 0x83: hyperstone_op83(cpustate); break;
		case 0x84: hyperstone_op84(cpustate); break;
		case 0x85: hyperstone_op85(cpustate); break;
		case 0x86: hyperstone_op86(cpustate); break;
		case 0x87: hyperstone_op87(cpustate); break;
		case 0x88: hyperstone_op88(cpustate); break;
		case 0x89: hyperstone_op89(cpustate); break;
		case 0x8a: hyperstone_op8a(cpustate); break;
		case 0x8b: hyperstone_op8b(cpustate); break;
		case 0x8c: hyperstone_op8c(cpustate); break;
		case 0x8d: hyperstone_op8d(cpustate); break;
		case 0x8e: hyperstone_op8e(cpustate); break;
		case 0x8f: hyperstone_op8f(cpustate); break;
		case 0x90: hyperstone_op90(cpustate); break;
		case 0x91: hyperstone_op91(cpustate); break;
		case 0x92: hyperstone_op92(cpustate); break;
		case 0x93: hyperstone_op93(cpustate); break;
		case 0x94: hyperstone_op94(cpustate); break;
		case 0x95: hyperstone_op95(cpustate); break;
		case 0x96: hyperstone_op96(cpustate); break;
		case 0x97: hyperstone_op97(cpustate); break;
		case 0x98: hyperstone_op98(cpustate); break;
		case 0x99: hyperstone_op99(cpustate); break;
		case 0x9a: hyperstone_op9a(cpustate); break;
		case 0x9b: hyperstone_op9b(cpustate); break;
		case 0x9c: hyperstone_op9c(cpustate); break;
		case 0x9d: hyperstone_op9d(cpustate); break;
		case 0x9e: hyperstone_op9e(cpustate); break;
		case 0x9f: hyperstone_op9f(cpustate); break;
		case 0xa0: hyperstone_opa0(cpustate); break;
		case 0xa1: hyperstone_opa1(cpustate); break;
		case 0xa2: hyperstone_opa2(cpustate); break;
		case 0xa3: hyperstone_opa3(cpustate); break;
		case 0xa4: hyperstone_opa4(cpustate); break;
		case 0xa5: hyperstone_opa5(cpustate); break;
		case 0xa6: hyperstone_opa6(cpustate); break;
		case 0xa7: hyperstone_opa7(cpustate); break;
		case 0xa8: hyperstone_opa8(cpustate); break;
		case 0xa9: hyperstone_opa9(cpustate); break;
		case 0xaa: hyperstone_opaa(cpustate); break;
		case 0xab: hyperstone_opab(cpustate); break;
		case 0xac: hyperstone_opac(cpustate); break;
		case 0xad: hyperstone_opad(cpustate); break;
		case 0xae: hyperstone_opae(cpustate); break;
		case 0xaf: hyperstone_opaf(cpustate); break;
		case 0xb0: hyperstone_opb0(cpustate); break;
		case 0xb1: hyperstone_opb1(cpustate); break;
		case 0xb2: hyperstone_opb2(cpustate); break;
		case 0xb3: hyperstone_opb3(cpustate); break;
		case 0xb4: hyperstone_opb4(cpustate); break;
		case 0xb5: hyperstone_opb5(cpustate); break;
		case 0xb6: hyperstone_opb6(cpustate); break;
		case 0xb7: hyperstone_opb7(cpustate); break;
		case 0xb8: hyperstone_opb8(cpustate); break;
		case 0xb9: hyperstone_opb9(cpustate); break;
		case 0xba: hyperstone_opba(cpustate); break;
		case 0xbb: hyperstone_opbb(cpustate); break;
		case 0xbc: hyperstone_opbc(cpustate); break;
		case 0xbd: hyperstone_opbd(cpustate); break;
		case 0xbe: hyperstone_opbe(cpustate); break;
		case 0xbf: hyperstone_opbf(cpustate); break;
		case 0xc0: hyperstone_opc0(cpustate); break;
		case 0xc1: hyperstone_opc1(cpustate); break;
		case 0xc2: hyperstone_opc2(cpustate); break;
		case 0xc3: hyperstone_opc3(cpustate); break;
		case 0xc4: hyperstone_opc4(cpustate); break;
		case 0xc5: hyperstone_opc5(cpustate); break;
		case 0xc6: hyperstone_opc6(cpustate); break;
		case 0xc7: hyperstone_opc7(cpustate); break;
		case 0xc8: hyperstone_opc8(cpustate); break;
		case 0xc9: hyperstone_opc9(cpustate); break;
		case 0xca: hyperstone_opca(cpustate); break;
		case 0xcb: hyperstone_opcb(cpustate); break;
		case 0xcc: hyperstone_opcc(cpustate); break;
		case 0xcd: hyperstone_opcd(cpustate); break;
		case 0xce: hyperstone_opce(cpustate); break;
		case 0xcf: hyperstone_opcf(cpustate); break;
		case 0xd0: hyperstone_opd0(cpustate); break;
		case 0xd1: hyperstone_opd1(cpustate); break;
		case 0xd2: hyperstone_opd2(cpustate); break;
		case 0xd3: hyperstone_opd3(cpustate); break;
		case 0xd4: hyperstone_opd4(cpustate); break;
		case 0xd5: hyperstone_opd5(cpustate); break;
		case 0xd6: hyperstone_opd6(cpustate); break;
		case 0xd7: hyperstone_opd7(cpustate); break;
		case 0xd8: hyperstone_opd8(cpustate); break;
		case 0xd9: hyperstone_opd9(cpustate); break;
		case 0xda: hyperstone_opda(cpustate); break;
		case 0xdb: hyperstone_opdb(cpustate); break;
		case 0xdc: hyperstone_opdc(cpustate); break;
		case 0xdd: hyperstone_opdd(cpustate); break;
		case 0xde: hyperstone_opde(cpustate); break;
		case 0xdf: hyperstone_opdf(cpustate); break;
		case 0xe0: hyperstone_ope0(cpustate); break;
		case 0xe1: hyperstone_ope1(cpustate); break;
		case 0xe2: hyperstone_ope2(cpustate); break;
		case 0xe3: hyperstone_ope3(cpustate); break;
		case 0xe4: hyperstone_ope4(cpustate); break;
		case 0xe5: hyperstone_ope5(cpustate); break;
		case 0xe6: hyperstone_ope6(cpustate); break;
		case 0xe7: hyperstone_ope7(cpustate); break;
		case 0xe8: hyperstone_ope8(cpustate); break;
		case 0xe9: hyperstone_ope9(cpustate); break;
		case 0xea: hyperstone_opea(cpustate); break;
		case 0xeb: hyperstone_opeb(cpustate); break;
		case 0xec: hyperstone_opec(cpustate); break;
		case 0xed: hyperstone_oped(cpustate); break;
		case 0xee: hyperstone_opee(cpustate); break;
		case 0xef: hyperstone_opef(cpustate); break;
		case 0xf0: hyperstone_opf0(cpustate); break;
		case 0xf1: hyperstone_opf1(cpustate); break;
		case 0xf2: hyperstone_opf2(cpustate); break;
		case 0xf3: hyperstone_opf3(cpustate); break;
		case 0xf4: hyperstone_opf4(cpustate); break;
		case 0xf5: hyperstone_opf5(cpustate); break;
		case 0xf6: hyperstone_opf6(cpustate); break;
		case 0xf7: hyperstone_opf7(cpustate); break;
		case 0xf8: hyperstone_opf8(cpustate); break;
		case 0xf9: hyperstone_opf9(cpustate); break;
		case 0xfa: hyperstone_opfa(cpustate); break;
		case 0xfb: hyperstone_opfb(cpustate); break;
		case 0xfc: hyperstone_opfc(cpustate); break;
		case 0xfd: hyperstone_opfd(cpustate); break;
		case 0xfe: hyperstone_opfe(cpustate); break;
		case 0xff: hyperstone_opff(cpustate); break;
	}
}
