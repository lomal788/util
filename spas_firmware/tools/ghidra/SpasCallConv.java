// 분석이 끝난 뒤 모든 함수에 Cosmic 호출 규약을 지정한다. analyzeHeadless 의 -postScript 로 실행한다.
//  RTC 로 끝나면 __cosmic_far, RTS 면 __cosmic, RTI 면 인터럽트(void(void), __cosmic)
//  복귀 명령으로 판단할 수 없으면 호출 방식(CALL 인지 JSR/BSR 인지)으로 정한다.
// 그다음 디컴파일러로 파라미터와 반환 타입을 식별해 함수 시그니처로 확정한다(Decompiler Parameter ID).
// 시그니처가 확정돼야 호출하는 쪽 디컴파일 결과에 스택 인자와 반환값이 나타난다.
//@category SPAS
import java.util.ArrayList;
import java.util.Map;
import java.util.TreeMap;

import ghidra.app.cmd.function.DecompilerParameterIdCmd;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.data.VoidDataType;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Function.FunctionUpdateType;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Parameter;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.SourceType;

public class SpasCallConv extends GhidraScript {

	@Override
	protected void run() throws Exception {
		Map<String, Integer> counts = new TreeMap<>();
		for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
			monitor.checkCancelled();
			String kind = classify(f);
			counts.merge(kind, 1, Integer::sum);
			switch (kind) {
				case "far":
					f.setCallingConvention("__cosmic_far");
					break;
				case "near":
					f.setCallingConvention("__cosmic");
					break;
				case "isr":
					f.setCallingConvention("__cosmic");
					f.replaceParameters(new ArrayList<Parameter>(), FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS,
						true, SourceType.USER_DEFINED);
					f.setReturnType(VoidDataType.dataType, SourceType.USER_DEFINED);
					break;
				default:
					break;
			}
		}
		println("calling conventions: " + counts);

		AddressSet entries = new AddressSet();
		int n = 0;
		for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
			if (f.getSignatureSource() != SourceType.USER_DEFINED) {
				entries.add(f.getEntryPoint());
				n++;
			}
		}
		long t0 = System.currentTimeMillis();
		// 호출되는 함수의 시그니처가 먼저 정해져야 호출부 인자가 맞게 나오므로 두 번 돌린다.
		for (int pass = 1; pass <= 2; pass++) {
			new DecompilerParameterIdCmd("SPAS parameter ID", entries, SourceType.ANALYSIS, true, true, 60)
				.applyTo(currentProgram, monitor);
			println("parameter ID pass " + pass + ": " + n + " functions, "
				+ (System.currentTimeMillis() - t0) / 1000 + "s");
		}
	}

	String classify(Function f) {
		boolean rtc = false, rts = false, rti = false;
		for (Instruction ins : currentProgram.getListing().getInstructions(f.getBody(), true)) {
			String m = ins.getMnemonicString().toUpperCase();
			if (m.equals("RTC")) rtc = true;
			else if (m.equals("RTS")) rts = true;
			else if (m.equals("RTI")) rti = true;
		}
		if (rti && !rtc && !rts) return "isr";
		if (rtc && !rts) return "far";
		if (rts && !rtc) return "near";
		// 복귀 명령이 없거나 섞여 있으면 호출부의 명령으로 판단
		int calls = 0, jsrs = 0;
		for (Reference r : getReferencesTo(f.getEntryPoint())) {
			if (!r.getReferenceType().isCall()) continue;
			Instruction ins = getInstructionAt(r.getFromAddress());
			if (ins == null) continue;
			String m = ins.getMnemonicString().toUpperCase();
			if (m.equals("CALL")) calls++;
			else if (m.equals("JSR") || m.equals("BSR")) jsrs++;
		}
		if (calls > 0 && jsrs == 0) return "far";
		if (jsrs > 0 && calls == 0) return "near";
		return "unknown";
	}
}
