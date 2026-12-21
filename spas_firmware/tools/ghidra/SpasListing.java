// 주소 범위의 Ghidra 목록(명령·데이터·레이블)을 텍스트로 쓴다. 분석 참고용, 읽기 전용.
// 인자: <출력 파일> <시작>-<끝> [<시작>-<끝> ...]   글로벌 16진수 주소. 함수 이름을 주면 그 함수 본문 전체.
//@category SPAS
import java.io.File;
import java.io.PrintWriter;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSetView;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Symbol;

public class SpasListing extends GhidraScript {

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		try (PrintWriter out = new PrintWriter(new File(args[0]), "UTF-8")) {
			for (int i = 1; i < args.length; i++) {
				AddressSetView set;
				String a = args[i];
				if (a.contains("-")) {
					String[] p = a.split("-");
					set = new ghidra.program.model.address.AddressSet(toAddr(Long.parseLong(p[0], 16)), toAddr(Long.parseLong(p[1], 16)));
				}
				else {
					Function f = getFunctionAt(toAddr(Long.parseLong(a, 16)));
					if (f == null) f = getFunctionContaining(toAddr(Long.parseLong(a, 16)));
					if (f == null) { out.println("// no function at " + a); continue; }
					set = f.getBody();
					out.println("// ==== " + f.getName() + " " + f.getEntryPoint());
				}
				for (CodeUnit cu : currentProgram.getListing().getCodeUnits(set, true)) {
					Address ad = cu.getAddress();
					for (Symbol s : getSymbols(ad.toString(), null)) out.println(s.getName() + ":");
					Symbol ps = currentProgram.getSymbolTable().getPrimarySymbol(ad);
					if (ps != null && ps.getSource() != ghidra.program.model.symbol.SourceType.DEFAULT) out.println(ps.getName() + ":");
					StringBuilder b = new StringBuilder();
					for (byte x : cu.getBytes()) b.append(String.format("%02x ", x & 0xFF));
					String text = cu instanceof Instruction ? cu.toString() : "DATA " + cu.toString();
					String c = cu.getComment(CodeUnit.EOL_COMMENT);
					out.printf("  %s %-6s %-18s %s%s%n", ad, SpasPaths.local(ad.getOffset()), b.toString().trim(), text, c == null ? "" : "  ; " + c);
				}
				out.println();
			}
		}
	}
}
