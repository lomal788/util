// Ghidra 에 디스어셈블된 JMP [D,PC](05 FF) 를 모두 찾아 분기표를 정적으로 정의한다.
// 인자: 0 = verify | apply (기본 verify)
//   verify: 아무것도 바꾸지 않는다. 실행으로 정의한 표(build/ghidra_jump_tables.csv)와 정적 판정을 비교한다.
//   apply : 실행으로 정의하지 않은 표를 정적으로 정의하고, 검사를 통과한 도착지만 디스어셈블한다. 새 코드에서 나온 JMP [D,PC] 도 반복(최대 5회)
//
// 표 크기: JMP 바로 앞의 범위 검사에서만 정한다. 추정하지 않는다.
//     (CMPB #n | CPD #n) ; (BHS/BCC | LBHS/LBCC) 기본 ; (ASLD | ASLB) ; JMP [D,PC]   → n 항목
//     (CMPB #n | CPD #n) ; (BHI | LBHI) 기본 ; ...                                     → n+1 항목
//   이 꼴이 아니면 표를 만들지 않고 no_bound 로 목록에만 남긴다(앞 12바이트를 함께 적는다).
// 표 자리 검사: 실행된 명령이 있거나, 표 자리 명령에 표 밖에서 들어오는 참조가 있으면 만들지 않는다(table_conflict).
// 도착지 검사(항목마다):
//   same_page  : 도착지 페이지 = JMP 페이지 (16비트 로컬 주소라 다른 페이지면 분기표 항목이 아니다)
//   not_inside : 다른 명령의 중간이 아님
//   flow       : 의사 디스어셈블로 따라가 복귀·무조건 분기·기존 코드 합류로 끝남. 잘못된 명령, 정의된 데이터, 페이지 경계,
//                400 명령 초과면 실패
//   세 가지를 통과하고 아직 코드가 아니면 디스어셈블한다.
// 구분 표시:
//   실행 확인 표  switchD_<JMP>, 북마크 SPAS/"jump table (executed)"
//   정적 추정 표  switchS_<JMP>, 북마크 SPAS/"jump table (static)", 정적으로만 디스어셈블한 도착지에 북마크 SPAS/"static jump target"
// 결과: build/ghidra_jump_tables_static.csv, build/ghidra_jump_entries_static.csv (verify 는 *_verify.csv)
//@category SPAS
import java.io.File;
import java.io.PrintWriter;
import java.math.BigInteger;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.TreeSet;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.PseudoDisassembler;
import ghidra.app.util.PseudoDisassemblerContext;
import ghidra.app.util.PseudoInstruction;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.data.ArrayDataType;
import ghidra.program.model.data.WordDataType;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.FlowType;
import ghidra.program.model.symbol.RefType;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceManager;
import ghidra.program.model.symbol.SourceType;

public class SpasStaticJumpTables extends GhidraScript {

	Memory mem;
	Listing listing;
	PseudoDisassembler pd;

	Address A(long g) { return SpasContext.addr(currentProgram, g); }

	int u8(long g) throws Exception { return mem.getByte(A(g)) & 0xFF; }

	static int page(long g) { return (int) ((g >> 14) & 0xFF); }

	long toGlobal(long src, int v) {
		int pg = page(src);
		if (v >= 0xC000) return 0x7FC000L | (v & 0x3FFF);
		if (v >= 0x8000) {
			if (pg == 0xFD || pg == 0xFF) {
				BigInteger val = currentProgram.getProgramContext().getValue(currentProgram.getRegister("PPAGE"), A(src), false);
				if (val == null) return -1;
				pg = val.intValue();
			}
			return 0x400000L | ((long) pg << 14) | (v & 0x3FFF);
		}
		if (v >= 0x4000) return 0x7F4000L | (v & 0x3FFF);
		return -1;
	}

	/** 범위 검사에서 항목 수, 없으면 -1 */
	int bound(long src, String[] how) throws Exception {
		int sh = u8(src - 1);
		if (sh != 0x59 && sh != 0x58) { how[0] = "no shift before JMP"; return -1; }
		long end;
		int br;
		if (u8(src - 5) == 0x18 && (u8(src - 4) == 0x24 || u8(src - 4) == 0x22)) { end = src - 5; br = u8(src - 4); }
		else if (u8(src - 3) == 0x24 || u8(src - 3) == 0x22) { end = src - 3; br = u8(src - 3); }
		else { how[0] = "no BHS/BCC/BHI before shift"; return -1; }
		// 비교 명령이 실제 명령 경계인지 Ghidra 명령으로 확인
		int n;
		Instruction cmp;
		if (u8(end - 2) == 0xC1 && (cmp = listing.getInstructionAt(A(end - 2))) != null) { n = u8(end - 1); how[0] = "CMPB #" + n; }
		else if (u8(end - 3) == 0x8C && (cmp = listing.getInstructionAt(A(end - 3))) != null) { n = u8(end - 2) << 8 | u8(end - 1); how[0] = "CPD #" + n; }
		else { how[0] = "no CMPB/CPD immediate before branch"; return -1; }
		if (br == 0x22) { n++; how[0] += " BHI"; } else how[0] += " BHS";
		return n;
	}

	/** 의사 디스어셈블로 흐름 검사. null 이면 정상, 아니면 실패 이유 */
	String checkFlow(long t) {
		long cur = t;
		int pg = page(t);
		for (int i = 0; i < 400; i++) {
			if (page(cur) != pg) return String.format("crosses page at %06X", cur);
			Address a = A(cur);
			if (listing.getInstructionAt(a) != null) return null;                 // 기존 코드에 합류
			if (listing.getInstructionContaining(a) != null) return String.format("runs into middle of %06X", listing.getInstructionContaining(a).getAddress().getOffset());
			Data d = listing.getDefinedDataContaining(a);
			if (d != null) return String.format("runs into data %06X", d.getMinAddress().getOffset());
			PseudoInstruction pi;
			try {
				pi = pd.disassemble(a, new PseudoDisassemblerContext(currentProgram.getProgramContext()), false);
			}
			catch (Exception ex) {
				return String.format("invalid at %06X", cur);
			}
			if (pi == null) return String.format("invalid at %06X", cur);
			FlowType ft = pi.getFlowType();
			if (ft.isTerminal()) return null;                                     // RTS/RTC/RTI 등
			if (ft.isJump() && !ft.isConditional()) return null;                  // 무조건 분기
			cur = pi.getMaxAddress().getOffset() + 1;
		}
		return "longer than 400 instructions";
	}

	@Override
	protected void run() throws Exception {
		mem = currentProgram.getMemory();
		listing = currentProgram.getListing();
		pd = new PseudoDisassembler(currentProgram);
		String[] args = getScriptArgs();
		boolean apply = args.length > 0 && args[0].equals("apply");
		File root = SpasPaths.root(this);

		// 실행으로 정의한 표
		Map<Long, Integer> obsN = new HashMap<>();
		List<String> ol = Files.readAllLines(new File(root, "build/ghidra_jump_tables.csv").toPath());
		for (String ln : ol.subList(1, ol.size())) {
			String[] f = ln.split(",");
			obsN.put(Long.parseLong(f[0], 16), Integer.parseInt(f[3]));
		}
		Map<Long, TreeSet<Long>> obsT = new TreeMap<>();
		List<String> il = Files.readAllLines(new File(root, "build/emu/run_can_indirect.csv").toPath());
		for (String ln : il.subList(1, il.size())) {
			String[] f = ln.split(",");
			if (f[3].startsWith("05 ff")) obsT.computeIfAbsent(Long.parseLong(f[0], 16), k -> new TreeSet<>()).add(Long.parseLong(f[1], 16));
		}
		Set<Long> executed = new HashSet<>();
		for (String ln : Files.readAllLines(new File(root, "build/emu/run_can_exec.txt").toPath()))
			if (!ln.isBlank()) executed.add(Long.parseLong(ln.trim(), 16));

		String sfx = apply ? "" : "_verify";
		File tOut = new File(root, "build/ghidra_jump_tables_static" + sfx + ".csv");
		File eOut = new File(root, "build/ghidra_jump_entries_static" + sfx + ".csv");
		ReferenceManager rm = currentProgram.getReferenceManager();
		long before = listing.getNumInstructions();
		Set<Long> processed = new HashSet<>();
		int[] cnt = new int[12];   // 0 sites,1 observed,2 obsMatch,3 obsMismatch,4 static defined,5 no_bound,6 table_conflict,7 entries,8 disasm,9 other_page,10 inside,11 bad_flow
		try (PrintWriter tw = new PrintWriter(tOut, "UTF-8"); PrintWriter ew = new PrintWriter(eOut, "UTF-8")) {
			tw.println("jmp,local,source,table,entries,bound,observed_check,targets_ok,other_page,inside,bad_flow,disassembled,result");
			ew.println("jmp,source,index,entry_addr,value,target,local,observed,check,result");
			for (int round = 0; round < (apply ? 5 : 1); round++) {
				List<Long> sites = new ArrayList<>();
				for (Instruction ins : listing.getInstructions(true)) {
					long g = ins.getAddress().getOffset();
					if (processed.contains(g)) continue;
					byte[] b = ins.getBytes();
					if (b.length >= 2 && (b[0] & 0xFF) == 0x05 && (b[1] & 0xFF) == 0xFF) sites.add(g);
				}
				if (sites.isEmpty()) break;
				for (long src : sites) {
					processed.add(src);
					cnt[0]++;
					boolean observed = obsN.containsKey(src);
					String source = observed ? "executed" : "static";
					long base = src + 2;
					String[] how = { "" };
					int n = bound(src, how);
					String obsCheck = "-";
					if (observed) {
						cnt[1]++;
						boolean ok = n == obsN.get(src);
						// 실행에서 본 도착지가 정적 표 항목에 모두 들어 있어야 한다
						Set<Long> stat = new HashSet<>();
						for (int i = 0; n > 0 && i < n; i++) stat.add(toGlobal(src, u8(base + 2L * i) << 8 | u8(base + 2L * i + 1)));
						for (long t : obsT.getOrDefault(src, new TreeSet<>())) if (!stat.contains(t)) ok = false;
						obsCheck = ok ? "match" : "mismatch";
						cnt[ok ? 2 : 3]++;
					}
					if (n <= 0 || n > 256) {
						cnt[5]++;
						StringBuilder pre = new StringBuilder();
						for (long a = src - 12; a < src; a++) pre.append(String.format("%02x ", u8(a)));
						tw.printf("%06X,%s,%s,%06X,0,%s [%s],%s,0,0,0,0,0,no_bound%n", src, SpasPaths.local(src), source, base, how[0],
							pre.toString().trim(), obsCheck);
						continue;
					}
					// 항목 검사(정적·실행 모두 기록)
					int ok = 0, other = 0, inside = 0, bad = 0, dis = 0;
					List<long[]> good = new ArrayList<>();
					List<String> rows = new ArrayList<>();
					for (int i = 0; i < n; i++) {
						long ea = base + 2L * i;
						int v = u8(ea) << 8 | u8(ea + 1);
						long t = toGlobal(src, v);
						boolean obs = obsT.getOrDefault(src, new TreeSet<>()).contains(t);
						String check;
						if (t < 0 || page(t) != page(src)) { check = "other_page"; other++; }
						else if (listing.getInstructionAt(A(t)) == null && listing.getInstructionContaining(A(t)) != null) { check = "inside"; inside++; }
						else {
							String why = listing.getInstructionAt(A(t)) != null ? null : checkFlow(t);
							if (why != null) { check = "bad_flow(" + why + ")"; bad++; }
							else { check = "ok"; ok++; good.add(new long[] { ea, t }); }
						}
						rows.add(String.format("%06X,%s,%d,%06X,%04X,%06X,%s,%d,%s", src, source, i, ea, v, Math.max(t, 0),
							t >= 0 ? SpasPaths.local(t) : "", obs ? 1 : 0, check.replace(',', ';')));
					}
					cnt[7] += n;
					cnt[9] += other;
					cnt[10] += inside;
					cnt[11] += bad;
					String result;
					if (observed) result = "executed_table";      // 이미 SpasJumpTables 로 정의됨
					else if (!apply) result = "would_define";
					else {
						// 표 자리 검사
						boolean conflict = false;
						for (long a = base; a < base + 2L * n; a++) {
							if (executed.contains(a)) conflict = true;
							Instruction ti = listing.getInstructionAt(A(a));
							if (ti != null) {
								for (Reference r : rm.getReferencesTo(A(a))) {
									long f = r.getFromAddress().getOffset();
									if (f < base || f >= base + 2L * n) conflict = true;
								}
							}
						}
						if (conflict) { result = "table_conflict"; cnt[6]++; }
						else {
							Address ab = A(base), ae = A(base + 2L * n - 1);
							listing.clearCodeUnits(ab, ae, false);
							currentProgram.getBookmarkManager().removeBookmarks(new AddressSet(ab, ae), "Error", monitor);
							listing.createData(ab, new ArrayDataType(WordDataType.dataType, n, 2));
							createLabel(ab, String.format("switchS_%06X", src), true, SourceType.USER_DEFINED);
							setPlateComment(ab, String.format("JMP [D,PC] %s 분기표 %d 항목 (%s). 정적 추정: 실행 미확인", SpasPaths.local(src), n, how[0]));
							createBookmark(ab, "SPAS", "jump table (static)");
							for (long[] et : good) {
								Address at = A(et[1]);
								rm.addMemoryReference(A(et[0]), at, RefType.DATA, SourceType.USER_DEFINED, 0);
								rm.addMemoryReference(A(src), at, RefType.COMPUTED_JUMP, SourceType.USER_DEFINED, CodeUnit.MNEMONIC);
								if (listing.getInstructionAt(at) == null) {
									new DisassembleCommand(at, null, true).applyTo(currentProgram, monitor);
									if (listing.getInstructionAt(at) != null) {
										dis++;
										createBookmark(at, "SPAS", "static jump target " + SpasPaths.local(src));
									}
								}
							}
							Function fn = getFunctionContaining(A(src));
							if (fn != null) CreateFunctionCmd.fixupFunctionBody(currentProgram, fn, monitor);
							result = "static_defined";
							cnt[4]++;
							cnt[8] += dis;
						}
					}
					if (observed && apply) {
						// 실행 확인 표 표시(이름은 SpasJumpTables 가 붙인 switchD_)
						if (currentProgram.getBookmarkManager().getBookmark(A(base), "Note", "SPAS") == null)
							createBookmark(A(base), "SPAS", "jump table (executed)");
					}
					for (String r : rows) ew.println(r + "," + result);
					tw.printf("%06X,%s,%s,%06X,%d,%s,%s,%d,%d,%d,%d,%d,%s%n", src, SpasPaths.local(src), source, base, n, how[0], obsCheck, ok, other,
						inside, bad, dis, result);
				}
			}
		}
		println(String.format("static jump tables (%s): sites %d, executed %d (match %d, mismatch %d), static defined %d, no_bound %d, "
			+ "table_conflict %d, entries %d, new targets disassembled %d, other_page %d, inside %d, bad_flow %d; instructions %d -> %d -> %s",
			apply ? "apply" : "verify", cnt[0], cnt[1], cnt[2], cnt[3], cnt[4], cnt[5], cnt[6], cnt[7], cnt[8], cnt[9], cnt[10], cnt[11],
			before, listing.getNumInstructions(), tOut));
	}
}
