// 함수 탐색. analyzeHeadless 의 -postScript 로 SpasCallConv.java 보다 먼저 실행한다.
//
// 자동 분석만으로는 main 에서 직접 이어지는 코드밖에 찾지 못한다.
//  - HCS12X 언어의 CALL 은 PPAGE 를 바꾸는 p-code 때문에 COMPUTED_CALL 참조로만 남아 대상이 디스어셈블되지 않는다.
//  - 대부분의 작업 함수는 스케줄러 표나 함수 포인터로 호출된다.
// 그래서 다음 세 가지를 반복한다.
//  1. 원본 바이트의 CALL 패턴(4A hh ll pp)이 같은 대상을 2번 이상 가리키면 진입점 후보로 넣는다.
//  2. 디스어셈블된 코드의 호출 참조 대상을 함수로 만든다.
//  3. 함수 끝(RTC/RTS/RTI/무조건 분기) 바로 다음 바이트가 비어 있으면 그 자리에서 이어지는 함수를 만든다.
// 1, 3 으로 만든 함수는 복귀 명령(RTC/RTS/RTI)이나 기존 함수로의 꼬리 분기로 끝나고 디스어셈블 오류가
// 없을 때만 남긴다. 아니면 함수와 명령을 지우고 그 주소는 다시 시도하지 않는다(상수 표 등 데이터 영역).
//@category SPAS
import java.util.ArrayList;
import java.util.HashSet;
import java.util.Set;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.address.AddressSetView;
import ghidra.program.model.listing.BookmarkType;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;

public class SpasDiscover extends GhidraScript {

	AddressSet code = new AddressSet();
	Set<Address> rejected = new HashSet<>();
	int rejectCount = 0;

	static boolean validPage(int pg) {
		return (pg >= 0xE0 && pg <= 0xE7) || pg >= 0xF0;
	}

	@Override
	protected void run() throws Exception {
		for (MemoryBlock b : currentProgram.getMemory().getBlocks()) {
			if (b.isExecute()) code.add(b.getStart(), b.getEnd());
		}
		int seeded = makeFunctions(rawCallTargets(2), true);
		analyzeChanges(currentProgram);
		println("raw CALL seeds: " + seeded + " functions, total " + count() + ", rejected " + rejectCount);
		for (int round = 1; round <= 200; round++) {
			int a = makeFunctions(callTargets(), false);
			int b = makeFunctions(adjacentStarts(), true);
			analyzeChanges(currentProgram);
			println("round " + round + ": call targets +" + a + ", adjacent +" + b + ", total " + count()
				+ ", rejected " + rejectCount);
			if (a + b == 0) break;
		}
	}

	int count() {
		return currentProgram.getFunctionManager().getFunctionCount();
	}

	/** 원본 바이트의 CALL ext (4A hh ll pp) 대상 중 minCount 번 이상 나오는 것 */
	List<Address> rawCallTargets(int minCount) throws Exception {
		Map<Long, Integer> hits = new TreeMap<>();
		for (MemoryBlock b : currentProgram.getMemory().getBlocks()) {
			if (!b.isExecute()) continue;
			byte[] buf = new byte[(int) b.getSize()];
			b.getBytes(b.getStart(), buf);
			for (int i = 0; i + 3 < buf.length; i++) {
				if ((buf[i] & 0xFF) != 0x4A) continue;
				int hi = buf[i + 1] & 0xFF, lo = buf[i + 2] & 0xFF, pg = buf[i + 3] & 0xFF;
				if (hi < 0x80 || hi > 0xBF || !validPage(pg)) continue;
				long g = 0x400000L | ((long) pg << 14) | (((hi << 8) | lo) & 0x3FFF);
				hits.merge(g, 1, Integer::sum);
			}
		}
		List<Address> out = new ArrayList<>();
		for (Map.Entry<Long, Integer> e : hits.entrySet()) {
			if (e.getValue() >= minCount) out.add(toAddr(e.getKey()));
		}
		return out;
	}

	/** 디스어셈블된 코드의 호출 참조 대상 */
	List<Address> callTargets() {
		List<Address> out = new ArrayList<>();
		ReferenceIterator it = currentProgram.getReferenceManager().getReferenceIterator(code.getMinAddress());
		while (it.hasNext()) {
			Reference r = it.next();
			if (r.getReferenceType().isCall() && code.contains(r.getToAddress())) out.add(r.getToAddress());
		}
		return out;
	}

	/** 함수 마지막 명령이 흐름을 끝내고, 바로 다음 바이트가 비어 있으며 채움값(FF)이 아닌 곳 */
	List<Address> adjacentStarts() throws Exception {
		List<Address> out = new ArrayList<>();
		for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
			Address end = f.getBody().getMaxAddress();
			Instruction last = getInstructionContaining(end);
			if (last == null || last.getFlowType().hasFallthrough()) continue;
			Address next = last.getMaxAddress().next();
			if (next == null || !code.contains(next)) continue;
			if (getInstructionContaining(next) != null || getDataContaining(next) != null) continue;
			if (getFunctionContaining(next) != null) continue;
			if ((getByte(next) & 0xFF) == 0xFF) continue;
			if (rejected.contains(next)) continue;
			out.add(next);
		}
		return out;
	}

	int makeFunctions(List<Address> targets, boolean verify) throws Exception {
		int made = 0;
		for (Address t : targets) {
			if (getFunctionAt(t) != null || rejected.contains(t)) continue;
			boolean fresh = false;
			if (getInstructionAt(t) == null) {
				if (getInstructionContaining(t) != null || getDataContaining(t) != null) continue; // 명령 중간이나 데이터
				new DisassembleCommand(t, null, true).applyTo(currentProgram, monitor);
				fresh = true;
			}
			if (getInstructionAt(t) == null) continue;
			Function owner = getFunctionContaining(t);
			if (owner != null && !owner.getEntryPoint().equals(t)) continue; // 다른 함수 본문 안
			if (!new CreateFunctionCmd(t).applyTo(currentProgram, monitor)) continue;
			Function f = getFunctionAt(t);
			if (verify && f != null && !plausible(f)) {
				AddressSet body = new AddressSet(f.getBody());
				removeFunction(f);
				if (fresh) clearListing(body);
				rejected.add(t);
				rejectCount++;
				continue;
			}
			made++;
		}
		return made;
	}

	/** 복귀 명령이나 기존 함수로의 꼬리 분기로 끝나고, 본문에 디스어셈블 오류 표시가 없는 함수 */
	boolean plausible(Function f) {
		AddressSetView errors = currentProgram.getBookmarkManager().getBookmarkAddresses(BookmarkType.ERROR);
		if (errors.intersects(f.getBody())) return false;
		Address next = f.getBody().getMaxAddress().next();
		if (next != null && errors.contains(next)) return false;
		boolean ends = false;
		for (Instruction ins : currentProgram.getListing().getInstructions(f.getBody(), true)) {
			String m = ins.getMnemonicString().toUpperCase();
			if (m.equals("RTC") || m.equals("RTS") || m.equals("RTI")) {
				ends = true;
			}
			else if (!ins.getFlowType().hasFallthrough() && ins.getFlowType().isJump()) {
				for (Address to : ins.getFlows()) {
					Function g = getFunctionAt(to);
					if (g != null && !g.equals(f)) ends = true; // 꼬리 분기
				}
			}
		}
		return ends;
	}
}
