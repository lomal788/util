// include/**/*.h 의 타입, 함수 프로토타입, 전역 변수 타입을 Ghidra 에 반영한다.
// 타입과 프로토타입은 헤더에서 고치고 이 스크립트로 Ghidra 에 넣는다(반대 방향은 없다).
//
// 1. 헤더 파일 이름으로 된 루트 카테고리(예: /spas_types.h)를 지우고 헤더를 다시 파싱한다.
//    이 카테고리의 타입은 헤더가 주인이다. Ghidra 에서 직접 고치면 다음 실행 때 사라진다.
// 2. 함수 프로토타입: 같은 이름의 함수가 프로그램에 하나 있으면 시그니처를 적용한다. 호출 규약은 유지한다.
// 3. 전역 변수: "extern 타입 이름[...];" 선언과 같은 이름의 심볼이 있으면 그 주소에 타입을 적용한다.
//
// 파싱 조건: -D__GHIDRA__ 가 정의된다. Cosmic 전용 키워드(@far, @interrupt 등)는 매크로로 감싸고
// __GHIDRA__ 에서는 빈 매크로가 되게 한다. Ghidra 의 HCS12X 데이터 구성은 int 가 4바이트라서
// -Dint=short 로 파싱한다(Cosmic int 는 2바이트). "short int", "long int" 처럼 쓰지 말고 short, long 만 쓴다.
//@category SPAS
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Iterator;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.cmd.function.FunctionRenameOption;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.cparser.C.CParserUtils;
import ghidra.app.util.cparser.C.CParserUtils.CParseResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.Category;
import ghidra.program.model.data.DataType;
import ghidra.program.model.data.DataTypeManager;
import ghidra.program.model.data.FunctionDefinition;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.util.data.DataTypeParser;
import ghidra.util.data.DataTypeParser.AllowedDataTypes;

public class SpasImportHeaders extends GhidraScript {

	static final String[] PARSE_ARGS = { "-D__GHIDRA__", "-Dint=short" };
	static final Pattern EXTERN = Pattern.compile(
		"\\bextern\\s+([A-Za-z_][\\w\\s]*?)\\s*(\\*[\\s*]*)?\\b([A-Za-z_]\\w*)\\s*((?:\\[[^\\]]*\\]\\s*)*);");

	@Override
	protected void run() throws Exception {
		File include = new File(SpasPaths.root(this), "include");
		List<File> headers = new ArrayList<>();
		collect(include, headers);
		if (headers.isEmpty()) {
			println("no headers in " + include);
			return;
		}
		Collections.sort(headers);
		DataTypeManager dtm = currentProgram.getDataTypeManager();

		for (File h : headers) {
			Category old = dtm.getRootCategory().getCategory(h.getName());
			if (old != null) dtm.getRootCategory().removeCategory(h.getName(), monitor);
		}
		String[] files = headers.stream().map(File::getAbsolutePath).toArray(String[]::new);
		CParseResults res = CParserUtils.parseHeaderFiles(new DataTypeManager[0], files,
			new String[] { include.getAbsolutePath() }, PARSE_ARGS, dtm, monitor);
		if (!res.successful()) {
			printerr(res.getFormattedParseMessage(null));
			throw new IllegalStateException("header parse failed");
		}
		println("parsed " + headers.size() + " headers");

		int applied = 0, missing = 0, ambiguous = 0;
		List<String> missingNames = new ArrayList<>();
		for (File h : headers) {
			Category cat = dtm.getRootCategory().getCategory(h.getName());
			if (cat == null) continue;
			// 파서는 프로토타입을 /<헤더 이름>/functions 하위 카테고리에 둔다
			for (DataType dt : allTypes(cat)) {
				if (!(dt instanceof FunctionDefinition fd)) continue;
				List<Function> fs = getGlobalFunctions(fd.getName());
				if (fs.isEmpty()) {
					missing++;
					missingNames.add(fd.getName());
					continue;
				}
				if (fs.size() > 1) {
					printerr("ambiguous function name: " + fd.getName());
					ambiguous++;
					continue;
				}
				Function f = fs.get(0);
				String conv = f.getCallingConventionName();
				new ApplyFunctionSignatureCmd(f.getEntryPoint(), fd, SourceType.USER_DEFINED, true,
					FunctionRenameOption.NO_CHANGE).applyTo(currentProgram, monitor);
				f.setCallingConvention(conv);
				applied++;
			}
		}
		println("prototypes applied " + applied + ", not in program " + missing + ", ambiguous " + ambiguous);
		if (!missingNames.isEmpty()) println("  not in program: " + String.join(", ", missingNames));

		int vars = 0, varMissing = 0;
		DataTypeParser parser = new DataTypeParser(dtm, dtm, null, AllowedDataTypes.ALL);
		for (File h : headers) {
			String text = new String(Files.readAllBytes(h.toPath()), StandardCharsets.UTF_8)
					.replaceAll("(?s)/\\*.*?\\*/", " ").replaceAll("//[^\\n]*", " ");
			Matcher m = EXTERN.matcher(text);
			while (m.find()) {
				String base = m.group(1).replaceAll("\\b(volatile|const|extern|static)\\b", " ").trim().replaceAll("\\s+", " ");
				if (base.equals("int")) base = "short";
				String stars = m.group(2) == null ? "" : m.group(2).replaceAll("\\s", "");
				String dims = m.group(4).replaceAll("\\s", "");
				String name = m.group(3);
				Address a = globalAddress(name);
				if (a == null) {
					varMissing++;
					continue;
				}
				DataType dt = parser.parse(base + stars + dims);
				clearListing(a, a.add(Math.max(dt.getLength(), 1) - 1));
				createData(a, dt);
				vars++;
			}
		}
		println("global variable types applied " + vars + ", not in program " + varMissing);
	}

	Address globalAddress(String name) {
		Iterator<Symbol> it = currentProgram.getSymbolTable().getSymbols(name).iterator();
		Address found = null;
		while (it.hasNext()) {
			Symbol s = it.next();
			if (!s.isGlobal() || !s.getAddress().isMemoryAddress()) continue;
			if (found != null) return null;
			found = s.getAddress();
		}
		return found;
	}

	static List<DataType> allTypes(Category cat) {
		List<DataType> out = new ArrayList<>(List.of(cat.getDataTypes()));
		for (Category sub : cat.getCategories()) out.addAll(allTypes(sub));
		return out;
	}

	static void collect(File dir, List<File> out) {
		File[] list = dir.listFiles();
		if (list == null) return;
		for (File f : list) {
			if (f.isDirectory()) collect(f, out);
			else if (f.getName().endsWith(".h")) out.add(f);
		}
	}
}
