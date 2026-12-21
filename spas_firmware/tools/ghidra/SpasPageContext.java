// G 명령(GLDAA, GSTD 등)마다 GPAGE 문맥값을 명령 단위로 지정하고, 그 값으로 다시 디스어셈블해 참조를 고친다.
//
// Ghidra 의 HCS12X 언어는 GPAGE 를 레지스터 문맥으로만 보고, `MOVB #$vv,$0010` 같은 메모리 쓰기를 따라가지 않는다.
// 그래서 G 명령마다 앞쪽 명령을 거슬러 올라가며(fall-through 경로만, 최대 MAX_BACK 개) GPAGE(0x0010)를 쓰는 명령을 찾는다.
//  - `MOVB #$vv,$0010` (18 0B vv 00 10): 값 vv 를 그 G 명령에만 지정한다.
//  - `STAA/STAB $0010`, `MOVB 메모리,$0010` 등: 값이 실행 중에 정해진다. 기본값을 두고 목록에 남긴다.
//  - 찾지 못함: 구역 기본값(SpasContext, 앱 0F, 부트로더 7F)을 둔다. Cosmic 코드는 GPAGE 를 바꾸면 기본값으로 되돌리므로
//    쓰기가 보이지 않는 G 명령은 기본값을 물려받는다(inherit). 호출 명령을 만나 멈춘 곳은 inherit_call.
// 거슬러 가다 분기로 들어오는 지점을 만나면, 들어오는 분기가 루프의 되돌아오는 분기(이미 지나온 구간이나 G 명령 뒤 64바이트 안,
// 그 사이 GPAGE 쓰기 없음)일 때만 계속 간다.
// 다른 곳에서 들어오면 값을 단정할 수 없어 멈춘다(inherit).
// 결과 목록: build/ghidra_gpage.csv (address,gpage,source,writer)
//   source = movb_imm | dynamic | inherit_call | inherit
// 에뮬레이터 실행값과의 대조: tools/emu/check_gpage.py
//
// 기존 프로젝트에 적용:  analyzeHeadless ghidra SPAS -process P-Flash.bin -noanalysis -scriptPath tools/ghidra -postScript SpasPageContext.java
//@category SPAS
import java.io.File;
import java.io.PrintWriter;
import java.math.BigInteger;
import java.util.ArrayList;
import java.util.List;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.listing.ProgramContext;
import ghidra.program.model.symbol.Reference;

public class SpasPageContext extends GhidraScript {

	static final int MAX_BACK = 32;

	static boolean isG(Instruction in) {
		String m = in.getMnemonicString().toUpperCase();
		return m.startsWith("GLD") || m.startsWith("GST");
	}

	/** 명령 바이트가 GPAGE(0x0010) 확장 주소 쓰기인가 */
	static boolean writesGpage(byte[] b) {
		int n = b.length;
		if (n >= 3 && (b[n - 2] & 0xFF) == 0x00 && (b[n - 1] & 0xFF) == 0x10) {
			int op = b[0] & 0xFF;
			if (op == 0x7A || op == 0x7B || op == 0x7C || op == 0x79) return true;   // STAA/STAB/STD/CLR ext
			if (op == 0x18 && n >= 4) {
				int op2 = b[1] & 0xFF;
				return op2 == 0x0B || op2 == 0x0C || op2 == 0x0D || op2 == 0x03 || op2 == 0x04 || op2 == 0x05; // MOVB/MOVW → ext
			}
		}
		return false;
	}

	/** in 으로 들어오는 분기 중 [lo, hi](이미 지나온 구간) 밖에서 오는 것이 있는가 */
	boolean hasFlowInFromOutside(Instruction in, Address lo, Address hi) {
		for (Reference r : currentProgram.getReferenceManager().getReferencesTo(in.getAddress())) {
			if (!r.getReferenceType().isFlow()) continue;
			Address f = r.getFromAddress();
			if (f.compareTo(lo) >= 0 && f.compareTo(hi) <= 0) continue;
			// G 명령 뒤 64바이트 안에서 되돌아오는 루프 분기는, 그 사이에 GPAGE 쓰기가 없으면 값이 같다
			if (f.compareTo(hi) > 0 && f.subtract(hi) <= 0x40 && !writerBetween(hi, f)) continue;
			return true;
		}
		return false;
	}

	/** (a, b] 구간의 명령 중 GPAGE 를 쓰는 것이 있는가 */
	boolean writerBetween(Address a, Address b) {
		InstructionIterator it = currentProgram.getListing().getInstructions(a, true);
		while (it.hasNext()) {
			Instruction in = it.next();
			if (in.getAddress().compareTo(b) > 0) break;
			try {
				if (writesGpage(in.getBytes())) return true;
			}
			catch (Exception ex) {
				return true;
			}
		}
		return false;
	}

	static boolean isCall(Instruction in) {
		return in.getFlowType().isCall();
	}

	@Override
	protected void run() throws Exception {
		SpasContext.setDefaults(currentProgram);
		Listing listing = currentProgram.getListing();
		ProgramContext ctx = currentProgram.getProgramContext();
		Register gpage = currentProgram.getRegister("GPAGE");

		List<Address> gs = new ArrayList<>();
		InstructionIterator it = listing.getInstructions(true);
		while (it.hasNext()) {
			Instruction in = it.next();
			if (isG(in)) gs.add(in.getAddress());
		}

		int[] count = new int[4];
		String[] names = { "movb_imm", "dynamic", "inherit_call", "inherit" };
		File outFile = new File(SpasPaths.root(this), "build/ghidra_gpage.csv");
		outFile.getParentFile().mkdirs();
		AddressSet redo = new AddressSet();
		try (PrintWriter out = new PrintWriter(outFile, "UTF-8")) {
			out.println("address,gpage,source,writer");
			for (Address a : gs) {
				Instruction g = listing.getInstructionAt(a);
				int value = SpasContext.defaultGpage(a.getOffset());
				int kind = 3;
				Address writer = null;
				Instruction p = g;
				for (int i = 0; i < MAX_BACK; i++) {
					// p 로 분기해 들어오는 경로가 있으면 합류점이라 앞쪽 값을 단정할 수 없다
					if (hasFlowInFromOutside(p, p.getAddress(), g.getMaxAddress())) break;
					Address from = p.getFallFrom();
					if (from == null) break;
					p = listing.getInstructionAt(from);
					if (p == null) break;
					byte[] b = p.getBytes();
					if (writesGpage(b)) {
						writer = p.getAddress();
						if ((b[0] & 0xFF) == 0x18 && (b[1] & 0xFF) == 0x0B) {
							value = b[2] & 0xFF;
							kind = 0;
						}
						else {
							kind = 1;
						}
						break;
					}
					if (isCall(p)) {
						kind = 2;
						break;
					}
				}
				count[kind]++;
				out.printf("%06X,%02X,%s,%s%n", a.getOffset(), value, names[kind],
					writer == null ? "" : String.format("%06X", writer.getOffset()));
				ctx.setValue(gpage, a, g.getMaxAddress(), BigInteger.valueOf(value));
				redo.add(a, g.getMaxAddress());
			}
		}

		// 지정한 값으로 G 명령만 다시 디스어셈블해 기본 참조를 다시 만든다(주석·라벨은 주소에 남는다)
		int redone = 0;
		for (Address a : gs) {
			Instruction g = listing.getInstructionAt(a);
			Address end = g.getMaxAddress();
			listing.clearCodeUnits(a, end, false);
			DisassembleCommand cmd = new DisassembleCommand(new AddressSet(a, end), new AddressSet(a, end), true);
			cmd.applyTo(currentProgram, monitor);
			if (listing.getInstructionAt(a) != null) redone++;
		}
		println("G instructions " + gs.size() + ": movb_imm " + count[0] + ", dynamic " + count[1]
			+ ", inherit after call " + count[2] + ", inherit " + count[3] + "; redisassembled " + redone
			+ " -> " + outFile);
	}
}
