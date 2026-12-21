// 실행 중 관찰한 JMP [D,PC] 분기표를 Ghidra 에 데이터 표로 정의하고, 실행되지 않은 항목의 도착지까지 디스어셈블한다.
// 입력: build/emu/run_can_indirect.csv (src,dst,count,src_bytes)  — tools/emu/run_can.py 가 만든다.
//       build/emu/run_can_exec.txt      실행한 명령 시작 주소(표 자리에 실행된 명령이 있으면 표로 바꾸지 않는다)
// 인자(선택): 0 = indirect csv, 1 = exec txt (spas_firmware 기준 경로)
//
// 원본의 분기표는 모두 다음 꼴이다(Cosmic switch):
//     CMPB #n / CPD #n ; BCC(LBCC) 기본 ; ASLD ; JMP [D,PC] ; 표: 16비트 로컬 주소 n 개
// - 항목 수 n 은 앞의 비교값에서 읽는다(BHI 면 n+1). 표 끝이 관찰된 가장 앞 도착지를 넘으면 쓰지 않고 그 도착지까지로 줄인다(bound=clipped).
// - 표 자리에 있던 코드 단위(분석기가 잘못 디스어셈블한 명령, 데이터)는 지우고 word[n] 배열을 만든다. 실행된 명령이 있으면 건드리지 않는다.
// - 항목마다 JMP 에서 도착지로 COMPUTED_JUMP 참조, 표 칸에서 DATA 참조를 넣는다.
// - 도착지가 다른 명령의 중간이면 디스어셈블하지 않고 conflict 로 남긴다. 아니면 디스어셈블한다.
// - 마지막에 그 함수 본문을 다시 계산한다.
// 결과: build/ghidra_jump_tables.csv (표 단위), build/ghidra_jump_entries.csv (항목 단위)
//@category SPAS
import java.io.File;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.TreeMap;
import java.util.TreeSet;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.ArrayDataType;
import ghidra.program.model.data.WordDataType;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.RefType;
import ghidra.program.model.symbol.ReferenceManager;
import ghidra.program.model.symbol.SourceType;

public class SpasJumpTables extends GhidraScript {

	Memory mem;

	int u8(long g) throws Exception {
		return mem.getByte(SpasContext.addr(currentProgram, g)) & 0xFF;
	}

	/** 표 항목(로컬 16비트)을 글로벌 주소로. 바꿀 수 없으면 -1 */
	long toGlobal(long src, int v) {
		int page = (int) ((src >> 14) & 0xFF);
		if (v >= 0xC000) return 0x7FC000L | (v & 0x3FFF);
		if (v >= 0x8000) {
			if (page == 0xFD || page == 0xFF) {
				Register pp = currentProgram.getRegister("PPAGE");
				java.math.BigInteger val = currentProgram.getProgramContext().getValue(pp, SpasContext.addr(currentProgram, src), false);
				if (val == null) return -1;
				page = val.intValue();
			}
			return 0x400000L | ((long) page << 14) | (v & 0x3FFF);
		}
		if (v >= 0x4000) return 0x7F4000L | (v & 0x3FFF);
		return -1;
	}

	/** 앞의 비교에서 항목 수. 찾지 못하면 -1. how[0] 에 근거 */
	int boundFromCompare(long src, String[] how) throws Exception {
		if (u8(src - 1) != 0x59 && u8(src - 1) != 0x58) return -1;   // ASLD / ASLB
		long end;
		int br;
		if (u8(src - 5) == 0x18 && (u8(src - 4) == 0x24 || u8(src - 4) == 0x22)) { end = src - 5; br = u8(src - 4); }
		else if (u8(src - 3) == 0x24 || u8(src - 3) == 0x22) { end = src - 3; br = u8(src - 3); }
		else return -1;
		int n;
		if (u8(end - 2) == 0xC1) { n = u8(end - 1); how[0] = String.format("CMPB #%d", n); }
		else if (u8(end - 3) == 0x8C) { n = u8(end - 2) << 8 | u8(end - 1); how[0] = String.format("CPD #%d", n); }
		else return -1;
		if (br == 0x22) { n++; how[0] += " BHI"; }
		else how[0] += " BCC";
		return n;
	}

	@Override
	protected void run() throws Exception {
		mem = currentProgram.getMemory();
		File root = SpasPaths.root(this);
		String[] args = getScriptArgs();
		File inInd = new File(root, args.length > 0 ? args[0] : "build/emu/run_can_indirect.csv");
		File inExec = new File(root, args.length > 1 ? args[1] : "build/emu/run_can_exec.txt");

		TreeMap<Long, TreeSet<Long>> sites = new TreeMap<>();
		List<String> lines = Files.readAllLines(inInd.toPath());
		for (String ln : lines.subList(1, lines.size())) {
			String[] f = ln.split(",");
			if (f.length < 4 || !f[3].startsWith("05 ff")) continue;
			sites.computeIfAbsent(Long.parseLong(f[0], 16), k -> new TreeSet<>()).add(Long.parseLong(f[1], 16));
		}
		Set<Long> executed = new HashSet<>();
		for (String ln : Files.readAllLines(inExec.toPath()))
			if (!ln.isBlank()) executed.add(Long.parseLong(ln.trim(), 16));

		Listing listing = currentProgram.getListing();
		ReferenceManager rm = currentProgram.getReferenceManager();
		int tables = 0, skipped = 0, entriesAll = 0, newTargets = 0, conflicts = 0, already = 0, failed = 0;
		long before = listing.getNumInstructions();
		File tOut = new File(root, "build/ghidra_jump_tables.csv");
		File eOut = new File(root, "build/ghidra_jump_entries.csv");
		try (PrintWriter tw = new PrintWriter(tOut, "UTF-8"); PrintWriter ew = new PrintWriter(eOut, "UTF-8")) {
			tw.println("jmp,local,table,entries,bound,observed_targets,unobserved_targets,disassembled,conflicts,result");
			ew.println("jmp,index,entry_addr,value,target,local,observed,result");
			for (var site : sites.entrySet()) {
				long src = site.getKey();
				TreeSet<Long> seen = site.getValue();
				long base = src + 2;
				String[] how = { "" };
				int n = boundFromCompare(src, how);
				long minT = seen.isEmpty() ? Long.MAX_VALUE : seen.first();
				String bound = how[0];
				if (n <= 0 || n > 256) { n = (minT != Long.MAX_VALUE && minT > base) ? (int) ((minT - base) / 2) : 0; bound = "observed"; }
				else if (minT > base && base + 2L * n > minT) { n = (int) ((minT - base) / 2); bound += " clipped"; }
				if (n <= 0) {
					tw.printf("%06X,%s,%06X,0,%s,%d,0,0,0,no_bound%n", src, SpasPaths.local(src), base, bound, seen.size());
					skipped++;
					continue;
				}
				boolean execInTable = false;
				for (long a = base; a < base + 2L * n; a++) if (executed.contains(a)) execInTable = true;
				if (execInTable) {
					tw.printf("%06X,%s,%06X,%d,%s,%d,0,0,0,executed_code_in_table%n", src, SpasPaths.local(src), base, n, bound, seen.size());
					skipped++;
					continue;
				}
				Address ab = SpasContext.addr(currentProgram, base);
				Address ae = SpasContext.addr(currentProgram, base + 2L * n - 1);
				listing.clearCodeUnits(ab, ae, false);
				currentProgram.getBookmarkManager().removeBookmarks(new ghidra.program.model.address.AddressSet(ab, ae), "Error", monitor);
				listing.createData(ab, new ArrayDataType(WordDataType.dataType, n, 2));
				createLabel(ab, String.format("switchD_%06X", src), true, SourceType.USER_DEFINED);
				setPlateComment(ab, String.format("JMP [D,PC] %s 분기표 %d 항목 (%s). 실행 관찰 %d개 도착지", SpasPaths.local(src), n, bound,
					seen.size()));
				Address asrc = SpasContext.addr(currentProgram, src);
				int unobserved = 0, dis = 0, conf = 0;
				Set<Long> doneTargets = new HashSet<>();
				for (int i = 0; i < n; i++) {
					long ea = base + 2L * i;
					int v = u8(ea) << 8 | u8(ea + 1);
					long t = toGlobal(src, v);
					entriesAll++;
					boolean obs = seen.contains(t);
					if (!obs) unobserved++;
					String result;
					if (t < 0 || mem.getBlock(SpasContext.addr(currentProgram, t)) == null) {
						result = "bad_address";
						failed++;
					}
					else {
						Address at = SpasContext.addr(currentProgram, t);
						rm.addMemoryReference(SpasContext.addr(currentProgram, ea), at, RefType.DATA, SourceType.USER_DEFINED, 0);
						rm.addMemoryReference(asrc, at, RefType.COMPUTED_JUMP, SourceType.USER_DEFINED, CodeUnit.MNEMONIC);
						Instruction ins = listing.getInstructionAt(at);
						Instruction inside = listing.getInstructionContaining(at);
						if (ins != null) {
							result = "already_code";
							if (doneTargets.add(t)) already++;
						}
						else if (inside != null) {
							result = String.format("conflict(inside %06X)", inside.getAddress().getOffset());
							if (doneTargets.add(t)) { conf++; conflicts++; }
						}
						else {
							new DisassembleCommand(at, null, true).applyTo(currentProgram, monitor);
							if (listing.getInstructionAt(at) != null) {
								result = "disassembled";
								if (doneTargets.add(t)) { dis++; newTargets++; }
							}
							else {
								result = "failed";
								failed++;
							}
						}
					}
					ew.printf("%06X,%d,%06X,%04X,%06X,%s,%d,%s%n", src, i, ea, v, Math.max(t, 0), t >= 0 ? SpasPaths.local(t) : "",
						obs ? 1 : 0, result);
				}
				Function fn = getFunctionContaining(asrc);
				if (fn != null) CreateFunctionCmd.fixupFunctionBody(currentProgram, fn, monitor);
				tw.printf("%06X,%s,%06X,%d,%s,%d,%d,%d,%d,defined%n", src, SpasPaths.local(src), base, n, bound, seen.size(), unobserved,
					dis, conf);
				tables++;
			}
		}
		long after = listing.getNumInstructions();
		println("jump tables: defined " + tables + ", skipped " + skipped + ", entries " + entriesAll + ", new targets disassembled "
			+ newTargets + ", already code " + already + ", conflicts " + conflicts + ", failed " + failed + "; instructions " + before
			+ " -> " + after + " -> " + tOut + ", " + eOut);
	}
}
